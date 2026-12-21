#include "GUI.h"
#include "GUIHelpers.h"
#include "Backup.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

using namespace std;
using namespace sf;

GUI::GUI()
    : window(),
      storage("data/events.dat"),
      currentScreen(Screen::StartMenu),
      activeField(0),
      selectedEvent(-1),
      scrollPosition(0),
      selectedSection(0),
      filterField(3),
      sortField(2),
      editField(0),
      textScroll(0),
      textScrollMax(0),
      filterContains(true),
      sortAscending(true),
      accessGranted(false),
      cursorVisible(true),
      searchById(false),
      confirmDelete(false) {

    fieldNames = {
        "Дата (ДД.ММ.ГГГГ)",
        "Тип события",
        "Описание",
        "IP-адрес источника",
        "Уровень опасности (1–3)",
        "Статус"
    };

    eventFields.resize(fieldNames.size());
}

string GUI::toUtf8(const String& value) const {
    auto converted = value.toUtf8();
    return string(converted.begin(), converted.end());
}

void GUI::updateMessage(const string& value) {
    message = value;
    if (!value.empty() && window.isOpen()) {
        // Сначала полностью обновляем основное окно с учётом текущего экрана.
        // Это не позволяет показывать за сообщением старое содержимое другого экрана.
        draw();
        showMessageBox(value);
    }
}

void GUI::showMessageBox(const string& value, const string& title) {
    bool error = value.find("ошиб") != string::npos ||
                 value.find("Некоррект") != string::npos ||
                 value.find("Невер") != string::npos ||
                 value.find("не совп") != string::npos ||
                 value.find("Не удалось") != string::npos ||
                 value.find("должен") != string::npos ||
                 value.find("Заполните") != string::npos ||
                 value.find("Выберите") != string::npos ||
                 value.find("уже существ") != string::npos;

    vector<string> lines = wrapDialogText(value, font, 13, 300.f);
    const unsigned int dialogHeight = static_cast<unsigned int>(
        max<size_t>(185, min<size_t>(540, 105 + lines.size() * 20)));
    RenderWindow dialog(VideoMode(460, dialogHeight),
        title.empty() ? (error ? "Ошибка" : "Готово") : title,
        Style::Default);
    dialog.setFramerateLimit(60);
    // Сообщение располагается по центру окна SecTrace, а не всего рабочего стола.
    // Основное окно при этом не перемещается.
    const Vector2i parentPosition = window.getPosition();
    const Vector2u parentSize = window.getSize();
    dialog.setPosition(Vector2i(
        parentPosition.x + (static_cast<int>(parentSize.x) - 460) / 2,
        parentPosition.y + (static_cast<int>(parentSize.y) - static_cast<int>(dialogHeight)) / 2));

    Image icon = loadApplicationIcon();
    dialog.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

    while (dialog.isOpen()) {
        sf::Event parentEvent;
        while (window.pollEvent(parentEvent)) {
            if (parentEvent.type == sf::Event::Closed) {
                window.close();
                dialog.close();
            }
        }
        if (!dialog.isOpen()) break;

        sf::Event event;
        while (dialog.pollEvent(event)) {
            if (event.type == sf::Event::Closed ||
                (event.type == sf::Event::KeyPressed &&
                 (event.key.code == Keyboard::Enter ||
                  event.key.code == Keyboard::Escape))) {
                dialog.close();
            }
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == Mouse::Left &&
                event.mouseButton.x >= 355 && event.mouseButton.x <= 440 &&
                event.mouseButton.y >= static_cast<int>(dialogHeight) - 53 &&
                event.mouseButton.y <= static_cast<int>(dialogHeight) - 15) {
                dialog.close();
            }
        }

        dialog.setActive(true);
        dialog.clear(Color(245, 245, 245));
        CircleShape symbol(20.f);
        symbol.setPosition(25.f, 46.f);
        symbol.setFillColor(error ? Color(195, 35, 35) : Color(45, 115, 175));
        dialog.draw(symbol);

        if (error) {
            RectangleShape slashA(Vector2f(3.f, 25.f));
            slashA.setOrigin(1.5f, 12.5f);
            slashA.setPosition(45.f, 66.f);
            slashA.setRotation(45.f);
            slashA.setFillColor(Color::White);
            dialog.draw(slashA);
            RectangleShape slashB(Vector2f(3.f, 25.f));
            slashB.setOrigin(1.5f, 12.5f);
            slashB.setPosition(45.f, 66.f);
            slashB.setRotation(-45.f);
            slashB.setFillColor(Color::White);
            dialog.draw(slashB);
        } else {
            Text mark;
            mark.setFont(font);
            mark.setCharacterSize(25);
            mark.setFillColor(Color::White);
            mark.setString("!");
            const FloatRect markBounds = mark.getLocalBounds();
            mark.setPosition(
                25.f + (40.f - markBounds.width) / 2.f - markBounds.left,
                46.f + (40.f - markBounds.height) / 2.f - markBounds.top - 1.f
            );
            dialog.draw(mark);
        }

        for (size_t i = 0; i < lines.size() && i < 22; ++i) {
            Text messageText;
            messageText.setFont(font);
            messageText.setCharacterSize(13);
            messageText.setFillColor(DARK);
            messageText.setString(String::fromUtf8(lines[i].begin(), lines[i].end()));
            messageText.setPosition(85.f, 28.f + static_cast<float>(i) * 20.f);
            dialog.draw(messageText);
        }

        RectangleShape button(Vector2f(82.f, 32.f));
        button.setPosition(355.f, static_cast<float>(dialogHeight) - 53.f);
        button.setFillColor(Color(225, 238, 250));
        button.setOutlineThickness(1.f);
        button.setOutlineColor(Color(90, 135, 175));
        dialog.draw(button);

        Text ok;
        ok.setFont(font);
        ok.setCharacterSize(14);
        ok.setFillColor(DARK);
        ok.setString("OK");
        ok.setPosition(385.f, static_cast<float>(dialogHeight) - 46.f);
        dialog.draw(ok);
        dialog.display();
    }
    if (window.isOpen()) window.setActive(true);
}

bool GUI::showConfirmBox(const string& value, const string& yesLabel) {
    vector<string> lines = wrapDialogText(value, font, 13, 310.f);
    RenderWindow dialog(VideoMode(500, 190),
        "Подтверждение", Style::Default);
    dialog.setFramerateLimit(60);
    const Vector2i parentPosition = window.getPosition();
    const Vector2u parentSize = window.getSize();
    dialog.setPosition(Vector2i(
        parentPosition.x + (static_cast<int>(parentSize.x) - 500) / 2,
        parentPosition.y + (static_cast<int>(parentSize.y) - 190) / 2));
    bool result = false;
    bool finished = false;

    Image icon = loadApplicationIcon();
    dialog.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

    while (dialog.isOpen() && !finished) {
        sf::Event parentEvent;
        while (window.pollEvent(parentEvent)) {
            if (parentEvent.type == sf::Event::Closed) {
                window.close();
                dialog.close();
                finished = true;
            }
        }
        if (!dialog.isOpen() || finished) break;

        sf::Event event;
        while (dialog.pollEvent(event)) {
            if (event.type == sf::Event::Closed ||
                (event.type == sf::Event::KeyPressed &&
                 event.key.code == Keyboard::Escape)) {
                finished = true;
                result = false;
            } else if (event.type == sf::Event::KeyPressed &&
                       (event.key.code == Keyboard::Enter ||
                        event.key.code == Keyboard::Y)) {
                finished = true;
                result = true;
            } else if (event.type == sf::Event::MouseButtonPressed &&
                       event.mouseButton.button == Mouse::Left) {
                int x = event.mouseButton.x;
                int y = event.mouseButton.y;
                if (y >= 135 && y <= 172 && x >= 220 && x <= 350) {
                    finished = true;
                    result = false;
                } else if (y >= 135 && y <= 172 &&
                           x >= 355 && x <= 485) {
                    finished = true;
                    result = true;
                }
            }
        }

        dialog.setActive(true);
        dialog.clear(Color(245, 245, 245));
        RectangleShape symbol(Vector2f(42.f, 42.f));
        symbol.setPosition(22.f, 42.f);
        symbol.setFillColor(Color(45, 115, 175));
        dialog.draw(symbol);
        Text question;
        question.setFont(font);
        question.setCharacterSize(27);
        question.setFillColor(Color::White);
        question.setString("?");
        FloatRect questionBounds = question.getLocalBounds();
        question.setPosition(
            22.f + (42.f - questionBounds.width) / 2.f - questionBounds.left,
            42.f + (42.f - questionBounds.height) / 2.f - questionBounds.top - 1.f
        );
        dialog.draw(question);
        for (size_t i = 0; i < lines.size() && i < 3; ++i) {
            Text messageText;
            messageText.setFont(font);
            messageText.setCharacterSize(13);
            messageText.setFillColor(DARK);
            messageText.setString(String::fromUtf8(lines[i].begin(), lines[i].end()));
            messageText.setPosition(80.f, 48.f + static_cast<float>(i) * 20.f);
            dialog.draw(messageText);
        }

        auto drawDialogButton = [&](const string& label, float x) {
            RectangleShape button(Vector2f(130.f, 34.f));
            button.setPosition(x, 135.f);
            button.setFillColor(Color(225, 238, 250));
            button.setOutlineThickness(1.f);
            button.setOutlineColor(Color(90, 135, 175));
            dialog.draw(button);
            Text text;
            text.setFont(font);
            text.setCharacterSize(14);
            text.setFillColor(DARK);
            text.setString(String::fromUtf8(label.begin(), label.end()));
            FloatRect textBounds = text.getLocalBounds();
            text.setPosition(
                x + (130.f - textBounds.width) / 2.f - textBounds.left,
                135.f + (34.f - textBounds.height) / 2.f - textBounds.top
            );
            dialog.draw(text);
        };
        drawDialogButton("Отмена", 220.f);
        drawDialogButton(yesLabel, 355.f);
        dialog.display();
    }

    if (dialog.isOpen()) dialog.close();
    if (window.isOpen()) window.setActive(true);
    return result;
}

