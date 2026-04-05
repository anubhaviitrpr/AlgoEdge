# Creating Custom Strategies

This guide explains how to create your own trading strategies with AlgoEdge.

## Strategy Basics

All trading strategies in AlgoEdge are built using the same framework, which consists of:

1. Creating a class that inherits from `BaseStrategy`
2. Implementing three required methods:
   * `init()` - Called once at the beginning of the backtest
   * `onData(const OHLCVData& data, size_t index)` - Called for each price data point
   * `onFinish()` - Called once at the end of the backtest

### Method Descriptions

#### `init()`
Purpose: Setup and initialization
- Initialize variables and strategy parameters
- Reset counters and position tracking flags
- Configure any data structures or containers
- Return true if initialization succeeded, false otherwise

#### `onData(const OHLCVData& data, size_t index)`
Purpose: Core trading logic
- Process the current price bar (OHLCV data)
- Update any indicators or calculations
- Make buy/sell decisions based on your strategy rules
- Generate trading signals via `emitSignal(bool isBuy, double price, size_t index, timestamp)`
- Track position state and calculate trade metrics

#### `onFinish()`
Purpose: Finalization and reporting
- Close any open positions
- Calculate final performance statistics
- Output results and trade summaries
- Perform any cleanup operations

## Implementation Guide

Follow these steps to create your own strategy:

### 1. Create a Strategy Header File (.h)

The header file defines the structure of your strategy class.

```cpp
// my_strategy.h
#ifndef MY_STRATEGY_H
#define MY_STRATEGY_H

#include "AlgoEdge/strategy/base_strategy.h"

namespace AlgoEdge {

class MyStrategy : public BaseStrategy {
public:
    // Constructor with parameters specific to your strategy
    MyStrategy(double parameter1, double parameter2);
    
    // Required overrides from BaseStrategy
    bool init() override;
    void onData(const OHLCVData& data, size_t index) override;
    void onFinish() override;
    
private:
    // Strategy parameters
    double parameter1_;
    double parameter2_;
    
    // State tracking
    bool inPosition_{false};
    
    // Trade statistics
    int numTrades_{0};
    double totalProfit_{0.0};
    double entryPrice_{0.0};

    // Last bar state — used in onFinish() to close any open position
    double lastClose_{0.0};
    size_t lastIndex_{0};
    std::chrono::system_clock::time_point lastTimestamp_{};

    // Optional: Helper methods for your strategy logic
    double calculateIndicator();
    bool checkBuyCondition(const OHLCVData& data);
    bool checkSellCondition(const OHLCVData& data);
};

} // namespace AlgoEdge

#endif // MY_STRATEGY_H
```

Key components:
- Class declaration inheriting from `BaseStrategy`
- Constructor for strategy parameters
- The three required override methods
- Private member variables to store state and track performance

### 2. Implement Your Strategy (.cpp)

The implementation file contains your strategy's actual logic.

