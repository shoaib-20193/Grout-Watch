#ifndef GROUTWATCH_DS_DYNAMIC_ARRAY_H
#define GROUTWATCH_DS_DYNAMIC_ARRAY_H

#include <cstddef>
#include <stdexcept>

namespace gw {
namespace ds {

/**
 * @brief Resizable contiguous array used across the project instead of std::vector.
 */
template <typename T>
class DynamicArray {
public:
    // Constructs an empty array with optional initial capacity. Time Complexity: O(initialCapacity)
    explicit DynamicArray(size_t initialCapacity = 0);

    // Deep-copies another DynamicArray. Time Complexity: O(n)
    DynamicArray(const DynamicArray& other);

    // Assigns a deep copy of another DynamicArray. Time Complexity: O(n + m)
    DynamicArray& operator=(const DynamicArray& other);

    // Releases owned array buffer. Time Complexity: O(n)
    ~DynamicArray();

    // Appends an element to the end, doubling capacity if needed. Time Complexity: O(1) amortized, O(n) worst
    void pushBack(const T& value);

    // Removes the last element (throws if empty). Time Complexity: O(1)
    void popBack();

    // Inserts an element at index, shifting trailing elements right. Time Complexity: O(n)
    void insertAt(size_t index, const T& value);

    // Removes the element at index, shifting trailing elements left. Time Complexity: O(n)
    void removeAt(size_t index);

    // Removes all elements while keeping allocated capacity. Time Complexity: O(1) for primitives, O(n) destruction
    void clear();

    // Ensures buffer holds at least newCapacity elements. Time Complexity: O(n) on reallocation
    void reserve(size_t newCapacity);

    // Resizes logical element count to newSize. Time Complexity: O(n)
    void resize(size_t newSize);

    // Unchecked element access by index. Time Complexity: O(1)
    T& operator[](size_t index);

    // Const unchecked element access by index. Time Complexity: O(1)
    const T& operator[](size_t index) const;

    // Bounds-checked element access by index. Time Complexity: O(1)
    T& at(size_t index);

    // Const bounds-checked element access by index. Time Complexity: O(1)
    const T& at(size_t index) const;

    // Returns reference to first element (throws if empty). Time Complexity: O(1)
    T& front();

    // Returns const reference to first element (throws if empty). Time Complexity: O(1)
    const T& front() const;

    // Returns reference to last element (throws if empty). Time Complexity: O(1)
    T& back();

    // Returns const reference to last element (throws if empty). Time Complexity: O(1)
    const T& back() const;

    // Checks whether value exists using linear scan. Time Complexity: O(n)
    bool contains(const T& value) const;

    // Returns index of first matching element or -1 if absent. Time Complexity: O(n)
    int indexOf(const T& value) const;

    // Returns current number of elements. Time Complexity: O(1)
    size_t size() const;

    // Returns current allocated capacity. Time Complexity: O(1)
    size_t capacity() const;

    // Returns true if array has no elements. Time Complexity: O(1)
    bool empty() const;

    // Swaps internal buffer and sizes with another DynamicArray. Time Complexity: O(1)
    void swap(DynamicArray& other);

private:
    T* data_;
    size_t size_;
    size_t capacity_;
};

} // namespace ds
} // namespace gw

#include "DynamicArray.tpp"

#endif // GROUTWATCH_DS_DYNAMIC_ARRAY_H
