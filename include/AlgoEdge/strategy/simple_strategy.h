/**
 * @file simple_strategy.h
 * @brief Defines a SimpleStrategy class for demonstration purposes
 */

#ifndef ALGOEDGE_SIMPLE_STRATEGY_H
#define ALGOEDGE_SIMPLE_STRATEGY_H

#include "AlgoEdge/strategy/base_strategy.h"
#include <vector>

namespace AlgoEdge {

/**
 * @class SimpleStrategy
 * @brief A simple moving average crossover strategy for demonstration
 * 
 * This strategy implements a basic moving average crossover system:
 * - Buy when the short-term moving average crosses above the long-term moving average
 * - Sell when the short-term moving average crosses below the long-term moving average
 */
class SimpleStrategy : public BaseStrategy {
public:
    /**
     * @brief Construct a new SimpleStrategy object
     * 
     * @param shortPeriod Period for the short-term moving average
     * @param longPeriod Period for the long-term moving average
     */
    SimpleStrategy(size_t shortPeriod = 10, size_t longPeriod = 30);
    
    /**
     * @brief Initialize the strategy
     * 
     * @return true if initialization was successful, false otherwise
     */
    bool init() override;
    
    /**
     * @brief Process a new data point
     * 
     * @param data The current OHLCV data point
     * @param index The index of the data point in the series
     */
    void onData(const OHLCVData& data, size_t index) override;
    
    /**
     * @brief Process the end of the backtest
     */
    void onFinish() override;
    
private:
    size_t shortPeriod_;  ///< Period for the short-term moving average
    size_t longPeriod_;   ///< Period for the long-term moving average
    
    std::vector<double> closes_;  ///< Close prices history
    
    double shortMA_{0.0};  ///< Current short-term moving average
    double longMA_{0.0};   ///< Current long-term moving average
    
    bool position_{false};  ///< Current position (true = long, false = no position)
    
    int totalTrades_{0};   ///< Total number of trades executed
    int winningTrades_{0}; ///< Number of winning trades
    
    double entryPrice_{0.0};  ///< Price at which position was entered
    
    /**
     * @brief Calculate the simple moving average
     * 
     * @param prices Vector of prices
     * @param period The period for the moving average
     * @param position The position from which to calculate (0 = latest)
     * @return The calculated moving average, or 0 if not enough data
     */
    double calculateSMA(const std::vector<double>& prices, size_t period, size_t position = 0) const;
};

} // namespace AlgoEdge

#endif // ALGOEDGE_SIMPLE_STRATEGY_H
