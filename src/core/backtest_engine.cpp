/**
 * @file backtest_engine.cpp
 * @brief Implementation of the BacktestEngine
 */

#include "AlgoEdge/core/backtest_engine.h"
#include <iostream>
#include <iomanip>
#include <numeric>
#include <cmath>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace AlgoEdge {

BacktestEngine::BacktestEngine() = default;

BacktestEngine::~BacktestEngine() = default;

BacktestEngine& BacktestEngine::addData(const std::string& csvFile, bool hasHeader) {
    dataFeeds_.emplace_back(csvFile, hasHeader);
    return *this;
}

BacktestEngine& BacktestEngine::addStrategy(StrategyPtr strategy) {
    strategies_.push_back(strategy);
    return *this;
}

static size_t getCurrentMemoryUsage() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(),
            (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;
    }
    return 0;
#elif defined(__APPLE__)
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<size_t>(usage.ru_maxrss); // bytes on macOS
    }
    return 0;
#else
    // Linux: ru_maxrss is in kilobytes
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<size_t>(usage.ru_maxrss) * 1024UL;
    }
    return 0;
#endif
}

void BacktestEngine::producerThread(SPSCQueue<OHLCVData>& queue, CSVDataFeed& dataFeed) {
    const auto& data = dataFeed.getData();
    
    for (const auto& ohlcv : data) {
        if (!queue.push(ohlcv)) {
            break;
        }
    }
    
    queue.finish();
}

void BacktestEngine::consumerThread(SPSCQueue<OHLCVData>& queue) {
    OHLCVData data("1970-01-01T00:00:00+00:00", 0, 0, 0, 0, 0);
    size_t index = 0;
    
    while (queue.pop(data)) {
        // Process existing trade signals up to this point in time
        while (!signals_.empty() && signals_.front().index <= index) {
            const auto& signal = signals_.front();
            
            if (signal.type == TradeSignal::Type::BUY && currentShares_ == 0.0) {
                // Buy with all available cash (simplified)
                currentShares_ = currentCash_ / signal.price;
                std::cout << "ENGINE: Executed BUY at " << signal.price 
                          << ", shares: " << currentShares_
                          << ", cash remaining: " << (currentCash_ - currentShares_ * signal.price) 
                          << std::endl;
                currentCash_ = 0.0;
                
                // Record the position
                positions_[currentSymbol_] = {signal.price, currentShares_, currentShares_ * signal.price};
            } 
            else if (signal.type == TradeSignal::Type::SELL && currentShares_ > 0.0) {
                // Sell all shares
                currentCash_ += currentShares_ * signal.price;
                std::cout << "ENGINE: Executed SELL at " << signal.price 
                          << ", shares: " << currentShares_
                          << ", cash: " << currentCash_ 
                          << std::endl;
                currentShares_ = 0.0;
                
                // Remove the position
                positions_.erase(currentSymbol_);
            }
            
            signals_.erase(signals_.begin());
        }
        
        // Update the value of any open positions
        if (currentShares_ > 0.0) {
            positions_[currentSymbol_].value = currentShares_ * data.getClose();
        }
        
        // Track last processed price
        lastProcessedPrice_ = data.getClose();
        
        // Process data point with strategies
        for (auto& strategy : strategies_) {
            strategy->onData(data, index);
        }
        
        // Calculate portfolio value for equity curve
        double portfolioValue = currentCash_;
        for (const auto& [sym, pos] : positions_) {
            portfolioValue += pos.value;
        }
        
        equityCurve_.push_back(portfolioValue);
        
        // Update high water mark and check drawdown
        if (portfolioValue > highWaterMark_) {
            highWaterMark_ = portfolioValue;
        }
        
        double currentDrawdown = 0.0;
        if (highWaterMark_ > 0.0) {
            currentDrawdown = (highWaterMark_ - portfolioValue) / highWaterMark_;
        }
        
        if (currentDrawdown > maxDrawdown_) {
            maxDrawdown_ = currentDrawdown;
        }
        
        // Update peak memory usage
        size_t currentMemory = getCurrentMemoryUsage();
        if (currentMemory > peakMemoryUsageBytes_) {
            peakMemoryUsageBytes_ = currentMemory;
        }
        
        index++;
    }
}

