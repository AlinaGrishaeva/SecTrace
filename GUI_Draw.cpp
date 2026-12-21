#include "GUI.h"
#include "GUIHelpers.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <sstream>

using namespace std;
using namespace sf;

void GUI::drawStartMenu() {
    window.clear(Color(250, 250, 250));

    drawText("SecTrace", 30, 27, 27, DARK);
    drawText("Выберите действие для начала работы.", 30, 76, 15, DARK);

    if (Auth().hasAccount()) {
        drawButton("Войти", 30, 132, 470, 38);
        drawButton("Создать учётную запись", 30, 184, 470, 38);
        drawButton("Выйти из программы", 30, 236, 470, 38);
    } else {
        drawButton("Создать учётную запись", 30, 158, 470, 38);
        drawButton("Выйти из программы", 30, 210, 470, 38);
    }

    window.display();
}

void GUI::drawLogin() {
    window.clear(Color(250, 250, 250));

    const bool registration = currentScreen == Screen::Registration;
    const float labelX = 12.f;
    const float fieldX = registration ? 143.f : 140.f;
    const float fieldWidth = 268.f;
    const float fieldHeight = 34.f;
    const float firstY = registration ? 81.f : 82.f;
    const float step = 40.f;

    drawText(registration ? "Создание учётной записи" : "Вход в программу",
             13.f, 27.f, registration ? 23 : 25, DARK);

    auto drawAuthField = [&](const string& label, const String& value,
                             int index, float y, bool masked) {
        drawText(label, labelX, y + 8.f, 13, DARK);

        RectangleShape box(Vector2f(fieldWidth, fieldHeight));
        box.setPosition(fieldX, y);
        box.setFillColor(Color::White);
        box.setOutlineThickness(2.f);
        box.setOutlineColor(activeField == index ? BLUE : Color(75, 85, 100));
        window.draw(box);

        String shown;
        if (masked) {
            for (size_t i = 0; i < value.getSize(); ++i) shown += '*';
        } else {
            shown = value;
        }

        Text text;
        text.setFont(font);
        text.setCharacterSize(14);
        text.setFillColor(DARK);
        text.setString(shown);
        text.setPosition(fieldX + 6.f, y + 7.f);
        window.draw(text);

        if (activeField == index && cursorVisible) {
            float cursorX = fieldX + 6.f;
            if (!shown.isEmpty()) cursorX += text.getLocalBounds().width;
            RectangleShape cursor(Vector2f(1.5f, 19.f));
            cursor.setPosition(cursorX, y + 7.f);
            cursor.setFillColor(DARK);
            window.draw(cursor);
        }
    };

    drawAuthField("Имя пользователя:", username, 0, firstY, false);
    drawAuthField("Пароль:", password, 1, firstY + step, true);

    if (registration) {
        drawAuthField("Повторите пароль:", repeatedPassword, 2,
                      firstY + step * 2.f, true);
        drawText("Пароль: от 8 до 128 символов.",
                 13.f, 207.f, 12, DARK);
        drawButton("Отмена", 209.f, 230.f, 97.f, 34.f);
        drawButton("Создать", 312.f, 230.f, 99.f, 34.f);
    } else {
        drawButton("Отмена", 218.f, 170.f, 88.f, 36.f);
        drawButton("Войти", 321.f, 170.f, 90.f, 36.f);
    }

    window.display();
}

void GUI::drawSidebar() {
    RectangleShape panel(Vector2f(220.f, DESIGN_HEIGHT - 30.f));
    panel.setPosition(0.f, 30.f);
    panel.setFillColor(Color(238, 238, 238));
    window.draw(panel);

    drawText("Менеджер событий", 14, 54, 18, DARK);
    drawText("Информационная безопасность", 14, 80, 12, MUTED);

    const vector<string> names = {
        "Главная", "Добавить событие", "Поиск", "Фильтрация",
        "Сортировка", "Статистика", "Аналитика", "Отчёты", "Файлы",
        "Настройки", "Резервная копия"
    };

    for (int i = 0; i < static_cast<int>(names.size()); ++i) {
        float y = 112.f + i * 46.f;
        if (selectedSection == i) {
            RectangleShape active(Vector2f(194.f, 38.f));
            active.setPosition(13.f, y);
            active.setFillColor(Color(218, 228, 240));
            window.draw(active);
            Text label;
            label.setFont(font);
            label.setCharacterSize(14);
            label.setFillColor(DARK);
            label.setString(String::fromUtf8(names[i].begin(), names[i].end()));
            FloatRect bounds = label.getLocalBounds();
            label.setPosition(std::round(13.f + (194.f - bounds.width) / 2.f - bounds.left),
                              std::round(y + (38.f - bounds.height) / 2.f - bounds.top));
            window.draw(label);
        } else {
            drawButton(names[i], 13.f, y, 194.f, 38.f);
        }
    }

    drawButton("Выход", 13, 650, 194, 38);
}

