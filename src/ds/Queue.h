#pragma once

#include <cassert>
#include <utility>

namespace ds {

// FIFO queue backed by a singly linked list with head and tail pointers,
// giving O(1) enqueue and dequeue.
template <typename T>
class Queue {
public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { clear(); }

    void enqueue(const T& value)
    {
        Node* node = new Node{value, nullptr};
        if (m_tail)
            m_tail->next = node;
        else
            m_head = node;
        m_tail = node;
        ++m_size;
    }

    T dequeue()
    {
        assert(!empty());
        Node* node = m_head;
        T value = std::move(node->value);
        m_head = node->next;
        if (!m_head) m_tail = nullptr;
        delete node;
        --m_size;
        return value;
    }

    const T& front() const
    {
        assert(!empty());
        return m_head->value;
    }

    bool empty() const { return m_head == nullptr; }
    int size() const { return m_size; }

    void clear()
    {
        while (!empty()) dequeue();
    }

    // Visits elements from front to back.
    template <typename F>
    void forEach(F visit) const
    {
        for (const Node* n = m_head; n; n = n->next) visit(n->value);
    }

private:
    struct Node {
        T value;
        Node* next;
    };
    Node* m_head = nullptr;
    Node* m_tail = nullptr;
    int m_size = 0;
};

} // namespace ds
