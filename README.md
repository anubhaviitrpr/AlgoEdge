# AlgoEdge

A modern C++17 backtesting engine for algorithmic trading strategies.

## Overview

AlgoEdge is a high-performance backtesting engine for quantitative traders and algorithmic trading enthusiasts. It allows you to test your trading ideas against historical market data to see how they would have performed. The engine processes OHLCV (Open, High, Low, Close, Volume) data and provides detailed performance metrics.

This project is designed to be easy to understand and extend, following clean code principles and modern C++17 practices. Whether you're a beginner learning C++ or an experienced trader, AlgoEdge provides a solid foundation for developing and testing trading strategies.

## Features

- Read OHLCV data from CSV files
- Backtest trading strategies with historical data
- Calculate and report performance metrics
- Create custom trading strategies
- Easy to use and extend

## Requirements

- C++17 compatible compiler
- CMake 3.14+
- Windows OS (support for other platforms planned)

## Project Structure

```
AlgoEdge/
├── CMakeLists.txt          # Main CMake configuration
├── include/                # Header files
│   └── AlgoEdge/
│       ├── core/           # Core engine components
│       ├── data/           # Data handling components
│       └── strategy/       # Strategy definitions
├── src/                    # Implementation files
│   ├── core/               # Core engine implementations
│   ├── data/               # Data handling implementations
│   └── strategy/           # Strategy implementations
├── examples/               # Example applications
└── docs/                   # Documentation
```

## Building the Project

```bash
# Create a build directory
mkdir build && cd build

# Configure CMake
cmake ..

# Build
cmake --build .
```

## Usage Example

Below is a complete example showing how to use AlgoEdge to test a strategy:

```cpp
#include "AlgoEdge/core/backtest_engine.h"          // Main backtesting engine
#include "AlgoEdge/strategy/simple_strategy.h"     // Example strategy
#include <memory>                                  // For std::make_shared
#include <iostream>                                // For console output

int main() {
    std::cout << "Starting AlgoEdge backtesting engine\n" << std::endl;
    
    // Step 1: Create the backtesting engine
    AlgoEdge::BacktestEngine backtestEngine;
    
    // Step 2: Add a data feed (your historical price data)
    // Replace with your actual CSV file path
    backtestEngine.addData("ITC.csv");
    
    // Step 3: Create a trading strategy
    // SimpleStrategy takes two parameters: short and long moving average periods
    // - Short period: 10 days (responds quickly to price changes)
    // - Long period: 30 days (smoother, shows longer-term trend)
    auto strategy = std::make_shared<AlgoEdge::SimpleStrategy>(10, 30);
    
    // Step 4: Add the strategy to the engine
    backtestEngine.addStrategy(strategy);
    
    // Step 5: Run the backtest through all the data
    std::cout << "Running backtest...\n" << std::endl;
    backtestEngine.run();
    
    // Step 6: Print the performance results
    std::cout << "\n--- BACKTEST RESULTS ---\n" << std::endl;
    backtestEngine.printResults();
    
    return 0;
}
```

This example shows how to:
1. Set up the AlgoEdge backtesting engine
2. Load historical price data from a CSV file
3. Create a simple moving average crossover strategy
4. Run a complete backtest
5. View the performance results

## Input CSV Format

AlgoEdge uses standard CSV (Comma-Separated Values) files for historical price data. These files should have the following format:

```
DateTime,Open,High,Low,Close,Volume
2022-10-12T09:15:00+05:30,327.95,327.95,326.85,327.25,111180
2022-10-12T09:16:00+05:30,327.25,327.75,326.55,327.1,257940
...
```

### CSV File Format Explained:

1. **Header Row**: The first line contains column names (DateTime, Open, High, Low, Close, Volume)
2. **Data Rows**: Each subsequent row contains one price bar with the following values:
   - **DateTime**: The exact date and time of the price data (in ISO format)
   - **Open**: The first price of the time period
   - **High**: The highest price during the time period
   - **Low**: The lowest price during the time period
   - **Close**: The last price of the time period
   - **Volume**: The number of shares traded during the time period
3. **Formatting**:
   - Values are separated by commas
   - No spaces around the commas
   - Decimal numbers use period (.) as decimal separator
   - Date and time follow ISO 8601 format (YYYY-MM-DDThh:mm:ss)

You can prepare CSV files using spreadsheet software like Excel or Google Sheets and save them as CSV, or download them from financial data providers. The project includes sample files (HINDUNILVR.csv and ITC.csv) to help you get started.

## Future Enhancements

- Live trading support
- Technical indicators library
- Order types (market, limit, stop, etc.)
- Multiple data feeds and synchronization
- Portfolio and risk management
- Performance and optimization
- Cross-platform support
- Visualization tools

## License

This project is licensed under the MIT License - see the LICENSE file for details.
