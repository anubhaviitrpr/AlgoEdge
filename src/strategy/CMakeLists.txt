set(SOURCES
    base_strategy.cpp
    simple_strategy.cpp
)

add_library(algoedge_strategy STATIC ${SOURCES})
target_include_directories(algoedge_strategy PUBLIC ${CMAKE_SOURCE_DIR}/include)
