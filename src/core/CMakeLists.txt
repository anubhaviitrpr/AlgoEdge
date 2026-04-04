set(SOURCES
    backtest_engine.cpp
)

add_library(algoedge_core STATIC ${SOURCES})
target_include_directories(algoedge_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(algoedge_core PUBLIC algoedge_data algoedge_strategy)