#include "core/SearchIndex.h"

#include "ds/BinarySearch.h"
#include "ds/QuickSort.h"

QStringList SearchIndex::tokenize(const QString& text)
{
    QString normalized;
    normalized.reserve(text.size());
    for (const QChar c : text.toLower())
        normalized.append(c.isLetterOrNumber() ? c : QChar(' '));
    return normalized.split(QChar(' '), Qt::SkipEmptyParts);
}

void SearchIndex::build(const QVector<Restaurant>& restaurants)
{
    m_entries.clear();
    m_restaurantCount = restaurants.size();
    for (int i = 0; i < restaurants.size(); ++i) {
        const QStringList words = tokenize(restaurants[i].name + QChar(' ') + restaurants[i].cuisine);
        for (const QString& w : words) m_entries.push_back({w, i});
    }
    ds::quickSort(m_entries, [](const Entry& a, const Entry& b) {
        const int c = QString::compare(a.keyword, b.keyword);
        return c != 0 ? c < 0 : a.restaurant < b.restaurant;
    });
}

QVector<int> SearchIndex::search(const QString& query) const
{
    m_lastSteps = 0;
    const QStringList words = tokenize(query);

    QVector<int> hits(m_restaurantCount, 0);
    for (const QString& word : words) {
        int steps = 0;
        int i = ds::lowerBound(
            m_entries, word, [](const Entry& e, const QString& key) { return QString::compare(e.keyword, key) < 0; },
            &steps);
        m_lastSteps += steps;

        // Entries sharing the prefix are contiguous after the lower bound.
        QVector<bool> seen(m_restaurantCount, false);
        for (; i < static_cast<int>(m_entries.size()) && m_entries[i].keyword.startsWith(word); ++i) {
            const int r = m_entries[i].restaurant;
            if (!seen[r]) {
                seen[r] = true;
                ++hits[r];
            }
        }
    }

    QVector<int> result;
    for (int r = 0; r < m_restaurantCount; ++r)
        if (hits[r] == words.size()) result.append(r);
    return result;
}