void GUI::setScreen(Screen screen) {
    currentScreen = screen;
    activeField = 0;
    textCaret = 0;
    // Для ещё не созданного дочернего окна размер и положение
    // задаются перед первым показом в createInterface().
    if (window.isOpen()) {
        resizeForScreen();
        window.requestFocus();
    }

    textScroll = 0;
    textScrollMax = 0;

    cursorVisible = true;
    cursorClock.restart();
}

void GUI::drawText(const string& value, float x, float y,
                   unsigned int size, Color color) {
    Text text;

    text.setFont(font);
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setString(String::fromUtf8(value.begin(), value.end()));

    text.setPosition(
        std::round(x),
        std::round(y)
    );

    window.draw(text);
}

void GUI::drawButton(const string& value, float x, float y,
                     float width, float height, bool enabled) {
    RectangleShape shape(Vector2f(width, height));
    shape.setPosition(x, y);
    shape.setFillColor(enabled ? LIGHT_BLUE
                               : Color(225, 225, 225));
    shape.setOutlineThickness(1.5f);
    shape.setOutlineColor(enabled ? BLUE : Color(150, 155, 165));
    window.draw(shape);

    Text text;
    text.setFont(font);
    unsigned int fontSize = 16;
    text.setCharacterSize(fontSize);
    text.setFillColor(enabled ? DARK : MUTED);
    text.setString(String::fromUtf8(value.begin(), value.end()));
    while (fontSize > 13 && text.getLocalBounds().width > width - 16.f) {
        --fontSize;
        text.setCharacterSize(fontSize);
    }
    FloatRect bounds = text.getLocalBounds();
    text.setPosition(std::round(x + (width - bounds.width) / 2.f - bounds.left),
                     std::round(y + (height - bounds.height) / 2.f - bounds.top));
    window.draw(text);
}

void GUI::drawInputField(const String& value, const string& hint,
                         float x, float y, float width, bool active) {
    RectangleShape box(Vector2f(width, 42));
    box.setPosition(x, y);
    box.setFillColor(Color(255, 255, 255));
    box.setOutlineThickness(2.f);
    box.setOutlineColor(active ? BLUE : Color(75, 85, 100));
    window.draw(box);

    Text text;
    text.setFont(font);
    text.setCharacterSize(16);
    text.setFillColor(value.isEmpty() ? Color(105, 105, 105) : DARK);
    String shown = value.isEmpty()
        ? String::fromUtf8(hint.begin(), hint.end()) : value;
    text.setString(shown);
    while (shown.getSize() > 0 &&
           text.getLocalBounds().width > width - 22.f) {
        shown.erase(shown.getSize() - 1);
        String preview = shown;
        preview += static_cast<Uint32>(0x2026);
        text.setString(preview);
    }
    text.setPosition(x + 11, y + 9);
    window.draw(text);

    if (active && cursorVisible) {
        float cursorX = x + 10;
        if (!value.isEmpty()) {
            size_t caret = static_cast<size_t>(max(0, min(textCaret, static_cast<int>(value.getSize()))));
            Text prefix;
            prefix.setFont(font);
            prefix.setCharacterSize(16);
            prefix.setString(value.substring(0, caret));
            cursorX += prefix.getLocalBounds().width;
        }

        RectangleShape cursor(Vector2f(2, 20));
        cursor.setPosition(cursorX, y + 9);
        cursor.setFillColor(DARK);
        window.draw(cursor);
    }
}

void GUI::createInterface() {
    // Создаём окно сразу с параметрами выбранного экрана.
    // До первой отрисовки оно остаётся скрытым.
    resizeForScreen();
    window.setFramerateLimit(60);
    window.setActive(true);

    Image icon = loadApplicationIcon();
    window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());

    if (!textViewport.create(779, 434)) {
        cerr << "Не удалось создать область просмотра текста.\n";
    }

    cursorClock.restart();
    updateEvents();
    draw();
    window.setVisible(true);

    // Некоторые оконные менеджеры переопределяют позицию скрытого окна
    // при его первом показе. Повторно центрируем уже видимое окно.
    VideoMode desktopMode = VideoMode::getDesktopMode();
    Vector2u windowSize = window.getSize();
    window.setPosition(Vector2i(
        (static_cast<int>(desktopMode.width) - static_cast<int>(windowSize.x)) / 2,
        (static_cast<int>(desktopMode.height) - static_cast<int>(windowSize.y)) / 2));
    window.requestFocus();
}

void GUI::resizeForScreen() {
    unsigned int width = 1100;
    unsigned int height = 720;
    string title = "SecTrace";

    if (currentScreen == Screen::StartMenu) {
        width = 532;
        height = 309;
        title = "SecTrace";
    } else if (currentScreen == Screen::Login) {
        width = 440;
        height = 216;
        title = "Вход в программу";
    } else if (currentScreen == Screen::Registration) {
        width = 440;
        height = 278;
        title = "Создание учётной записи";
    } else {
        if (childWindow) {
            switch (currentScreen) {
                case Screen::EditChoice:
                    width = 560; height = 460; break;
                case Screen::EditEvent:
                    if (editField >= 0 && editField < 6) {
                        width = 520; height = 280;
                    } else {
                        width = 700; height = 560;
                    }
                    break;
                case Screen::AddEvent:
                    width = 800; height = 640; break;
                case Screen::Search:
                    width = 800; height = 480; break;
                case Screen::Filter:
                case Screen::Sort:
                    width = 650; height = 470; break;
                case Screen::Statistics:
                case Screen::Analytics:
                    width = 900; height = 660; break;
                case Screen::DateRange:
                    if (!dateRangeOutput.empty()) { width = 900; height = 720; }
                    else { width = 620; height = 430; }
                    break;
                case Screen::Reports:
                    width = 600; height = 350; break;
                case Screen::Files:
                    if (!fileText.empty()) { width = 900; height = 720; }
                    else { width = 760; height = 570; }
                    break;
                case Screen::Settings:
                    width = 500; height = 330; break;
                case Screen::ChangePassword:
                    width = 580; height = 390; break;
                case Screen::DeleteAccount:
                    width = 500; height = 270; break;
                case Screen::Backup:
                    width = 650; height = 430; break;
                default:
                    width = 700; height = 560; break;
            }
        }
        switch (currentScreen) {
            case Screen::Main: title = "SecTrace"; break;
            case Screen::AddEvent: title = "Добавление события"; break;
            case Screen::EditEvent: title = "Изменение события"; break;
            case Screen::Search: title = "Поиск события"; break;
            case Screen::Filter: title = "Фильтрация событий"; break;
            case Screen::Sort: title = "Сортировка событий"; break;
            case Screen::Statistics: title = "Статистика событий"; break;
            case Screen::Analytics: title = "Аналитика событий"; break;
            case Screen::DateRange: title = "Анализ за период"; break;
            case Screen::Reports: title = "Отчёты"; break;
            case Screen::Files: title = "Файлы"; break;
            case Screen::EditChoice: title = "Выбор изменения события"; break;
            case Screen::ConfirmDelete: title = "Удаление события"; break;
            case Screen::Settings: title = "Настройки"; break;
            case Screen::ChangePassword: title = "Изменение пароля"; break;
            case Screen::DeleteAccount: title = "Удаление учётной записи"; break;
            case Screen::Backup: title = "Резервное копирование"; break;
            default: title = "SecTrace"; break;
        }
    }

    if (currentScreen != Screen::StartMenu && currentScreen != Screen::Login &&
        currentScreen != Screen::Registration && currentScreen != Screen::Main) {
        title = "SecTrace — " + title;
    }
    if (!window.isOpen()) {
        // Не создаём сначала маленькое окно главного меню для дочернего экрана.
        // Окно создаётся сразу с конечным размером и скрывается до отрисовки.
        window.create(VideoMode(width, height), title, Style::Default);
        window.setVisible(false);
    } else {
        window.setTitle(title);
        if (window.getSize() != Vector2u(width, height)) {
            window.setSize(Vector2u(width, height));
        }
    }

    VideoMode desktopMode = VideoMode::getDesktopMode();
    Vector2u desktop(desktopMode.width, desktopMode.height);
    window.setPosition(Vector2i(
        static_cast<int>((desktop.x - width) / 2),
        static_cast<int>((desktop.y - height) / 2)));

    window.setView(View(FloatRect(0.f, 0.f,
        static_cast<float>(width), static_cast<float>(height))));
    if (childWindow && currentScreen == Screen::EditChoice) {
        window.setView(View(FloatRect(0.f, 0.f, 560.f, 460.f)));
    } else if (childWindow && currentScreen == Screen::EditEvent &&
               editField >= 0 && editField < 6) {
        window.setView(View(FloatRect(0.f, 0.f, 520.f, 280.f)));
    } else if (childWindow && currentScreen == Screen::AddEvent) {
        window.setView(View(FloatRect(0.f, 0.f, 800.f, 640.f)));
    } else if (childWindow && currentScreen == Screen::Search) {
        window.setView(View(FloatRect(0.f, 0.f, 800.f, 480.f)));
    } else if (childWindow && currentScreen == Screen::Files) {
        if (!fileText.empty()) window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
        else window.setView(View(FloatRect(0.f, 0.f, 760.f, 570.f)));
    } else if (childWindow && currentScreen == Screen::Reports) {
        window.setView(View(FloatRect(0.f, 0.f, 600.f, 350.f)));
    } else if (childWindow && currentScreen == Screen::Settings) {
        window.setView(View(FloatRect(0.f, 0.f, 500.f, 330.f)));
    } else if (childWindow && currentScreen == Screen::ChangePassword) {
        window.setView(View(FloatRect(0.f, 0.f, 580.f, 390.f)));
    } else if (childWindow && currentScreen == Screen::DeleteAccount) {
        window.setView(View(FloatRect(0.f, 0.f, 500.f, 270.f)));
    } else if (childWindow && currentScreen == Screen::Backup) {
        window.setView(View(FloatRect(0.f, 0.f, 650.f, 430.f)));
    } else if (childWindow && (currentScreen == Screen::Statistics || currentScreen == Screen::Analytics)) {
        window.setView(View(FloatRect(0.f, 0.f, 900.f, 660.f)));
    } else if (childWindow && currentScreen == Screen::DateRange) {
        if (!dateRangeOutput.empty())
            window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
        else
            window.setView(View(FloatRect(0.f, 0.f, 620.f, 430.f)));
    } else if (childWindow && (currentScreen == Screen::Filter || currentScreen == Screen::Sort)) {
        window.setView(View(FloatRect(0.f, 0.f, 650.f, 470.f)));
    } else if (childWindow) {
        window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
    } else if (currentScreen != Screen::StartMenu &&
               currentScreen != Screen::Login &&
               currentScreen != Screen::Registration) {
        applyFixedView(window);
    }
}

