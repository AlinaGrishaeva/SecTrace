#ifndef BACKUP_H
#define BACKUP_H

#include <string>

class Backup {
public:
    static bool create(const std::string& root, std::string& error);
    static bool restore(const std::string& root, std::string& error);
};

#endif
