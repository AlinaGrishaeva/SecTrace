#ifndef EVENTSTORAGE_H
#define EVENTSTORAGE_H

#include "Event.h"

#include <string>
#include <fstream>
#include <iosfwd>
#include <cstdint>
#include <vector>

using namespace std;

class EventStorage {
public:
    explicit EventStorage(const string& fileName);

    int getNextId() const;

    // Получение всех событий для графического интерфейса
    vector<Event> getAllEvents() const;

    void printAll(ostream& output) const;
    void printStatistics(ostream& output) const;
    void printSecurityAnalysis(ostream& output) const;

    void printEventsByDateRange(
        const string& startDate,
        const string& endDate,
        ostream& output
    ) const;

    void printIpStatistics(ostream& output) const;
    void printSeverityStatistics(ostream& output) const;

    void add(const Event& event) const;

    bool findById(int id, Event& result) const;
    bool updateById(int id, const Event& replacement) const;
    bool deleteById(int id) const;

    void createFilteredFile(
        int field,
        const string& value,
        bool contains,
        const string& outputFile
    ) const;

    void createSortedFile(
        int field,
        bool ascending,
        const string& outputFile
    ) const;

    const string& getFileName() const;

private:
    string fileName;

    void ensureFile() const;
    void writeHeader(ofstream& file) const;
    void checkHeader(ifstream& file) const;

    void writeEvent(ostream& file, const Event& event) const;
    bool readEvent(istream& file, Event& event) const;

    void writeString(ostream& file, const string& value) const;
    string readString(istream& file, uint32_t maxLength) const;
};

#endif
