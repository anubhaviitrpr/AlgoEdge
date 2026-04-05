/**
 * @file simple_strategy.cpp
 * @brief Demonstrates the usage of AlgoEdge with a simple strategy
 */

#include "AlgoEdge/core/backtest_engine.h"
#include "AlgoEdge/strategy/simple_strategy.h"
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <csv_file> [mode]" << std::endl;
        std::cerr << "mode: batch (default) | threaded" << std::endl;
        return 1;
    }
    
    std::string csvFile = argv[1];
    bool useThreading = (argc >= 3 && std::string(argv[2]) == "threaded");
    
    try {
        AlgoEdge::BacktestEngine engine;
        
        engine.enableThreading(useThreading);
        engine.setBufferSize(1000);
        engine.addData(csvFile, true);
        
        auto strategy = std::make_shared<AlgoEdge::SimpleStrategy>(10, 30);
        engine.addStrategy(strategy);
        
        std::cout << "Starting backtest..." << std::endl;
        if (engine.run()) {
            engine.printResults();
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
