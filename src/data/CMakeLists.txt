set(SOURCES
    csv_datafeed.cpp
    ohlcv_data.cpp
)

add_library(algoedge_data STATIC ${SOURCES})
target_include_directories(algoedge_data PUBLIC ${CMAKE_SOURCE_DIR}/include)
