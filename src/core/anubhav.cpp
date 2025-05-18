/**
 * @file anubhav.cpp
 * @brief Implementation of the Anubhav backtesting engine
 */

#include "AlgoEdge/core/anubhav.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <string>
#include <map>
#include <ctime>

namespace AlgoEdge {

Anubhav::Anubhav() = default;

Anubhav::~Anubhav() = default;

Anubhav& Anubhav::addData(const std::string& csvFile, bool hasHeader) {
    dataFeeds_.emplace_back(csvFile, hasHeader);
    return *this;
}

Anubhav& Anubhav::addStrategy(StrategyPtr strategy) {
    strategies_.push_back(strategy);
    return *this;
}

bool Anubhav::run() {
    if (dataFeeds_.empty()) {
        std::cerr << "No data feeds added to the engine." << std::endl;
        return false;
    }
    
    if (strategies_.empty()) {
        std::cerr << "No strategies added to the engine." << std::endl;
        return false;
    }
    
    // Reset the engine state
    signals_.clear();
    currentCash_ = initialCash_;
    positions_.clear();
    equityCurve_.clear();
    highWaterMark_ = initialCash_;
    maxDrawdown_ = 0.0;
    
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
    // In a more complex implementation, we would handle multiple data feeds
    const auto& data = dataFeeds_[0].getData();    // Run the backtest
    double shares = 0.0;  // For a simple long-only strategy
    std::string symbol = "STOCK"; // Default symbol for now, in future we'd use actual symbol

    for (size_t i = 0; i < data.size(); ++i) {
        // Process existing trade signals up to this point in time
        while (!signals_.empty() && signals_.front().index <= i) {
            const auto& signal = signals_.front();
            
            if (signal.type == TradeSignal::Type::BUY && shares == 0.0) {
                // Buy with all available cash (simplified)
                shares = currentCash_ / signal.price;
                std::cout << "ENGINE: Executed BUY at " << signal.price 
                          << ", shares: " << shares
                          << ", cash remaining: " << (currentCash_ - shares * signal.price) 
                          << std::endl;
                currentCash_ = 0.0;
                
                // Record the position
                positions_[symbol] = {signal.price, shares, shares * signal.price};
            } 
            else if (signal.type == TradeSignal::Type::SELL && shares > 0.0) {
                // Sell all shares
                currentCash_ += shares * signal.price;
                std::cout << "ENGINE: Executed SELL at " << signal.price 
                          << ", shares: " << shares
                          << ", cash: " << currentCash_ 
                          << std::endl;
                shares = 0.0;
                
                // Remove the position
                positions_.erase(symbol);
            }
            
            signals_.erase(signals_.begin());
        }
        
        // Update the value of any open positions
        if (shares > 0.0) {
            positions_[symbol].value = shares * data[i].getClose();
        }
        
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
        if (highWaterMark_ > 0.0) {  // Avoid division by zero
            currentDrawdown = (highWaterMark_ - portfolioValue) / highWaterMark_;
        }
        
        if (currentDrawdown > maxDrawdown_) {
            maxDrawdown_ = currentDrawdown;
        }
    }
    
    // Let strategies finish up
    for (auto& strategy : strategies_) {
        strategy->onFinish();
    }
    
    // Process any remaining signals after all data
    while (!signals_.empty()) {
        const auto& signal = signals_.front();
        
        if (signal.type == TradeSignal::Type::SELL && shares > 0.0) {
            // Sell all shares
            currentCash_ += shares * signal.price;
            std::cout << "ENGINE: Executed final SELL at " << signal.price 
                      << ", shares: " << shares
                      << ", cash: " << currentCash_ 
                      << std::endl;
            shares = 0.0;
            positions_.erase(symbol);
        }
        
        signals_.erase(signals_.begin());
    }
    
    // Close any remaining positions at the last price
    if (shares > 0.0 && !data.empty()) {
        double lastPrice = data.back().getClose();
        currentCash_ += shares * lastPrice;
        std::cout << "ENGINE: Closing final position at " << lastPrice
                  << ", shares: " << shares 
                  << ", cash: " << currentCash_
                  << std::endl;
        shares = 0.0;
        positions_.clear();
    }
    
    // Calculate final results
    finalCash_ = currentCash_;
    totalReturn_ = (finalCash_ / initialCash_) - 1.0;
    
    return true;
}

void Anubhav::printResults() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "==================================" << std::endl;
    std::cout << "       Backtest Results           " << std::endl;
    std::cout << "==================================" << std::endl;
    std::cout << "Initial Cash:     $" << initialCash_ << std::endl;
    std::cout << "Final Cash:       $" << finalCash_ << std::endl;
    std::cout << "Total Return:     " << (totalReturn_ * 100) << "%" << std::endl;
    std::cout << "Max Drawdown:     " << (maxDrawdown_ * 100) << "%" << std::endl;
    // Calculate additional statistics
    if (!equityCurve_.empty() && !dataFeeds_.empty()) {
        const auto& data = dataFeeds_[0].getData();
          // Calculate the actual time period in years using first and last data points
        double years = 0.0;
        if (!data.empty() && data.size() >= 2) {
            // Get first and last dates
            auto firstDate = data.front().getDateTime();
            auto lastDate = data.back().getDateTime();
            
            // Debug: Print first and last dates in human-readable format
            auto printDateTime = [](const std::chrono::system_clock::time_point& tp, const std::string& label) {
                auto tt = std::chrono::system_clock::to_time_t(tp);
                std::tm localTime = {};
                
                #ifdef _WIN32
                localtime_s(&localTime, &tt);
                #else
                localtime_r(&tt, &localTime);
                #endif
                
                char buffer[100];
                std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &localTime);
                std::cout << label << ": " << buffer << std::endl;
            };
            
            printDateTime(firstDate, "Start Date");
            printDateTime(lastDate, "End Date");
            
            // Calculate difference in seconds (for safety, ensure dates are in correct order)
            if (lastDate > firstDate) {
                auto durationInSeconds = std::chrono::duration_cast<std::chrono::seconds>(lastDate - firstDate).count();
                
                // Convert to years (approximate, not accounting for leap years)
                constexpr double secondsPerYear = 365.25 * 24 * 60 * 60;
                years = static_cast<double>(durationInSeconds) / secondsPerYear;
                
                // Also calculate years based on trading days for comparison
                double tradingDays = static_cast<double>(data.size()) / 390.0; // Assuming 390 minutes per trading day
                double tradingYears = tradingDays / 252.0; // Assuming 252 trading days per year
                
                std::cout << "Backtest Period:   " << years << " calendar years" << std::endl;
                std::cout << "Trading Days:      " << tradingDays << " days" << std::endl;
                std::cout << "Trading Period:    " << tradingYears << " trading years" << std::endl;
            } else {
                // Fallback if dates are somehow incorrect
                std::cout << "WARNING: Date calculation error - first date is after last date!" << std::endl;
                years = static_cast<double>(data.size()) / (252.0 * 390.0); // Assuming 390 minutes per trading day
                std::cout << "Backtest Period:   " << years << " years (estimated from data points)" << std::endl;
            }
        } else {
            // Fallback to simplistic calculation
            years = static_cast<double>(equityCurve_.size()) / 252.0;
            std::cout << "Backtest Period:   " << years << " years (estimated from equity curve)" << std::endl;
        }
          // Calculate annualized return
        double annualizedReturn = 0.0;
        if (years > 0) {
            // Convert total return to annualized using CAGR formula
            annualizedReturn = std::pow(1.0 + totalReturn_, 1.0 / years) - 1.0;
            std::cout << "Annualized Return: " << (annualizedReturn * 100) << "%" << std::endl;
            
            // Double-check with a different calculation to verify
            double startValue = initialCash_;
            double endValue = finalCash_;
            double alternativeCAGR = std::pow(endValue / startValue, 1.0 / years) - 1.0;
            std::cout << "CAGR Check:        " << (alternativeCAGR * 100) << "%" << std::endl;
        }
        
