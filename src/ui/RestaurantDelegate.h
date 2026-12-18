#pragma once

#include "core/CityGraph.h"
#include "core/Restaurant.h"
#include "core/Sorting.h"

#include <QStyledItemDelegate>

// Paints a restaurant card (illustration, name, cuisine, price, rating,
// route distance, ETA and promo badge) for the results list.
class RestaurantDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    static constexpr int RestaurantRole = Qt::UserRole + 1;

    RestaurantDelegate(const QVector<Restaurant>& restaurants, const CityGraph& city, QObject* parent = nullptr);

    void setSortKey(SortKey key) { m_sortKey = key; }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    const QVector<Restaurant>& m_restaurants;
    const CityGraph& m_city;
    SortKey m_sortKey = SortKey::Name;
};
