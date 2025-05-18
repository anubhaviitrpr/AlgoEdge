/**
 * @file ohlcv_data.cpp
 * @brief Implementation of the OHLCVData class
 */

#include "AlgoEdge/data/ohlcv_data.h"
#include <sstream>
#include <iomanip>
#include <chrono>

namespace AlgoEdge {

OHLCVData::OHLCVData(const std::string& datetime, 
                     Price open, 
                     Price high, 
                     Price low, 
                     Price close, 
                     Volume volume)
    : open_(open), high_(high), low_(low), close_(close), volume_(volume) {
    
    // Parse the datetime string into a timestamp
    // Format expected: YYYY-MM-DDThh:mm:ss+zz:zz (ISO 8601)
    // Ignoring timezone information as per requirements
    
    std::tm tm = {};
    std::stringstream ss(datetime);
    
    // Parse date and time parts (ignoring timezone)
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    
    if (ss.fail()) {
        throw std::runtime_error("Failed to parse datetime: " + datetime);
    }
    
    // Convert to time_point
    auto tp = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    datetime_ = tp;
}

} // namespace AlgoEdge
