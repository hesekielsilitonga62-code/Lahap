#pragma once

#include "core/CityGraph.h"
#include "core/Restaurant.h"
#include "core/SearchIndex.h"
#include "core/Sorting.h"
#include "ds/BinarySearchTree.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

#include <QHash>
#include <QMainWindow>
#include <QTime>
#include <QVector>

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTabWidget;
class QTreeWidget;
class QTreeWidgetItem;
class MapWidget;
class RestaurantDelegate;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    struct Order {
        int number;
        int restaurant;
        QTime placedAt;
    };

    QWidget* buildSidePanel();
    QWidget* buildRoutePage();
    QWidget* buildHistoryPage();
    QWidget* buildQueuePage();
    QWidget* buildHeapPage();
    QWidget* buildTreePage();
    void buildPriceTree();
    QTreeWidgetItem* addTreeNode(const ds::BinarySearchTree<int, int>::Node* node, const QString& side);

    void refresh();
    void select(int restaurant, bool recordHistory = true);
    void syncListSelection();
    void updateSortButtons();

    void updateRoutePage();
    void updateHistoryPage();
    void updateQueuePage();
    void updateHeapPage();
    void updateTreePage();

    void goBack();
    void enqueueOrder(int restaurant);
    void processNextOrder();

    const QVector<Restaurant>& m_restaurants;
    CityGraph m_city;
    SearchIndex m_index;
    ds::BinarySearchTree<int, int> m_priceTree; // key: price, value: restaurant index
    ds::Stack<int> m_history;
    ds::Queue<Order> m_orders;
    int m_nextOrderNumber = 1;

    QString m_query;
    QString m_category = QStringLiteral("Semua");
    int m_priceFilter = 0;
    SortKey m_sortKey = SortKey::Name;
    SortDir m_sortDir = SortDir::Asc;
    QVector<int> m_results;
    int m_selected = -1;
    bool m_navigating = false;
    bool m_syncing = false;

    // Side panel
    QLineEdit* m_search = nullptr;
    QComboBox* m_priceCombo = nullptr;
    QButtonGroup* m_fieldGroup = nullptr;
    QPushButton* m_dirAsc = nullptr;
    QPushButton* m_dirDesc = nullptr;
    QLabel* m_resultSummary = nullptr;
    QLabel* m_searchInfo = nullptr;
    QListWidget* m_list = nullptr;
    RestaurantDelegate* m_delegate = nullptr;

    MapWidget* m_map = nullptr;
    QTabWidget* m_tabs = nullptr;

    // Graph page
    QLabel* m_routeSummary = nullptr;
    QListWidget* m_routeSteps = nullptr;
    // Stack page
    QListWidget* m_historyList = nullptr;
    QLabel* m_historyInfo = nullptr;
    QPushButton* m_backButton = nullptr;
    QPushButton* m_clearHistoryButton = nullptr;
    // Queue page
    QListWidget* m_queueList = nullptr;
    QLabel* m_queueInfo = nullptr;
    QPushButton* m_enqueueButton = nullptr;
    QPushButton* m_dequeueButton = nullptr;
    // Heap page
    QComboBox* m_heapMode = nullptr;
    QListWidget* m_heapList = nullptr;
    QLabel* m_heapInfo = nullptr;
    // Tree page
    QTreeWidget* m_tree = nullptr;
    QLabel* m_treeInfo = nullptr;
    QHash<int, QTreeWidgetItem*> m_treeItems;
};