void GUI::drawMain() {
    drawText("Главная", CONTENT_X, 48, 24, BLUE);
    drawText("Файл событий: data/events.dat", CONTENT_X, 82, 13, MUTED);

    drawButton("Изменить", CONTENT_X, 115, 112, 36,
               selectedEvent >= 0);
    drawButton("Удалить", CONTENT_X + 120, 115, 112, 36,
               selectedEvent >= 0);
    drawButton("Обновить", CONTENT_X + 240, 115, 112, 36);

    RectangleShape table(Vector2f(820.f, 450.f));
    table.setPosition(CONTENT_X, 170.f);
    table.setFillColor(Color::White);
    table.setOutlineThickness(1.f);
    table.setOutlineColor(BORDER);
    window.draw(table);

    RectangleShape header(Vector2f(818.f, 34.f));
    header.setPosition(CONTENT_X + 1.f, 171.f);
    header.setFillColor(Color(225, 230, 237));
    window.draw(header);

    drawText("ID", CONTENT_X + 12, 180, 13, DARK);
    drawText("Дата", CONTENT_X + 55, 180, 13, DARK);
    drawText("Тип события", CONTENT_X + 145, 180, 13, DARK);
    drawText("IP-адрес", CONTENT_X + 390, 180, 13, DARK);
    drawText("Уровень", CONTENT_X + 525, 180, 13, DARK);
    drawText("Статус", CONTENT_X + 655, 180, 13, DARK);

    int last = min(static_cast<int>(events.size()), scrollPosition + 17);
    for (int i = scrollPosition; i < last; ++i) {
        float y = 211.f + (i - scrollPosition) * 23.f;
        if (i == selectedEvent) {
            RectangleShape row(Vector2f(818.f, 22.f));
            row.setPosition(CONTENT_X + 1.f, y - 2.f);
            row.setFillColor(LIGHT_BLUE);
            window.draw(row);
        }
        const auto& event = events[i];
        drawText(to_string(event.id), CONTENT_X + 12, y, 12, DARK);
        drawText(event.date, CONTENT_X + 55, y, 12, DARK);
        drawText(trimText(event.type, 28), CONTENT_X + 145, y, 12, DARK);
        drawText(event.source, CONTENT_X + 390, y, 12, DARK);
        drawText(severityToString(event.severity), CONTENT_X + 525, y, 12, DARK);
        drawText(trimText(event.status, 16), CONTENT_X + 655, y, 12, DARK);
    }

    drawText("Количество записей: " + to_string(events.size()),
             CONTENT_X, 638, 13, MUTED);
}

void GUI::drawEventForm(bool editing) {
    const vector<string> hints = {
        "Например: 14.12.2026",
        "Например: Несанкционированный доступ",
        "Описание произошедшего",
        "Например: 192.168.1.10",
        "1 — низкая, 2 — средняя, 3 — высокая",
        "Например: Новое / Обработано / Устранено"
    };

    const bool singleFieldEdit = editing && editField >= 0 && editField < 6;
    if (singleFieldEdit) {
        drawText("Изменение: " + fieldNames[static_cast<size_t>(editField)],
                 24, 24, 21, DARK);
        drawText("Новое значение", 24, 78, 16, DARK);
        drawInputField(eventFields[static_cast<size_t>(editField)],
                       "Введите новое значение", 24, 105, 470,
                       activeField == editField);
        drawButton("Сохранить", 24, 178, 130, 38);
        drawButton("Отмена", 170, 178, 110, 38);
        return;
    }

    drawText(editing ? "Редактирование события" : "Добавление события",
             CONTENT_X, 38, 27, DARK);

    for (size_t i = 0; i < eventFields.size(); ++i) {
        float y = 92.f + static_cast<float>(i) * 75.f;
        drawText(fieldNames[i], CONTENT_X, y + 5.f, 16, DARK);
        drawInputField(eventFields[i], hints[i],
                       CONTENT_X, y + 29.f, 700.f,
                       activeField == static_cast<int>(i));
    }

    const float buttonsY = 560.f;
    drawButton(editing ? "Сохранить изменения" : "Добавить событие",
               CONTENT_X, buttonsY, 235, 42);
    drawButton(childWindow ? "Назад" : "Отмена", CONTENT_X + 255, buttonsY, 150, 42);
}

