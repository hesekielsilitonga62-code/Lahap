#pragma once

#include <algorithm>

namespace ds {

// Unbalanced binary search tree. Equal keys are inserted into the right
// subtree, so duplicates (e.g. two restaurants with the same price) are kept.
template <typename K, typename V>
class BinarySearchTree {
public:
    struct Node {
        K key;
        V value;
        Node* left = nullptr;
        Node* right = nullptr;
    };

    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;
    ~BinarySearchTree() { destroy(m_root); }

    void insert(const K& key, const V& value)
    {
        Node** slot = &m_root;
        while (*slot) slot = (key < (*slot)->key) ? &(*slot)->left : &(*slot)->right;
        *slot = new Node{key, value};
        ++m_size;
    }

    // In-order visit of every node with lo <= key <= hi. Subtrees that cannot
    // contain matching keys are pruned.
    template <typename F>
    void rangeQuery(const K& lo, const K& hi, F visit) const
    {
        range(m_root, lo, hi, visit);
    }

    template <typename F>
    void inOrder(F visit) const
    {
        walk(m_root, visit);
    }

    const Node* root() const { return m_root; }
    int size() const { return m_size; }
    int height() const { return height(m_root); }

private:
    static void destroy(Node* n)
    {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    static int height(const Node* n) { return n ? 1 + std::max(height(n->left), height(n->right)) : 0; }

    template <typename F>
    static void range(const Node* n, const K& lo, const K& hi, F& visit)
    {
        if (!n) return;
        if (lo < n->key) range(n->left, lo, hi, visit);
        if (!(n->key < lo) && !(hi < n->key)) visit(n->key, n->value);
        if (!(hi < n->key)) range(n->right, lo, hi, visit);
    }

    template <typename F>
    static void walk(const Node* n, F& visit)
    {
        if (!n) return;
        walk(n->left, visit);
        visit(n->key, n->value);
        walk(n->right, visit);
    }

    Node* m_root = nullptr;
    int m_size = 0;
};

} // namespace ds
