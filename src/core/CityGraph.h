#pragma once

#include "core/Restaurant.h"
#include "ds/Graph.h"

#include <QString>
#include <QStringList>

#include <vector>

// Road network of the illustrated neighbourhood. Junctions form a 5x7 grid of
// streets (plus two diagonal avenues). The user's location and every
// restaurant join the nearest street through a drop-off node projected onto
// that street, so routes follow the drawn roads. Shortest routes from the
// user are computed once with Dijkstra and reused for distance sorting.
class CityGraph {
public:
    static constexpr int kRows = 5;
    static constexpr int kCols = 7;
    static constexpr double kMetersPerUnit = 5.0;

    struct Road {
        int a;
        int b;
        bool major;
        int street;
    };

    struct Step {
        QString text;
        double meters;
    };

    explicit CityGraph(const QVector<Restaurant>& restaurants);

    const ds::Graph& graph() const { return m_graph; }
    const std::vector<Road>& roads() const { return m_roads; }
    int junction(int row, int col) const { return row * kCols + col; }
    int junctionCount() const { return kRows * kCols; }
    int userNode() const { return m_userNode; }
    int restaurantNode(int restaurant) const { return m_restaurantNodes[restaurant]; }

    QString streetName(int street) const;
    QString nodeName(int node) const;

    double routeMeters(int restaurant) const;
    std::vector<int> routeNodes(int restaurant) const;
    std::vector<Step> routeSteps(int restaurant) const;
    int junctionsOnRoute(int restaurant) const;

private:
    int addPlace(const QPointF& pos, const QString& name, const QString& dropOffName);

    const QVector<Restaurant>& m_restaurants;
    ds::Graph m_graph;
    std::vector<Road> m_roads;
    QStringList m_streets;
    QStringList m_nodeNames;
    int m_userNode = -1;
    int m_accessStreet = -1;
    std::vector<int> m_restaurantNodes;
    ds::Graph::ShortestPaths m_fromUser;
};
