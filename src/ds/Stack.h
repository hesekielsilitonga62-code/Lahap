#pragma once

#include <cassert>
#include <utility>

namespace ds {

// LIFO stack backed by a singly linked list.
template <typename T>
class Stack {
public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    void push(const T& value)
    {
        m_top = new Node{value, m_top};
        ++m_size;
    }

    T pop()
    {
        assert(!empty());
        Node* node = m_top;
        T value = std::move(node->value);
        m_top = node->next;
        delete node;
        --m_size;
        return value;
    }

    const T& top() const
    {
        assert(!empty());
        return m_top->value;
    }

    bool empty() const { return m_top == nullptr; }
    int size() const { return m_size; }

    void clear()
    {
        while (!empty()) pop();
    }

    // Visits elements from the top of the stack to the bottom.
    template <typename F>
    void forEach(F visit) const
    {
        for (const Node* n = m_top; n; n = n->next) visit(n->value);
    }

private:
    struct Node {
        T value;
        Node* next;
    };
    Node* m_top = nullptr;
    int m_size = 0;
};

} // namespace ds
