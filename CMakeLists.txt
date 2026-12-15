cmake_minimum_required(VERSION 3.20)
project(GraphAlgorithms LANGUAGES CXX)

option(GRAPH_BUILD_GUI "Build the Qt editor" OFF)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(graph_core STATIC
    src/core/Coloring.cpp
    src/core/DijkstraFrontier.cpp
    src/core/ShortestPaths.cpp
    src/core/ShortestPathsSearch.cpp
    src/core/VertexQueue.cpp
)
target_include_directories(graph_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(graph_core SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cfs_rbt")
target_compile_features(graph_core PUBLIC cxx_std_23)

include(CTest)
if(BUILD_TESTING)
    add_executable(graph_tests tests/graph_tests_main.cpp)
    target_include_directories(graph_tests PRIVATE src/core)
    target_include_directories(graph_tests SYSTEM PRIVATE third_party/cfs_rbt)
    target_link_libraries(graph_tests PRIVATE graph_core)
    add_test(NAME graph_core COMMAND graph_tests)
endif()

if(GRAPH_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    qt_add_executable(graph_app
        src/gui/main.cpp
        src/gui/DemoGraphs.cpp
        src/gui/GraphController.cpp
        src/gui/GraphDocument.cpp
        src/gui/GraphItems.cpp
        src/gui/GraphScene.cpp
        src/gui/GraphView.cpp
        src/gui/MainWindow.cpp
    )
    set_target_properties(graph_app PROPERTIES WIN32_EXECUTABLE TRUE)
    target_link_libraries(graph_app PRIVATE graph_core Qt6::Widgets)
    if(MSVC)
        target_compile_options(graph_app PRIVATE /utf-8)
    endif()
endif()
