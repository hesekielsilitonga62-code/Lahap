#pragma once

#include <QPointF>

#include <vector>

namespace ds {

// Undirected weighted graph stored as adjacency lists. Edge weights are the
// Euclidean distance between node positions. Shortest paths use Dijkstra's
// algorithm driven by the min-heap PriorityQueue.
class Graph {
public:
    struct Edge {
        int to;
        double weight;
        int label; // free-form tag, e.g. the street an edge belongs to
    };

    struct ShortestPaths {
        int source = -1;
        std::vector<double> dist;
        std::vector<int> prev;
        std::vector<int> prevLabel;
    };

    int addNode(const QPointF& pos, bool passable = true);
    void addEdge(int a, int b, int label = -1);

    int nodeCount() const { return static_cast<int>(m_pos.size()); }
    int edgeCount() const { return m_edgeCount; }
    const QPointF& position(int node) const { return m_pos[node]; }
    bool isPassable(int node) const { return m_passable[node]; }
    const std::vector<Edge>& neighbors(int node) const { return m_adj[node]; }

    // Non-passable nodes (e.g. restaurants) can be reached but are never used
    // as a shortcut in the middle of a route.
    ShortestPaths dijkstra(int source) const;
    static std::vector<int> pathTo(const ShortestPaths& sp, int target);

private:
    std::vector<QPointF> m_pos;
    std::vector<bool> m_passable;
    std::vector<std::vector<Edge>> m_adj;
    int m_edgeCount = 0;
};

} // namespace ds