void GUI::updateEvents() {
    events = storage.getAllEvents();

    if (selectedEvent >= static_cast<int>(events.size()))
        selectedEvent = -1;

    int maximum = max(0, static_cast<int>(events.size()) - 17);
    if (scrollPosition > maximum) scrollPosition = maximum;
}

void GUI::tryAuthorization(Auth& authorization) {
    string user = toUtf8(username);
    string pass = toUtf8(password);

    if (user.empty() || pass.empty()) {
        updateMessage("Заполните имя пользователя и пароль.");
        return;
    }

    if (currentScreen == Screen::Registration) {
        if (pass != toUtf8(repeatedPassword)) {
            updateMessage("Пароли не совпадают.");
            repeatedPassword.clear();
            activeField = 2;
            return;
        }

        string error;
        if (authorization.registerFirstAccount(user, pass, error)) {
            authenticatedUsername = user;
            inactivityClock.restart();
            writeAuditRecord(user, "Создание учётной записи");
            accessGranted = true;
            username.clear();
            password.clear();
            repeatedPassword.clear();
            updateEvents();
            setScreen(Screen::Main);
            // После регистрации сразу показываем главное окно без отдельного диалога.
            message.clear();
        } else {
            updateMessage(error);
        }
        return;
    }

    if (authorization.authenticate(user, pass)) {
        failedLoginAttempts = 0;
        inactivityClock.restart();
        writeAuditRecord(user, "Успешный вход");
        authenticatedUsername = user;
        accessGranted = true;
        username.clear();
        password.clear();
        updateMessage("");
        updateEvents();
        setScreen(Screen::Main);
    } else {
        ++failedLoginAttempts;
        writeAuditRecord(user, "Неудачная попытка входа", "Попытка " + to_string(failedLoginAttempts));
        username.clear();
        password.clear();
        activeField = 0;
        if (failedLoginAttempts >= 3) {
            showMessageBox("Превышено допустимое количество попыток входа. SecTrace будет закрыта.", "Доступ запрещён");
            window.close();
        } else {
            showMessageBox("Неверное имя пользователя или пароль. Осталось попыток: " +
                           to_string(3 - failedLoginAttempts) + ".", "Ошибка входа");
        }
    }
}

void GUI::clearEventFields() {
    for (auto& field : eventFields) field.clear();
    eventFieldErrors.assign(6, "");
    textCaret = 0;
    activeField = 0;
}

::Event GUI::fieldsToEvent(int id) const {
    ::Event event;
    event.id = id;
    event.date = toUtf8(eventFields[0]);
    event.type = toUtf8(eventFields[1]);
    event.description = toUtf8(eventFields[2]);
    event.source = toUtf8(eventFields[3]);

    string severity = toUtf8(eventFields[4]);

    try {
        size_t position = 0;
        event.severity = severity.empty()
            ? 0 : stoi(severity, &position);

        if (!severity.empty() && position != severity.size())
            event.severity = -1;
    } catch (...) {
        event.severity = -1;
    }

    event.status = toUtf8(eventFields[5]);
    return event;
}

