#ifndef GROUTWATCH_DS_AVL_TREE_TPP
#define GROUTWATCH_DS_AVL_TREE_TPP

namespace gw {
namespace ds {

template <typename K, typename V>
AVLTree<K, V>::AVLTree() : root_(nullptr), size_(0) {}

template <typename K, typename V>
AVLTree<K, V>::AVLTree(const AVLTree& other)
    : root_(copyRec(other.root_)), size_(other.size_) {}

template <typename K, typename V>
AVLTree<K, V>& AVLTree<K, V>::operator=(const AVLTree& other) {
    if (this == &other) {
        return *this;
    }
    AVLTree<K, V> copy(other);
    swap(copy);
    return *this;
}

template <typename K, typename V>
AVLTree<K, V>::~AVLTree() {
    clear();
}

template <typename K, typename V>
int AVLTree<K, V>::nodeHeight(const Node* node) {
    return (node == nullptr) ? 0 : node->height;
}

template <typename K, typename V>
int AVLTree<K, V>::balanceFactor(const Node* node) {
    if (node == nullptr) {
        return 0;
    }
    return nodeHeight(node->left) - nodeHeight(node->right);
}

template <typename K, typename V>
void AVLTree<K, V>::updateHeight(Node* node) {
    int lh = nodeHeight(node->left);
    int rh = nodeHeight(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::rotateRight(Node* y) {
    Node* x = y->left;
    Node* t2 = x->right;
    x->right = y;
    y->left = t2;
    updateHeight(y);
    updateHeight(x);
    return x;
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::rotateLeft(Node* x) {
    Node* y = x->right;
    Node* t2 = y->left;
    y->left = x;
    x->right = t2;
    updateHeight(x);
    updateHeight(y);
    return y;
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::rebalance(Node* node) {
    updateHeight(node);
    int bf = balanceFactor(node);

    // Left-heavy
    if (bf > 1) {
        if (balanceFactor(node->left) < 0) {
            node->left = rotateLeft(node->left); // LR case
        }
        return rotateRight(node); // LL case
    }
    // Right-heavy
    if (bf < -1) {
        if (balanceFactor(node->right) > 0) {
            node->right = rotateRight(node->right); // RL case
        }
        return rotateLeft(node); // RR case
    }
    return node;
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::minValueNode(Node* node) {
    Node* cur = node;
    while (cur != nullptr && cur->left != nullptr) {
        cur = cur->left;
    }
    return cur;
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::insertRec(Node* node, const K& key, const V& value, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        ++size_;
        return new Node(key, value);
    }
    if (key < node->key) {
        node->left = insertRec(node->left, key, value, inserted);
    } else if (node->key < key) {
        node->right = insertRec(node->right, key, value, inserted);
    } else {
        node->value = value;
        inserted = false;
        return node;
    }
    return rebalance(node);
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::removeRec(Node* node, const K& key, bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }
    if (key < node->key) {
        node->left = removeRec(node->left, key, removed);
    } else if (node->key < key) {
        node->right = removeRec(node->right, key, removed);
    } else {
        removed = true;
        if (node->left == nullptr || node->right == nullptr) {
            Node* child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            --size_;
            return child;
        }
        // Two children: replace with in-order successor (minimum of right subtree)
        Node* succ = minValueNode(node->right);
        node->key = succ->key;
        node->value = succ->value;
        bool dummy = false;
        node->right = removeRec(node->right, succ->key, dummy);
    }
    return rebalance(node);
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::findRec(Node* node, const K& key) {
    if (node == nullptr) {
        return nullptr;
    }
    if (key < node->key) {
        return findRec(node->left, key);
    }
    if (node->key < key) {
        return findRec(node->right, key);
    }
    return node;
}

template <typename K, typename V>
void AVLTree<K, V>::rangeQueryRec(const Node* node, const K& minKey, const K& maxKey, DynamicArray<V>& outValues) {
    if (node == nullptr) {
        return;
    }
    if (minKey < node->key) {
        rangeQueryRec(node->left, minKey, maxKey, outValues);
    }
    if (!(node->key < minKey) && !(maxKey < node->key)) {
        outValues.pushBack(node->value);
    }
    if (node->key < maxKey) {
        rangeQueryRec(node->right, minKey, maxKey, outValues);
    }
}

template <typename K, typename V>
void AVLTree<K, V>::inOrderKeysRec(const Node* node, DynamicArray<K>& outKeys) {
    if (node == nullptr) {
        return;
    }
    inOrderKeysRec(node->left, outKeys);
    outKeys.pushBack(node->key);
    inOrderKeysRec(node->right, outKeys);
}

template <typename K, typename V>
void AVLTree<K, V>::inOrderValuesRec(const Node* node, DynamicArray<V>& outValues) {
    if (node == nullptr) {
        return;
    }
    inOrderValuesRec(node->left, outValues);
    outValues.pushBack(node->value);
    inOrderValuesRec(node->right, outValues);
}

template <typename K, typename V>
bool AVLTree<K, V>::isBalancedRec(const Node* node, int& outHeight) {
    if (node == nullptr) {
        outHeight = 0;
        return true;
    }
    int lh = 0;
    int rh = 0;
    if (!isBalancedRec(node->left, lh) || !isBalancedRec(node->right, rh)) {
        return false;
    }
    int diff = lh - rh;
    if (diff < -1 || diff > 1) {
        return false;
    }
    outHeight = 1 + (lh > rh ? lh : rh);
    return outHeight == node->height;
}

template <typename K, typename V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::copyRec(const Node* node) {
    if (node == nullptr) {
        return nullptr;
    }
    Node* cloned = new Node(node->key, node->value);
    cloned->height = node->height;
    cloned->left = copyRec(node->left);
    cloned->right = copyRec(node->right);
    return cloned;
}

template <typename K, typename V>
void AVLTree<K, V>::destroyRec(Node* node) {
    if (node == nullptr) {
        return;
    }
    destroyRec(node->left);
    destroyRec(node->right);
    delete node;
}

template <typename K, typename V>
bool AVLTree<K, V>::insert(const K& key, const V& value) {
    bool inserted = false;
    root_ = insertRec(root_, key, value, inserted);
    return inserted;
}

template <typename K, typename V>
bool AVLTree<K, V>::remove(const K& key) {
    bool removed = false;
    root_ = removeRec(root_, key, removed);
    return removed;
}

template <typename K, typename V>
V* AVLTree<K, V>::find(const K& key) {
    Node* found = findRec(root_, key);
    return (found != nullptr) ? &(found->value) : nullptr;
}

template <typename K, typename V>
const V* AVLTree<K, V>::find(const K& key) const {
    Node* found = findRec(root_, key);
    return (found != nullptr) ? &(found->value) : nullptr;
}

template <typename K, typename V>
bool AVLTree<K, V>::contains(const K& key) const {
    return findRec(root_, key) != nullptr;
}

template <typename K, typename V>
void AVLTree<K, V>::rangeQuery(const K& minKey, const K& maxKey, DynamicArray<V>& outValues) const {
    if (maxKey < minKey) {
        return;
    }
    rangeQueryRec(root_, minKey, maxKey, outValues);
}

template <typename K, typename V>
void AVLTree<K, V>::inOrderKeys(DynamicArray<K>& outKeys) const {
    inOrderKeysRec(root_, outKeys);
}

template <typename K, typename V>
void AVLTree<K, V>::inOrderValues(DynamicArray<V>& outValues) const {
    inOrderValuesRec(root_, outValues);
}

template <typename K, typename V>
void AVLTree<K, V>::clear() {
    destroyRec(root_);
    root_ = nullptr;
    size_ = 0;
}

template <typename K, typename V>
size_t AVLTree<K, V>::size() const {
    return size_;
}

template <typename K, typename V>
int AVLTree<K, V>::height() const {
    return nodeHeight(root_);
}

template <typename K, typename V>
bool AVLTree<K, V>::isBalanced() const {
    int h = 0;
    return isBalancedRec(root_, h);
}

template <typename K, typename V>
bool AVLTree<K, V>::empty() const {
    return size_ == 0;
}

template <typename K, typename V>
void AVLTree<K, V>::swap(AVLTree& other) {
    Node* tmpRoot = root_;
    size_t tmpSize = size_;
    root_ = other.root_;
    size_ = other.size_;
    other.root_ = tmpRoot;
    other.size_ = tmpSize;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_AVL_TREE_TPP
