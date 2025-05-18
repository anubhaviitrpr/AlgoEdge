/**
 * @file base_strategy.h
 * @brief Defines the BaseStrategy abstract class
 */

#ifndef ALGOEDGE_BASE_STRATEGY_H
#define ALGOEDGE_BASE_STRATEGY_H

#include <memory>
#include <functional>
#include "AlgoEdge/data/ohlcv_data.h"

namespace AlgoEdge {

// Forward declaration for signal callback type
using SignalCallback = std::function<void(
    bool isBuy,
    double price,
    size_t index,
    const std::chrono::system_clock::time_point& timestamp
)>;

/**
 * @class BaseStrategy
 * @brief Abstract base class for trading strategies
 * 
 * This class defines the interface that all trading strategies must implement.
 * Specific strategies should inherit from this class and override the necessary methods.
 */
class BaseStrategy {
public:
    /**
     * @brief Default constructor
     */
    BaseStrategy() = default;
    
    /**
     * @brief Destructor
     */
    virtual ~BaseStrategy() = default;
    
    /**
     * @brief Set the signal callback
     * 
     * This allows the engine to receive signals from the strategy.
     * 
     * @param callback The callback function to be called when a signal is generated
     */
    void setSignalCallback(SignalCallback callback) {
        signalCallback_ = callback;
    }
    
    /**
     * @brief Initialize the strategy
     * 
     * This method is called once before the backtest starts.
     * 
     * @return true if initialization was successful, false otherwise
     */
    virtual bool init() = 0;
    
    /**
     * @brief Process a new data point
     * 
     * This method is called for each data point in the backtest.
     * 
     * @param data The current OHLCV data point
     * @param index The index of the data point in the series
     */
    virtual void onData(const OHLCVData& data, size_t index) = 0;
    
    /**
     * @brief Process the end of the backtest
     * 
     * This method is called once after all data points have been processed.
     */
    virtual void onFinish() = 0;
    
protected:
    /**
     * @brief Emit a signal from the strategy
     * 
     * @param isBuy Whether this is a buy (true) or sell (false) signal
     * @param price The price at which the signal occurred
     * @param index The index in the data series
     * @param timestamp The timestamp of the signal
     */
    void emitSignal(bool isBuy, double price, size_t index, 
                   const std::chrono::system_clock::time_point& timestamp) {
        if (signalCallback_) {
            signalCallback_(isBuy, price, index, timestamp);
        }
    }
    
private:
    SignalCallback signalCallback_; ///< Callback for trade signals
};

/**
 * @typedef StrategyPtr
 * @brief Shared pointer to a BaseStrategy object
 */
using StrategyPtr = std::shared_ptr<BaseStrategy>;

} // namespace AlgoEdge

#endif // ALGOEDGE_BASE_STRATEGY_H