void GUI::saveNewEvent() {
    ::Event event = fieldsToEvent(storage.getNextId());
    string error;

    if (!event.date.empty() && !validDateFormat(event.date)) error = "Некорректная дата. Используйте формат ДД.ММ.ГГГГ.";
    else if (!event.type.empty() && utf8Length(event.type) > 50) error = "Некорректный тип события: не более 50 символов.";
    else if (!event.description.empty() && utf8Length(event.description) > 300) error = "Некорректное описание: не более 300 символов.";
    else if (!event.source.empty() && !validIPv4(event.source)) error = "Некорректный IP-адрес. Введите IPv4-адрес.";
    else if (!eventFields[4].isEmpty() && event.severity != 1 && event.severity != 2 && event.severity != 3) error = "Некорректный уровень опасности. Допустимые значения: 1, 2 или 3.";
    else if (!event.status.empty() && utf8Length(event.status) > 30) error = "Некорректный статус: не более 30 символов.";
    if (!error.empty()) { showMessageBox(error, "Некорректные данные"); return; }
    if (!isValidEvent(event, error)) { showMessageBox(error, "Некорректные данные"); return; }
    if (!showConfirmBox("Добавить новое событие?")) return;

    try {
        storage.add(event);
        writeAuditRecord(authenticatedUsername, "Добавление события", "ID=" + to_string(event.id));
        updateEvents();
        clearEventFields();
        selectedEvent = -1;
        if (childWindow) window.close();
        else setScreen(Screen::Main);
        updateMessage("Событие успешно добавлено.");
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::loadSelectedEvent() {
    eventFieldErrors.assign(6, "");
    if (selectedEvent < 0 ||
        selectedEvent >= static_cast<int>(events.size())) return;

    const ::Event& event = events[selectedEvent];

    eventFields[0] = String::fromUtf8(
        event.date.begin(), event.date.end());
    eventFields[1] = String::fromUtf8(
        event.type.begin(), event.type.end());
    eventFields[2] = String::fromUtf8(
        event.description.begin(), event.description.end());
    eventFields[3] = String::fromUtf8(
        event.source.begin(), event.source.end());
    eventFields[4] = to_string(event.severity);
    eventFields[5] = String::fromUtf8(
        event.status.begin(), event.status.end());
}

void GUI::saveEditedEvent() {
    if (selectedEvent < 0 ||
        selectedEvent >= static_cast<int>(events.size())) {
        updateMessage("Сначала выберите событие.");
        return;
    }

    int id = events[selectedEvent].id;
    ::Event replacement = fieldsToEvent(id);
    string error;

    if (!isValidEvent(replacement, error)) {
        showMessageBox(error, "Некорректные данные");
        return;
    }
    if (!showConfirmBox("Сохранить изменения события?")) return;
    if (replacement.date == events[selectedEvent].date &&
        replacement.type == events[selectedEvent].type &&
        replacement.description == events[selectedEvent].description &&
        replacement.source == events[selectedEvent].source &&
        replacement.severity == events[selectedEvent].severity &&
        replacement.status == events[selectedEvent].status) {
        showMessageBox("Нечего изменять. Значения события остались прежними.", "Информация");
        return;
    }

    try {
        if (storage.updateById(id, replacement)) {
            writeAuditRecord(authenticatedUsername, "Изменение события", "ID=" + to_string(id));
            updateEvents();

            for (size_t i = 0; i < events.size(); ++i) {
                if (events[i].id == id) {
                    selectedEvent = static_cast<int>(i);
                    break;
                }
            }

            if (childWindow) window.close();
            else setScreen(Screen::Main);
            showMessageBox("Изменения сохранены.", "Информация");
        } else {
            updateMessage("Событие не найдено.");
        }
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::saveSingleField() {
    if (selectedEvent < 0 ||
        selectedEvent >= static_cast<int>(events.size())) {
        updateMessage("Сначала выберите событие.");
        return;
    }

    if (editField < 0 || editField >= 6) return;

    int id = events[selectedEvent].id;
    ::Event replacement = events[selectedEvent];

    string value = toUtf8(eventFields[editField]);

    switch (editField) {
        case 0:
            replacement.date = value;
            break;
        case 1:
            replacement.type = value;
            break;
        case 2:
            replacement.description = value;
            break;
        case 3:
            replacement.source = value;
            break;
        case 4:
            try {
                size_t position = 0;
                replacement.severity = stoi(value, &position);
                if (position != value.size()) {
                    updateMessage("Уровень опасности должен быть числом.");
                    return;
                }
            } catch (...) {
                updateMessage("Укажите уровень опасности от 1 до 3.");
                return;
            }
            break;
        case 5:
            replacement.status = value;
            break;
    }

    string error;
    if (!isValidEvent(replacement, error)) {
        showMessageBox(error, "Некорректные данные");
        return;
    }
    if (!showConfirmBox("Сохранить изменения события?")) return;
    if (value == (editField == 0 ? events[selectedEvent].date :
                  editField == 1 ? events[selectedEvent].type :
                  editField == 2 ? events[selectedEvent].description :
                  editField == 3 ? events[selectedEvent].source :
                  editField == 4 ? to_string(events[selectedEvent].severity) :
                                   events[selectedEvent].status)) {
        showMessageBox("Нечего изменять. Значение осталось прежним.", "Информация");
        return;
    }

    try {
        if (storage.updateById(id, replacement)) {
            updateEvents();

            for (size_t i = 0; i < events.size(); ++i) {
                if (events[i].id == id) {
                    selectedEvent = static_cast<int>(i);
                    break;
                }
            }

            if (childWindow) window.close();
            else setScreen(Screen::Main);
            showMessageBox("Изменения сохранены.", "Информация");
        } else {
            updateMessage("Событие не найдено.");
        }
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::deleteSelectedEvent() {
    if (selectedEvent < 0 ||
        selectedEvent >= static_cast<int>(events.size())) {
        updateMessage("Выберите запись в таблице.");
        return;
    }

    int id = events[selectedEvent].id;

    try {
        if (storage.deleteById(id)) {
            writeAuditRecord(authenticatedUsername, "Удаление события", "ID=" + to_string(id));
            selectedEvent = -1;
            updateEvents();
            updateMessage("Событие удалено.");
        } else {
            updateMessage("Не удалось удалить событие.");
        }
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::searchEvents() {
    string query = lowerUtf8(toUtf8(searchText));
    vector<::Event> all = storage.getAllEvents();
    events.clear();

    for (const auto& event : all) {
        if (query.empty() || to_string(event.id).find(query) != string::npos ||
            lowerUtf8(event.date).find(query) != string::npos ||
            lowerUtf8(event.type).find(query) != string::npos ||
            lowerUtf8(event.description).find(query) != string::npos ||
            lowerUtf8(event.source).find(query) != string::npos ||
            lowerUtf8(event.status).find(query) != string::npos ||
            lowerUtf8(severityToString(event.severity)).find(query) != string::npos) {
            events.push_back(event);
        }
    }
    ostringstream result;
    result << "Найдено событий: " << events.size() << "\nID событий: ";
    if (events.empty()) result << "нет";
    for (size_t i = 0; i < events.size(); ++i) {
        if (i) result << ", ";
        result << events[i].id;
    }
    searchResultsText = result.str();
    selectedEvent = -1;
    scrollPosition = 0;
    if (events.empty()) {
        showMessageBox("Совпадений не найдено.", "Результат поиска");
    } else {
        ostringstream details;
        details << "Найдено событий: " << events.size() << "\nID событий: ";
        for (size_t idIndex = 0; idIndex < events.size(); ++idIndex) {
            if (idIndex) details << ", ";
            details << events[idIndex].id;
        }
        details << "\n\n";
        for (size_t resultIndex = 0; resultIndex < events.size() && resultIndex < 1; ++resultIndex) {
            const auto& item = events[resultIndex];
            details << "ID: " << item.id << "\nДата: " << item.date
                    << "\nТип: " << item.type << "\nОписание: " << item.description
                    << "\nIP: " << item.source << "\nКритичность: "
                    << severityToString(item.severity) << "\nСтатус: " << item.status << "\n\n";
        }
        showMessageBox(details.str(), "Результаты поиска");
    }
    updateMessage("");
}

void GUI::searchEventById() {
    string query = toUtf8(searchText);
    if (query.empty()) {
        showMessageBox("Введите ID события.", "Поиск");
        return;
    }
    try {
        size_t position = 0;
        int id = stoi(query, &position);
        if (position != query.size() || id <= 0) {
            showMessageBox("ID должен быть положительным целым числом.", "Поиск");
            return;
        }
        ::Event found;
        events.clear();
        bool exists = storage.findById(id, found);
        if (exists) events.push_back(found);
        searchResultsText = exists ? "Событие найдено." : "Событие с таким ID не найдено.";
        selectedEvent = -1;
        scrollPosition = 0;

        if (exists) {
            ostringstream details;
            details << "Событие найдено\n\n"
                    << "ID: " << found.id << "\n"
                    << "Дата: " << found.date << "\n"
                    << "Тип события: " << found.type << "\n"
                    << "Описание: " << found.description << "\n"
                    << "IP-адрес источника: " << found.source << "\n"
                    << "Критичность: " << severityToString(found.severity) << "\n"
                    << "Статус: " << found.status;
            showMessageBox(details.str(), "Событие найдено");
        } else {
            showMessageBox("Событие с таким ID не найдено.", "Результат поиска");
        }
    } catch (...) {
        showMessageBox("Введите корректный числовой ID.", "Поиск");
    }
}

void GUI::showStatistics() {
    ostringstream out;

    out << "ОБЩИЕ ПОКАЗАТЕЛИ СОБЫТИЙ\n\n";
    out << "Всего зарегистрировано событий: " << storage.getAllEvents().size() << "\n\n";
    storage.printStatistics(out);

    statisticsText = out.str();

    setScreen(Screen::Statistics);
}

void GUI::showAnalytics() {
    ostringstream out;

    out << "СТАТИСТИКА ПО IP-АДРЕСАМ\n\n";
    storage.printIpStatistics(out);

    out << "\nРАСПРЕДЕЛЕНИЕ ПО УРОВНЮ ОПАСНОСТИ\n\n";
    storage.printSeverityStatistics(out);

    out << "\nАНАЛИЗ ПОДОЗРИТЕЛЬНОЙ АКТИВНОСТИ\n\n";
    storage.printSecurityAnalysis(out);

    statisticsText = out.str();
    setScreen(Screen::Analytics);
}

void GUI::showDateRangeAnalytics() {
    if (!validDateFormat(toUtf8(startDate)) ||
        !validDateFormat(toUtf8(endDate))) {
        message.clear();
        showMessageBox("Некорректная дата. Используйте формат ДД.ММ.ГГГГ.", "Некорректные данные");
        return;
    }

    string first = toUtf8(startDate);
    string last = toUtf8(endDate);

    if (dateKey(first) > dateKey(last)) {
        message.clear();
        showMessageBox("Начальная дата не может быть позже конечной.", "Некорректный период");
        return;
    }

    ostringstream out;
    storage.printEventsByDateRange(first, last, out);
    dateRangeOutput = out.str();
    message.clear();

    setScreen(Screen::DateRange);
    updateMessage("");
}

void GUI::applyFilter() {
    string value = toUtf8(filterValue);

    if (value.empty()) {
        showMessageBox("Введите значение для фильтрации.", "Некорректные данные");
        return;
    }

    if (filterField == 1) {
        try {
            size_t position = 0;
            int id = stoi(value, &position);
            if (position != value.size() || id < 0) {
                showMessageBox("ID должен быть положительным целым числом.", "Некорректные данные");
                return;
            }
        } catch (...) {
            showMessageBox("Введите корректный ID.", "Некорректные данные");
            return;
        }
    }

    if (filterField == 2 && !validDateFormat(value)) {
        showMessageBox("Некорректная дата. Используйте формат ДД.ММ.ГГГГ.", "Некорректные данные");
        return;
    }

    if (filterField == 5 && !validIPv4(value)) {
        showMessageBox("Введите корректный IPv4-адрес.", "Некорректные данные");
        return;
    }

    if (filterField == 6) {
        if (value != "1" && value != "2" && value != "3") {
            showMessageBox("Уровень опасности должен быть 1, 2 или 3.", "Некорректные данные");
            return;
        }
    }

    bool containsAllowed =
        filterField == 3 || filterField == 4 || filterField == 7;

    if (!containsAllowed) filterContains = false;

    try {
        filterOutput = "data/filtered_events.dat";

        storage.createFilteredFile(
            filterField, value, filterContains, filterOutput);

        if (childWindow) {
            sectionResultApplied = true;
            sectionResultPath = filterOutput;
            window.close();
        } else {
            EventStorage filtered(filterOutput);
            events = filtered.getAllEvents();
            selectedEvent = -1;
            scrollPosition = 0;
            setScreen(Screen::Main);
            showMessageBox("Фильтрация выполнена. Результат отображён в главном окне.", "Информация");
        }
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::applySort() {
    try {
        sortOutput = "data/sorted_events.dat";

        storage.createSortedFile(
            sortField, sortAscending, sortOutput);

        if (childWindow) {
            sectionResultApplied = true;
            sectionResultPath = sortOutput;
            window.close();
        } else {
            EventStorage sorted(sortOutput);
            events = sorted.getAllEvents();
            selectedEvent = -1;
            scrollPosition = 0;
            setScreen(Screen::Main);
            showMessageBox("Сортировка выполнена. Результат отображён в главном окне.", "Информация");
        }
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::createReports() {
    try {
        filesystem::create_directories("reports");
        filesystem::create_directories("data");

        ostringstream out;

        out << "ОТЧЁТ ПО СОБЫТИЯМ ИНФОРМАЦИОННОЙ БЕЗОПАСНОСТИ\n\n";
        storage.printAll(out);

        out << "\nСТАТИСТИКА СОБЫТИЙ\n\n";
        storage.printStatistics(out);

        out << "\nСТАТИСТИКА ПО IP-АДРЕСАМ\n\n";
        storage.printIpStatistics(out);

        out << "\nРАСПРЕДЕЛЕНИЕ ПО УРОВНЮ ОПАСНОСТИ\n\n";
        storage.printSeverityStatistics(out);

        out << "\nАНАЛИЗ ПОДОЗРИТЕЛЬНОЙ АКТИВНОСТИ\n\n";
        storage.printSecurityAnalysis(out);

        reportText = out.str();

        ofstream dataReport("data/security_report.txt");
        if (!dataReport)
            throw runtime_error("Не удалось создать отчёт в папке data.");

        dataReport << reportText;
        dataReport.close();

        ofstream reportFile("reports/security_report.txt");
        if (!reportFile)
            throw runtime_error("Не удалось создать отчёт в папке reports.");

        reportFile << reportText;
        reportFile.close();

        updateMessage(
            "Отчёт создан: data/security_report.txt и reports/security_report.txt");
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::openSelectedFile() {
    if (selectedFile.empty()) {
        updateMessage("Выберите файл.");
        return;
    }

    try {
        if (!filesystem::exists(selectedFile)) {
            updateMessage("Выбранный файл ещё не создан.");
            return;
        }

        if (selectedFile.size() >= 4 &&
            selectedFile.substr(selectedFile.size() - 4) == ".dat") {

            EventStorage fileStorage(selectedFile);
            ostringstream out;
            fileStorage.printAll(out);
            fileText = out.str();
        } else {
            ifstream file(selectedFile);

            if (!file)
                throw runtime_error("Не удалось открыть выбранный файл.");

            ostringstream out;
            out << file.rdbuf();
            fileText = out.str();
        }

        setScreen(Screen::Files);
    } catch (const exception& e) {
        updateMessage(e.what());
    }
}

void GUI::selectSection(int section) {
    selectedSection = section;
    updateMessage("");

    switch (section) {
        case 0:
            updateEvents();
            setScreen(Screen::Main);
            break;

        case 1:
            clearEventFields();
            setScreen(Screen::AddEvent);
            break;

        case 2:
            searchText.clear();
            searchResultsText.clear();
            searchById = false;
            setScreen(Screen::Search);
            break;

        case 3:
            filterValue.clear();
            filterField = 3;
            filterContains = true;
            setScreen(Screen::Filter);
            break;

        case 4:
            setScreen(Screen::Sort);
            break;

        case 5:
            showStatistics();
            break;

        case 6:
            showAnalytics();
            break;

        case 7:
            reportText.clear();
            setScreen(Screen::Reports);
            break;

        case 8:
            selectedFile.clear();
            fileText.clear();
            setScreen(Screen::Files);
            break;
        case 9:
            setScreen(Screen::Settings);
            break;
        case 10:
            setScreen(Screen::Backup);
            break;
    }
}

void GUI::openSectionWindow(int section, Auth& authorization) {
    if (section == 0) {
        updateEvents();
        selectedSection = 0;
        return;
    }

    GUI child;
    child.childWindow = true;
    child.username = username;
    child.authenticatedUsername = authenticatedUsername;
    child.accessGranted = accessGranted;
    child.selectedEvent = selectedEvent;

    if (!child.font.loadFromFile(FONT_PATH) &&
        !child.font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        updateMessage("Не удалось загрузить шрифт для нового окна.");
        return;
    }

    CONTENT_X = 30;
    child.updateEvents();
    child.selectSection(section);
    child.createInterface();

    while (window.isOpen() && child.window.isOpen()) {
        CONTENT_X = 250;
        handleEvents(authorization);
        if (window.isOpen()) draw();

        CONTENT_X = 30;
        if (child.window.isOpen()) {
            child.handleEvents(authorization);
            child.draw();
        }
    }

    if (child.window.isOpen()) child.window.close();
    CONTENT_X = 250;
    updateEvents();
    selectedEvent = child.selectedEvent;
    selectedSection = 0;
    if (child.sectionResultApplied && !child.sectionResultPath.empty()) {
        EventStorage resultStorage(child.sectionResultPath);
        events = resultStorage.getAllEvents();
        selectedEvent = -1;
        scrollPosition = 0;
        setScreen(Screen::Main);
        updateMessage("Результат операции отображён в главном окне.");
    }
    if (child.accountDeleted) {
        accessGranted = false;
        authenticatedUsername.clear();
        username.clear();
        password.clear();
        repeatedPassword.clear();
        setScreen(Screen::StartMenu);
        if (!authorization.hasAccount()) {
            filesystem::remove("data/events.dat");
            filesystem::remove("data/filtered_events.dat");
            filesystem::remove("data/sorted_events.dat");
            filesystem::remove("data/security_report.txt");
            filesystem::remove("reports/security_report.txt");
            updateMessage("Учётная запись и связанные с ней данные удалены. Создайте новую учётную запись для продолжения.");
        } else {
            updateMessage("Учётная запись удалена. Создайте новую учётную запись для продолжения.");
        }
    }
}

void GUI::openEditWindow(Auth& authorization) {
    if (selectedEvent < 0 || selectedEvent >= static_cast<int>(events.size()))
        return;

    int selectedId = events[selectedEvent].id;
    GUI child;
    child.childWindow = true;
    child.username = username;
    child.authenticatedUsername = authenticatedUsername;
    child.accessGranted = accessGranted;
    child.selectedEvent = selectedEvent;

    if (!child.font.loadFromFile(FONT_PATH) &&
        !child.font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        updateMessage("Не удалось загрузить шрифт для нового окна.");
        return;
    }

    CONTENT_X = 30;
    child.updateEvents();
    child.editField = -1;
    child.loadSelectedEvent();
    child.setScreen(Screen::EditChoice);
    child.createInterface();

    while (window.isOpen() && child.window.isOpen()) {
        CONTENT_X = 250;
        handleEvents(authorization);
        if (window.isOpen()) draw();

        CONTENT_X = 30;
        if (child.window.isOpen()) {
            child.handleEvents(authorization);
            child.draw();
        }
    }

    if (child.window.isOpen()) child.window.close();
    CONTENT_X = 250;
    updateEvents();
    selectedEvent = -1;
    for (size_t i = 0; i < events.size(); ++i) {
        if (events[i].id == selectedId) {
            selectedEvent = static_cast<int>(i);
            break;
        }
    }
}

sf::String* GUI::activeTextValue() {
    if (currentScreen == Screen::Login || currentScreen == Screen::Registration) {
        if (activeField == 0) return &username;
        if (activeField == 1) return &password;
        if (currentScreen == Screen::Registration && activeField == 2) return &repeatedPassword;
    }
    if (currentScreen == Screen::AddEvent || currentScreen == Screen::EditEvent) {
        if (currentScreen == Screen::EditEvent && editField >= 0 && editField < 6)
            return &eventFields[static_cast<size_t>(editField)];
        if (activeField >= 0 && activeField < static_cast<int>(eventFields.size()))
            return &eventFields[static_cast<size_t>(activeField)];
    }
    if (currentScreen == Screen::Search) return &searchText;
    if (currentScreen == Screen::Filter) return &filterValue;
    if (currentScreen == Screen::DateRange) return activeField == 0 ? &startDate : &endDate;
    if (currentScreen == Screen::ChangePassword) {
        if (activeField == 0) return &currentPassword;
        if (activeField == 1) return &newPassword;
        if (activeField == 2) return &repeatedNewPassword;
    }
    if (currentScreen == Screen::DeleteAccount) return &deleteAccountPassword;
    return nullptr;
}

void GUI::validateEventField(int index) {
    if (index < 0 || index >= 6) return;
    if (eventFieldErrors.size() != 6) eventFieldErrors.assign(6, "");
    string value = toUtf8(eventFields[static_cast<size_t>(index)]);
    string error;
    if (value.empty()) error = "Обязательное поле";
    else if (index == 0 && !validDateFormat(value)) error = "Некорректная дата (ДД.ММ.ГГГГ)";
    else if (index == 1 && utf8Length(value) > 50) error = "Не более 50 символов";
    else if (index == 2 && utf8Length(value) > 300) error = "Не более 300 символов";
    else if (index == 3 && !validIPv4(value)) error = "Некорректный IPv4-адрес";
    else if (index == 4 && value != "1" && value != "2" && value != "3") error = "Введите 1, 2 или 3";
    else if (index == 5 && utf8Length(value) > 30) error = "Не более 30 символов";
    eventFieldErrors[static_cast<size_t>(index)] = error;
}

void GUI::handleTextInput(Uint32 character) {
    sf::String* value = activeTextValue();
    if (!value) return;
    if (character == 8) {
        if (textCaret > 0 && !value->isEmpty()) {
            value->erase(static_cast<size_t>(textCaret - 1));
            --textCaret;
        }
        cursorVisible = true;
        cursorClock.restart();
        return;
    }
    if (character < 32) return;
    size_t limit = 500;
    if (currentScreen == Screen::Login || currentScreen == Screen::Registration) limit = activeField == 0 ? 32 : 128;
    else if (currentScreen == Screen::DateRange) limit = 10;
    else if (currentScreen == Screen::ChangePassword || currentScreen == Screen::DeleteAccount) limit = 128;
    else if (currentScreen == Screen::Search || currentScreen == Screen::Filter) limit = 100;
    if (value->getSize() < limit) {
        value->insert(static_cast<size_t>(textCaret), character);
        ++textCaret;
    }
    cursorVisible = true;
    cursorClock.restart();
}

void GUI::handleKeyPressed(Keyboard::Key key,
                           Auth& authorization) {
    if (key == Keyboard::Escape) {
        if (childWindow) {
            if (currentScreen == Screen::AddEvent) {
                if (showConfirmBox("Вы уверены, что хотите выйти? Введённые параметры не сохранены.", "Выйти")) window.close();
            } else window.close();
            return;
        }
        if (currentScreen == Screen::StartMenu) {
            window.close();
            return;
        }
        if (currentScreen == Screen::Login ||
            currentScreen == Screen::Registration) {
            setScreen(Screen::StartMenu);
            username.clear();
            password.clear();
            repeatedPassword.clear();
            return;
        }

        if (currentScreen == Screen::ConfirmDelete ||
            currentScreen == Screen::EditChoice ||
            currentScreen == Screen::DateRange ||
            currentScreen == Screen::DeleteAccount ||
            currentScreen == Screen::ChangePassword) {
            selectSection(0);
            return;
        }

        selectSection(0);
        return;
    }

    if (key == Keyboard::Left || key == Keyboard::Right ||
        key == Keyboard::Home || key == Keyboard::End || key == Keyboard::Delete) {
        sf::String* value = activeTextValue();
        if (value) {
            if (key == Keyboard::Left && textCaret > 0) --textCaret;
            else if (key == Keyboard::Right && textCaret < static_cast<int>(value->getSize())) ++textCaret;
            else if (key == Keyboard::Home) textCaret = 0;
            else if (key == Keyboard::End) textCaret = static_cast<int>(value->getSize());
            else if (key == Keyboard::Delete && textCaret < static_cast<int>(value->getSize())) value->erase(static_cast<size_t>(textCaret));
        }
        cursorVisible = true;
        cursorClock.restart();
    }

    if (key == Keyboard::Tab) {
        if (currentScreen == Screen::Login ||
            currentScreen == Screen::Registration) {
            int fieldCount = currentScreen == Screen::Registration ? 3 : 2;
            activeField = (activeField + 1) % fieldCount;
            sf::String* next = activeTextValue(); textCaret = next ? static_cast<int>(next->getSize()) : 0;
        }
        else if (currentScreen == Screen::AddEvent ||
                 currentScreen == Screen::EditEvent) {
            activeField = (activeField + 1) % 6;
            textCaret = static_cast<int>(eventFields[static_cast<size_t>(activeField)].getSize());
        }
        else if (currentScreen == Screen::DateRange) {
            activeField = (activeField + 1) % 2;
        }
        else if (currentScreen == Screen::ChangePassword) {
            activeField = (activeField + 1) % 3;
        }

        cursorVisible = true;
        cursorClock.restart();
    }

    if (key == Keyboard::Enter) {
        if (currentScreen == Screen::Login ||
            currentScreen == Screen::Registration) {
            tryAuthorization(authorization);
        }
        else if (currentScreen == Screen::AddEvent) {
            saveNewEvent();
        }
        else if (currentScreen == Screen::EditEvent) {
            if (editField == -1) saveEditedEvent();
            else saveSingleField();
        }
        else if (currentScreen == Screen::Search) {
            if (searchById) searchEventById();
            else searchEvents();
        }
        else if (currentScreen == Screen::Filter) {
            applyFilter();
        }
        else if (currentScreen == Screen::DateRange) {
            showDateRangeAnalytics();
        }
        else if (currentScreen == Screen::ChangePassword) {
            if (toUtf8(newPassword) != toUtf8(repeatedNewPassword)) {
                updateMessage("Пароли не совпадают.");
            } else {
                string error;
                if (authorization.changePassword(authenticatedUsername,
                                                 toUtf8(currentPassword),
                                                 toUtf8(newPassword), error)) {
                    currentPassword.clear();
                    newPassword.clear();
                    repeatedNewPassword.clear();
                    setScreen(Screen::Settings);
                    updateMessage("Пароль изменён.");
                } else {
                    updateMessage(error);
                }
            }
        }
    }

    if (key == Keyboard::Enter && currentScreen == Screen::DeleteAccount) {
        string error;
        if (authorization.deleteAccount(authenticatedUsername,
                                        toUtf8(deleteAccountPassword), error)) {
            deleteAccountPassword.clear();
            accountDeleted = true;
            accessGranted = false;
            window.close();
        } else {
            updateMessage(error);
        }
    }

    if (currentScreen == Screen::Main) {
        if (key == Keyboard::Down &&
            scrollPosition + 17 < static_cast<int>(events.size())) {
            ++scrollPosition;
        }

        if (key == Keyboard::Up && scrollPosition > 0) {
            --scrollPosition;
        }
    }
}

void GUI::handleMouseClick(int x, int y,
                           Auth& authorization) {
    window.setActive(true);
    window.requestFocus();
    auto placeCaret = [&](const sf::String& value, float fieldX, float clickX) {
        Text measure;
        measure.setFont(font);
        measure.setCharacterSize(16);
        textCaret = 0;
        for (size_t i = 1; i <= value.getSize(); ++i) {
            measure.setString(value.substring(0, i));
            if (fieldX + 11.f + measure.getLocalBounds().width >= clickX) break;
            textCaret = static_cast<int>(i);
        }
    };
    if (currentScreen == Screen::StartMenu) {
        if (authorization.hasAccount()) {
            if (x >= 30 && x <= 500 && y >= 132 && y <= 170) {
                username.clear(); password.clear();
                setScreen(Screen::Login);
            } else if (x >= 30 && x <= 500 && y >= 184 && y <= 222) {
                if (showConfirmBox("Учётная запись уже создана. Хотите удалить её и создать новую?", "Удалить")) {
                    if (showConfirmBox("Все данные событий и отчёты будут удалены без возможности восстановления. Продолжить?", "Удалить")) {
                        if (authorization.deleteAllAccounts()) {
                            filesystem::remove("data/events.dat");
                            filesystem::remove("data/filtered_events.dat");
                            filesystem::remove("data/sorted_events.dat");
                            filesystem::remove("data/security_report.txt");
                            filesystem::remove("reports/security_report.txt");
                            username.clear(); password.clear(); repeatedPassword.clear();
                            setScreen(Screen::StartMenu);
                            showMessageBox("Учётная запись и связанные данные удалены. Теперь можно создать новую учётную запись.", "Информация");
                        } else showMessageBox("Не удалось удалить учётную запись.", "Ошибка");
                    } else setScreen(Screen::StartMenu);
                } else setScreen(Screen::StartMenu);
            } else if (x >= 30 && x <= 500 && y >= 236 && y <= 274) {
                if (showConfirmBox("Завершить работу программы?", "Да")) window.close();
            }
        } else {
            if (x >= 30 && x <= 500 && y >= 158 && y <= 196) {
                username.clear(); password.clear(); repeatedPassword.clear();
                setScreen(Screen::Registration);
            } else if (x >= 30 && x <= 500 && y >= 210 && y <= 248) {
                if (showConfirmBox("Завершить работу программы?", "Да")) window.close();
            }
        }
        return;
    }

    if (currentScreen == Screen::Login ||
        currentScreen == Screen::Registration) {
        bool registration = currentScreen == Screen::Registration;
        const float fieldX = registration ? 143.f : 140.f;
        const float fieldWidth = 268.f;
        const float firstY = registration ? 81.f : 82.f;
        const float step = 40.f;

        if (x >= fieldX && x <= fieldX + fieldWidth &&
            y >= firstY && y <= firstY + 34.f) {
            activeField = 0;
            placeCaret(username, fieldX, static_cast<float>(x));
        } else if (x >= fieldX && x <= fieldX + fieldWidth &&
                   y >= firstY + step && y <= firstY + step + 34.f) {
            activeField = 1;
            placeCaret(password, fieldX, static_cast<float>(x));
        } else if (registration && x >= fieldX &&
                   x <= fieldX + fieldWidth &&
                   y >= firstY + step * 2.f &&
                   y <= firstY + step * 2.f + 34.f) {
            activeField = 2;
            placeCaret(repeatedPassword, fieldX, static_cast<float>(x));
        } else if (registration && y >= 230 && y <= 264) {
            if (x >= 312 && x <= 411) {
                tryAuthorization(authorization);
            } else if (x >= 209 && x <= 306) {
                username.clear();
                password.clear();
                repeatedPassword.clear();
                setScreen(Screen::StartMenu);
            }
        } else if (!registration && y >= 170 && y <= 206) {
            if (x >= 321 && x <= 411) {
                tryAuthorization(authorization);
            } else if (x >= 218 && x <= 306) {
                username.clear();
                password.clear();
                setScreen(Screen::StartMenu);
            }
        }

        cursorVisible = true;
        cursorClock.restart();
        return;
    }

    if (childWindow && currentScreen != Screen::AddEvent &&
        currentScreen != Screen::EditEvent && currentScreen != Screen::EditChoice &&
        currentScreen != Screen::ConfirmDelete && currentScreen != Screen::DateRange &&
        currentScreen != Screen::ChangePassword && currentScreen != Screen::DeleteAccount &&
        !(currentScreen == Screen::Files && !fileText.empty()) &&
        y >= static_cast<int>(window.getSize().y) - 48 &&
        x >= static_cast<int>(window.getSize().x) - 150) {
        window.close();
        return;
    }

    if (!childWindow && y >= 0 && y <= 30) {
        if (x <= 50) {
            showMessageBox("Файл событий хранится локально в data/events.dat.", "Файл");
        } else if (x <= 120) {
            showMessageBox("Менеджер событий информационной безопасности. Версия 1.0.", "Справка");
        }
        return;
    }

    if (!childWindow && x < 220) {
        if (y >= 112 && y < 112 + 11 * 46) {
            openSectionWindow((y - 112) / 46, authorization);
            return;
        }
        if (y >= 650) {
            if (showConfirmBox("Вы уверены, что хотите вернуться на начальный экран?", "Выйти")) {
                setScreen(Screen::StartMenu);
                accessGranted = false;
                username.clear();
                password.clear();
                repeatedPassword.clear();
            }
            return;
        }
    }

    if (currentScreen == Screen::Backup) {
        if (y >= 270 && y <= 312 && x >= CONTENT_X + 20 && x <= CONTENT_X + 225) {
            createBackup();
        } else if (y >= 270 && y <= 312 && x >= CONTENT_X + 245 && x <= CONTENT_X + 480) {
            if (showConfirmBox("Текущие файлы данных будут заменены сохранённой копией. Продолжить?", "Восстановить")) {
                restoreBackup();
            }
        } else if (y >= 345 && y <= 383 && x >= CONTENT_X + 20 && x <= CONTENT_X + 140) {
            window.close();
        }
        return;
    }

    if (currentScreen == Screen::Settings) {
        if (y >= 155 && y <= 195 && x >= CONTENT_X && x <= CONTENT_X + 205) {
            currentPassword.clear();
            newPassword.clear();
            repeatedNewPassword.clear();
            activeField = 0;
            setScreen(Screen::ChangePassword);
            return;
        }
        if (y >= 210 && y <= 250 && x >= CONTENT_X && x <= CONTENT_X + 270) {
            if (showConfirmBox("Удалить учётную запись без возможности восстановления?", "Удалить")) {
                deleteAccountPassword.clear();
                activeField = 0;
                setScreen(Screen::DeleteAccount);
            }
            return;
        }
    }

    if (currentScreen == Screen::DeleteAccount) {
        if (y >= 112 && y <= 154 && x >= CONTENT_X && x <= CONTENT_X + 430) {
            activeField = 0;
            placeCaret(deleteAccountPassword, static_cast<float>(CONTENT_X), static_cast<float>(x));
        } else if (y >= 180 && y <= 220) {
            if (x >= CONTENT_X && x <= CONTENT_X + 150) {
                string error;
                if (authorization.deleteAccount(authenticatedUsername,
                                                toUtf8(deleteAccountPassword), error)) {
                    writeAuditRecord(authenticatedUsername, "Удаление учётной записи");
                    deleteAccountPassword.clear();
                    accountDeleted = true;
                    accessGranted = false;
                    window.close();
                } else {
                    updateMessage(error);
                }
            } else if (x >= CONTENT_X + 170 && x <= CONTENT_X + 300) {
                deleteAccountPassword.clear();
                setScreen(Screen::Settings);
            }
        }
        return;
    }

    if (currentScreen == Screen::ChangePassword) {
        if (y >= 120 && y <= 152 && x >= CONTENT_X + 190 && x <= CONTENT_X + 520) {
            activeField = 0; placeCaret(currentPassword, CONTENT_X + 190.f, static_cast<float>(x));
        } else if (y >= 180 && y <= 212 && x >= CONTENT_X + 190 && x <= CONTENT_X + 520) {
            activeField = 1; placeCaret(newPassword, CONTENT_X + 190.f, static_cast<float>(x));
        } else if (y >= 240 && y <= 272 && x >= CONTENT_X + 190 && x <= CONTENT_X + 520) {
            activeField = 2; placeCaret(repeatedNewPassword, CONTENT_X + 190.f, static_cast<float>(x));
        }
        else if (y >= 335 && y <= 371) {
            if (x >= CONTENT_X && x <= CONTENT_X + 130) {
                if (toUtf8(newPassword) != toUtf8(repeatedNewPassword)) {
                    updateMessage("Пароли не совпадают.");
                } else {
                    string error;
                    if (authorization.changePassword(authenticatedUsername,
                                                     toUtf8(currentPassword),
                                                     toUtf8(newPassword), error)) {
                        currentPassword.clear();
                        newPassword.clear();
                        repeatedNewPassword.clear();
                        setScreen(Screen::Settings);
                        updateMessage("Пароль изменён.");
                    } else {
                        updateMessage(error);
                    }
                }
            } else if (x >= CONTENT_X + 145 && x <= CONTENT_X + 255) {
                setScreen(Screen::Settings);
            }
        }
        return;
    }

    if (currentScreen == Screen::Main) {
        if (y >= 115 && y <= 151) {
            if (x >= CONTENT_X && x <= CONTENT_X + 112 && selectedEvent >= 0) {
                if (childWindow) {
                    editField = -1;
                    loadSelectedEvent();
                    setScreen(Screen::EditChoice);
                } else {
                    openEditWindow(authorization);
                }
            } else if (x >= CONTENT_X + 120 &&
                       x <= CONTENT_X + 232 && selectedEvent >= 0) {
                if (showConfirmBox("Удалить выбранное событие?", "Удалить"))
                    deleteSelectedEvent();
            } else if (x >= CONTENT_X + 240 &&
                       x <= CONTENT_X + 352) {
                updateEvents();
                updateMessage("Список событий обновлён.");
            }
            return;
        }
        if (y >= 211 && y < 211 + 17 * 23) {
            int index = scrollPosition + static_cast<int>((y - 211) / 23);
            if (index >= 0 && index < static_cast<int>(events.size()))
                selectedEvent = index;
            return;
        }
    }

    if (currentScreen == Screen::EditChoice) {
        if (y >= 72 && y < 72 + 7 * 47 &&
            x >= 24 && x <= 354) {
            int choice = (y - 72) / 47;

            if (choice == 6) {
                editField = -1;
                loadSelectedEvent();
                setScreen(Screen::EditEvent);
            } else {
                editField = choice;
                loadSelectedEvent();
                setScreen(Screen::EditEvent);
                activeField = choice;
            }
            return;
        }

        if (x >= 374 && x <= 524 &&
            y >= 72 && y <= 110) {
            window.close();
            return;
        }
    }

    if (currentScreen == Screen::ConfirmDelete) {
        if (y >= 310 && y <= 353) {
            if (x >= CONTENT_X && x <= CONTENT_X + 150) {
                deleteSelectedEvent();
                setScreen(Screen::Main);
            }
            else if (x >= CONTENT_X + 175 &&
                     x <= CONTENT_X + 325) {
                setScreen(Screen::Main);
            }
            return;
        }
    }

    if (currentScreen == Screen::AddEvent ||
        currentScreen == Screen::EditEvent) {

        const bool singleFieldEdit = currentScreen == Screen::EditEvent &&
                                     editField >= 0 && editField < 6;
        if (singleFieldEdit && x >= 24 && x <= 494 && y >= 105 && y <= 144) {
            activeField = editField;
            placeCaret(eventFields[static_cast<size_t>(editField)], 24.f, static_cast<float>(x));
            return;
        }
        if (!singleFieldEdit && x >= CONTENT_X && x <= CONTENT_X + 700) {
            for (int i = 0; i < 6; ++i) {
                int fieldTop = 121 + i * 75;
                if (y >= fieldTop && y <= fieldTop + 42) {
                    activeField = i;
                    placeCaret(eventFields[static_cast<size_t>(i)], static_cast<float>(CONTENT_X), static_cast<float>(x));
                    return;
                }
            }
        }

        if ((singleFieldEdit && y >= 178 && y <= 214) ||
            (!singleFieldEdit && y >= 560 && y <= 602)) {
            if (x <= (singleFieldEdit ? 154 : CONTENT_X + 235)) {
                if (currentScreen == Screen::AddEvent) {
                    saveNewEvent();
                }
                else {
                    if (editField == -1) saveEditedEvent();
                    else saveSingleField();
                }
            }
            else {
                if (singleFieldEdit || (currentScreen == Screen::EditEvent && childWindow)) {
                    setScreen(Screen::EditChoice);
                } else if (childWindow) {
                    if (showConfirmBox("Вы уверены, что хотите выйти? Введённые параметры не сохранены.", "Выйти")) window.close();
                } else {
                    if (showConfirmBox("Вы уверены, что хотите вернуться на главный экран? Введённые параметры не сохранены.", "Выйти")) setScreen(Screen::Main);
                }
            }
            return;
        }
    }

    if (currentScreen == Screen::Search) {
        if (y >= 145 && y <= 187) {
            placeCaret(searchText, static_cast<float>(CONTENT_X), static_cast<float>(x));
            return;
        }

        if (y >= 215 && y <= 259) {
            if (x < CONTENT_X + 175) {
                if (searchById) searchEventById();
                else searchEvents();
            } else {
                searchText.clear();
                searchEvents();
            }
            return;
        }

        if (y >= 285 && y <= 329 &&
            x >= CONTENT_X && x <= CONTENT_X + 330) {
            searchById = !searchById;
            searchText.clear();
            searchResultsText.clear();
            events.clear();
            updateMessage("");
            return;
        }
    }

    if (currentScreen == Screen::Filter) {
        if (y >= 165 && y <= 203) {
            if (x < CONTENT_X + 115) {
                filterField = filterField == 1
                    ? 7 : filterField - 1;
            } else {
                filterField = filterField == 7
                    ? 1 : filterField + 1;
            }

            if (filterField != 3 &&
                filterField != 4 &&
                filterField != 7) {
                filterContains = false;
            } else {
                filterContains = true;
            }
            return;
        }

        if (y >= 230 && y <= 269) {
            placeCaret(filterValue, static_cast<float>(CONTENT_X), static_cast<float>(x));
            return;
        }

        if (y >= 290 && y <= 330) {
            bool textField =
                filterField == 3 ||
                filterField == 4 ||
                filterField == 7;

            if (x >= CONTENT_X &&
                x <= CONTENT_X + 250) {
                
		if (textField)
                    filterContains = !filterContains;
            } else {
                applyFilter();
            }
            return;
        }
    }

    if (currentScreen == Screen::Sort) {
        if (y >= 165 && y <= 205) {
            if (x < CONTENT_X + 185) {
                sortField = sortField == 1
                    ? 7 : sortField - 1;
            } else {
                sortField = sortField == 7
                    ? 1 : sortField + 1;
            }
            return;
        }

        if (y >= 235 && y <= 277) {
            if (x < CONTENT_X + 230)
                sortAscending = !sortAscending;
            else
                applySort();
            return;
        }
    }

    if (currentScreen == Screen::Statistics) {
        if (y >= 555 && y <= 595 && x >= CONTENT_X && x <= CONTENT_X + 125) {
            window.close();
        }
        return;
    }

    if (currentScreen == Screen::Analytics) {
        if (y >= 535 && y <= 575 && x >= CONTENT_X && x <= CONTENT_X + 125) {
            window.close();
            return;
        }
        if (x >= CONTENT_X + 500 && x <= CONTENT_X + 705 && y >= 535 && y <= 575) {
            startDate.clear();
            endDate.clear();
            dateRangeOutput.clear();
            activeField = 0;
            setScreen(Screen::DateRange);
            return;
        }
    }

    if (currentScreen == Screen::DateRange) {

    	if (!dateRangeOutput.empty()) {
            if (y >= 645 && y <= 685 &&
                x >= CONTENT_X &&
                x <= CONTENT_X + 210) {

                dateRangeOutput.clear();
                textScroll = 0;
                setScreen(Screen::Analytics);
            }

            return;
    	}

    if (y >= 135 && y <= 174) {
        activeField = 0;
        placeCaret(startDate, static_cast<float>(CONTENT_X), static_cast<float>(x));
        return;
    }

    if (y >= 235 && y <= 274) {
        activeField = 1;
        placeCaret(endDate, static_cast<float>(CONTENT_X), static_cast<float>(x));
        return;
    }

    if (y >= 310 && y <= 352) {
        if (x < CONTENT_X + 210) {
            showDateRangeAnalytics();
        } else {
            setScreen(Screen::Analytics);
        }

        return;
    }
}


    if (currentScreen == Screen::Reports) {
        if (y >= 125 && y <= 169) {
            if (x < CONTENT_X + 200) {
                createReports();
            } else {
                string path = filesystem::exists(
                    "data/security_report.txt")
                    ? "data/security_report.txt"
                    : "reports/security_report.txt";

                ifstream file(path);

                if (file) {
                    ostringstream out;
                    out << file.rdbuf();

                    reportText = out.str();
		    fileText = reportText;
                    selectedFile = path;

                    textScroll = 0;
                    setScreen(Screen::Files);
                } else {
                    updateMessage("Сначала создайте отчёт.");
                }
            }
            return;
        }
    }

    if (currentScreen == Screen::Files) {
        if (!fileText.empty()) {
            if (y >= 645 && y <= 685) fileText.clear();
            return;
        }

        if (y >= 115 && y < 115 + 6 * 65 &&
            x >= CONTENT_X + 560 &&
            x <= CONTENT_X + 700) {
            int index = (y - 115) / 65;

            const vector<string> files = {
                "data/events.dat",
                "data/filtered_events.dat",
                "data/sorted_events.dat",
                "data/security_report.txt",
                "reports/security_report.txt",
                "data/activity.log"
            };

            if (index >= 0 &&
                index < static_cast<int>(files.size())) {
                selectedFile = files[index];
                openSelectedFile();
            }
            return;
        }
    }
}

void GUI::handleEvents(Auth& authorization) {
    sf::Event event;

    if (accessGranted && !childWindow && currentScreen != Screen::StartMenu &&
        inactivityClock.getElapsedTime().asSeconds() >= 300.f) {
        writeAuditRecord(authenticatedUsername, "Автоматическая блокировка", "5 минут бездействия");
        accessGranted = false;
        authenticatedUsername.clear();
        username.clear(); password.clear(); repeatedPassword.clear();
        failedLoginAttempts = 0;
        setScreen(Screen::Login);
        updateMessage("Сеанс завершён из-за пяти минут бездействия. Войдите снова.");
        inactivityClock.restart();
    }

    while (window.pollEvent(event)) {
        if (event.type == sf::Event::MouseButtonPressed ||
            event.type == sf::Event::KeyPressed ||
            event.type == sf::Event::TextEntered ||
            event.type == sf::Event::MouseWheelScrolled) {
            if (accessGranted) inactivityClock.restart();
        }
        if (event.type == sf::Event::Closed) {
            // Дополнительное окно закрывается сразу. Подтверждение нужно
            // только при закрытии главного окна приложения.
            if (childWindow) {
                window.close();
            } else if (showConfirmBox(
                           "Действительно ли вы хотите закрыть программу?",
                           "Закрыть")) {
                window.close();
            }
        }
        else if (event.type == sf::Event::Resized) {
            if (currentScreen == Screen::StartMenu) {
                window.setView(View(FloatRect(0.f, 0.f, 532.f, 309.f)));
            } else if (currentScreen == Screen::Login) {
                window.setView(View(FloatRect(0.f, 0.f, 440.f, 216.f)));
            } else if (currentScreen == Screen::Registration) {
                window.setView(View(FloatRect(0.f, 0.f, 440.f, 278.f)));
            } else if (childWindow && currentScreen == Screen::EditChoice) {
                window.setView(View(FloatRect(0.f, 0.f, 560.f, 460.f)));
            } else if (childWindow && currentScreen == Screen::EditEvent &&
                       editField >= 0 && editField < 6) {
                window.setView(View(FloatRect(0.f, 0.f, 520.f, 280.f)));
            } else if (childWindow && currentScreen == Screen::Search) {
                window.setView(View(FloatRect(0.f, 0.f, 800.f, 480.f)));
            } else if (childWindow && currentScreen == Screen::Files) {
                if (!fileText.empty()) window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
                else window.setView(View(FloatRect(0.f, 0.f, 760.f, 570.f)));
            } else if (childWindow && currentScreen == Screen::Reports) {
                window.setView(View(FloatRect(0.f, 0.f, 600.f, 350.f)));
            } else if (childWindow && currentScreen == Screen::Settings) {
                window.setView(View(FloatRect(0.f, 0.f, 500.f, 330.f)));
            } else if (childWindow && currentScreen == Screen::ChangePassword) {
                window.setView(View(FloatRect(0.f, 0.f, 580.f, 390.f)));
            } else if (childWindow && currentScreen == Screen::DeleteAccount) {
                window.setView(View(FloatRect(0.f, 0.f, 500.f, 270.f)));
            } else if (childWindow && currentScreen == Screen::Backup) {
                window.setView(View(FloatRect(0.f, 0.f, 650.f, 430.f)));
            } else if (childWindow && (currentScreen == Screen::Statistics || currentScreen == Screen::Analytics)) {
                window.setView(View(FloatRect(0.f, 0.f, 900.f, 660.f)));
            } else if (childWindow && currentScreen == Screen::DateRange) {
                if (!dateRangeOutput.empty())
                    window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
                else
                    window.setView(View(FloatRect(0.f, 0.f, 620.f, 430.f)));
            } else if (childWindow && (currentScreen == Screen::Filter || currentScreen == Screen::Sort)) {
                window.setView(View(FloatRect(0.f, 0.f, 650.f, 470.f)));
            } else if (childWindow) {
                window.setView(View(FloatRect(0.f, 0.f, 900.f, 720.f)));
            } else {
                applyFixedView(window);
            }
        }
        else if (event.type == sf::Event::TextEntered) {
            handleTextInput(event.text.unicode);
        }
        else if (event.type == sf::Event::KeyPressed) {
            handleKeyPressed(event.key.code, authorization);
        }
        else if (event.type == sf::Event::MouseButtonPressed) {
            if (event.mouseButton.button == sf::Mouse::Left) {
                window.requestFocus();
                Vector2i pixelPosition(
                    event.mouseButton.x,
                    event.mouseButton.y
                );

                Vector2f position =
                    window.mapPixelToCoords(pixelPosition);

                bool textPage =
                    (currentScreen == Screen::Files &&
                     !fileText.empty()) ||
                    (currentScreen == Screen::DateRange &&
                     !dateRangeOutput.empty());

                if (textPage &&
                    position.x >= CONTENT_X + 780 &&
                    position.x <= CONTENT_X + 810 &&
                    position.y >= 108 &&
                    position.y <= 542 &&
                    textScrollMax > 0) {

                    float contentHeight =
                        static_cast<float>(textScrollMax + 434);

                    float thumbHeight = max(
                        35.f,
                        434.f * 434.f / contentHeight
                    );

                    float thumbPosition = 108.f +
                        (434.f - thumbHeight) *
                        static_cast<float>(textScroll) /
                        static_cast<float>(textScrollMax);

                    if (position.y >= thumbPosition &&
                        position.y <= thumbPosition + thumbHeight) {

                        draggingTextScroll = true;

                        textDragOffset =
                            position.y - thumbPosition;
                    }
                }
                else {
                    handleMouseClick(
                        static_cast<int>(position.x),
                        static_cast<int>(position.y),
                        authorization
                    );
                }
            }
        }
        else if (event.type == sf::Event::MouseMoved) {
            if (draggingTextScroll && textScrollMax > 0) {
                Vector2f position = window.mapPixelToCoords(
                    Vector2i(
                        event.mouseMove.x,
                        event.mouseMove.y
                    )
                );

                float contentHeight =
                    static_cast<float>(textScrollMax + 434);

                float thumbHeight = max(
                    35.f,
                    434.f * 434.f / contentHeight
                );

                float availableTrack = 434.f - thumbHeight;

                if (availableTrack > 0) {
                    float newThumbPosition =
                        position.y - textDragOffset - 108.f;

                    newThumbPosition = max(
                        0.f,
                        min(newThumbPosition, availableTrack)
                    );

                    textScroll = static_cast<int>(
                        newThumbPosition / availableTrack *
                        textScrollMax
                    );
                }
            }
        }
        else if (event.type == sf::Event::MouseButtonReleased) {
            if (event.mouseButton.button == sf::Mouse::Left) {
                draggingTextScroll = false;
            }
        }
        else if (event.type == sf::Event::MouseWheelScrolled) {
            if (event.mouseWheelScroll.wheel ==
                sf::Mouse::VerticalWheel) {

                bool textPage =
                    (currentScreen == Screen::Files &&
                     !fileText.empty()) ||
                    (currentScreen == Screen::DateRange &&
                     !dateRangeOutput.empty());

                if (currentScreen == Screen::Main) {
                    scrollPosition -= static_cast<int>(event.mouseWheelScroll.delta);
                    scrollPosition = max(0, min(scrollPosition,
                        max(0, static_cast<int>(events.size()) - 17)));
                }
                if (textPage) {
                    Vector2f position = window.mapPixelToCoords(
                        Vector2i(
                            event.mouseWheelScroll.x,
                            event.mouseWheelScroll.y
                        )
                    );

                    if (position.x >= CONTENT_X &&
                        position.x <= CONTENT_X + 815 &&
                        position.y >= 90 &&
                        position.y <= 625) {

                        textScroll -= static_cast<int>(
                            event.mouseWheelScroll.delta * 45
                        );

                        textScroll = max(
                            0,
                            min(textScroll, textScrollMax)
                        );
                    }
                }
            }
        }
    }
}

bool GUI::run(Auth& authorization) {
    if (!font.loadFromFile(FONT_PATH) &&
        !font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        cerr << "Не удалось загрузить шрифт Noto Sans или DejaVu Sans.\n";
        return false;
    }

    setScreen(Screen::StartMenu);
    createInterface();

    while (window.isOpen()) {
        handleEvents(authorization);
        draw();
    }

    return accessGranted;
}

void GUI::createBackup() {
    string error;
    if (!Backup::create(".", error)) {
        updateMessage("Не удалось создать резервную копию: " + error);
        return;
    }
    writeAuditRecord(authenticatedUsername, "Создание резервной копии");
    updateMessage("Резервная копия создана и проверена.");
}

void GUI::restoreBackup() {
    string error;
    if (!Backup::restore(".", error)) {
        updateMessage("Не удалось восстановить данные: " + error);
        return;
    }
    updateEvents();
    writeAuditRecord(authenticatedUsername, "Восстановление резервной копии");
    updateMessage("Данные восстановлены из проверенной резервной копии.");
}
