#ifndef GROUTWATCH_DS_QUEUE_H
#define GROUTWATCH_DS_QUEUE_H

#include "DynamicArray.h"
#include <cstddef>
#include <stdexcept>

namespace gw {
namespace ds {

/**
 * @brief Linked FIFO queue.
 * Used in GroutWatch for Next Up queue management and Graph BFS traversal.
 */
template <typename T>
class Queue {
public:
    // Constructs an empty FIFO queue. Time Complexity: O(1)
    Queue();

    // Deep-copies another queue preserving FIFO order. Time Complexity: O(n)
    Queue(const Queue& other);

    // Assigns a deep copy of another queue. Time Complexity: O(n + m)
    Queue& operator=(const Queue& other);

    // Releases all queue nodes. Time Complexity: O(n)
    ~Queue();

    // Adds an element to the back of the queue. Time Complexity: O(1)
    void enqueue(const T& value);

    // Removes the front element (throws if empty). Time Complexity: O(1)
    void dequeue();

    // Pops front element into out; returns false if empty. Time Complexity: O(1)
    bool tryDequeue(T& out);

    // Removes first occurrence of value while preserving FIFO order. Time Complexity: O(n)
    bool removeValue(const T& value);

    // Checks if value exists in queue. Time Complexity: O(n)
    bool contains(const T& value) const;

    // Returns mutable reference to front element (throws if empty). Time Complexity: O(1)
    T& front();

    // Returns const reference to front element (throws if empty). Time Complexity: O(1)
    const T& front() const;

    // Returns mutable reference to back element (throws if empty). Time Complexity: O(1)
    T& back();

    // Returns const reference to back element (throws if empty). Time Complexity: O(1)
    const T& back() const;

    // Exports all elements in FIFO order into a DynamicArray. Time Complexity: O(n)
    DynamicArray<T> toArray() const;

    // Removes and frees all nodes. Time Complexity: O(n)
    void clear();

    // Returns number of elements in the queue. Time Complexity: O(1)
    size_t size() const;

    // Returns true if queue is empty. Time Complexity: O(1)
    bool empty() const;

private:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& val) : data(val), next(nullptr) {}
    };

    Node* head_;
    Node* tail_;
    size_t size_;

    void swap(Queue& other);
};

} // namespace ds
} // namespace gw

#include "Queue.tpp"

#endif // GROUTWATCH_DS_QUEUE_H