```cpp
// my_strategy.cpp
#include "my_strategy.h"
#include <iostream>
#include <iomanip>
#include <ctime>

namespace AlgoEdge {

MyStrategy::MyStrategy(double parameter1, double parameter2)
    : parameter1_(parameter1), parameter2_(parameter2) {
}

bool MyStrategy::init() {
    // Log strategy information
    std::cout << "Initializing strategy with parameters: " 
              << parameter1_ << ", " << parameter2_ << std::endl;
    
    // Initialize tracking variables
    inPosition_ = false;
    numTrades_ = 0;
    totalProfit_ = 0.0;
    
    return true;
}

void MyStrategy::onData(const OHLCVData& data, size_t index) {
    // Example trading logic (replace with your own)
    double price = data.getClose();

    // Track last bar so onFinish() can close any open position
    lastClose_     = price;
    lastIndex_     = index;
    lastTimestamp_ = data.getDateTime();

    // Buy condition
    if (!inPosition_ && checkBuyCondition(data)) {
        inPosition_ = true;
        entryPrice_ = price;
        numTrades_++;
        
        auto t = std::chrono::system_clock::to_time_t(data.getDateTime());
        std::cout << "BUY at $" << price << " on " << std::ctime(&t);
        
        // Important: Signal the engine about the trade
        emitSignal(true, price, index, data.getDateTime());
    }
    // Sell condition
    else if (inPosition_ && checkSellCondition(data)) {
        inPosition_ = false;
        double profit = price - entryPrice_;
        totalProfit_ += profit;
        
        std::cout << "SELL at $" << price 
                  << " (Profit: $" << std::fixed << std::setprecision(2) << profit << ")" 
                  << std::endl;
        
        emitSignal(false, price, index, data.getDateTime());
    }
}

void MyStrategy::onFinish() {
    // Close any open position so the engine tallies results correctly
    if (inPosition_ && lastIndex_ > 0) {
        inPosition_ = false;
        emitSignal(false, lastClose_, lastIndex_, lastTimestamp_);
    }

    // Print results
    std::cout << "Strategy completed with " << numTrades_ << " trades" << std::endl;
    std::cout << "Total profit: $" << std::fixed << std::setprecision(2) << totalProfit_ << std::endl;
}

// Helper methods implementation
bool MyStrategy::checkBuyCondition(const OHLCVData& data) {
    // Your buy logic here
    return data.getClose() > parameter1_;
}

bool MyStrategy::checkSellCondition(const OHLCVData& data) {
    // Your sell logic here
    return data.getClose() < parameter2_;
}

} // namespace AlgoEdge
```

Key points:
- The constructor initializes parameters
- `init()` sets up initial state and resets counters
- `onData()` implements your core trading logic with buy/sell conditions
- `emitSignal()` notifies the engine of your trading decisions
- `onFinish()` reports final results and handles cleanup
- Helper methods keep code organized and readable

### 3. Adding to the Build System

Add your strategy to the CMake build system:

```cmake
# In src/strategy/CMakeLists.txt
set(SOURCES
    base_strategy.cpp
    simple_strategy.cpp
    my_strategy.cpp  # Add your new strategy source file here
)

add_library(algoedge_strategy STATIC ${SOURCES})
target_include_directories(algoedge_strategy PUBLIC ${CMAKE_SOURCE_DIR}/include)
```

### 4. Using Your Strategy

Create a main program to run a backtest with your strategy:

```cpp
#include "AlgoEdge/core/backtest_engine.h"
#include "my_strategy.h"
#include <memory>

int main(int argc, char* argv[]) {
    AlgoEdge::BacktestEngine engine;

    engine.enableThreading(false);          // false = single-threaded batch mode
    engine.setBufferSize(1000);             // SPSC queue depth (used in threaded mode)
    engine.addData(argv[1], true);          // true = CSV has a header row
    engine.addStrategy(std::make_shared<AlgoEdge::MyStrategy>(100.0, 95.0));

    if (engine.run()) {
        engine.printResults();
    }

    return 0;
}
```

Execution steps:
1. Create a `BacktestEngine` instance
2. Add your data file and strategy via the fluent interface
3. Run the backtest
4. Display the results

## Advanced Strategy Development

### Working with Technical Indicators

Most strategies use indicators for decision making. Here's a pattern for implementing them:

