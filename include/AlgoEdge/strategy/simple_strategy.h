#ifndef ALGOEDGE_SIMPLE_STRATEGY_H
#define ALGOEDGE_SIMPLE_STRATEGY_H

#include "AlgoEdge/strategy/base_strategy.h"
#include <deque>
#include <chrono>

namespace AlgoEdge {

class SimpleStrategy : public BaseStrategy {
public:
    SimpleStrategy(size_t shortPeriod = 10, size_t longPeriod = 30);

    bool init()                                      override;
    void onData(const OHLCVData& data, size_t index) override;
    void onFinish()                                  override;

private:
    size_t shortPeriod_;
    size_t longPeriod_;

    // Sliding window — capped at longPeriod_ elements, O(1) pop_front
    std::deque<double> closes_;

    // Running sums for O(1) MA computation
    double shortSum_{0.0};
    double longSum_{0.0};

    // Current and previous MA values
    double shortMA_{0.0};
    double longMA_{0.0};
    double prevShortMA_{0.0};
    double prevLongMA_{0.0};

    // True after first complete long window — guards first-bar crossover
    bool warmupDone_{false};

    // Position state
    bool   position_{false};
    double entryPrice_{0.0};

    // Last bar's timestamp — used in onFinish() instead of now()
    std::chrono::system_clock::time_point lastTimestamp_;

    // Trade statistics
    int totalTrades_{0};
    int winningTrades_{0};
};

} // namespace AlgoEdge

#endif // ALGOEDGE_SIMPLE_STRATEGY_H