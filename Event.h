#ifndef EVENT_H
#define EVENT_H

#include <string>
#include <cstddef>

struct Event {
    int id = 0;
    std::string date;
    std::string type;
    std::string description;
    std::string source;
    int severity = 1;
    std::string status;
};

std::string severityToString(int severity);
std::string lowerUtf8(const std::string& text);
std::size_t utf8Length(const std::string& text);
bool isValidDate(const std::string& date);
bool isValidIPv4(const std::string& address);
bool isValidEvent(const Event& event, std::string& error);

#endif