```cpp
class IndicatorStrategy : public BaseStrategy {
private:
    // Data storage
    std::vector<double> prices_;
    
    // Parameters
    size_t period1_;
    size_t period2_;
    
    // Calculate an indicator (e.g., Simple Moving Average)
    double calculateIndicator(size_t period) {
        if (prices_.size() < period) return 0.0;
        
        double sum = 0.0;
        for (size_t i = prices_.size() - period; i < prices_.size(); ++i) {
            sum += prices_[i];
        }
        return sum / period;
    }

public:
    void onData(const OHLCVData& data, size_t index) override {
        // Store price data
        prices_.push_back(data.getClose());
        
        // Wait for enough data
        if (prices_.size() < std::max(period1_, period2_)) return;
        
        // Calculate indicators
        double indicator1 = calculateIndicator(period1_);
        double indicator2 = calculateIndicator(period2_);
        
        // Trading logic based on indicators
        if (!inPosition_ && indicator1 > indicator2) {
            // Buy signal
            emitSignal(true, data.getClose(), index, data.getDateTime());
            inPosition_ = true;
        }
        else if (inPosition_ && indicator1 < indicator2) {
            // Sell signal
            emitSignal(false, data.getClose(), index, data.getDateTime());
            inPosition_ = false;
        }
    }
};
```

### Strategy Parameterization

Create flexible strategies by using constructor parameters:

```cpp
// Parameterized constructor
MyStrategy::MyStrategy(
    size_t period = 14,          // Indicator period
    double threshold = 70.0,     // Signal threshold
    double stopLoss = 0.05       // 5% stop loss
) : period_(period), 
    threshold_(threshold),
    stopLoss_(stopLoss) {
}
```

This allows creating multiple strategy variations without code changes:

```cpp
// Create different strategy configurations
auto fastStrategy = std::make_shared<AlgoEdge::MyStrategy>(5, 65.0, 0.03);
auto moderateStrategy = std::make_shared<AlgoEdge::MyStrategy>(14, 70.0, 0.05);
auto conservativeStrategy = std::make_shared<AlgoEdge::MyStrategy>(21, 80.0, 0.07);
```

### Multi-Indicator Strategy Pattern

Combining multiple indicators can improve strategy performance. Here's how to structure a multi-indicator strategy:

```cpp
void onData(const OHLCVData& data, size_t index) override {
    // Update price history
    storePriceData(data);
    
    // Wait for enough data
    if (!haveEnoughData()) return;
    
    // Calculate indicators
    double indicator1 = calculateIndicator1();
    double indicator2 = calculateIndicator2();
    double indicator3 = calculateIndicator3();
    
    // Entry logic - combine multiple conditions
    if (!inPosition_) {
        bool condition1 = indicator1 > threshold1_;
        bool condition2 = indicator2 < threshold2_;
        bool condition3 = data.getVolume() > avgVolume_ * 1.5;
        
        if (condition1 && condition2 && condition3) {
            // Buy with multiple confirmations
            executeEntry(data, index);
        }
    }
    // Exit logic - multiple exit strategies
    else {
        // Primary exit: technical signal
        bool technicalExit = indicator1 < indicator2;
        // Safety exit: stop loss
        bool stopLossHit = data.getLow() <= stopLossLevel_;
        // Profit target exit
        bool targetHit = data.getHigh() >= takeProfitLevel_;
        
        if (technicalExit || stopLossHit || targetHit) {
            executeExit(data, index);
        }
    }
}
```

## Best Practices

### Code Organization
- **Separate Calculation and Logic**: Keep indicator calculations and trading decisions in separate methods
- **Use Helper Methods**: Create focused methods for specific tasks rather than large monolithic functions
- **Structure for Clarity**: Group related code and follow a consistent naming convention

### Technical Implementation
- **Handle Edge Cases**: Always check for sufficient data before calculations
- **Avoid Lookahead Bias**: Never use future data in your calculations
- ```cpp
  // WRONG (uses future data)
  if (prices_[index + 1] > prices_[index]) { /* ... */ }
  
  // CORRECT (uses only past and present)
  if (index > 0 && prices_[index] > prices_[index - 1]) { /* ... */ }
  ```
- **Optimize Performance**: Cache calculated values and minimize object creation in tight loops
- **Risk Management**: Always include position sizing and stop-loss mechanisms

### Documentation
- Document buy/sell conditions clearly
- Note any assumptions about market conditions
- Explain the purpose behind each parameter
- Include information about optimal timeframes and markets

Following these practices will help you create strategies that are robust, maintainable, and reliable.
