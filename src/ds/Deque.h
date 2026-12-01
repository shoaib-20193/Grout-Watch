#ifndef GROUTWATCH_DS_DEQUE_H
#define GROUTWATCH_DS_DEQUE_H

#include "DynamicArray.h"
#include <cstddef>
#include <stdexcept>

namespace gw {
namespace ds {

/**
 * @brief Circular-buffer double-ended queue supporting O(1) operations at both ends.
 * Used in GroutWatch for bounded Recently Viewed history.
 */
template <typename T>
class Deque {
public:
    // Constructs an empty deque with optional initial capacity. Time Complexity: O(initialCapacity)
    explicit Deque(size_t initialCapacity = 8);

    // Deep-copies another deque preserving front-to-back order. Time Complexity: O(n)
    Deque(const Deque& other);

    // Assigns a deep copy of another deque. Time Complexity: O(n + m)
    Deque& operator=(const Deque& other);

    // Releases internal circular buffer. Time Complexity: O(n)
    ~Deque();

    // Inserts an element at the front. Time Complexity: O(1) amortized, O(n) worst
    void pushFront(const T& value);

    // Appends an element at the back. Time Complexity: O(1) amortized, O(n) worst
    void pushBack(const T& value);

    // Removes the front element (throws if empty). Time Complexity: O(1)
    void popFront();

    // Removes the back element (throws if empty). Time Complexity: O(1)
    void popBack();

    // Removes element at logical index 0..size()-1. Time Complexity: O(n)
    void removeAt(size_t index);

    // Removes first matching occurrence of value; returns true if removed. Time Complexity: O(n)
    bool removeValue(const T& value);

    // Moves existing element at index to the front. Time Complexity: O(n)
    void moveIndexToFront(size_t index);

    // Returns mutable reference at logical index. Time Complexity: O(1)
    T& at(size_t index);

    // Returns const reference at logical index. Time Complexity: O(1)
    const T& at(size_t index) const;

    // Returns mutable reference to front element (throws if empty). Time Complexity: O(1)
    T& front();

    // Returns const reference to front element (throws if empty). Time Complexity: O(1)
    const T& front() const;

    // Returns mutable reference to back element (throws if empty). Time Complexity: O(1)
    T& back();

    // Returns const reference to back element (throws if empty). Time Complexity: O(1)
    const T& back() const;

    // Returns index of first matching element or -1 if absent. Time Complexity: O(n)
    int indexOf(const T& value) const;

    // Returns true if value exists in deque. Time Complexity: O(n)
    bool contains(const T& value) const;

    // Exports all elements from front to back. Time Complexity: O(n)
    DynamicArray<T> toArray() const;

    // Removes all elements while keeping buffer capacity. Time Complexity: O(n)
    void clear();

    // Returns current number of elements. Time Complexity: O(1)
    size_t size() const;

    // Returns current allocated capacity. Time Complexity: O(1)
    size_t capacity() const;

    // Returns true if deque is empty. Time Complexity: O(1)
    bool empty() const;

private:
    T* buffer_;
    size_t head_;
    size_t size_;
    size_t capacity_;

    void grow();
    void swap(Deque& other);
};

} // namespace ds
} // namespace gw

#include "Deque.tpp"

#endif // GROUTWATCH_DS_DEQUE_H
