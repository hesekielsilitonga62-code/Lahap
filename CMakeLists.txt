cmake_minimum_required(VERSION 3.16)
project(LahapResto VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(CORE_SOURCES
    src/core/Restaurant.h
    src/core/Restaurant.cpp
    src/core/SearchIndex.h
    src/core/SearchIndex.cpp
    src/core/CityGraph.h
    src/core/CityGraph.cpp
    src/core/Sorting.h
    src/ds/QuickSort.h
    src/ds/BinarySearch.h
    src/ds/Stack.h
    src/ds/Queue.h
    src/ds/PriorityQueue.h
    src/ds/BinarySearchTree.h
    src/ds/Graph.h
    src/ds/Graph.cpp
)

add_executable(LahapResto
    src/main.cpp
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/RestaurantDelegate.h
    src/ui/RestaurantDelegate.cpp
    src/ui/MapWidget.h
    src/ui/MapWidget.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    resources/resources.qrc
    ${CORE_SOURCES}
)
target_include_directories(LahapResto PRIVATE src)
target_link_libraries(LahapResto PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
set_target_properties(LahapResto PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)

option(LAHAP_BUILD_TESTS "Build the console data-structure tests" ON)
if(LAHAP_BUILD_TESTS)
    enable_testing()
    add_executable(ds_tests tests/test_ds.cpp ${CORE_SOURCES})
    target_include_directories(ds_tests PRIVATE src)
    target_link_libraries(ds_tests PRIVATE Qt${QT_VERSION_MAJOR}::Core)
    add_test(NAME ds_tests COMMAND ds_tests)
endif()
