/**
 * @file simple_strategy.cpp
 * @brief SimpleStrategy — O(1) sliding window MAs, results identical to original.
 */

#include "AlgoEdge/strategy/simple_strategy.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>

namespace AlgoEdge {

SimpleStrategy::SimpleStrategy(size_t shortPeriod, size_t longPeriod)
    : shortPeriod_(shortPeriod), longPeriod_(longPeriod)
{
    if (shortPeriod_ == 0 || longPeriod_ == 0)
        throw std::invalid_argument("MA periods must be > 0");
    if (shortPeriod_ >= longPeriod_)
        throw std::invalid_argument("shortPeriod must be < longPeriod");
}

bool SimpleStrategy::init() {
    std::cout << "Initializing SimpleStrategy:\n"
              << "  Short MA period : " << shortPeriod_ << "\n"
              << "  Long  MA period : " << longPeriod_  << "\n";

    closes_.clear();
    shortSum_    = longSum_    = 0.0;
    shortMA_     = longMA_     = 0.0;
    prevShortMA_ = prevLongMA_ = 0.0;
    position_    = false;
    entryPrice_  = 0.0;
    totalTrades_ = winningTrades_ = 0;
    lastTimestamp_ = {};
    warmupDone_  = false;

    return true;
}

void SimpleStrategy::onData(const OHLCVData& data, size_t index) {
    lastTimestamp_ = data.getDateTime();

    // Step 1: push new price, update sums, cap deque
    double newPrice = data.getClose();

    // If deque is at capacity, evict oldest from longSum_
    // Note: oldest is NOT in shortSum_ (it's outside short window)
    // so shortSum_ only needs adjustment when short window overflows
    if (closes_.size() == longPeriod_) {
        longSum_ -= closes_.front();
        closes_.pop_front();
    }

    closes_.push_back(newPrice);
    longSum_  += newPrice;
    shortSum_ += newPrice;

    // Evict from short window if overfull
    // The element leaving the short window is at [size - shortPeriod_ - 1]
    if (closes_.size() > shortPeriod_) {
        shortSum_ -= closes_[closes_.size() - shortPeriod_ - 1];
    }

    const size_t n = closes_.size();

    // Step 2: only act when both windows are full
    if (n < longPeriod_) return;

    // Step 3: compute current MAs
    double curShortMA = shortSum_ / static_cast<double>(shortPeriod_);
    double curLongMA  = longSum_  / static_cast<double>(longPeriod_);

    // Step 4: on the very first bar where long window is full,
    // we have no valid previous MA — skip crossover check
    if (!warmupDone_) {
        prevShortMA_ = curShortMA;
        prevLongMA_  = curLongMA;
        shortMA_     = curShortMA;
        longMA_      = curLongMA;
        warmupDone_  = true;
        return;
    }

    // Step 5: crossover detection using saved previous values
    bool crossedAbove = (prevShortMA_ <= prevLongMA_) && (curShortMA > curLongMA);
    bool crossedBelow = (prevShortMA_ >= prevLongMA_) && (curShortMA < curLongMA);

    // Step 6: trade logic
    if (!position_ && crossedAbove) {
        position_   = true;
        entryPrice_ = data.getClose();
        emitSignal(true, data.getClose(), index, data.getDateTime());
    }
    else if (position_ && crossedBelow) {
        position_ = false;
        ++totalTrades_;
        if (data.getClose() > entryPrice_) ++winningTrades_;
        emitSignal(false, data.getClose(), index, data.getDateTime());
    }

    // Step 7: save current as previous for next bar
    prevShortMA_ = curShortMA;
    prevLongMA_  = curLongMA;
    shortMA_     = curShortMA;
    longMA_      = curLongMA;
}

void SimpleStrategy::onFinish() {
    if (position_ && !closes_.empty()) {
        position_ = false;
        ++totalTrades_;
        emitSignal(false, closes_.back(), closes_.size() - 1, lastTimestamp_);
    }

    std::cout << std::fixed << std::setprecision(2)
              << "================== Strategy Summary ==================\n"
              << "Total trades   : " << totalTrades_   << "\n"
              << "Winning trades : " << winningTrades_ << "\n"
              << "Win rate       : "
              << (totalTrades_ > 0
                     ? (winningTrades_ * 100.0 / totalTrades_)
                     : 0.0)
              << "%\n"
              << "======================================================\n";
}

} // namespace AlgoEdge