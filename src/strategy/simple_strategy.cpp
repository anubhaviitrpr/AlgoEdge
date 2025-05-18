/**
 * @file simple_strategy.cpp
 * @brief Implementation of the SimpleStrategy class
 */

#include "AlgoEdge/strategy/simple_strategy.h"
#include <iostream>
#include <numeric>
#include <algorithm>
#include <iomanip>

namespace AlgoEdge {

SimpleStrategy::SimpleStrategy(size_t shortPeriod, size_t longPeriod)
    : shortPeriod_(shortPeriod), longPeriod_(longPeriod) {
}

bool SimpleStrategy::init() {
    std::cout << "Initializing SimpleStrategy with parameters:" << std::endl;
    std::cout << "  Short-term MA period: " << shortPeriod_ << std::endl;
    std::cout << "  Long-term MA period: " << longPeriod_ << std::endl;
    
    // Reset strategy state
    closes_.clear();
    shortMA_ = longMA_ = 0.0;
    position_ = false;
    totalTrades_ = winningTrades_ = 0;
    entryPrice_ = 0.0;
    
    return true;
}

void SimpleStrategy::onData(const OHLCVData& data, size_t index) {
    // Store the close price
    closes_.push_back(data.getClose());
    
    // We need at least longPeriod data points to start
    if (closes_.size() < longPeriod_) {
        return;
    }
    
    // Calculate moving averages
    shortMA_ = calculateSMA(closes_, shortPeriod_);
    longMA_ = calculateSMA(closes_, longPeriod_);
    
    // Previous moving averages (if available)
    double prevShortMA = (index > 0) ? calculateSMA(closes_, shortPeriod_, 1) : 0.0;
    double prevLongMA = (index > 0) ? calculateSMA(closes_, longPeriod_, 1) : 0.0;
    
    // Moving average crossover logic
    bool crossedAbove = (prevShortMA <= prevLongMA) && (shortMA_ > longMA_);
    bool crossedBelow = (prevShortMA >= prevLongMA) && (shortMA_ < longMA_);
      // Execute trading logic
    if (!position_ && crossedAbove) {
        // Buy signal
        position_ = true;
        entryPrice_ = data.getClose();
        std::cout << "BUY at " << data.getClose() 
                  << std::endl;
        
        // Emit the buy signal to the engine
        emitSignal(true, data.getClose(), index, data.getDateTime());
    }
    else if (position_ && crossedBelow) {
        // Sell signal
        position_ = false;
        totalTrades_++;
        
        double profit = data.getClose() - entryPrice_;
        if (profit > 0) {
            winningTrades_++;
        }
        
        std::cout << "SELL at " << data.getClose() 
                  << " (P&L: " << profit << ")"
                  << std::endl;
        
        // Emit the sell signal to the engine
        emitSignal(false, data.getClose(), index, data.getDateTime());
    }
}

void SimpleStrategy::onFinish() {
    // Close any open position at the end of the backtest
    if (position_) {
        std::cout << "Closing final position at the end of the backtest" << std::endl;
        position_ = false;
        totalTrades_++;
        
        // We don't have the last close price in the strategy, but the engine will have it
        // Let's emit a sell signal with the last known price (which isn't optimal but will work for demo)
        if (!closes_.empty()) {
            double lastPrice = closes_.back();
            // We don't have the exact index or timestamp here, but the engine can use the last data point
            // In a real implementation, we'd track the exact position of the last data point
            emitSignal(false, lastPrice, closes_.size() - 1, 
                      std::chrono::system_clock::now()); // Using current time as a placeholder
        }
    }
    
    // Print summary
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "================== Strategy Summary ==================" << std::endl;
    std::cout << "Total trades: " << totalTrades_ << std::endl;
    std::cout << "Winning trades: " << winningTrades_ << std::endl;
    std::cout << "Win rate: " << (totalTrades_ > 0 ? (winningTrades_ * 100.0 / totalTrades_) : 0.0) << "%" << std::endl;
    std::cout << "====================================================" << std::endl;
}

double SimpleStrategy::calculateSMA(const std::vector<double>& prices, size_t period, size_t position) const {
    if (prices.size() <= position || prices.size() < period + position) {
        return 0.0;
    }
    
    // Get a view of the relevant prices
    auto start = prices.end() - period - position;
    auto end = prices.end() - position;
    
    // Calculate the mean
    return std::accumulate(start, end, 0.0) / static_cast<double>(period);
}

} // namespace AlgoEdge
