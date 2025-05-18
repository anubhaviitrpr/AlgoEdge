/**
 * @file simple_strategy.cpp
 * @brief Demonstrates the usage of AlgoEdge with a simple strategy
 */

#include "AlgoEdge/core/anubhav.h"
#include "AlgoEdge/strategy/simple_strategy.h"
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    // Check if a CSV file was provided
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <csv_file>" << std::endl;
        std::cerr << "Example: " << argv[0] << " ohlcv_data.csv" << std::endl;
        return 1;
    }
    
    std::string csvFile = argv[1];
    
    try {
        // Create the backtesting engine
        AlgoEdge::Anubhav anubhav;
        
        // Add data feed
        anubhav.addData(csvFile, true);  // true = CSV has header
        
        // Create and add strategy
        auto strategy = std::make_shared<AlgoEdge::SimpleStrategy>(50, 200);  // 10-day short MA, 30-day long MA
        anubhav.addStrategy(strategy);
        
        // Run the backtest
        std::cout << "Starting backtest..." << std::endl;
        if (anubhav.run()) {
            // Print results
            anubhav.printResults();
        } else {
            std::cerr << "Backtest failed." << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