bool BacktestEngine::run() {
    if (dataFeeds_.empty()) {
        std::cerr << "No data feeds added to the engine." << std::endl;
        return false;
    }
    
    if (strategies_.empty()) {
        std::cerr << "No strategies added to the engine." << std::endl;
        return false;
    }
    
    // Start timing
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Reset the engine state
    signals_.clear();
    currentCash_ = initialCash_;
    positions_.clear();
    equityCurve_.clear();
    highWaterMark_ = initialCash_;
    maxDrawdown_ = 0.0;
    peakMemoryUsageBytes_ = 0;
    lastProcessedPrice_ = 0.0;
    currentShares_ = 0.0;
    
    // Load all data feeds
    for (auto& dataFeed : dataFeeds_) {
        if (!dataFeed.load()) {
            std::cerr << "Failed to load data feed." << std::endl;
            return false;
        }
    }
    
    // Set up signal callbacks for strategies
    for (auto& strategy : strategies_) {
        strategy->setSignalCallback([this](bool isBuy, double price, size_t index, 
                                         const std::chrono::system_clock::time_point& timestamp) {
            signals_.push_back({
                isBuy ? TradeSignal::Type::BUY : TradeSignal::Type::SELL,
                price,
                index,
                timestamp
            });
        });
    }
    
    // Initialize strategies
    for (auto& strategy : strategies_) {
        if (!strategy->init()) {
            std::cerr << "Failed to initialize strategy." << std::endl;
            return false;
        }
    }
    
    // For simplicity, we'll use only the first data feed for now
    const auto& data = dataFeeds_[0].getData();
    
    if (useThreading_) {
        std::cout << "\n[Producer-Consumer Mode]" << std::endl;
        std::cout << "Queue capacity: " << bufferSize_ << std::endl;
        
        SPSCQueue<OHLCVData> queue(bufferSize_);
        
        std::thread producer(&BacktestEngine::producerThread, this, std::ref(queue), std::ref(dataFeeds_[0]));
        std::thread consumer(&BacktestEngine::consumerThread, this, std::ref(queue));
        
        producer.join();
        consumer.join();
    } else {
        std::cout << "\n[Batch Processing Mode]" << std::endl;
        
        // Original single-threaded batch processing
        for (size_t i = 0; i < data.size(); ++i) {
            // Process existing trade signals up to this point in time
            while (!signals_.empty() && signals_.front().index <= i) {
                const auto& signal = signals_.front();
                
                if (signal.type == TradeSignal::Type::BUY && currentShares_ == 0.0) {
                    // Buy with all available cash (simplified)
                    currentShares_ = currentCash_ / signal.price;
                    std::cout << "ENGINE: Executed BUY at " << signal.price 
                              << ", shares: " << currentShares_
                              << ", cash remaining: " << (currentCash_ - currentShares_ * signal.price) 
                              << std::endl;
                    currentCash_ = 0.0;
                    
                    // Record the position
                    positions_[currentSymbol_] = {signal.price, currentShares_, currentShares_ * signal.price};
                } 
                else if (signal.type == TradeSignal::Type::SELL && currentShares_ > 0.0) {
                    // Sell all shares
                    currentCash_ += currentShares_ * signal.price;
                    std::cout << "ENGINE: Executed SELL at " << signal.price 
                              << ", shares: " << currentShares_
                              << ", cash: " << currentCash_ 
                              << std::endl;
                    currentShares_ = 0.0;
                    
                    // Remove the position
                    positions_.erase(currentSymbol_);
                }
                
                signals_.erase(signals_.begin());
            }
            
            // Update the value of any open positions
            if (currentShares_ > 0.0) {
                positions_[currentSymbol_].value = currentShares_ * data[i].getClose();
            }
            
            // Track last processed price
            lastProcessedPrice_ = data[i].getClose();
            
            // Process data point with strategies
            for (auto& strategy : strategies_) {
                strategy->onData(data[i], i);
            }
            
            // Calculate portfolio value for equity curve
            double portfolioValue = currentCash_;
            for (const auto& [sym, pos] : positions_) {
                portfolioValue += pos.value;
            }
            
            equityCurve_.push_back(portfolioValue);
            
            // Update high water mark and check drawdown
            if (portfolioValue > highWaterMark_) {
                highWaterMark_ = portfolioValue;
            }
            
            double currentDrawdown = 0.0;
            if (highWaterMark_ > 0.0) {
                currentDrawdown = (highWaterMark_ - portfolioValue) / highWaterMark_;
            }
            
            if (currentDrawdown > maxDrawdown_) {
                maxDrawdown_ = currentDrawdown;
            }
            
            // Update peak memory usage
            size_t currentMemory = getCurrentMemoryUsage();
            if (currentMemory > peakMemoryUsageBytes_) {
                peakMemoryUsageBytes_ = currentMemory;
            }
        }
    }
    
    // Let strategies finish up
    for (auto& strategy : strategies_) {
        strategy->onFinish();
    }
    
    // Process any remaining signals after all data
    while (!signals_.empty()) {
        const auto& signal = signals_.front();
        
        if (signal.type == TradeSignal::Type::SELL && currentShares_ > 0.0) {
            // Sell all shares
            currentCash_ += currentShares_ * signal.price;
            std::cout << "ENGINE: Executed final SELL at " << signal.price 
                      << ", shares: " << currentShares_
                      << ", cash: " << currentCash_ 
                      << std::endl;
            currentShares_ = 0.0;
            positions_.erase(currentSymbol_);
        }
        
        signals_.erase(signals_.begin());
    }
    
    // Close any remaining positions at the last price
    if (currentShares_ > 0.0 && lastProcessedPrice_ > 0.0) {
        currentCash_ += currentShares_ * lastProcessedPrice_;
        std::cout << "Closing final position at the end of the backtest" << std::endl;
        std::cout << "ENGINE: Closing final position at " << lastProcessedPrice_
                  << ", shares: " << currentShares_ 
                  << ", cash: " << currentCash_
                  << std::endl;
        currentShares_ = 0.0;
        positions_.clear();
    }
    
    // Calculate final results
    finalCash_ = currentCash_;
    totalReturn_ = (finalCash_ / initialCash_) - 1.0;
    
    // End timing
    auto endTime = std::chrono::high_resolution_clock::now();
    executionTimeMs_ = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    
    return true;
}

void BacktestEngine::printResults() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "==================================" << std::endl;
    std::cout << "       Backtest Results           " << std::endl;
    std::cout << "==================================" << std::endl;
    std::cout << "Initial Cash:     $" << initialCash_ << std::endl;
    std::cout << "Final Cash:       $" << finalCash_ << std::endl;
    std::cout << "Total Return:     " << (totalReturn_ * 100) << "%" << std::endl;
    std::cout << "Max Drawdown:     " << (maxDrawdown_ * 100) << "%" << std::endl;
    std::cout << "Execution Time:   " << executionTimeMs_ << " ms" << std::endl;
    std::cout << "Peak Memory:      " << (peakMemoryUsageBytes_ / 1024.0 / 1024.0) << " MB" << std::endl;
    std::cout << "==================================" << std::endl;
}

} // namespace AlgoEdge
