cmake_minimum_required(VERSION 3.20)
project(sentinel-stack VERSION 2.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-O3 -Wall -Wextra -pthread)

find_library(SENTINELFS_LIB NAMES sentinelfs PATHS /usr/local/lib REQUIRED)
find_package(SentinelCenturyPillars QUIET PATHS /usr/local/lib/cmake/SentinelCenturyPillars)

add_executable(aryo
    src/aryo.cpp
)

target_include_directories(aryo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    /usr/local/include
)

target_link_libraries(aryo PRIVATE
    ${SENTINELFS_LIB}
    pthread
)

if(SentinelCenturyPillars_FOUND)
    target_link_libraries(aryo PRIVATE SentinelCenturyPillars::sentinel_century_pillars)
    target_compile_definitions(aryo PRIVATE SENTINEL_HAS_CENTURY_PILLARS=1)
    message(STATUS "[sentinel-stack] Linked SentinelCenturyPillars SDK (100 Pillars + 15 Frontier Contracts)")
endif()

install(TARGETS aryo DESTINATION /usr/local/bin)