void GUI::drawSearch() {
    drawText("Поиск событий", CONTENT_X, 38, 28, DARK);
    drawText("Поиск по ID, дате, типу, описанию, IP и статусу",
             CONTENT_X, 88, 15, MUTED);
    drawInputField(searchText, "Введите поисковый запрос",
                   CONTENT_X, 145, 700, true);
    drawButton("Найти", CONTENT_X, 215, 165, 44);
    drawButton("Показать все", CONTENT_X + 185, 215, 190, 44);
    drawButton(searchById ? "Режим: поиск по ID" : "Режим: поиск по всем полям",
               CONTENT_X, 285, 330, 44);
    drawText("Переключите режим, если нужно найти запись по точному ID.",
             CONTENT_X, 360, 16, MUTED);

    if (!searchResultsText.empty() && !searchById) {
        RectangleShape resultPanel(Vector2f(815.f, 230.f));
        resultPanel.setPosition(static_cast<float>(CONTENT_X), 400.f);
        resultPanel.setFillColor(WHITE);
        resultPanel.setOutlineThickness(1.f);
        resultPanel.setOutlineColor(BORDER);
        window.draw(resultPanel);

        drawText(searchResultsText, CONTENT_X + 16, 414, 17,
                 events.empty() ? RED : GREEN);

        if (!events.empty() && searchById) {
            const ::Event& item = events[0];
            drawText("ID: " + to_string(item.id) + "     Дата: " + item.date,
                     CONTENT_X + 16, 447, 15, DARK);
            drawText("Тип события: " + trimText(item.type, 75),
                     CONTENT_X + 16, 477, 15, DARK);
            drawText("Описание: " + trimText(item.description, 85),
                     CONTENT_X + 16, 507, 15, DARK);
            drawText("IP-адрес: " + item.source,
                     CONTENT_X + 16, 537, 15, DARK);
            drawText("Критичность: " + severityToString(item.severity) +
                     "     Статус: " + item.status,
                     CONTENT_X + 16, 567, 15, DARK);
        }
    }
}

void GUI::drawFilter() {
    drawText("Фильтрация событий", CONTENT_X, 45, 27, DARK);

    drawText(
        "Выберите поле и задайте значение для отбора записей",
        CONTENT_X, 86, 14, MUTED);

    const vector<string> fields = {
        "ID (1)", "Дата (2)", "Тип события (3)",
        "Описание (4)", "IP-адрес (5)",
        "Уровень (6)", "Статус (7)"
    };

    drawText(
        "Поле: " + fields[filterField - 1],
        CONTENT_X, 130, 16, DARK);

    drawButton("Поле <", CONTENT_X, 165, 110, 38);
    drawButton("Поле >", CONTENT_X + 125, 165, 110, 38);

    drawInputField(
        filterValue, "Значение фильтра",
        CONTENT_X, 230, 600, true);

    bool textField =
        filterField == 3 || filterField == 4 || filterField == 7;

    drawButton(
    textField
        ? (filterContains
            ? "Искать по части текста: да"
            : "Искать по части текста: нет")
        : "Только точное совпадение",
    CONTENT_X, 290, 250, 40, textField);

    drawButton(
        "Применить фильтр",
        CONTENT_X + 270, 290, 200, 40);

    drawText(
        "Для ID, даты, IP и уровня используется точное совпадение.",
        CONTENT_X, 350, 14, MUTED);

    drawText(
        "Результат сохраняется в data/filtered_events.dat",
        CONTENT_X, 380, 14, MUTED);

    drawText(message, CONTENT_X, 430, 14, RED);
}

