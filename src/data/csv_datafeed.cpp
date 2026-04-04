/**
 * @file csv_datafeed.cpp
 * @brief Implementation of the CSVDataFeed class
 */

#include "AlgoEdge/data/csv_datafeed.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstring>   // std::memchr
#include <cstdlib>   // std::strtod, std::strtol

namespace AlgoEdge {

CSVDataFeed::CSVDataFeed(const std::string& filename, bool hasHeader)
    : filename_(filename), hasHeader_(hasHeader) {
}

bool CSVDataFeed::load() {
    std::ifstream file(filename_);
    if (!file.is_open()) {
        return false;
    }

    std::string line;

    // Skip header if present
    if (hasHeader_ && std::getline(file, line)) {}

    // Reserve generous capacity upfront to avoid repeated reallocations
    // across 700K+ rows. A reallocation at N elements copies all N elements.
    data_.reserve(800000);

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        try {
            data_.push_back(parseLine(line));
        } catch (const std::exception& e) {
            std::cerr << "Error parsing line: " << e.what() << "\n";
        }
    }

    return !data_.empty();
}

OHLCVData CSVDataFeed::parseLine(const std::string& line) const {
    // Fast path: walk raw char* directly.
    //
    // std::stringstream constructs a locale-aware heap object per call.
    // std::stod(string) copies the token into a new std::string first.
    // strtod/strtol operate on const char* with no allocation and no locale.
    //
    // CSV format: DateTime,Open,High,Low,Close,Volume

    const char* p   = line.data();
    const char* end = p + line.size();

    // Field 1: datetime string (everything up to the first comma)
    const char* comma = static_cast<const char*>(std::memchr(p, ',', end - p));
    if (!comma) throw std::runtime_error("parseLine: missing comma in: " + line);
    std::string datetime(p, comma);
    p = comma + 1;

    // Fields 2–6: numeric — strtod/strtol advance *next past the parsed token
    char* next;
    const double open   = std::strtod(p, &next); p = next + 1;
    const double high   = std::strtod(p, &next); p = next + 1;
    const double low    = std::strtod(p, &next); p = next + 1;
    const double close  = std::strtod(p, &next); p = next + 1;
    const long   volume = std::strtol(p, &next, 10);

    return OHLCVData(datetime, open, high, low, close, volume);
}

} // namespace AlgoEdge
