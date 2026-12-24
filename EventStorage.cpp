#include "EventStorage.h"

#include <algorithm>
#include <map>
#include <utility>
#include <string>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <limits>
#include <functional>
#include <iomanip>
#include <vector>
#include <iostream>
#include <stdexcept>

using namespace std;

namespace {
    const char FILE_SIGNATURE[4] = {'S', 'E', 'V', 'T'};
    const uint32_t FILE_VERSION = 1;
    const uint32_t MAX_TEXT_LENGTH = 1000;

    string makeDateKey(const string& date) {
        return date.substr(6, 4) + date.substr(3, 2) + date.substr(0, 2);
    }
}

EventStorage::EventStorage(const string& name) : fileName(name) {
    ensureFile();
}

void EventStorage::ensureFile() const {
    filesystem::path parent = filesystem::path(fileName).parent_path();
    if (!parent.empty()) filesystem::create_directories(parent);

    if (!filesystem::exists(fileName)) {
        ofstream file(fileName, ios::binary);
        if (!file) throw runtime_error("Не удалось создать файл данных.");
        writeHeader(file);
        file.close();
        if (!file) throw runtime_error("Не удалось завершить создание файла данных.");
        return;
    }

    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл данных.");
    checkHeader(file);
}

void EventStorage::writeHeader(ofstream& file) const {
    file.write(FILE_SIGNATURE, sizeof(FILE_SIGNATURE));
    file.write(reinterpret_cast<const char*>(&FILE_VERSION), sizeof(FILE_VERSION));
    if (!file) throw runtime_error("Ошибка записи заголовка файла.");
}

void EventStorage::checkHeader(ifstream& file) const {
    char signature[4] = {};
    uint32_t version = 0;
    file.read(signature, sizeof(signature));
    file.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!file || !equal(signature, signature + 4, FILE_SIGNATURE) || version != FILE_VERSION)
        throw runtime_error("Файл данных имеет неверный формат или поврежден.");
}

void EventStorage::writeString(ostream& file, const string& value) const {
    if (value.size() > MAX_TEXT_LENGTH)
        throw runtime_error("Слишком длинное текстовое поле.");
    uint32_t length = static_cast<uint32_t>(value.size());
    file.write(reinterpret_cast<const char*>(&length), sizeof(length));
    file.write(value.data(), static_cast<streamsize>(length));
    if (!file) throw runtime_error("Ошибка записи текстового поля.");
}

string EventStorage::readString(istream& file, uint32_t maxLength) const {
    uint32_t length = 0;
    file.read(reinterpret_cast<char*>(&length), sizeof(length));
    if (!file || length > maxLength)
        throw runtime_error("Повреждено текстовое поле в файле.");
    string value(length, '\0');
    if (length > 0) file.read(&value[0], static_cast<streamsize>(length));
    if (!file) throw runtime_error("Файл данных неожиданно закончился.");
    return value;
}

void EventStorage::writeEvent(ostream& file, const Event& event) const {
    file.write(reinterpret_cast<const char*>(&event.id), sizeof(event.id));
    writeString(file, event.date);
    writeString(file, event.type);
    writeString(file, event.description);
    writeString(file, event.source);
    file.write(reinterpret_cast<const char*>(&event.severity), sizeof(event.severity));
    writeString(file, event.status);
    if (!file) throw runtime_error("Ошибка записи события.");
}

bool EventStorage::readEvent(istream& file, Event& event) const {
    int id = 0;
    file.read(reinterpret_cast<char*>(&id), sizeof(id));
    if (file.gcount() == 0 && file.eof()) return false;
    if (!file) throw runtime_error("Повреждена запись события: не удалось прочитать идентификатор.");

    event.id = id;
    event.date = readString(file, 10);
    event.type = readString(file, 150);
    event.description = readString(file, 900);
    event.source = readString(file, 100);
    file.read(reinterpret_cast<char*>(&event.severity), sizeof(event.severity));
    if (!file) throw runtime_error("Повреждена запись события: не удалось прочитать критичность.");
    event.status = readString(file, 90);

    string error;
    if (!isValidEvent(event, error))
        throw runtime_error("В файле обнаружена некорректная запись: " + error);
    return true;
}

int EventStorage::getNextId() const {
    if (!filesystem::exists(fileName)) return 1;

    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для чтения.");
    checkHeader(file);

    int nextId = 1;
    Event event;
    while (readEvent(file, event)) {
        if (event.id >= nextId) {
            if (event.id == numeric_limits<int>::max())
                throw runtime_error("Достигнут предел идентификаторов событий.");
            nextId = event.id + 1;
        }
    }
    return nextId;
}
vector<Event> EventStorage::getAllEvents() const {
    ensureFile();

    ifstream file(fileName, ios::binary);

    if (!file) {
        throw runtime_error("Failed to open event file.");
    }

    checkHeader(file);

    vector<Event> events;
    Event event;

    while (readEvent(file, event)) {
        events.push_back(event);
    }

    return events;
}


