#ifndef GUI_H
#define GUI_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Auth.h"
#include "Event.h"
#include "EventStorage.h"

class GUI {
private:
    enum class Screen {
        StartMenu, Login, Registration, Main, AddEvent, EditEvent,
        Search, Filter, Sort, Statistics, Analytics,
        DateRange, Reports, Files, EditChoice, ConfirmDelete, Settings, ChangePassword, DeleteAccount, Backup
    };

    sf::RenderWindow window;
    bool childWindow = false;
    bool accountDeleted = false;
    bool sectionResultApplied = false;
    std::string sectionResultPath;
    std::string searchResultsText;
    std::vector<std::string> eventFieldErrors;
    int textCaret = 0;
    sf::Font font;
    EventStorage storage;
    Screen currentScreen;

    sf::String username;
    sf::String password;
    sf::String repeatedPassword;
    sf::String currentPassword;
    sf::String newPassword;
    sf::String repeatedNewPassword;
    sf::String deleteAccountPassword;
    sf::String searchText;
    std::vector<std::string> fieldNames;
    std::vector<sf::String> eventFields;
    std::vector<::Event> events;

    std::string authenticatedUsername;
    std::string message;
    std::string statisticsText;
    std::string reportText;
    std::string fileText;
    sf::String filterValue;
    sf::String startDate;
    sf::String endDate;

    std::string filterOutput;
    std::string sortOutput;
    std::string selectedFile;
    std::string dateRangeOutput;

    int activeField;
    int selectedEvent;
    int scrollPosition;
    int selectedSection;
    int filterField;
    int sortField;
    int editField;
    
    int textScroll;
    int textScrollMax;

    sf::RenderTexture textViewport;

    bool filterContains;
    bool sortAscending;
    bool accessGranted;
    bool cursorVisible;
    bool searchById;
    bool confirmDelete;
    bool draggingTextScroll = false;
    float textDragOffset = 0.f;
    sf::Clock cursorClock;
    sf::Clock inactivityClock;
    int failedLoginAttempts = 0;

    void createInterface();
    void resizeForScreen();
    void updateEvents();

    std::string toUtf8(const sf::String& value) const;
    void updateMessage(const std::string& value);
    void showMessageBox(const std::string& value, const std::string& title = "");
    bool showConfirmBox(const std::string& value, const std::string& yesLabel = "Да");

    void drawText(const std::string& value, float x, float y,
                  unsigned int size, sf::Color color);

    void drawButton(const std::string& value, float x, float y,
                    float width, float height, bool enabled = true);

    void drawInputField(const sf::String& value, const std::string& hint,
                        float x, float y, float width, bool active);

    void draw();
    void drawStartMenu();
    void drawLogin();
    void drawSettings();
    void drawChangePassword();
    void drawDeleteAccount();
    void drawWorkspace();
    void drawSidebar();
    void drawMain();
    void drawEventForm(bool editing);
    void drawSearch();
    void drawFilter();
    void drawSort();
    void drawTextPage(const std::string& heading,
                      const std::string& body);
    void drawReports();
    void drawFiles();
    void drawDateRange();
    void drawEditChoice();
    void drawDeleteConfirmation();
    void drawBackup();
    void drawStatisticsDashboard();
    void drawAnalyticsDashboard();
    void createBackup();
    void restoreBackup();

    void handleEvents(Auth& authorization);
    void handleTextInput(sf::Uint32 character);
    sf::String* activeTextValue();
    void validateEventField(int index);
    void handleKeyPressed(sf::Keyboard::Key key,
                          Auth& authorization);
    void handleMouseClick(int x, int y, Auth& authorization);

    void tryAuthorization(Auth& authorization);

    void clearEventFields();
    void loadSelectedEvent();

    ::Event fieldsToEvent(int id) const;

    void saveNewEvent();
    void saveEditedEvent();
    void saveSingleField();
    void deleteSelectedEvent();

    void searchEvents();
    void searchEventById();

    void showStatistics();
    void showAnalytics();
    void showDateRangeAnalytics();

    void applyFilter();
    void applySort();

    void createReports();
    void openSelectedFile();

    void selectSection(int section);
    void openSectionWindow(int section, Auth& authorization);
    void openEditWindow(Auth& authorization);
    void setScreen(Screen screen);

public:
    GUI();
    bool run(Auth& authorization);
};

#endif