void GUI::drawSort() {
    drawText("Сортировка событий", CONTENT_X, 45, 27, DARK);

    drawText(
        "Выберите поле, порядок сортировки и нажмите «Выполнить сортировку»",
        CONTENT_X, 86, 14, MUTED);

    const vector<string> fields = {
        "ID", "Дата", "Тип события", "Описание",
        "IP-адрес", "Уровень опасности", "Статус"
    };

    drawText(
        "Поле сортировки: " + fields[sortField - 1],
        CONTENT_X, 120, 17, DARK);

    drawButton("Предыдущее поле", CONTENT_X, 165, 180, 40);
    drawButton(
        "Следующее поле", CONTENT_X + 195, 165, 180, 40);

    drawButton(
        sortAscending ? "По возрастанию" : "По убыванию",
        CONTENT_X, 235, 220, 42);

    drawButton(
        "Выполнить сортировку",
        CONTENT_X + 240, 235, 220, 42);

    drawText(
        "Результат сохраняется в data/sorted_events.dat и открывается в обзоре.",
        CONTENT_X, 320, 14, MUTED);

    drawText(message, CONTENT_X, 370, 14, RED);
}

void GUI::drawTextPage(const string& heading, const string& body) {
    drawText(heading, CONTENT_X, 43, 26, DARK);

    RectangleShape panel(Vector2f(815, 460));
    panel.setPosition(CONTENT_X, 90);
    panel.setFillColor(WHITE);
    panel.setOutlineThickness(1);
    panel.setOutlineColor(BORDER);
    window.draw(panel);

    const float textWidth = 779.f;
    const float textHeight = 434.f;
    const unsigned int characterSize = 16;

    Text measureText;
    measureText.setFont(font);
    measureText.setCharacterSize(characterSize);

    auto getTextWidth = [&](const String& value) {
        measureText.setString(value);
        return measureText.getLocalBounds().width;
    };

    String source = String::fromUtf8(body.begin(), body.end());

    vector<String> lines;
    String currentLine;
    String currentWord;

    auto addWord = [&]() {
        if (currentWord.isEmpty()) {
            return;
        }

        String candidate = currentLine;

        if (!candidate.isEmpty()) {
            candidate += static_cast<Uint32>(' ');
        }

        candidate += currentWord;

        if (getTextWidth(candidate) <= textWidth) {
            currentLine = candidate;
        }
        else {
            if (!currentLine.isEmpty()) {
                lines.push_back(currentLine);
                currentLine.clear();
            }

            if (getTextWidth(currentWord) <= textWidth) {
                currentLine = currentWord;
            }
            else {
                String part;

                for (size_t i = 0; i < currentWord.getSize(); i++) {
                    String nextPart = part;
                    nextPart += currentWord[i];

                    if (!part.isEmpty() &&
                        getTextWidth(nextPart) > textWidth) {

                        lines.push_back(part);
                        part.clear();
                    }

                    part += currentWord[i];
                }

                currentLine = part;
            }
        }

        currentWord.clear();
    };

    for (size_t i = 0; i < source.getSize(); i++) {
        Uint32 character = source[i];

        if (character == '\n') {
            addWord();
            lines.push_back(currentLine);
            currentLine.clear();
        }
        else if (character == ' ' || character == '\t' ||
                 character == '\r') {
            addWord();

            if (!currentLine.isEmpty()) {
                String candidate = currentLine;
                candidate += static_cast<Uint32>(' ');

                if (getTextWidth(candidate) <= textWidth) {
                    currentLine = candidate;
                }
            }
        }
        else {
            currentWord += character;
        }
    }

    addWord();
    lines.push_back(currentLine);

    String wrappedText;

    for (size_t i = 0; i < lines.size(); i++) {
        wrappedText += lines[i];

        if (i + 1 < lines.size()) {
            wrappedText += static_cast<Uint32>('\n');
        }
    }

    Text text;
    text.setFont(font);
    text.setCharacterSize(characterSize);
    text.setFillColor(DARK);
    text.setString(wrappedText);
    text.setPosition(0, 0);

    float lineSpacing = font.getLineSpacing(characterSize);

    int contentHeight = static_cast<int>(
        std::ceil(lines.size() * lineSpacing + 20.f)
    );

    textScrollMax = max(
        0,
        contentHeight - static_cast<int>(textHeight)
    );

    textScroll = max(
        0,
        min(textScroll, textScrollMax)
    );

    textViewport.clear(WHITE);

    text.setPosition(
        0,
        -static_cast<float>(textScroll)
    );

    textViewport.draw(text);
    textViewport.display();

    Sprite textSprite(textViewport.getTexture());
    textSprite.setPosition(CONTENT_X + 18, 108);

    window.draw(textSprite);

    RectangleShape scrollTrack(Vector2f(8, textHeight));
    scrollTrack.setPosition(CONTENT_X + 790, 108);
    scrollTrack.setFillColor(Color(238, 241, 245));
    window.draw(scrollTrack);

    float thumbHeight = textHeight;

    if (contentHeight > textHeight) {
        thumbHeight = max(
            35.f,
            textHeight * textHeight /
            static_cast<float>(contentHeight)
        );
    }

    float thumbPosition = 108.f;

    if (textScrollMax > 0) {
        thumbPosition +=
            (textHeight - thumbHeight) *
            static_cast<float>(textScroll) /
            static_cast<float>(textScrollMax);
    }

    RectangleShape scrollThumb(Vector2f(8, thumbHeight));
    scrollThumb.setPosition(CONTENT_X + 790, thumbPosition);
    scrollThumb.setFillColor(BLUE);

    window.draw(scrollThumb);
}

