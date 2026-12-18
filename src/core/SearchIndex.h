#pragma once

#include "core/Restaurant.h"

#include <QString>
#include <QVector>

#include <vector>

// Keyword index over restaurant names and cuisines. Every word is stored as a
// (keyword, restaurant) entry, the entries are ordered with quick sort and
// queries use binary search (lower bound) to find all keywords starting with
// each query word. Multi-word queries return restaurants matching every word.
class SearchIndex {
public:
    struct Entry {
        QString keyword;
        int restaurant;
    };

    void build(const QVector<Restaurant>& restaurants);
    QVector<int> search(const QString& query) const;

    int entryCount() const { return static_cast<int>(m_entries.size()); }
    int lastSteps() const { return m_lastSteps; }

    static QStringList tokenize(const QString& text);

private:
    std::vector<Entry> m_entries;
    int m_restaurantCount = 0;
    mutable int m_lastSteps = 0;
};