void EventStorage::printAll(ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для чтения.");
    checkHeader(file);

    bool hasRecords = false;
    Event event;
    while (readEvent(file, event)) {
        hasRecords = true;
        output << "\nID: " << event.id
               << "\nДата: " << event.date
               << "\nТип: " << event.type
               << "\nОписание: " << event.description
               << "\nИсточник: " << event.source
               << "\nКритичность: " << severityToString(event.severity)
               << "\nСтатус: " << event.status
               << "\n";
    }
    if (!hasRecords) output << "Записей нет.\n";
}

void EventStorage::printStatistics(ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для анализа.");
    checkHeader(file);

    int total = 0;
    int severityCounts[4] = {0, 0, 0, 0};
    map<string, int> typeCounts;
    Event event;

    while (readEvent(file, event)) {
        ++total;
        ++severityCounts[event.severity];
        ++typeCounts[event.type];
    }

    if (total == 0) {
        output << "Нет данных для анализа.\n";
        return;
    }

    output << "\nАнализ событий\n";
    output << "Всего событий: " << total << "\n";
    output << "Низкая критичность: " << severityCounts[1] << "\n";
    output << "Средняя критичность: " << severityCounts[2] << "\n";
    output << "Высокая критичность: " << severityCounts[3] << "\n";
    output << "Количество событий по типам:\n";
    for (const auto& item : typeCounts)
        output << "  " << item.first << ": " << item.second << "\n";

    if (severityCounts[3] > 0)
        output << "Внимание: зарегистрировано событий высокой критичности: "
               << severityCounts[3] << "\n";
}

void EventStorage::printEventsByDateRange(const string& startDate,
                                                const string& endDate,
                                                ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для анализа периода.");
    checkHeader(file);

    const string startKey = makeDateKey(startDate);
    const string endKey = makeDateKey(endDate);
    int total = 0;
    int severityCounts[4] = {0, 0, 0, 0};
    Event event;

    output << "\nСобытия за период с " << startDate << " по " << endDate << "\n";
    while (readEvent(file, event)) {
        const string currentKey = makeDateKey(event.date);
        if (currentKey >= startKey && currentKey <= endKey) {
            ++total;
            ++severityCounts[event.severity];
            output << "\nID: " << event.id
                   << "\nДата: " << event.date
                   << "\nТип: " << event.type
                   << "\nОписание: " << event.description
                   << "\nИсточник: " << event.source
                   << "\nКритичность: " << severityToString(event.severity)
                   << "\nСтатус: " << event.status
                   << "\n";
        }
    }

    if (total == 0) {
        output << "За выбранный период событий нет.\n";
        return;
    }

    output << "\nИтого за период: " << total << "\n";
    output << "Низкая критичность: " << severityCounts[1] << "\n";
    output << "Средняя критичность: " << severityCounts[2] << "\n";
    output << "Высокая критичность: " << severityCounts[3] << "\n";
}

void EventStorage::printIpStatistics(ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для подсчета IP-адресов.");
    checkHeader(file);

    map<string, int> ipCounts;
    Event event;
    int total = 0;

    while (readEvent(file, event)) {
        ++ipCounts[event.source];
        ++total;
    }

    if (total == 0) {
        output << "Нет данных для анализа.\n";
        return;
    }

    multimap<int, string, greater<int>> rating;
    for (const auto& item : ipCounts) {
        rating.insert(make_pair(item.second, item.first));
    }

    output << "\nРейтинг IP-адресов по количеству событий\n";
    int place = 1;
    for (const auto& item : rating) {
        output << place << ". " << item.second << " — " << item.first << " событ.\n";
        ++place;
    }
    output << "Всего событий: " << total << "\n";
}

void EventStorage::printSeverityStatistics(ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для анализа критичности.");
    checkHeader(file);

    int counts[4] = {0, 0, 0, 0};
    int total = 0;
    Event event;
    while (readEvent(file, event)) {
        ++counts[event.severity];
        ++total;
    }

    if (total == 0) {
        output << "Нет данных для анализа.\n";
        return;
    }

    output << "\nРаспределение событий по критичности\n";
    output << fixed << setprecision(1);
    output << "Низкая: " << counts[1] << " (" << counts[1] * 100.0 / total << "%)\n";
    output << "Средняя: " << counts[2] << " (" << counts[2] * 100.0 / total << "%)\n";
    output << "Высокая: " << counts[3] << " (" << counts[3] * 100.0 / total << "%)\n";
    output << "Всего: " << total << "\n";
}

