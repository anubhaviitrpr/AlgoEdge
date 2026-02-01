/**
 * @file anubhav.h
 * @brief Defines the Anubhav backtesting engine
 */

#ifndef ALGOEDGE_ANUBHAV_H
#define ALGOEDGE_ANUBHAV_H

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <chrono>
#include <unordered_map>
#include <thread>
#include <atomic>
#include "AlgoEdge/data/csv_datafeed.h"
#include "AlgoEdge/strategy/base_strategy.h"
#include "AlgoEdge/core/spsc_queue.h"

namespace AlgoEdge {

/**
 * @struct TradeSignal
 * @brief Represents a trade signal from a strategy
 */
struct TradeSignal {
    enum class Type { BUY, SELL } type;  ///< Type of signal
    double price;                        ///< Price at which the signal occurred
    size_t index;                        ///< Index in the data series
    std::chrono::system_clock::time_point timestamp; ///< Timestamp of the signal
};

/**
 * @typedef SignalCallback
 * @brief Callback function for trade signals
 */
using SignalCallback = std::function<void(
    bool isBuy,
    double price,
    size_t index,
    const std::chrono::system_clock::time_point& timestamp
)>;

/**
 * @struct Position
 * @brief Represents a trading position
 */
struct Position {
    double entryPrice;    ///< Entry price of the position
    double shares;        ///< Number of shares in the position
    double value;         ///< Current value of the position
};


/**
 * @class Anubhav
 * @brief Main backtesting engine for AlgoEdge
 * 
 * This class is the core of the AlgoEdge backtesting system, similar to
 * backtrader's 'cerebro'. It coordinates data feeds, strategies, and the
 * execution of backtests.
 */
class Anubhav {
public:
    /**
     * @brief Construct a new Anubhav engine
     */
    Anubhav();
    
    /**
     * @brief Destroy the Anubhav engine
     */
    ~Anubhav();
    
    /**
     * @brief Add a data feed to the engine
     * 
     * @param csvFile Path to the CSV file
     * @param hasHeader Whether the CSV file has a header row
     * @return Reference to this Anubhav instance for method chaining
     */
    Anubhav& addData(const std::string& csvFile, bool hasHeader = true);
    
    /**
     * @brief Add a strategy to the engine
     * 
     * @param strategy The strategy to add
     * @return Reference to this Anubhav instance for method chaining
     */
    Anubhav& addStrategy(StrategyPtr strategy);
    
    /**
     * @brief Run the backtest
     * 
     * @return true if the backtest completed successfully, false otherwise
     */
    bool run();
    
    /**
     * @brief Print the results of the backtest
     */
    void printResults() const;
    
    /**
     * @brief Set queue buffer size
     */
    void setBufferSize(size_t size) { bufferSize_ = size; }
    
    /**
     * @brief Enable producer-consumer threading
     */
    void enableThreading(bool enable) { useThreading_ = enable; }
    
private:
    /**
     * @brief Producer thread: read CSV and push to queue
     */
    void producerThread(SPSCQueue<OHLCVData>& queue, CSVDataFeed& dataFeed);
    
    /**
     * @brief Consumer thread: pop from queue and process
     */
    void consumerThread(SPSCQueue<OHLCVData>& queue);
    
    std::vector<CSVDataFeed> dataFeeds_;  ///< Data feeds for the backtest
    std::vector<StrategyPtr> strategies_;  ///< Strategies for the backtest
    std::vector<TradeSignal> signals_;     ///< Collection of trade signals
    
    // Portfolio tracking
    double initialCash_{100000.0};        ///< Initial cash amount
    double finalCash_{initialCash_};      ///< Final cash amount after the backtest
    double currentCash_{initialCash_};    ///< Current cash amount during the backtest
    double maxDrawdown_{0.0};             ///< Maximum drawdown during the backtest
    double totalReturn_{0.0};             ///< Total return of the backtest
    double highWaterMark_{initialCash_};  ///< Highest portfolio value
    std::vector<double> equityCurve_;     ///< Portfolio value over time
    std::unordered_map<std::string, Position> positions_;
    double currentShares_{0.0};           ///< Current shares in position
    std::string currentSymbol_{"STOCK"};  ///< Symbol for positions
    
    // Threading configuration
    size_t bufferSize_{1000};
    bool useThreading_{true};
    double lastProcessedPrice_{0.0};  ///< Last processed close price (for position closing)
    
    // Performance tracking
    double executionTimeMs_{0.0};
    size_t peakMemoryUsageBytes_{0};
};

} // namespace AlgoEdge

#endif // ALGOEDGE_ANUBHAV_H
