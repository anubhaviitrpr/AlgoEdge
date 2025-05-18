# AlgoEdge Technical Documentation

## Core Concepts

### Anubhav Engine

The central component of AlgoEdge is the `Anubhav` engine. The name "Anubhav" means "experience" in Sanskrit, and this engine provides the experience of testing trading strategies with historical data.

This engine coordinates:

- **Data Feeds**: Sources of market data (price history) for testing your trading strategies
- **Strategies**: Your trading algorithms that decide when to buy and sell
- **Execution**: The process of running your strategy against historical data
- **Results**: Performance statistics like total return and drawdown that show how well your strategy performed

### Data Handling

#### OHLCVData

The `OHLCVData` class represents a single price bar (or "candle" in candlestick charts) of market data:

- **DateTime**: The exact time when this price data was recorded
- **Open**: The first price at which trades happened during this time period
- **High**: The highest price reached during this time period
- **Low**: The lowest price reached during this time period
- **Close**: The last price at which trades happened during this time period
- **Volume**: The total number of shares or contracts traded during this time period

Think of it as a summary of all trading activity during a specific time interval (like a minute, hour, or day).

#### CSVDataFeed

The `CSVDataFeed` class reads and processes price data from CSV (Comma Separated Values) files:

- **Loading**: It reads data from standard CSV files that contain price history
- **Parsing**: It converts text data from the file into proper date/time and numeric formats
- **Access**: It provides methods for your strategy to easily access this data

This makes it simple to test your strategies with different stocks or time periods by just changing the input file.

### Strategy Framework

#### BaseStrategy

The `BaseStrategy` is a template or blueprint that all trading strategies must follow. It defines three key methods that every strategy needs to implement:

- **init()**: This is called once at the beginning of your backtest. Use it to set up your strategy's initial state, like initializing variables or configuring settings.

- **onData()**: This is called for each price bar in your data. This is where you put your main trading logic—analyzing prices, making decisions, and generating buy or sell signals.

- **onFinish()**: This is called once at the end of your backtest. Use it to calculate final results or print summary statistics about how your strategy performed.

#### SimpleStrategy

AlgoEdge includes a `SimpleStrategy` class as a working example that you can learn from. This strategy:

- Uses a moving average crossover system (a common technique that compares short-term and long-term price averages to identify trends)
- Generates buy signals when the short-term moving average crosses above the long-term moving average
- Generates sell signals when the short-term moving average crosses below the long-term moving average
- Keeps track of all trades and calculates statistics like win rate and profit

### Backtesting Process

AlgoEdge runs your trading strategy through historical data in six steps:

1. **Initialization**: The program sets up the backtesting environment, preparing everything needed for the test. This includes creating the main engine object (`Anubhav`), telling it which data files to use, and which strategy to test.

2. **Data Loading**: The program loads your price data from the CSV files into memory. It converts text data into a format that can be efficiently processed by your strategy.

3. **Strategy Setup**: The program calls your strategy's `init()` method. This is your chance to set up any initial variables, parameters, or calculations before trading begins.

4. **Market Simulation**: For each price bar in your data (each row in your CSV file), the program calls your strategy's `onData()` method. Your strategy analyzes this data and decides whether to buy, sell, or do nothing.

5. **Wrap-up**: After processing all historical data, the program calls your strategy's `onFinish()` method. This is where you can do final calculations or close any open positions.

6. **Results Analysis**: The program calculates and displays key performance metrics like total return, annualized return, maximum drawdown (biggest loss from a peak), and risk metrics like Sharpe ratio that show how well your strategy balanced risk and reward.

## Extension Points

AlgoEdge is designed to be flexible so you can extend it in various ways without changing the core code. Here are the key areas where you can add your own functionality:

### New Data Sources

You can create new ways to get price data into AlgoEdge:

- **Different File Formats**: Add support for JSON, Excel, or other specialized formats like HDF5
- **Market Data APIs**: Connect to services like Alpha Vantage, Yahoo Finance, or your broker's API
- **Real-time Data Feeds**: Add support for live market data for eventual live trading

To add a new data source, you would create a new class similar to `CSVDataFeed` but customize it for your specific data format or source.

### Custom Strategies

This is where most of your creativity will go! Create your own unique trading strategies by:

1. Creating a new class that inherits from `BaseStrategy`
2. Implementing these three required methods:
   - `init()` to set up your strategy (initialize variables, prepare indicators)
   - `onData()` to analyze each price bar and make trading decisions
   - `onFinish()` to calculate final results and clean up

Your strategy can be as simple or complex as you want—from basic price patterns to advanced machine learning models.

### Advanced Features

AlgoEdge is continually growing, with plans to add:

- **Technical Indicators Library**: Ready-to-use indicators like RSI, MACD, Bollinger Bands
- **Position Sizing**: Smart ways to decide how much to invest in each trade
- **Advanced Order Types**: Support for limit orders, stop losses, and other complex orders
- **Multi-Asset Trading**: Ability to trade multiple stocks or assets at once
- **Portfolio Optimization**: Tools to optimize your strategy across multiple assets

## Best Practices

### Strategy Development

When creating your trading strategies, follow these tips for better results:

- **Focus on One Thing**: Make each strategy do one specific thing well. For example, create separate strategies for trend following vs. mean reversion, rather than trying to do both in one strategy.

- **Organize Your Code**: Keep your code organized by separating different functions:
  - Put indicator calculations in their own methods
  - Keep decision logic (buy/sell signals) separate
  - Have clear entry and exit rules

- **Manage Risk**: Always include proper risk management in your strategy:
  - Limit position sizes (don't put all your money in one trade)
  - Use stop-loss levels to protect against big losses
  - Consider position sizing based on volatility

- **Test Thoroughly**: Test your strategy with different stocks and time periods to make sure it works consistently.

### Performance Optimization

For faster backtests, especially with large datasets:

- **Minimize New Objects**: Avoid creating new objects inside loops that run many times
  ```cpp
  // Good practice - create vector once outside loop
  std::vector<double> prices;
  prices.reserve(data.size());  // Pre-allocate memory
  for (const auto& bar : data) {
      prices.push_back(bar.getClose());
  }
  ```

- **Use Efficient Data Structures**: Choose appropriate containers for your data:
  - Use `std::vector` for sequential access to historical data
  - Consider `std::deque` for data where you frequently add/remove from both ends

- **Pre-calculate When Possible**: If you use the same calculated value many times, calculate it once and store it.

- **Focus on Critical Paths**: Optimize the most frequently executed parts of your code first.

### Testing

Thorough testing helps ensure your strategies work correctly:

- **Component Testing**: Test each part of your system separately (indicators, signal generation, etc.)

- **Full System Testing**: Run complete backtests to see how all components work together

- **Benchmark Comparison**: Compare your results with known good implementations or published results

- **Out-of-Sample Testing**: Always test your strategy on data it hasn't "seen" during development:
  - Develop using data from one time period
  - Validate on a completely different time period
  - Be wary of strategies that work great in testing but fail on new data
