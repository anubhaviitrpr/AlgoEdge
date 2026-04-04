/**
 * @file backtest_engine.h
 * @brief Defines the BacktestEngine — the core orchestrator of AlgoEdge
 */

#ifndef ALGOEDGE_BACKTEST_ENGINE_H
#define ALGOEDGE_BACKTEST_ENGINE_H

#include <memory>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include "AlgoEdge/data/csv_datafeed.h"
#include "AlgoEdge/strategy/base_strategy.h"
#include "AlgoEdge/core/spsc_queue.h"

namespace AlgoEdge {

/**
 * @struct TradeSignal
 * @brief Represents a trade signal emitted by a strategy
 */
struct TradeSignal {
    enum class Type { BUY, SELL } type;
    double price;
    size_t index;
    std::chrono::system_clock::time_point timestamp;
};

/**
 * @struct Position
 * @brief Represents an open trading position
 */
struct Position {
    double entryPrice;
    double shares;
    double value;
};

/**
 * @class BacktestEngine
 * @brief Orchestrates data feeds, strategies, and trade execution for backtesting.
 *
 * Inspired by backtrader's Cerebro. Supports both single-threaded batch mode
 * and a producer-consumer threaded mode via SPSCQueue.
 */
class BacktestEngine {
public:
    BacktestEngine();
    ~BacktestEngine();

    // Fluent interface for configuration
    BacktestEngine& addData(const std::string& csvFile, bool hasHeader = true);
    BacktestEngine& addStrategy(StrategyPtr strategy);
    void setBufferSize(size_t size)    { bufferSize_ = size; }
    void enableThreading(bool enable)  { useThreading_ = enable; }
    void setInitialCash(double cash)   { initialCash_ = cash; }
    void setVerbose(bool verbose)      { verbose_ = verbose; }

    // Run the backtest
    bool run();

    // Output
    void printResults() const;

private:
    // Internal helpers
    void processBar(const OHLCVData& data, size_t index);
    void producerThread(SPSCQueue<OHLCVData>& queue, CSVDataFeed& dataFeed);
    void consumerThread(SPSCQueue<OHLCVData>& queue);

    // Data & strategy collections
    std::vector<CSVDataFeed>  dataFeeds_;
    std::vector<StrategyPtr>  strategies_;

    // Signal queue — drained each bar
    std::vector<TradeSignal>  signals_;
    size_t                    signalCursor_{0};   // replaces erase(begin())

    // Portfolio state
    double initialCash_{100000.0};
    double currentCash_{initialCash_};
    double finalCash_{0.0};
    double currentShares_{0.0};
    double lastProcessedPrice_{0.0};
    double highWaterMark_{initialCash_};
    double maxDrawdown_{0.0};
    double totalReturn_{0.0};
    Position            currentPosition_{};
    bool                inPosition_{false};
    std::vector<double> equityCurve_;

    // Threading config
    size_t bufferSize_{1000};
    bool   useThreading_{true};
    bool   verbose_{false};

    // Performance metrics
    double executionTimeMs_{0.0};
    size_t peakMemoryUsageBytes_{0};
};

} // namespace AlgoEdge

#endif // ALGOEDGE_BACKTEST_ENGINE_H