void GUI::drawDateRange() {
    if (!dateRangeOutput.empty()) {
        drawTextPage(
            "Результаты анализа за период",
            dateRangeOutput
        );

        drawButton(
            "Назад к аналитике",
            CONTENT_X,
            645,
            210,
            40
        );

        return;
    }

    drawText(
        "Анализ событий за период",
        CONTENT_X,
        45,
        26,
        DARK
    );

    drawText(
        "Начальная дата (ДД.ММ.ГГГГ)",
        CONTENT_X,
        105,
        15,
        DARK
    );

    drawInputField(
        startDate,
        "Например: 01.12.2026",
        CONTENT_X,
        135,
        350,
        activeField == 0
    );

    drawText(
        "Конечная дата (ДД.ММ.ГГГГ)",
        CONTENT_X,
        205,
        15,
        DARK
    );

    drawInputField(
        endDate,
        "Например: 15.12.2026",
        CONTENT_X,
        235,
        350,
        activeField == 1
    );

    drawButton(
        "Выполнить анализ",
        CONTENT_X,
        310,
        210,
        42
    );

    drawButton(
        "Назад",
        CONTENT_X + 230,
        310,
        130,
        42
    );

}

void GUI::drawEditChoice() {
    drawText("Выберите, что необходимо изменить",
             24, 22, 22, DARK);

    const vector<string> names = {
        "Дата", "Тип события", "Описание", "IP-адрес источника",
        "Уровень опасности", "Статус", "Изменить всю запись"
    };

    for (int i = 0; i < static_cast<int>(names.size()); ++i) {
        float y = 72.f + i * 47.f;
        drawButton(names[i], 24.f, y, 330.f, 38.f);
    }

    drawButton(childWindow ? "Назад" : "Отмена", 374.f, 72.f, 150.f, 38.f);
}

void GUI::drawDeleteConfirmation() {
    drawText("Подтверждение удаления", CONTENT_X, 45, 25, DARK);
    drawText("Вы действительно хотите удалить выбранное событие?",
             CONTENT_X, 120, 16, DARK);

    if (selectedEvent >= 0 &&
        selectedEvent < static_cast<int>(events.size())) {
        const auto& event = events[selectedEvent];
        drawText("ID записи: " + to_string(event.id),
                 CONTENT_X, 175, 16, DARK);
        drawText("Дата: " + event.date, CONTENT_X, 205, 16, DARK);
        drawText("Тип события: " + event.type, CONTENT_X, 235, 16, DARK);
    }

    drawButton("Удалить", CONTENT_X, 310, 150, 43);
    drawButton("Отмена", CONTENT_X + 175, 310, 150, 43);
}

void GUI::drawReports() {
    drawText("Отчёты", CONTENT_X, 28, 25, DARK);
    drawText("Работа с отчётом по событиям безопасности",
             CONTENT_X, 72, 15, MUTED);
    drawButton("Создать отчёт", CONTENT_X, 125, 190, 42);
    drawButton("Показать отчёт", CONTENT_X + 210, 125, 190, 42);
    drawText("Файл: reports/security_report.txt", CONTENT_X, 205, 14, DARK);
    if (!message.empty()) drawText(message, CONTENT_X, 250, 14, RED);
}

