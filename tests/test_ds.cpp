// Console checks for the data structures and algorithms used by the app.
// Build target: ds_tests (see CMakeLists.txt).

#include "core/CityGraph.h"
#include "core/Restaurant.h"
#include "core/SearchIndex.h"
#include "ds/BinarySearch.h"
#include "ds/BinarySearchTree.h"
#include "ds/Graph.h"
#include "ds/PriorityQueue.h"
#include "ds/Queue.h"
#include "ds/QuickSort.h"
#include "ds/Stack.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

static int failures = 0;

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);                                               \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

static void testQuickSort()
{
    std::srand(7);
    for (int round = 0; round < 50; ++round) {
        std::vector<int> v(std::rand() % 200);
        for (int& x : v) x = std::rand() % 50; // many duplicates
        ds::quickSort(v, [](int a, int b) { return a < b; });
        for (size_t i = 1; i < v.size(); ++i) CHECK(v[i - 1] <= v[i]);
    }
    std::vector<int> desc = {3, 9, 1, 7, 5};
    ds::quickSort(desc, [](int a, int b) { return a > b; });
    CHECK((desc == std::vector<int>{9, 7, 5, 3, 1}));
}

static void testBinarySearch()
{
    const std::vector<int> v = {1, 3, 3, 5, 8, 13};
    auto lt = [](int e, int k) { return e < k; };
    auto klt = [](int k, int e) { return k < e; };
    CHECK(ds::lowerBound(v, 3, lt) == 1);
    CHECK(ds::lowerBound(v, 4, lt) == 3);
    CHECK(ds::lowerBound(v, 99, lt) == 6);
    CHECK(ds::binarySearch(v, 8, lt, klt) == 4);
    CHECK(ds::binarySearch(v, 2, lt, klt) == -1);
}

static void testStackQueue()
{
    ds::Stack<int> s;
    for (int i = 1; i <= 3; ++i) s.push(i);
    CHECK(s.size() == 3 && s.top() == 3);
    CHECK(s.pop() == 3 && s.pop() == 2 && s.pop() == 1 && s.empty());

    ds::Queue<int> q;
    for (int i = 1; i <= 3; ++i) q.enqueue(i);
    CHECK(q.size() == 3 && q.front() == 1);
    CHECK(q.dequeue() == 1 && q.dequeue() == 2);
    q.enqueue(4);
    CHECK(q.dequeue() == 3 && q.dequeue() == 4 && q.empty());
}

static void testHeap()
{
    ds::PriorityQueue<int, bool (*)(const int&, const int&)> minHeap(
        [](const int& a, const int& b) { return a < b; });
    for (int x : {5, 1, 9, 3, 7, 1}) minHeap.push(x);
    int last = -1;
    while (!minHeap.empty()) {
        const int x = minHeap.pop();
        CHECK(x >= last);
        last = x;
    }
}

static void testBst()
{
    ds::BinarySearchTree<int, int> t;
    for (int x : {50, 30, 70, 20, 40, 60, 80, 40}) t.insert(x, x * 10);
    CHECK(t.size() == 8);
    std::vector<int> keys;
    t.rangeQuery(35, 65, [&](int k, int) { keys.push_back(k); });
    CHECK((keys == std::vector<int>{40, 40, 50, 60}));
    CHECK(t.height() == 4);
}

static void testGraph()
{
    ds::Graph g;
    const int a = g.addNode({0, 0});
    const int b = g.addNode({3, 4});
    const int c = g.addNode({6, 0});
    const int d = g.addNode({3, -1}, false); // shortcut that must not be traversed
    g.addEdge(a, b);
    g.addEdge(b, c);
    g.addEdge(a, d);
    g.addEdge(d, c);
    const auto sp = g.dijkstra(a);
    CHECK(std::abs(sp.dist[c] - 10.0) < 1e-9);
    CHECK((ds::Graph::pathTo(sp, c) == std::vector<int>{a, b, c}));
}

static void testAppData()
{
    const QVector<Restaurant>& rs = allRestaurants();
    CHECK(rs.size() == 50);

    SearchIndex index;
    index.build(rs);
    const QVector<int> ayam = index.search(QStringLiteral("ayam"));
    CHECK(!ayam.isEmpty());
    for (int i : ayam) CHECK(rs[i].name.contains(QStringLiteral("Ayam"), Qt::CaseInsensitive) ||
                             rs[i].cuisine.contains(QStringLiteral("Ayam"), Qt::CaseInsensitive));
    const QVector<int> bakmi = index.search(QStringLiteral("bakmi ayam"));
    CHECK(bakmi.size() == 1 && rs[bakmi[0]].name == QStringLiteral("Bakmi Ayam Pak Kumis"));
    CHECK(index.search(QStringLiteral("zzz")).isEmpty());
    CHECK(index.search(QString()).size() == 50);

    CityGraph city(rs);
    for (int i = 0; i < rs.size(); ++i) {
        CHECK(std::isfinite(city.routeMeters(i)));
        const auto path = city.routeNodes(i);
        CHECK(path.size() >= 2 && path.front() == city.userNode() && path.back() == city.restaurantNode(i));
        // Intermediate nodes must be passable street nodes, never other restaurants.
        for (size_t k = 1; k + 1 < path.size(); ++k) CHECK(city.graph().isPassable(path[k]));
    }
}

int main()
{
    testQuickSort();
    testBinarySearch();
    testStackQueue();
    testHeap();
    testBst();
    testGraph();
    testAppData();
    if (failures == 0) std::printf("Semua pengujian lulus.\n");
    return failures == 0 ? 0 : 1;
}