void EventStorage::printSecurityAnalysis(ostream& output) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для анализа подозрительной активности.");
    checkHeader(file);

    struct ActivityInfo {
        int failedLoginCount = 0;
        int highSeverityCount = 0;
    };

    map<pair<string, string>, ActivityInfo> activity;
    Event event;
    int total = 0;

    while (readEvent(file, event)) {
        ++total;
        pair<string, string> key(event.date, event.source);

        if (event.type == "Неудачная авторизация") {
            ++activity[key].failedLoginCount;
        }

        if (event.severity == 3) {
            ++activity[key].highSeverityCount;
        }
    }

    output << "\nАнализ подозрительной активности\n";
    output << "Проверено событий: " << total << "\n";

    if (total == 0) {
        output << "Нет данных для анализа.\n";
        return;
    }

    const int FAILED_LOGIN_LIMIT = 3;
    const int HIGH_SEVERITY_LIMIT = 2;
    bool alertFound = false;

    for (const auto& item : activity) {
        const string& date = item.first.first;
        const string& source = item.first.second;
        const ActivityInfo& info = item.second;

        if (info.failedLoginCount >= FAILED_LOGIN_LIMIT) {
            alertFound = true;
            output << "\n[ПРЕДУПРЕЖДЕНИЕ] Повторяющиеся неудачные авторизации.\n";
            output << "Дата: " << date << "\n";
            output << "Источник: " << source << "\n";
            output << "Количество попыток: " << info.failedLoginCount << "\n";
            output << "Правило: не менее " << FAILED_LOGIN_LIMIT
                   << " неудачных авторизаций за один день.\n";
        }

        if (info.highSeverityCount >= HIGH_SEVERITY_LIMIT) {
            alertFound = true;
            output << "\n[ПРЕДУПРЕЖДЕНИЕ] Несколько событий высокой критичности.\n";
            output << "Дата: " << date << "\n";
            output << "Источник: " << source << "\n";
            output << "Количество событий: " << info.highSeverityCount << "\n";
            output << "Правило: не менее " << HIGH_SEVERITY_LIMIT
                   << " событий высокой критичности за один день.\n";
        }
    }

    if (!alertFound) {
        output << "Подозрительных признаков по заданным правилам не обнаружено.\n";
    }

    output << "\nПримечание: анализ основан на дате, источнике, типе и критичности.\n";
    output << "Результат является предупреждением и требует проверки специалистом.\n";
    output << "\n";
}

void EventStorage::add(const Event& event) const {
    string error;
    if (!isValidEvent(event, error)) throw invalid_argument(error);

    const string tempName = fileName + ".tmp";
    const bool sourceExists = filesystem::exists(fileName);
    ifstream input;
    if (sourceExists) {
        input.open(fileName, ios::binary);
        if (!input) throw runtime_error("Не удалось открыть исходный файл для добавления.");
        checkHeader(input);
    }

    ofstream output(tempName, ios::binary | ios::trunc);
    if (!output)
        throw runtime_error("Не удалось создать временный файл для добавления.");

    writeHeader(output);
    if (sourceExists) {
        Event current;
        while (readEvent(input, current)) writeEvent(output, current);
    }
    writeEvent(output, event);

    if (input.is_open()) input.close();
    output.close();
    if (!output) {
        remove(tempName.c_str());
        throw runtime_error("Ошибка записи временного файла при добавлении.");
    }

    error_code renameError;
    filesystem::rename(tempName, fileName, renameError);
    if (renameError) {
        remove(tempName.c_str());
        throw runtime_error("Не удалось сохранить добавленную запись: " + renameError.message());
    }
}

bool EventStorage::findById(int id, Event& result) const {
    ifstream file(fileName, ios::binary);
    if (!file) throw runtime_error("Не удалось открыть файл для поиска.");
    checkHeader(file);
    Event current;
    while (readEvent(file, current)) {
        if (current.id == id) {
            result = current;
            return true;
        }
    }
    return false;
}

bool EventStorage::updateById(int id, const Event& replacement) const {
    string error;
    if (!isValidEvent(replacement, error)) throw invalid_argument(error);

    const string tempName = fileName + ".tmp";
    ifstream input(fileName, ios::binary);
    ofstream output(tempName, ios::binary | ios::trunc);
    if (!input || !output) throw runtime_error("Не удалось открыть основной или временный файл.");
    checkHeader(input);
    writeHeader(output);

    bool found = false;
    Event current;
    while (readEvent(input, current)) {
        if (current.id == id) {
            Event updated = replacement;
            updated.id = id;
            writeEvent(output, updated);
            found = true;
        } else {
            writeEvent(output, current);
        }
    }
    input.close();
    output.close();
    if (!output) {
        remove(tempName.c_str());
        throw runtime_error("Ошибка записи временного файла.");
    }
    if (!found) {
        remove(tempName.c_str());
        return false;
    }
    error_code renameError;
    filesystem::rename(tempName, fileName, renameError);
    if (renameError) {
        remove(tempName.c_str());
        throw runtime_error("Не удалось заменить исходный файл: " + renameError.message());
    }
    return true;
}

