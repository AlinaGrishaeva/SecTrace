#include "Backup.h"

#include <filesystem>
#include <fstream>
#include <cstdint>
#include <vector>
#include <utility>
#include <stdexcept>

using namespace std;
namespace fs = std::filesystem;

namespace {
const vector<pair<string, string>> backupFiles = {
    {"data/events.dat", "events.dat"},
    {"data/auth.dat", "auth.dat"},
    {"data/filtered_events.dat", "filtered_events.dat"},
    {"data/sorted_events.dat", "sorted_events.dat"},
    {"data/security_report.txt", "data_security_report.txt"},
    {"reports/security_report.txt", "reports_security_report.txt"},
    {"data/activity.log", "activity.log"}
};

bool validBackup(const fs::path& folder) {
    fs::path events = folder / "events.dat";
    fs::path auth = folder / "auth.dat";
    if (!fs::exists(events) || !fs::exists(auth) ||
        fs::file_size(events) < 8 || fs::file_size(auth) == 0) return false;

    ifstream file(events, ios::binary);
    char signature[4] = {};
    uint32_t version = 0;
    file.read(signature, 4);
    file.read(reinterpret_cast<char*>(&version), sizeof(version));
    return file && string(signature, 4) == "SEVT" && version == 1;
}
}

bool Backup::create(const string& root, string& error) {
    try {
        fs::path base(root);
        fs::path folder = base / "backups/latest";
        fs::create_directories(folder);
        int copied = 0;
        for (const auto& item : backupFiles) {
            fs::path source = base / item.first;
            if (!fs::exists(source)) continue;
            fs::copy_file(source, folder / item.second, fs::copy_options::overwrite_existing);
            ++copied;
        }
        if (copied == 0 || !validBackup(folder)) {
            error = "Резервная копия неполная или повреждена.";
            return false;
        }
        return true;
    } catch (const exception& e) {
        error = e.what();
        return false;
    }
}

bool Backup::restore(const string& root, string& error) {
    try {
        fs::path base(root);
        fs::path folder = base / "backups/latest";
        if (!validBackup(folder)) {
            error = "Резервная копия неполная или повреждена.";
            return false;
        }

        fs::path safety = base / "backups/pre_restore";
        fs::create_directories(safety);
        for (const auto& item : backupFiles) {
            fs::path current = base / item.first;
            if (fs::exists(current))
                fs::copy_file(current, safety / item.second, fs::copy_options::overwrite_existing);
        }

        try {
            for (const auto& item : backupFiles) {
                fs::path source = folder / item.second;
                if (!fs::exists(source)) continue;
                fs::path destination = base / item.first;
                fs::create_directories(destination.parent_path());
                fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
            }
        } catch (...) {
            for (const auto& item : backupFiles) {
                fs::path saved = safety / item.second;
                if (!fs::exists(saved)) continue;
                fs::path destination = base / item.first;
                fs::create_directories(destination.parent_path());
                fs::copy_file(saved, destination, fs::copy_options::overwrite_existing);
            }
            throw;
        }
        return true;
    } catch (const exception& e) {
        error = e.what();
        return false;
    }
}