void GUI::drawFiles() {
    if (!fileText.empty()) {
        drawTextPage("Просмотр файла: " + selectedFile, fileText);
        drawButton("Назад к файлам", CONTENT_X, 645, 190, 40);
        return;
    }

    drawText("Файлы проекта", CONTENT_X, 45, 26, DARK);

    drawText(
        "Выберите файл для просмотра его содержимого",
        CONTENT_X, 86, 14, MUTED);

    const vector<string> files = {
        "data/events.dat",
        "data/filtered_events.dat",
        "data/sorted_events.dat",
        "data/security_report.txt",
        "reports/security_report.txt",
        "data/activity.log"
    };

    for (int i = 0; i < static_cast<int>(files.size()); ++i) {
        float y = 115 + i * 65;

        RectangleShape row(Vector2f(700, 48));
        row.setPosition(CONTENT_X, y);
        row.setFillColor(WHITE);
        row.setOutlineThickness(1);
        row.setOutlineColor(BORDER);
        window.draw(row);

        drawText(files[i], CONTENT_X + 15, y + 13, 15, DARK);

        drawButton(
            "Открыть",
            CONTENT_X + 560, y + 6, 120, 35,
            filesystem::exists(files[i]));
    }

    drawText(message, CONTENT_X, 520, 14, RED);
}

void GUI::drawBackup() {
    drawText("Резервное копирование", CONTENT_X, 35, 25, DARK);
    drawText("Сохранение и восстановление файлов SecTrace.", CONTENT_X, 82, 15, MUTED);

    RectangleShape panel(Vector2f(560.f, 205.f));
    panel.setPosition(CONTENT_X, 115.f);
    panel.setFillColor(WHITE);
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(BORDER);
    window.draw(panel);

    drawText("Резервная копия включает:", CONTENT_X + 20, 132, 16, DARK);
    drawText("• файл событий и данные учётной записи", CONTENT_X + 20, 165, 14, DARK);
    drawText("• результаты фильтрации и сортировки", CONTENT_X + 20, 193, 14, DARK);
    drawText("• сформированные отчёты", CONTENT_X + 20, 221, 14, DARK);

    drawButton("Создать копию", CONTENT_X + 20, 270, 205, 42);
    drawButton("Восстановить копию", CONTENT_X + 245, 270, 235, 42);
    drawButton("Назад", CONTENT_X + 20, 345, 120, 38);
    drawText("Копия хранится в папке backups/latest.", CONTENT_X + 20, 395, 13, MUTED);
}

void GUI::drawStatisticsDashboard() {
    drawText("Статистика событий", CONTENT_X, 38, 25, DARK);
    int total = static_cast<int>(events.size());
    int severity[4] = {0, 0, 0, 0};
    map<string, int> types;
    for (const auto& event : events) {
        if (event.severity >= 1 && event.severity <= 3) ++severity[event.severity];
        ++types[event.type];
    }
    const float cardY = 95.f;
    const float cardW = 192.f;
    const float cardH = 88.f;
    const Color cardColors[4] = {Color(225, 237, 250), Color(226, 242, 233), Color(255, 242, 218), Color(250, 226, 226)};
    const string labels[4] = {"Всего событий", "Низкая", "Средняя", "Высокая"};
    const int values[4] = {total, severity[1], severity[2], severity[3]};
    for (int i = 0; i < 4; ++i) {
        RectangleShape card(Vector2f(cardW, cardH));
        card.setPosition(CONTENT_X + i * 205.f, cardY);
        card.setFillColor(cardColors[i]);
        card.setOutlineThickness(1.f);
        card.setOutlineColor(BORDER);
        window.draw(card);
        drawText(labels[i], CONTENT_X + 14 + i * 205.f, cardY + 13, 14, DARK);
        drawText(to_string(values[i]), CONTENT_X + 14 + i * 205.f, cardY + 42, 25, DARK);
    }
    drawText("Распределение по критичности", CONTENT_X, 220, 18, DARK);
    const string names[3] = {"Низкая", "Средняя", "Высокая"};
    const Color colors[3] = {Color(75, 155, 110), Color(225, 165, 55), Color(190, 75, 75)};
    for (int i = 1; i <= 3; ++i) {
        float y = 265.f + (i - 1) * 70.f;
        drawText(names[i - 1], CONTENT_X, y, 14, DARK);
        RectangleShape track(Vector2f(560.f, 20.f));
        track.setPosition(CONTENT_X + 125.f, y);
        track.setFillColor(Color(235, 237, 240));
        window.draw(track);
        float ratio = total ? static_cast<float>(severity[i]) / total : 0.f;
        RectangleShape bar(Vector2f(560.f * ratio, 20.f));
        bar.setPosition(CONTENT_X + 125.f, y);
        bar.setFillColor(colors[i - 1]);
        window.draw(bar);
        drawText(to_string(severity[i]), CONTENT_X + 700.f, y, 14, DARK);
    }
    drawText("Различных типов событий: " + to_string(types.size()), CONTENT_X, 490, 14, MUTED);
    drawButton("Назад", CONTENT_X, 555, 125, 38);
}

