#include "Event.h"
#include "EventStorage.h"
#include "Auth.h"
#include "Backup.h"

#include <filesystem>
#include <iostream>
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace std;
namespace fs = std::filesystem;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name) {
    if (condition) {
        cout << "[OK] " << name << '\n';
        ++passed;
    } else {
        cout << "[FAIL] " << name << '\n';
        ++failed;
    }
}

Event makeEvent(int id, const string& date, const string& type,
                const string& source, int severity = 1) {
    Event event;
    event.id = id;
    event.date = date;
    event.type = type;
    event.description = "Тестовое событие";
    event.source = source;
    event.severity = severity;
    event.status = "Новое";
    return event;
}

int main() {
    const fs::path testDirectory = "test_data";
    try {
        fs::remove_all(testDirectory);
        fs::create_directories(testDirectory);

        string error;
        Event valid = makeEvent(1, "20.12.2026", "Проверка", "192.168.1.10");
        check(isValidEvent(valid, error), "Корректное событие проходит проверку");

        Event invalidDate = valid;
        invalidDate.date = "31.02.2026";
        check(!isValidEvent(invalidDate, error), "Некорректная дата отклоняется");

        Event invalidIp = valid;
        invalidIp.source = "300.1.1.1";
        check(!isValidEvent(invalidIp, error), "Некорректный IPv4-адрес отклоняется");

        check(isValidDate("29.02.2024"), "Проверяется високосная дата");
        check(!isValidDate("29.02.2025"), "Невисокосная дата отклоняется");
        check(severityToString(3) == "Высокая", "Преобразование уровня критичности");

        const string mainFile = (testDirectory / "events.dat").string();
        EventStorage storage(mainFile);
        check(storage.getNextId() == 1, "Для пустого файла следующий ID равен 1");

        storage.add(makeEvent(1, "20.12.2026", "Неудачная авторизация", "192.168.1.10"));
        storage.add(makeEvent(2, "20.12.2026", "Неудачная авторизация", "192.168.1.10"));
        storage.add(makeEvent(3, "20.12.2026", "Неудачная авторизация", "192.168.1.10"));
        storage.add(makeEvent(4, "20.12.2026", "Изменение прав", "10.0.0.5", 3));
        storage.add(makeEvent(5, "20.12.2026", "Изменение настроек", "10.0.0.5", 3));
        storage.add(makeEvent(6, "19.12.2026", "Проверка", "192.168.1.20"));

        check(storage.getNextId() == 7, "Следующий ID определяется по записям файла");

        ostringstream initialSecurityReport;
        storage.printSecurityAnalysis(initialSecurityReport);
        check(initialSecurityReport.str().find("Повторяющиеся неудачные авторизации") != string::npos,
              "Обнаруживаются три неудачные авторизации с одного IP за день");
        check(initialSecurityReport.str().find("Несколько событий высокой критичности") != string::npos,
              "Обнаруживаются два события высокой критичности с одного IP за день");

        bool invalidEventRejected = false;
        try {
            storage.add(makeEvent(7, "31.02.2026", "Проверка", "192.168.1.30"));
        } catch (const invalid_argument&) {
            invalidEventRejected = true;
        }
        check(invalidEventRejected, "Добавление события с некорректными данными запрещено");

        Event found;
        check(storage.findById(3, found) && found.type == "Неудачная авторизация",
              "Поиск события по ID");
        check(!storage.findById(99, found), "Поиск отсутствующего ID возвращает false");

        Event replacement = makeEvent(3, "20.12.2026", "Успешная авторизация", "192.168.1.10");
        check(storage.updateById(3, replacement), "Изменение существующего события");
        check(storage.findById(3, found) && found.type == "Успешная авторизация",
              "Изменённые данные сохраняются в файле");
        check(!storage.updateById(99, replacement), "Изменение отсутствующего ID возвращает false");

        check(storage.deleteById(6), "Удаление существующего события");
        check(!storage.findById(6, found), "Удалённое событие больше не находится");
        check(!storage.deleteById(99), "Удаление отсутствующего ID возвращает false");

        const string filteredFile = (testDirectory / "filtered.dat").string();
        storage.createFilteredFile(3, "авторизация", true, filteredFile);
        EventStorage filtered(filteredFile);
        check(filtered.getAllEvents().size() == 3,
              "Фильтрация выбирает события по части названия типа");

        const string sortedFile = (testDirectory / "sorted.dat").string();
        storage.createSortedFile(1, false, sortedFile);
        EventStorage sorted(sortedFile);
        vector<Event> sortedEvents = sorted.getAllEvents();
        check(sortedEvents.size() == 5 && sortedEvents.front().id == 5,
              "Сортировка по ID в порядке убывания");

        ostringstream securityReport;
        storage.printSecurityAnalysis(securityReport);
        check(securityReport.str().find("Повторяющиеся неудачные авторизации") == string::npos,
              "После изменения третьей записи порог неудачных входов не достигается");
        check(securityReport.str().find("Несколько событий высокой критичности") != string::npos,
              "Обнаруживаются два события высокой критичности с одного IP за день");

        const string damagedFile = (testDirectory / "damaged.dat").string();
        {
            ofstream damaged(damagedFile, ios::binary);
            damaged << "BAD!";
        }
        bool damagedRejected = false;
        try {
            EventStorage damaged(damagedFile);
        } catch (const runtime_error&) {
            damagedRejected = true;
        }
        check(damagedRejected, "Файл с неверной сигнатурой отклоняется");

        fs::path originalDirectory = fs::current_path();
        fs::path authDirectory = fs::absolute(testDirectory / "auth_workspace");
        fs::create_directories(authDirectory);
        fs::current_path(authDirectory);
        Auth auth;
        string authError;
        check(!auth.hasAccount(), "До регистрации учётная запись отсутствует");
        check(!auth.registerFirstAccount("admin", "short", authError),
              "Слишком короткий пароль отклоняется");
        check(auth.registerFirstAccount("admin", "SecurePass123", authError),
              "Регистрация первой учётной записи");
        check(auth.hasAccount(), "После регистрации учётная запись существует");
        check(auth.authenticate("admin", "SecurePass123"),
              "Авторизация с правильным паролем");
        check(!auth.authenticate("admin", "WrongPass123"),
              "Авторизация с неправильным паролем отклоняется");
        check(!auth.registerFirstAccount("admin", "AnotherPass123", authError),
              "Повторная регистрация существующего пользователя запрещена");
        check(!auth.changePassword("admin", "WrongPass123", "NewPass123", authError),
              "Смена пароля с неверным текущим паролем запрещена");
        check(auth.changePassword("admin", "SecurePass123", "NewPass123", authError),
              "Смена пароля с правильным текущим паролем");
        check(!auth.authenticate("admin", "SecurePass123"),
              "Старый пароль больше не подходит");
        check(auth.authenticate("admin", "NewPass123"),
              "Новый пароль используется для входа");
        check(!auth.deleteAccount("admin", "WrongPass123", authError),
              "Удаление учётной записи с неверным паролем запрещено");
        check(auth.deleteAccount("admin", "NewPass123", authError),
              "Удаление учётной записи с правильным паролем");
        check(!auth.hasAccount(), "После удаления учётных записей больше нет");
        fs::current_path(originalDirectory);

        fs::path backupRoot = fs::absolute(testDirectory / "backup_workspace");
        fs::create_directories(backupRoot / "data");
        fs::create_directories(backupRoot / "reports");
        EventStorage backupStorage((backupRoot / "data/events.dat").string());
        backupStorage.add(makeEvent(1, "20.12.2026", "Проверка", "192.168.1.1"));
        {
            ofstream authFile(backupRoot / "data/auth.dat");
            authFile << "SEMA2\nadmin\nsalt\nhash\n";
            ofstream logFile(backupRoot / "data/activity.log");
            logFile << "Тестовая запись аудита\n";
        }
        string backupError;
        check(Backup::create(backupRoot.string(), backupError),
              "Создание резервной копии обязательных файлов");
        {
            ofstream changed(backupRoot / "data/activity.log", ios::trunc);
            changed << "Изменённые данные\n";
        }
        check(Backup::restore(backupRoot.string(), backupError),
              "Восстановление из корректной резервной копии");
        {
            ifstream restored(backupRoot / "data/activity.log");
            string line;
            getline(restored, line);
            check(line == "Тестовая запись аудита",
                  "После восстановления возвращается исходный журнал аудита");
        }
        fs::path invalidRoot = fs::absolute(testDirectory / "invalid_backup_workspace");
        fs::create_directories(invalidRoot / "backups/latest");
        fs::create_directories(invalidRoot / "data");
        {
            ofstream badEvents(invalidRoot / "backups/latest/events.dat", ios::binary);
            badEvents << "BAD!0000";
            ofstream badAuth(invalidRoot / "backups/latest/auth.dat");
            badAuth << "account";
            ofstream current(invalidRoot / "data/current.txt");
            current << "Не менять";
        }
        check(!Backup::restore(invalidRoot.string(), backupError),
              "Восстановление из повреждённой копии запрещено");
        {
            ifstream current(invalidRoot / "data/current.txt");
            string line;
            getline(current, line);
            check(line == "Не менять",
                  "При отказе восстановления текущие данные не изменяются");
        }

    } catch (const exception& exception) {
        cout << "[ERROR] Ошибка выполнения тестов: " << exception.what() << '\n';
        ++failed;
    }

    fs::remove_all(testDirectory);
    cout << "\nРезультат: " << passed << " пройдено, " << failed << " не пройдено.\n";
    return failed == 0 ? 0 : 1;
}
