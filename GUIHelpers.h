#ifndef GUI_HELPERS_H
#define GUI_HELPERS_H

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace std;
using namespace sf;

inline int CONTENT_X = 250;

namespace GUIHelpers {
inline const string FONT_PATH =
    "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf";

inline const Color BACKGROUND(245, 245, 245);
inline const Color SIDEBAR(238, 238, 238);
inline const Color DARK(35, 35, 35);
inline const Color MUTED(90, 90, 90);
inline const Color BLUE(55, 105, 165);
inline const Color LIGHT_BLUE(232, 240, 250);
inline const Color BORDER(170, 170, 170);
inline const Color WHITE(255, 255, 255);
inline const Color RED(185, 55, 55);
inline const Color GREEN(45, 135, 95);

const float DESIGN_WIDTH = 1100.f;
const float DESIGN_HEIGHT = 720.f;

inline vector<string> wrapDialogText(const string& value, const Font& font,
                               unsigned int size, float maxWidth) {
    istringstream words(value);
    vector<string> lines;
    string word;
    string line;
    Text measure;
    measure.setFont(font);
    measure.setCharacterSize(size);

    while (words >> word) {
        string candidate = line.empty() ? word : line + " " + word;
        measure.setString(String::fromUtf8(candidate.begin(), candidate.end()));
        if (!line.empty() && measure.getLocalBounds().width > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty()) lines.push_back(line);
    if (lines.empty()) lines.push_back("");
    return lines;
}

inline string trimText(const string& value, size_t limit) {
    size_t characterCount = 0;

    for (unsigned char byte : value) {
        if ((byte & 0xC0) != 0x80) {
            ++characterCount;
        }
    }

    if (characterCount <= limit) {
        return value;
    }

    if (limit < 4) {
        return "...";
    }

    limit -= 3;

    size_t bytePosition = 0;
    size_t copiedCharacters = 0;

    while (bytePosition < value.size() &&
           copiedCharacters < limit) {

        unsigned char first =
            static_cast<unsigned char>(value[bytePosition]);

        size_t sequenceLength = 1;

        if ((first & 0xE0) == 0xC0) {
            sequenceLength = 2;
        }
        else if ((first & 0xF0) == 0xE0) {
            sequenceLength = 3;
        }
        else if ((first & 0xF8) == 0xF0) {
            sequenceLength = 4;
        }

        if (bytePosition + sequenceLength > value.size()) {
            break;
        }

        bytePosition += sequenceLength;
        ++copiedCharacters;
    }

    return value.substr(0, bytePosition) + "...";
}

inline void applyFixedView(RenderWindow& target) {
    Vector2u size = target.getSize();
    if (size.x == 0 || size.y == 0) return;

    float windowRatio = static_cast<float>(size.x) / size.y;
    float designRatio = DESIGN_WIDTH / DESIGN_HEIGHT;

    View view(FloatRect(0.f, 0.f, DESIGN_WIDTH, DESIGN_HEIGHT));

    if (windowRatio > designRatio) {
        float width = designRatio / windowRatio;
        view.setViewport(FloatRect((1.f - width) / 2.f, 0.f,
                                   width, 1.f));
    } else {
        float height = windowRatio / designRatio;
        view.setViewport(FloatRect(0.f, (1.f - height) / 2.f,
                                   1.f, height));
    }

    target.setView(view);
}

inline Image loadApplicationIcon() {
    Image icon;
    if (icon.loadFromFile("resources/sectrace.png"))
        return icon;

    icon.create(32, 32, Color(35, 92, 155));
    for (int y = 7; y <= 15; ++y) {
        for (int x = 10; x <= 21; ++x) {
            if ((x == 10 || x == 21) && y <= 12)
                icon.setPixel(x, y, Color::White);
            if (y == 7 && x >= 12 && x <= 19)
                icon.setPixel(x, y, Color::White);
        }
    }
    for (int y = 14; y <= 26; ++y)
        for (int x = 7; x <= 24; ++x)
            icon.setPixel(x, y, Color(250, 250, 250));
    for (int y = 18; y <= 23; ++y)
        for (int x = 15; x <= 16; ++x)
            icon.setPixel(x, y, Color(35, 92, 155));
    return icon;
}

inline bool validDateFormat(const string& value) {
    if (value.size() != 10 || value[2] != '.' || value[5] != '.')
        return false;

    for (size_t i = 0; i < value.size(); ++i) {
        if (i == 2 || i == 5) continue;
        if (value[i] < '0' || value[i] > '9') return false;
    }

    int day = stoi(value.substr(0, 2));
    int month = stoi(value.substr(3, 2));
    int year = stoi(value.substr(6, 4));

    if (year < 1900 || month < 1 || month > 12) return false;

    int days[] = {31, 28, 31, 30, 31, 30,
                  31, 31, 30, 31, 30, 31};

    bool leap = (year % 400 == 0) ||
                (year % 4 == 0 && year % 100 != 0);

    if (leap) days[1] = 29;

    return day >= 1 && day <= days[month - 1];
}

inline string dateKey(const string& date) {
    if (date.size() != 10) return "";
    return date.substr(6, 4) + date.substr(3, 2) +
           date.substr(0, 2);
}

inline void writeAuditRecord(const string& username, const string& action, const string& details = "") {
    try {
        filesystem::create_directories("data");
        ofstream log("data/activity.log", ios::app);
        if (!log) return;
        auto now = chrono::system_clock::to_time_t(chrono::system_clock::now());
        tm localTime{};
#ifdef _WIN32
        localtime_s(&localTime, &now);
#else
        localtime_r(&now, &localTime);
#endif
        log << put_time(&localTime, "%d.%m.%Y %H:%M:%S")
            << " | " << (username.empty() ? "не авторизован" : username)
            << " | " << action;
        if (!details.empty()) log << " | " << details;
        log << '\n';
    } catch (...) {
        // Ошибка журнала не должна блокировать основную операцию.
    }
}

inline bool validIPv4(const string& ip) {
    stringstream stream(ip);
    string part;
    int count = 0;

    while (getline(stream, part, '.')) {
        if (part.empty() || part.size() > 3) return false;

        for (char c : part) {
            if (c < '0' || c > '9') return false;
        }

        int number = stoi(part);
        if (number < 0 || number > 255) return false;
        ++count;
    }

    return count == 4;
}
}

using namespace GUIHelpers;

#endif
