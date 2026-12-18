#include "core/CityGraph.h"

#include "ds/QuickSort.h"

#include <cmath>

namespace {

// Slightly irregular grid so the map reads as a real neighbourhood.
const QPointF kJunctions[CityGraph::kRows][CityGraph::kCols] = {
    {{40, 62}, {162, 55}, {283, 66}, {395, 58}, {508, 64}, {630, 52}, {762, 60}},
    {{38, 178}, {158, 186}, {278, 176}, {398, 182}, {514, 174}, {622, 188}, {758, 180}},
    {{42, 304}, {165, 296}, {285, 308}, {395, 300}, {505, 306}, {628, 296}, {760, 302}},
    {{40, 418}, {160, 426}, {280, 416}, {395, 422}, {512, 414}, {625, 424}, {762, 418}},
    {{38, 548}, {163, 540}, {282, 550}, {398, 544}, {508, 552}, {632, 542}, {758, 548}},
};

const char* const kRowStreets[CityGraph::kRows] = {
    "Jl. Suryo", "Jl. Wolter Monginsidi", "Jl. Sudirman", "Jl. Wijaya", "Jl. Panglima Polim",
};
const char* const kColStreets[CityGraph::kCols] = {
    "Jl. Benda", "Jl. Gunawarman", "Jl. Senayan", "Jl. Senopati", "Jl. Kemang Raya", "Jl. Bangka", "Jl. Ampera",
};

QString shortStreet(const QString& s)
{
    return s.startsWith(QStringLiteral("Jl. ")) ? s.mid(4) : s;
}

} // namespace

CityGraph::CityGraph(const QVector<Restaurant>& restaurants) : m_restaurants(restaurants)
{
    for (const char* s : kRowStreets) m_streets << QString::fromUtf8(s);
    for (const char* s : kColStreets) m_streets << QString::fromUtf8(s);
    const int diagSouthWest = m_streets.size();
    m_streets << QStringLiteral("Jl. Hang Lekir");
    const int diagNorthEast = m_streets.size();
    m_streets << QStringLiteral("Jl. Bumi");
    m_accessStreet = m_streets.size();
    m_streets << QStringLiteral("jalan masuk");

    for (int r = 0; r < kRows; ++r)
        for (int c = 0; c < kCols; ++c) {
            m_graph.addNode(kJunctions[r][c], true);
            m_nodeNames << QStringLiteral("Simpang %1 / %2")
                               .arg(shortStreet(QString::fromUtf8(kColStreets[c])),
                                    shortStreet(QString::fromUtf8(kRowStreets[r])));
        }

    auto road = [&](int a, int b, bool major, int street) {
        m_graph.addEdge(a, b, street);
        m_roads.push_back({a, b, major, street});
    };

    // Horizontal streets (some blocks are closed for parks and the river).
    for (int r = 0; r < kRows; ++r)
        for (int c = 0; c + 1 < kCols; ++c) {
            if ((r == 1 && c == 2) || (r == 3 && c == 5)) continue;
            road(junction(r, c), junction(r, c + 1), r == 2, r);
        }
    // Vertical streets.
    for (int c = 0; c < kCols; ++c)
        for (int r = 0; r + 1 < kRows; ++r) {
            if ((c == 1 && r == 3) || (c == 5 && r == 0)) continue;
            road(junction(r, c), junction(r + 1, c), c == 3, kRows + c);
        }
    // Diagonal avenues through the central roundabout.
    road(junction(4, 1), junction(3, 2), true, diagSouthWest);
    road(junction(3, 2), junction(2, 3), true, diagSouthWest);
    road(junction(2, 3), junction(1, 4), true, diagNorthEast);
    road(junction(1, 4), junction(0, 5), true, diagNorthEast);

    m_userNode = addPlace(userLocation(), QStringLiteral("Lokasi Anda"), QString());
    for (const Restaurant& r : m_restaurants)
        m_restaurantNodes.push_back(addPlace(r.pos(), r.name, QStringLiteral("depan %1").arg(r.name)));

    m_fromUser = m_graph.dijkstra(m_userNode);
}

int CityGraph::addPlace(const QPointF& pos, const QString& name, const QString& dropOffName)
{
    // Find the closest point on any street segment.
    int bestRoad = -1;
    double bestDist = 0;
    QPointF bestPoint;
    for (int i = 0; i < static_cast<int>(m_roads.size()); ++i) {
        const QPointF a = m_graph.position(m_roads[i].a);
        const QPointF b = m_graph.position(m_roads[i].b);
        const QPointF ab = b - a;
        const double len2 = QPointF::dotProduct(ab, ab);
        const double t = len2 > 0 ? qBound(0.0, QPointF::dotProduct(pos - a, ab) / len2, 1.0) : 0.0;
        const QPointF proj = a + ab * t;
        const QPointF d = pos - proj;
        const double dist = std::hypot(d.x(), d.y());
        if (bestRoad < 0 || dist < bestDist) {
            bestRoad = i;
            bestDist = dist;
            bestPoint = proj;
        }
    }

    const Road& road = m_roads[bestRoad];
    const int dropOff = m_graph.addNode(bestPoint, true);
    m_nodeNames << (dropOffName.isEmpty() ? m_streets[road.street] : dropOffName);
    m_graph.addEdge(dropOff, road.a, road.street);
    m_graph.addEdge(dropOff, road.b, road.street);

    const int place = m_graph.addNode(pos, false);
    m_nodeNames << name;
    m_graph.addEdge(place, dropOff, m_accessStreet);
    return place;
}

QString CityGraph::streetName(int street) const
{
    return street >= 0 && street < m_streets.size() ? m_streets[street] : QString();
}

QString CityGraph::nodeName(int node) const
{
    return node >= 0 && node < m_nodeNames.size() ? m_nodeNames[node] : QString();
}

double CityGraph::routeMeters(int restaurant) const
{
    return m_fromUser.dist[restaurantNode(restaurant)] * kMetersPerUnit;
}

std::vector<int> CityGraph::routeNodes(int restaurant) const
{
    return ds::Graph::pathTo(m_fromUser, restaurantNode(restaurant));
}

int CityGraph::junctionsOnRoute(int restaurant) const
{
    int n = 0;
    for (int node : routeNodes(restaurant))
        if (node < junctionCount()) ++n;
    return n;
}

std::vector<CityGraph::Step> CityGraph::routeSteps(int restaurant) const
{
    std::vector<Step> steps;
    const std::vector<int> path = routeNodes(restaurant);
    if (path.empty()) return steps;

    steps.push_back({QStringLiteral("Berangkat dari Lokasi Anda"), 0});

    // Merge consecutive edges on the same street into a single instruction.
    size_t i = 1;
    while (i < path.size()) {
        const int street = m_fromUser.prevLabel[path[i]];
        double length = 0;
        size_t j = i;
        while (j < path.size() && m_fromUser.prevLabel[path[j]] == street) {
            length += m_fromUser.dist[path[j]] - m_fromUser.dist[path[j - 1]];
            ++j;
        }
        const int end = path[j - 1];
        QString text;
        if (street != m_accessStreet)
            text = QStringLiteral("Ikuti %1 sampai %2").arg(streetName(street), nodeName(end));
        else if (i == 1)
            text = QStringLiteral("Keluar ke %1").arg(nodeName(end));
        else
            text = QStringLiteral("Masuk ke %1").arg(nodeName(end));
        steps.push_back({text, length * kMetersPerUnit});
        i = j;
    }

    steps.push_back({QStringLiteral("Tiba di %1").arg(m_restaurants[restaurant].name), 0});
    return steps;
}
