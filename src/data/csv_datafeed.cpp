/**
 * @file csv_datafeed.cpp
 * @brief Implementation of the CSVDataFeed class
 */

#include "AlgoEdge/data/csv_datafeed.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdexcept>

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
    if (hasHeader_ && std::getline(file, line)) {
        // Header line skipped
    }
    
    // Read data lines
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        
        try {
            data_.push_back(parseLine(line));
        } catch (const std::exception& e) {
            // Log the error but continue processing other lines
            // In a real application, you might want to handle this differently
            std::cerr << "Error parsing line: " << e.what() << std::endl;
        }
    }
    
    return !data_.empty();
}

OHLCVData CSVDataFeed::parseLine(const std::string& line) const {
    std::stringstream ss(line);
    std::string datetime, temp;
    double open, high, low, close;
    long volume;
    
    // Parse the CSV fields
    std::getline(ss, datetime, ',');
    
    std::getline(ss, temp, ',');
    open = std::stod(temp);
    
    std::getline(ss, temp, ',');
    high = std::stod(temp);
    
    std::getline(ss, temp, ',');
    low = std::stod(temp);
    
    std::getline(ss, temp, ',');
    close = std::stod(temp);
    
    std::getline(ss, temp, ',');
    volume = std::stol(temp);
    
    return OHLCVData(datetime, open, high, low, close, volume);
}

} // namespace AlgoEdge
