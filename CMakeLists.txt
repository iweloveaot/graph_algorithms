cmake_minimum_required(VERSION 3.20)
project(GraphAlgorithms LANGUAGES CXX)

option(GRAPH_BUILD_GUI "Build the Qt editor" OFF)
if(GRAPH_BUILD_GUI)
    message(FATAL_ERROR "The Qt editor is not implemented yet. Use GRAPH_BUILD_GUI=OFF.")
endif()

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(graph_core STATIC
    src/core/Coloring.cpp
    src/core/DijkstraFrontier.cpp
    src/core/DynamicArray.cpp
    src/core/Graph.cpp
    src/core/ShortestPaths.cpp
    src/core/VertexQueue.cpp
)
target_include_directories(graph_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(graph_core SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cfs_rbt")
target_compile_features(graph_core PUBLIC cxx_std_23)