        // Calculate returns - depends on data frequency, we'll detect daily returns
        if (equityCurve_.size() > 1) {
            // For intraday data, we should group returns by day for volatility calculation
            std::map<std::string, double> dailyEquity;
            
            if (!data.empty()) {
                // Group equity curve by day
                for (size_t i = 0; i < std::min(data.size(), equityCurve_.size()); ++i) {
                    auto timePoint = data[i].getDateTime();
                    auto tt = std::chrono::system_clock::to_time_t(timePoint);
                    std::tm localTime = {};
                    
                    #ifdef _WIN32
                    localtime_s(&localTime, &tt);
                    #else
                    localtime_r(&tt, &localTime);
                    #endif
                    
                    // Format date as YYYY-MM-DD
                    char dateStr[11];
                    std::strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", &localTime);
                    
                    // Store the last equity value for each day
                    dailyEquity[dateStr] = equityCurve_[i];
                }
            }
            
            std::vector<double> dailyReturns;
            
            // If we successfully grouped by day
            if (dailyEquity.size() > 1) {
                auto it = dailyEquity.begin();
                auto prevValue = it->second;
                ++it;
                
                for (; it != dailyEquity.end(); ++it) {
                    dailyReturns.push_back(it->second / prevValue - 1.0);
                    prevValue = it->second;
                }
            } else {
                // Fallback to raw returns if grouping failed
                for (size_t i = 1; i < equityCurve_.size(); ++i) {
                    dailyReturns.push_back(equityCurve_[i] / equityCurve_[i-1] - 1.0);
                }
            }
              // Calculate mean
            double mean = std::accumulate(dailyReturns.begin(), dailyReturns.end(), 0.0) / dailyReturns.size();
            
            // Calculate variance
            double variance = 0.0;
            for (const double& ret : dailyReturns) {
                variance += std::pow(ret - mean, 2);
            }
            variance /= dailyReturns.size();
            
            // Standard deviation (daily volatility)
            double dailyVolatility = std::sqrt(variance);
            
            // Annualized volatility (assuming 252 trading days per year)
            double annualizedVolatility = dailyVolatility * std::sqrt(252.0);
            
            std::cout << "Daily Volatility: " << (dailyVolatility * 100) << "%" << std::endl;
            std::cout << "Ann. Volatility:  " << (annualizedVolatility * 100) << "%" << std::endl;
            
            // Sharpe ratio (assuming risk-free rate of 0% for simplicity)
            if (annualizedVolatility > 0) {
                double sharpeRatio = annualizedReturn / annualizedVolatility;
                std::cout << "Sharpe Ratio:     " << sharpeRatio << std::endl;
                
                // Calculate other common performance metrics
                
                // Sortino ratio (downside volatility)
                std::vector<double> negativeReturns;
                for (const auto& ret : dailyReturns) {
                    if (ret < 0) {
                        negativeReturns.push_back(ret);
                    }
                }
                
                if (!negativeReturns.empty()) {
                    double downsideVariance = 0.0;
                    for (const double& ret : negativeReturns) {
                        downsideVariance += ret * ret;  // Squared negative returns
                    }
                    downsideVariance /= negativeReturns.size();
                    
                    double downsideVolatility = std::sqrt(downsideVariance) * std::sqrt(252.0);
                    if (downsideVolatility > 0) {
                        double sortinoRatio = annualizedReturn / downsideVolatility;
                        std::cout << "Sortino Ratio:    " << sortinoRatio << std::endl;
                    }
                }
                
                // Calculate max drawdown duration
                if (!equityCurve_.empty()) {
                    size_t maxDDDuration = 0;
                    size_t currentDDDuration = 0;
                    double peak = equityCurve_[0];
                    
                    for (const auto& value : equityCurve_) {
                        if (value >= peak) {
                            peak = value;
                            currentDDDuration = 0;
                        } else {
                            currentDDDuration++;
                            if (currentDDDuration > maxDDDuration) {
                                maxDDDuration = currentDDDuration;
                            }
                        }
                    }
                    
                    std::cout << "Max DD Duration:  " << maxDDDuration << " periods" << std::endl;
                }
            }
        }
    }
    
    std::cout << "==================================" << std::endl;
}

} // namespace AlgoEdge
