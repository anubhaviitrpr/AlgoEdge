# AlgoEdge

A high-performance C++17 backtesting engine for algorithmic trading strategies.

## Overview

AlgoEdge processes OHLCV (Open, High, Low, Close, Volume) data from CSV files,
executes trading strategies against historical market data, and reports detailed
performance metrics. The engine is built around three principles:

- **Correctness** — signal timestamps match actual bar times; O(1) signal draining with cursor; bounded-memory sliding windows
- **Performance** — no syscalls in the hot loop; `strtod`/`memchr` CSV parsing; direct `Position` member instead of hash map lookup per bar
- **Extensibility** — inherit from `BaseStrategy`, implement three methods, plug in

## Features

- OHLCV data ingestion from CSV files (`strtod` pointer-walking parser)
- Fixed-position ISO 8601 datetime parser (no locale, no `mktime`)
- SMA crossover strategy with O(1) sliding window sums
- Producer/consumer threading via lock-free SPSC queue
- O(1) signal draining — index cursor, no `vector::erase`
- Custom strategy interface (`BaseStrategy`)
- Performance metrics: return, max drawdown, execution time, peak memory
- Linux support

## Requirements

- C++17 compiler (GCC 9+)
- CMake 3.14+

## Project Structure

```
AlgoEdge/
├── CMakeLists.txt
├── include/
│   └── AlgoEdge/
│       ├── core/
│       │   ├── backtest_engine.h   # BacktestEngine: orchestrates data + strategy + execution
│       │   └── spsc_queue.h        # Lock-free single-producer single-consumer ring buffer
│       ├── data/
│       │   ├── ohlcv_data.h        # OHLCV bar value object
│       │   └── csv_datafeed.h      # CSV file reader/parser
│       └── strategy/
│           ├── base_strategy.h     # Abstract strategy interface
│           └── simple_strategy.h   # SMA crossover strategy
├── src/
│   ├── core/backtest_engine.cpp
│   ├── data/
│   │   ├── ohlcv_data.cpp          # Fixed-position ISO 8601 datetime parser
│   │   └── csv_datafeed.cpp        # strtod/memchr CSV line parser
│   └── strategy/
│       ├── base_strategy.cpp
│       └── simple_strategy.cpp     # Sliding sum SMA, bounded deque window
├── examples/
│   └── simple_strategy.cpp         # main(): wires engine + strategy
└── docs/
    ├── technical-overview.md
    └── custom-strategies-guide.md
```

## Building

### Linux

```bash
git clone https://github.com/anubhaviitrpr/AlgoEdge.git
cd AlgoEdge
cmake -B build
cmake --build build -j$(nproc)
```

Build type defaults to Release. To set explicitly:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## Running

```bash
./build/examples/simple_strategy path/to/data.csv
./build/examples/simple_strategy path/to/data.csv threaded   # producer-consumer mode
```

## Usage Example

```cpp
#include "AlgoEdge/core/backtest_engine.h"
#include "AlgoEdge/strategy/simple_strategy.h"
#include <memory>

int main(int argc, char* argv[]) {
    AlgoEdge::BacktestEngine engine;

    engine.enableThreading(false);          // false = single-threaded batch mode
    engine.setBufferSize(1000);             // SPSC queue depth (used in threaded mode)
    engine.addData(argv[1], true);          // true = CSV has a header row
    engine.addStrategy(std::make_shared<AlgoEdge::SimpleStrategy>(10, 30));

    if (engine.run()) {
        engine.printResults();
    }

    return 0;
}
```

## Input CSV Format

```
DateTime,Open,High,Low,Close,Volume
2022-10-12T09:15:00+05:30,327.95,327.95,326.85,327.25,111180
2022-10-12T09:16:00+05:30,327.25,327.75,326.55,327.10,257940
```

| Column   | Type                          | Example                      |
|----------|-------------------------------|------------------------------|
| DateTime | ISO 8601 with timezone offset | `2022-10-12T09:15:00+05:30`  |
| Open     | decimal                       | `327.95`                     |
| High     | decimal                       | `327.95`                     |
| Low      | decimal                       | `326.85`                     |
| Close    | decimal                       | `327.25`                     |
| Volume   | integer                       | `111180`                     |

Sample files included: `ITC.csv`, `HINDUNILVR.csv`, `HDFCBANK.csv`.

## Writing a Custom Strategy

```cpp
#include "AlgoEdge/strategy/base_strategy.h"

class MyStrategy : public AlgoEdge::BaseStrategy {
public:
    bool init() override {
        // initialise indicators, reset state
        return true;
    }

    void onData(const AlgoEdge::OHLCVData& data, size_t index) override {
        // analyse each bar; call emitSignal() to trade
        if (/* buy condition */)
            emitSignal(true,  data.getClose(), index, data.getDateTime());
        if (/* sell condition */)
            emitSignal(false, data.getClose(), index, data.getDateTime());
    }

    void onFinish() override {
        // close any open position before the engine tallies results
        if (inPosition_)
            emitSignal(false, lastClose_, lastIndex_, lastTimestamp_);
    }
};
```

See [docs/custom-strategies-guide.md](docs/custom-strategies-guide.md) for the full walkthrough.

## Roadmap

- [ ] Order book engine (bids/asks, O(1) top-of-book)
- [ ] Technical indicators library (RSI, MACD, Bollinger Bands)
- [ ] Multi-symbol / multi-timeframe support
- [ ] GitHub Actions CI with benchmark regression checks
- [ ] Live trading interface

## License

MIT License — see [LICENSE](LICENSE) for details.
