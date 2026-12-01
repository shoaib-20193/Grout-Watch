#ifndef GROUTWATCH_DS_DOUBLY_LINKED_LIST_H
#define GROUTWATCH_DS_DOUBLY_LINKED_LIST_H

#include "DynamicArray.h"
#include <cstddef>
#include <stdexcept>

namespace gw {
namespace ds {

/**
 * @brief Doubly linked list supporting O(1) end operations and ordered reordering.
 * Used in GroutWatch for the ordered Want-to-Watch / Watchlist collection.
 */
template <typename T>
class DoublyLinkedList {
public:
    // Constructs an empty doubly linked list. Time Complexity: O(1)
    DoublyLinkedList();

    // Deep-copies nodes from another list. Time Complexity: O(n)
    DoublyLinkedList(const DoublyLinkedList& other);

    // Assigns a deep copy of another list. Time Complexity: O(n + m)
    DoublyLinkedList& operator=(const DoublyLinkedList& other);

    // Releases all allocated nodes. Time Complexity: O(n)
    ~DoublyLinkedList();

    // Inserts an element at the front. Time Complexity: O(1)
    void pushFront(const T& value);

    // Appends an element at the back. Time Complexity: O(1)
    void pushBack(const T& value);

    // Removes the front element (throws if empty). Time Complexity: O(1)
    void popFront();

    // Removes the back element (throws if empty). Time Complexity: O(1)
    void popBack();

    // Inserts an element at the given 0-based position. Time Complexity: O(n)
    void insertAt(size_t index, const T& value);

    // Removes and discards the element at index. Time Complexity: O(n)
    void removeAt(size_t index);

    // Removes the first occurrence of value; returns true if removed. Time Complexity: O(n)
    bool removeValue(const T& value);

    // Moves node from fromIndex to toIndex; returns false if no-op (same index). Time Complexity: O(n)
    bool moveIndex(size_t fromIndex, size_t toIndex);

    // Finds index of first matching element or -1 if absent. Time Complexity: O(n)
    int indexOf(const T& value) const;

    // Returns true if value exists in the list. Time Complexity: O(n)
    bool contains(const T& value) const;

    // Returns mutable reference at index (bounds checked). Time Complexity: O(n)
    T& at(size_t index);

    // Returns const reference at index (bounds checked). Time Complexity: O(n)
    const T& at(size_t index) const;

    // Returns mutable reference to front element. Time Complexity: O(1)
    T& front();

    // Returns const reference to front element. Time Complexity: O(1)
    const T& front() const;

    // Returns mutable reference to back element. Time Complexity: O(1)
    T& back();

    // Returns const reference to back element. Time Complexity: O(1)
    const T& back() const;

    // Removes and frees all nodes. Time Complexity: O(n)
    void clear();

    // Exports all elements in list order into a DynamicArray. Time Complexity: O(n)
    DynamicArray<T> toArray() const;

    // Returns number of elements in the list. Time Complexity: O(1)
    size_t size() const;

    // Returns true if list is empty. Time Complexity: O(1)
    bool empty() const;

private:
    struct Node {
        T data;
        Node* prev;
        Node* next;
        explicit Node(const T& val) : data(val), prev(nullptr), next(nullptr) {}
    };

    Node* head_;
    Node* tail_;
    size_t size_;

    Node* nodeAt(size_t index) const;
    void detachNode(Node* node);
    void insertBefore(Node* target, Node* node);
    void swap(DoublyLinkedList& other);
};

} // namespace ds
} // namespace gw

#include "DoublyLinkedList.tpp"

#endif // GROUTWATCH_DS_DOUBLY_LINKED_LIST_H
