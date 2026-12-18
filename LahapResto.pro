QT += widgets
CONFIG += c++17
TARGET = LahapResto
TEMPLATE = app
INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/core/Restaurant.cpp \
    src/core/SearchIndex.cpp \
    src/core/CityGraph.cpp \
    src/ds/Graph.cpp \
    src/ui/Theme.cpp \
    src/ui/RestaurantDelegate.cpp \
    src/ui/MapWidget.cpp \
    src/ui/MainWindow.cpp

HEADERS += \
    src/core/Restaurant.h \
    src/core/SearchIndex.h \
    src/core/CityGraph.h \
    src/core/Sorting.h \
    src/ds/QuickSort.h \
    src/ds/BinarySearch.h \
    src/ds/Stack.h \
    src/ds/Queue.h \
    src/ds/PriorityQueue.h \
    src/ds/BinarySearchTree.h \
    src/ds/Graph.h \
    src/ui/Theme.h \
    src/ui/RestaurantDelegate.h \
    src/ui/MapWidget.h \
    src/ui/MainWindow.h

RESOURCES += resources/resources.qrc