void GUI::drawAnalyticsDashboard() {
    drawText("Аналитика безопасности", CONTENT_X, 38, 25, DARK);
    int total = static_cast<int>(events.size());
    int severity[4] = {0, 0, 0, 0};
    map<string, int> sources;
    for (const auto& event : events) {
        if (event.severity >= 1 && event.severity <= 3) ++severity[event.severity];
        ++sources[event.source];
    }
    drawText("Общая оценка событий", CONTENT_X, 92, 18, DARK);
    RectangleShape summary(Vector2f(760.f, 82.f));
    summary.setPosition(CONTENT_X, 125.f);
    summary.setFillColor(Color(232, 240, 250));
    summary.setOutlineThickness(1.f);
    summary.setOutlineColor(BORDER);
    window.draw(summary);
    drawText("Всего зарегистрировано: " + to_string(total), CONTENT_X + 18, 142, 16, DARK);
    drawText("Событий высокой критичности: " + to_string(severity[3]), CONTENT_X + 18, 174, 15, severity[3] ? RED : GREEN);
    drawText("Распределение по уровням критичности", CONTENT_X, 235, 18, DARK);
    const string names[3] = {"Низкая", "Средняя", "Высокая"};
    const Color colors[3] = {Color(75, 155, 110), Color(225, 165, 55), Color(190, 75, 75)};
    for (int i = 1; i <= 3; ++i) {
        float y = 280.f + (i - 1) * 58.f;
        drawText(names[i - 1], CONTENT_X, y, 14, DARK);
        RectangleShape track(Vector2f(510.f, 18.f));
        track.setPosition(CONTENT_X + 125.f, y);
        track.setFillColor(Color(235, 237, 240));
        window.draw(track);
        float ratio = total ? static_cast<float>(severity[i]) / total : 0.f;
        RectangleShape bar(Vector2f(510.f * ratio, 18.f));
        bar.setPosition(CONTENT_X + 125.f, y);
        bar.setFillColor(colors[i - 1]);
        window.draw(bar);
        drawText(to_string(severity[i]), CONTENT_X + 655.f, y, 14, DARK);
    }
    drawText("Количество источников событий: " + to_string(sources.size()), CONTENT_X, 465, 14, MUTED);
    drawButton("Анализ за период", CONTENT_X + 500, 535, 205, 40);
    drawButton("Назад", CONTENT_X, 535, 125, 40);
}

void GUI::drawSettings() {
    drawText("Настройки", CONTENT_X, 25, 24, DARK);
    drawText("Учётная запись: " + authenticatedUsername, CONTENT_X, 75, 15, DARK);
    drawText("Язык интерфейса: Русский", CONTENT_X, 108, 14, DARK);
    drawButton("Изменить пароль", CONTENT_X, 155, 205, 40);
    drawButton("Удалить учётную запись", CONTENT_X, 210, 270, 40);
}

