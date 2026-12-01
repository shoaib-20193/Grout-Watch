#ifndef GROUTWATCH_DS_AVL_TREE_H
#define GROUTWATCH_DS_AVL_TREE_H

#include "DynamicArray.h"
#include <cstddef>

namespace gw {
namespace ds {

/**
 * @brief Self-balancing AVL binary search tree mapping unique keys K to values V.
 * Used in GroutWatch for movie runtime indexing and O(log n + k) range queries.
 */
template <typename K, typename V>
class AVLTree {
public:
    // Constructs an empty AVL tree. Time Complexity: O(1)
    AVLTree();

    // Deep-copies another AVL tree recursively. Time Complexity: O(n)
    AVLTree(const AVLTree& other);

    // Assigns a deep copy of another AVL tree. Time Complexity: O(n + m)
    AVLTree& operator=(const AVLTree& other);

    // Frees all tree nodes recursively. Time Complexity: O(n)
    ~AVLTree();

    // Inserts (key, value) or updates existing key; returns true if new key inserted. Time Complexity: O(log n)
    bool insert(const K& key, const V& value);

    // Removes node with given key if present; returns true if removed. Time Complexity: O(log n)
    bool remove(const K& key);

    // Returns pointer to value for key or nullptr if missing. Time Complexity: O(log n)
    V* find(const K& key);

    // Returns const pointer to value for key or nullptr if missing. Time Complexity: O(log n)
    const V* find(const K& key) const;

    // Checks whether key exists in the tree. Time Complexity: O(log n)
    bool contains(const K& key) const;

    // Collects all values whose keys lie in [minKey, maxKey] in ascending key order. Time Complexity: O(log n + k)
    void rangeQuery(const K& minKey, const K& maxKey, DynamicArray<V>& outValues) const;

    // Collects all keys in sorted ascending order. Time Complexity: O(n)
    void inOrderKeys(DynamicArray<K>& outKeys) const;

    // Collects all values in sorted ascending key order. Time Complexity: O(n)
    void inOrderValues(DynamicArray<V>& outValues) const;

    // Frees all nodes and resets size to 0. Time Complexity: O(n)
    void clear();

    // Returns number of keys stored in the tree. Time Complexity: O(1)
    size_t size() const;

    // Returns height of tree (0 for empty tree). Time Complexity: O(1)
    int height() const;

    // Verifies AVL balance invariant across all nodes (for testing). Time Complexity: O(n)
    bool isBalanced() const;

    // Returns true if tree has no nodes. Time Complexity: O(1)
    bool empty() const;

private:
    struct Node {
        K key;
        V value;
        Node* left;
        Node* right;
        int height;
        Node(const K& k, const V& v)
            : key(k), value(v), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root_;
    size_t size_;

    static int nodeHeight(const Node* node);
    static int balanceFactor(const Node* node);
    static void updateHeight(Node* node);
    static Node* rotateRight(Node* y);
    static Node* rotateLeft(Node* x);
    static Node* rebalance(Node* node);
    static Node* minValueNode(Node* node);

    Node* insertRec(Node* node, const K& key, const V& value, bool& inserted);
    Node* removeRec(Node* node, const K& key, bool& removed);
    static Node* findRec(Node* node, const K& key);
    static void rangeQueryRec(const Node* node, const K& minKey, const K& maxKey, DynamicArray<V>& outValues);
    static void inOrderKeysRec(const Node* node, DynamicArray<K>& outKeys);
    static void inOrderValuesRec(const Node* node, DynamicArray<V>& outValues);
    static bool isBalancedRec(const Node* node, int& outHeight);
    static Node* copyRec(const Node* node);
    static void destroyRec(Node* node);
    void swap(AVLTree& other);
};

} // namespace ds
} // namespace gw

#include "AVLTree.tpp"

#endif // GROUTWATCH_DS_AVL_TREE_H
