#include "ds/Graph.h"

#include "ds/PriorityQueue.h"
#include "ds/Stack.h"

#include <cmath>
#include <limits>

namespace ds {

int Graph::addNode(const QPointF& pos, bool passable)
{
    m_pos.push_back(pos);
    m_passable.push_back(passable);
    m_adj.emplace_back();
    return nodeCount() - 1;
}

void Graph::addEdge(int a, int b, int label)
{
    const QPointF d = m_pos[b] - m_pos[a];
    const double w = std::hypot(d.x(), d.y());
    m_adj[a].push_back({b, w, label});
    m_adj[b].push_back({a, w, label});
    ++m_edgeCount;
}

Graph::ShortestPaths Graph::dijkstra(int source) const
{
    struct Item {
        double dist;
        int node;
    };
    struct Closer {
        bool operator()(const Item& a, const Item& b) const { return a.dist < b.dist; }
    };

    const int n = nodeCount();
    ShortestPaths sp;
    sp.source = source;
    sp.dist.assign(n, std::numeric_limits<double>::infinity());
    sp.prev.assign(n, -1);
    sp.prevLabel.assign(n, -1);
    std::vector<bool> settled(n, false);

    PriorityQueue<Item, Closer> frontier;
    sp.dist[source] = 0;
    frontier.push({0, source});

    while (!frontier.empty()) {
        const Item cur = frontier.pop();
        if (settled[cur.node]) continue;
        settled[cur.node] = true;
        if (cur.node != source && !m_passable[cur.node]) continue;

        for (const Edge& e : m_adj[cur.node]) {
            const double nd = cur.dist + e.weight;
            if (nd < sp.dist[e.to]) {
                sp.dist[e.to] = nd;
                sp.prev[e.to] = cur.node;
                sp.prevLabel[e.to] = e.label;
                frontier.push({nd, e.to});
            }
        }
    }
    return sp;
}

std::vector<int> Graph::pathTo(const ShortestPaths& sp, int target)
{
    std::vector<int> path;
    if (target < 0 || std::isinf(sp.dist[target])) return path;
    // Walk the predecessor chain backwards, then reverse it with a stack.
    Stack<int> reversed;
    for (int v = target; v != -1; v = sp.prev[v]) reversed.push(v);
    while (!reversed.empty()) path.push_back(reversed.pop());
    return path;
}

} // namespace ds
