#pragma once

#include <cassert>
#include <utility>
#include <vector>

namespace ds {

// Binary heap priority queue. `HigherPriority(a, b)` returns true when `a`
// should leave the queue before `b`:
//   - `a.key < b.key` gives a min-heap
//   - `a.key > b.key` gives a max-heap
template <typename T, typename HigherPriority>
class PriorityQueue {
public:
    explicit PriorityQueue(HigherPriority cmp = HigherPriority()) : m_cmp(cmp) {}

    void push(const T& value)
    {
        m_heap.push_back(value);
        siftUp(static_cast<int>(m_heap.size()) - 1);
    }

    T pop()
    {
        assert(!empty());
        T top = std::move(m_heap.front());
        m_heap.front() = std::move(m_heap.back());
        m_heap.pop_back();
        if (!m_heap.empty()) siftDown(0);
        return top;
    }

    const T& top() const
    {
        assert(!empty());
        return m_heap.front();
    }

    bool empty() const { return m_heap.empty(); }
    int size() const { return static_cast<int>(m_heap.size()); }

private:
    void siftUp(int i)
    {
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (!m_cmp(m_heap[i], m_heap[parent])) break;
            std::swap(m_heap[i], m_heap[parent]);
            i = parent;
        }
    }

    void siftDown(int i)
    {
        const int n = static_cast<int>(m_heap.size());
        for (;;) {
            const int l = 2 * i + 1;
            const int r = l + 1;
            int best = i;
            if (l < n && m_cmp(m_heap[l], m_heap[best])) best = l;
            if (r < n && m_cmp(m_heap[r], m_heap[best])) best = r;
            if (best == i) break;
            std::swap(m_heap[i], m_heap[best]);
            i = best;
        }
    }

    std::vector<T> m_heap;
    HigherPriority m_cmp;
};

} // namespace ds
