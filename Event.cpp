#include "Event.h"

#include <cctype>

using namespace std;


size_t utf8Length(const string& text) {
    size_t count = 0;
    for (unsigned char symbol : text) {
        if ((symbol & 0xC0) != 0x80) ++count;
    }
    return count;
}

string severityToString(int severity) {
    if (severity == 1) return "Низкая";
    if (severity == 2) return "Средняя";
    if (severity == 3) return "Высокая";
    return "Неизвестная";
}

bool isValidDate(const string& date) {
    if (date.size() != 10 || date[2] != '.' || date[5] != '.')
        return false;

    for (size_t i = 0; i < date.size(); ++i) {
        if (i != 2 && i != 5 && !isdigit(static_cast<unsigned char>(date[i])))
            return false;
    }

    int day = (date[0] - '0') * 10 + (date[1] - '0');
    int month = (date[3] - '0') * 10 + (date[4] - '0');
    int year = (date[6] - '0') * 1000 + (date[7] - '0') * 100 +
               (date[8] - '0') * 10 + (date[9] - '0');

    if (year < 1 || month < 1 || month > 12)
        return false;

    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (leap) daysInMonth[1] = 29;

    return day >= 1 && day <= daysInMonth[month - 1];
}


std::string lowerUtf8(const std::string& text) {
    std::string result;
    for (size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        unsigned int code = 0;
        size_t count = 1;
        if ((c & 0x80) == 0) code = c;
        else if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
            code = ((c & 0x1F) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3F); count = 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
            code = ((c & 0x0F) << 12) | ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6) | (static_cast<unsigned char>(text[i + 2]) & 0x3F); count = 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < text.size()) {
            code = ((c & 0x07) << 18) | ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 12) | ((static_cast<unsigned char>(text[i + 2]) & 0x3F) << 6) | (static_cast<unsigned char>(text[i + 3]) & 0x3F); count = 4;
        } else { result.push_back(text[i++]); continue; }
        if (code >= 'A' && code <= 'Z') code += 32;
        else if (code >= 0x410 && code <= 0x42F) code += 0x20;
        else if (code == 0x401) code = 0x451;
        if (code < 0x80) result.push_back(static_cast<char>(code));
        else if (code < 0x800) { result.push_back(static_cast<char>(0xC0 | (code >> 6))); result.push_back(static_cast<char>(0x80 | (code & 0x3F))); }
        else if (code < 0x10000) { result.push_back(static_cast<char>(0xE0 | (code >> 12))); result.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F))); result.push_back(static_cast<char>(0x80 | (code & 0x3F))); }
        else { result.push_back(static_cast<char>(0xF0 | (code >> 18))); result.push_back(static_cast<char>(0x80 | ((code >> 12) & 0x3F))); result.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F))); result.push_back(static_cast<char>(0x80 | (code & 0x3F))); }
        i += count;
    }
    return result;
}

bool isValidEvent(const Event& event, string& error) {
    error.clear();

    bool hasEmptyFields =
        event.date.empty() ||
        event.type.empty() ||
        event.description.empty() ||
        event.source.empty() ||
        event.severity == 0 ||
        event.status.empty();

    if (hasEmptyFields) {
        error = "Заполните все параметры.";
        return false;
    }

    if (event.id <= 0) {
        error += "Некорректный идентификатор события.";
        return false;
    }

    if (!event.date.empty() && !isValidDate(event.date)) {
        error += "Некорректная дата. Используйте формат ДД.ММ.ГГГГ.";
        return false;
    }

    if (!event.type.empty() && utf8Length(event.type) > 50) {
        error += "Тип события не должен превышать 50 символов.";
        return false;
    }

    if (!event.description.empty() &&
        utf8Length(event.description) > 300) {
        error += "Описание не должно превышать 300 символов.";
        return false;
    }

    if (!event.source.empty() && !isValidIPv4(event.source)) {
        error += "Укажите корректный IPv4-адрес источника.";
        return false;
    }

    if (event.severity != 0 &&
        (event.severity < 1 || event.severity > 3)) {
        error += "Уровень опасности должен быть от 1 до 3.";
        return false;
    }

    if (!event.status.empty() && utf8Length(event.status) > 30) {
        error += "Статус не должен превышать 30 символов.";
        return false;
    }

    if (!error.empty()) {
        return false;
    }

    return true;
}

bool isValidIPv4(const string& address) {
    int parts = 0;
    size_t start = 0;

    while (start < address.size()) {
        size_t end = address.find('.', start);
        if (end == string::npos) end = address.size();

        size_t length = end - start;
        if (length == 0 || length > 3) return false;
        if (length > 1 && address[start] == '0') return false;

        int number = 0;
        for (size_t i = start; i < end; ++i) {
            unsigned char symbol = static_cast<unsigned char>(address[i]);
            if (!isdigit(symbol)) return false;
            number = number * 10 + (address[i] - '0');
        }

        if (number > 255) return false;
        ++parts;
        if (end == address.size()) break;
        start = end + 1;
    }

    return parts == 4 && !address.empty() && address.back() != '.';
}
