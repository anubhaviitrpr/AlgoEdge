/**
 * @file ohlcv_data.h
 * @brief Defines the OHLCV data structure for financial timeseries
 */

#ifndef ALGOEDGE_OHLCV_DATA_H
#define ALGOEDGE_OHLCV_DATA_H

#include <string>
#include <chrono>
#include <vector>
#include <memory>

namespace AlgoEdge {

/**
 * @class OHLCVData
 * @brief Represents OHLCV (Open, High, Low, Close, Volume) financial data point
 * 
 * This class stores a single data point of OHLCV data along with its timestamp
 */
class OHLCVData {
public:
    using Timestamp = std::chrono::system_clock::time_point;
    using Price = double;
    using Volume = long;
    
    /**
     * @brief Construct a new OHLCVData object with the given values
     * 
     * @param datetime The timestamp of the data point
     * @param open The opening price
     * @param high The highest price
     * @param low The lowest price
     * @param close The closing price
     * @param volume The volume traded
     */
    OHLCVData(const std::string& datetime, 
               Price open, 
               Price high, 
               Price low, 
               Price close, 
               Volume volume);
    
    /**
     * @brief Get the timestamp
     * @return Timestamp as time_point
     */
    Timestamp getDateTime() const { return datetime_; }
    
    /**
     * @brief Get the open price
     * @return Opening price
     */
    Price getOpen() const { return open_; }
    
    /**
     * @brief Get the high price
     * @return Highest price
     */
    Price getHigh() const { return high_; }
    
    /**
     * @brief Get the low price
     * @return Lowest price
     */
    Price getLow() const { return low_; }
    
    /**
     * @brief Get the close price
     * @return Closing price
     */
    Price getClose() const { return close_; }
    
    /**
     * @brief Get the volume
     * @return Volume traded
     */
    Volume getVolume() const { return volume_; }
    
private:
    Timestamp datetime_;  ///< Timestamp of the data point
    Price open_;          ///< Opening price
    Price high_;          ///< Highest price
    Price low_;           ///< Lowest price
    Price close_;         ///< Closing price
    Volume volume_;       ///< Volume traded
};

/**
 * @typedef OHLCVSeries
 * @brief A series of OHLCV data points
 */
using OHLCVSeries = std::vector<OHLCVData>;

} // namespace AlgoEdge

#endif // ALGOEDGE_OHLCV_DATA_H