void GUI::drawChangePassword() {
    drawText("Изменение пароля", CONTENT_X, 48, 24, DARK);
    auto masked = [](const String& value) {
        String result;
        for (size_t i = 0; i < value.getSize(); ++i) result += '*';
        return result;
    };
    drawText("Текущий пароль", CONTENT_X, 130, 14, DARK);
    drawInputField(masked(currentPassword), "Текущий пароль",
                   CONTENT_X + 190, 120, 330, activeField == 0);
    drawText("Новый пароль", CONTENT_X, 190, 14, DARK);
    drawInputField(masked(newPassword), "Новый пароль",
                   CONTENT_X + 190, 180, 330, activeField == 1);
    drawText("Повторите пароль", CONTENT_X, 250, 14, DARK);
    drawInputField(masked(repeatedNewPassword), "Повторите пароль",
                   CONTENT_X + 190, 240, 330, activeField == 2);
    drawText("От 8 до 128 символов.", CONTENT_X, 295, 12, MUTED);
    drawButton("Сохранить", CONTENT_X, 335, 130, 36);
    drawButton(childWindow ? "Назад" : "Отмена", CONTENT_X + 145, 335, 110, 36);
}

void GUI::drawDeleteAccount() {
    drawText("Удаление учётной записи", CONTENT_X, 24, 21, DARK);
    drawText("Введите текущий пароль для подтверждения.",
             CONTENT_X, 76, 14, DARK);
    auto masked = [](const String& value) {
        String result;
        for (size_t i = 0; i < value.getSize(); ++i) result += '*';
        return result;
    };
    drawInputField(masked(deleteAccountPassword), "Текущий пароль",
                   CONTENT_X, 112, 430, activeField == 0);
    drawButton("Удалить", CONTENT_X, 180, 150, 40);
    drawButton(childWindow ? "Назад" : "Отмена", CONTENT_X + 170, 180, 130, 40);
}

void GUI::drawWorkspace() {
    window.clear(Color(245, 245, 245));

    if (!childWindow) {
        RectangleShape menuBar(Vector2f(DESIGN_WIDTH, 30.f));
        menuBar.setFillColor(Color(225, 235, 247));
        window.draw(menuBar);
        drawText("Файл", 12, 7, 13, DARK);
        drawText("Справка", 62, 7, 13, DARK);
        drawText("SecTrace", 1000, 7, 13, BLUE);
        drawSidebar();
    }

    switch (currentScreen) {
        case Screen::Main:
            drawMain();
            break;

        case Screen::AddEvent:
            drawEventForm(false);
            break;

        case Screen::EditEvent:
            drawEventForm(true);
            break;

        case Screen::Search:
            drawSearch();
            break;

        case Screen::Filter:
            drawFilter();
            break;

        case Screen::Sort:
            drawSort();
            break;

        case Screen::Statistics:
            drawStatisticsDashboard();
            break;

        case Screen::Analytics:
            drawAnalyticsDashboard();
            break;

        case Screen::Backup:
            drawBackup();
            break;

        case Screen::DateRange:
            drawDateRange();
            break;

        case Screen::Reports:
            drawReports();
            break;

        case Screen::Files:
            drawFiles();
            break;

        case Screen::Settings:
            drawSettings();
            break;

        case Screen::ChangePassword:
            drawChangePassword();
            break;

        case Screen::DeleteAccount:
            drawDeleteAccount();
            break;

        case Screen::EditChoice:
            drawEditChoice();
            break;

        case Screen::ConfirmDelete:
            drawDeleteConfirmation();
            break;

        default:
            drawMain();
            break;
    }

    if (childWindow && currentScreen != Screen::AddEvent &&
        currentScreen != Screen::EditEvent && currentScreen != Screen::EditChoice &&
        currentScreen != Screen::ConfirmDelete && currentScreen != Screen::DateRange &&
        currentScreen != Screen::ChangePassword && currentScreen != Screen::DeleteAccount &&
        !(currentScreen == Screen::Files && !fileText.empty())) {
        float backY = static_cast<float>(window.getSize().y) - 46.f;
        float backX = static_cast<float>(window.getSize().x) - 145.f;
        drawButton("Назад", backX, backY, 115.f, 34.f);
    }

    window.display();
}

void GUI::draw() {
    if (cursorClock.getElapsedTime().asMilliseconds() >= 500) {
        cursorVisible = !cursorVisible;
        cursorClock.restart();
    }

    if (currentScreen == Screen::StartMenu) {
        drawStartMenu();
    } else if (currentScreen == Screen::Login ||
               currentScreen == Screen::Registration) {
        drawLogin();
    } else {
        drawWorkspace();
    }
}

