/**
 * @file csv_datafeed.h
 * @brief Defines the CSVDataFeed class for reading OHLCV data from CSV files
 */

#ifndef ALGOEDGE_CSV_DATAFEED_H
#define ALGOEDGE_CSV_DATAFEED_H

#include <string>
#include <vector>
#include <memory>
#include "AlgoEdge/data/ohlcv_data.h"

namespace AlgoEdge {

/**
 * @class CSVDataFeed
 * @brief Reads and provides OHLCV data from CSV files
 * 
 * This class is responsible for reading OHLCV data from CSV files
 * and providing an interface to access that data for backtesting.
 */
class CSVDataFeed {
public:
    /**
     * @brief Construct a new CSVDataFeed object
     * 
     * @param filename Path to the CSV file
     * @param hasHeader Whether the CSV file has a header row
     */
    explicit CSVDataFeed(const std::string& filename, bool hasHeader = true);
    
    /**
     * @brief Load data from the CSV file
     * 
     * @return true if data was loaded successfully, false otherwise
     */
    bool load();
    
    /**
     * @brief Get the loaded OHLCV data series
     * 
     * @return The OHLCV data series
     */
    const OHLCVSeries& getData() const { return data_; }
    
    /**
     * @brief Get the number of data points loaded
     * 
     * @return Number of data points
     */
    size_t size() const { return data_.size(); }
    
    /**
     * @brief Check if any data was loaded
     * 
     * @return true if no data was loaded, false otherwise
     */
    bool empty() const { return data_.empty(); }
    
private:
    std::string filename_;  ///< Path to the CSV file
    bool hasHeader_;        ///< Whether the CSV file has a header row
    OHLCVSeries data_;      ///< The loaded OHLCV data
    
    /**
     * @brief Parse a CSV line into an OHLCVData object
     * 
     * @param line The CSV line to parse
     * @return The parsed OHLCVData object
     */
    OHLCVData parseLine(const std::string& line) const;
};

} // namespace AlgoEdge

#endif // ALGOEDGE_CSV_DATAFEED_H