bool EventStorage::deleteById(int id) const {
    const string tempName = fileName + ".tmp";
    ifstream input(fileName, ios::binary);
    ofstream output(tempName, ios::binary | ios::trunc);
    if (!input || !output) throw runtime_error("Не удалось открыть основной или временный файл.");
    checkHeader(input);
    writeHeader(output);

    bool found = false;
    Event current;
    while (readEvent(input, current)) {
        if (current.id == id) found = true;
        else writeEvent(output, current);
    }
    input.close();
    output.close();
    if (!output) {
        remove(tempName.c_str());
        throw runtime_error("Ошибка записи временного файла.");
    }
    if (!found) {
        remove(tempName.c_str());
        return false;
    }
    error_code renameError;
    filesystem::rename(tempName, fileName, renameError);
    if (renameError) {
        remove(tempName.c_str());
        throw runtime_error("Не удалось заменить исходный файл: " + renameError.message());
    }
    return true;
}

namespace {
    string getFieldValue(const Event& event, int field) {
        switch (field) {
            case 1: return to_string(event.id);
            case 2: return event.date;
            case 3: return event.type;
            case 4: return event.description;
            case 5: return event.source;
            case 6: return to_string(event.severity);
            case 7: return event.status;
            default: return "";
        }
    }

    int compareEvents(const Event& left, const Event& right, int field, bool ascending) {
        int result = 0;

        if (field == 1) {
            if (left.id < right.id) result = -1;
            else if (left.id > right.id) result = 1;
        } else if (field == 2) {
            const string leftDate = makeDateKey(left.date);
            const string rightDate = makeDateKey(right.date);
            if (leftDate < rightDate) result = -1;
            else if (leftDate > rightDate) result = 1;
        } else if (field == 3) {
            if (left.type < right.type) result = -1;
            else if (left.type > right.type) result = 1;
        } else if (field == 4) {
            if (left.description < right.description) result = -1;
            else if (left.description > right.description) result = 1;
        } else if (field == 5) {
            if (left.source < right.source) result = -1;
            else if (left.source > right.source) result = 1;
        } else if (field == 6) {
            if (left.severity < right.severity) result = -1;
            else if (left.severity > right.severity) result = 1;
        } else if (field == 7) {
            if (left.status < right.status) result = -1;
            else if (left.status > right.status) result = 1;
        }

        if (result != 0 && !ascending) result = -result;
        if (result == 0) {
            if (left.id < right.id) result = -1;
            else if (left.id > right.id) result = 1;
        }
        return result;
    }
}

void EventStorage::createFilteredFile(int field, const string& value,
                                      bool contains, const string& outputFile) const {
    ifstream input(fileName, ios::binary);
    if (!input) throw runtime_error("Не удалось открыть исходный файл для фильтрации.");
    checkHeader(input);

    ofstream output(outputFile, ios::binary | ios::trunc);
    if (!output) throw runtime_error("Не удалось создать файл с результатами фильтрации.");
    writeHeader(output);

    int foundCount = 0;
    Event current;
    while (readEvent(input, current)) {
        const string fieldValue = getFieldValue(current, field);
        const string normalizedField = lowerUtf8(fieldValue);
        const string normalizedValue = lowerUtf8(value);
        bool matches = contains
            ? normalizedField.find(normalizedValue) != string::npos
            : normalizedField == normalizedValue;
        if (matches) {
            writeEvent(output, current);
            ++foundCount;
        }
    }

    output.close();
    if (!output) throw runtime_error("Ошибка записи файла с результатами фильтрации.");
    if (foundCount == 0) cout << "По заданному условию записи не найдены.\n";
    else cout << "Количество отобранных записей: " << foundCount << "\n";
}

void EventStorage::createSortedFile(int field, bool ascending,
                                    const string& outputFile) const {
    ifstream input(fileName, ios::binary);
    if (!input) throw runtime_error("Не удалось открыть исходный файл для сортировки.");
    checkHeader(input);

    vector<Event> events;
    Event event;
    while (readEvent(input, event)) {
        events.push_back(event);
    }
    input.close();

    sort(events.begin(), events.end(),
        [field, ascending](const Event& left, const Event& right) {
            return compareEvents(left, right, field, ascending) < 0;
        });

    ofstream output(outputFile, ios::binary | ios::trunc);
    if (!output) throw runtime_error("Не удалось создать отсортированный файл.");
    writeHeader(output);

    for (const Event& item : events) {
        writeEvent(output, item);
    }

    output.close();
    if (!output) throw runtime_error("Не удалось завершить запись отсортированного файла.");
}

const string& EventStorage::getFileName() const {
    return fileName;
}
