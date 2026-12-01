#ifndef GROUTWATCH_DS_STACK_H
#define GROUTWATCH_DS_STACK_H

#include <cstddef>
#include <stdexcept>

namespace gw {
namespace ds {

/**
 * @brief Linked LIFO stack.
 * Used in GroutWatch for Undo operation history.
 */
template <typename T>
class Stack {
public:
    // Constructs an empty stack. Time Complexity: O(1)
    Stack();

    // Deep-copies another stack preserving top-to-bottom order. Time Complexity: O(n)
    Stack(const Stack& other);

    // Assigns a deep copy of another stack. Time Complexity: O(n + m)
    Stack& operator=(const Stack& other);

    // Releases all stack nodes. Time Complexity: O(n)
    ~Stack();

    // Pushes value onto top of stack. Time Complexity: O(1)
    void push(const T& value);

    // Removes top element (throws if empty). Time Complexity: O(1)
    void pop();

    // Pops top element into out; returns false if empty. Time Complexity: O(1)
    bool tryPop(T& out);

    // Returns mutable reference to top element (throws if empty). Time Complexity: O(1)
    T& top();

    // Returns const reference to top element (throws if empty). Time Complexity: O(1)
    const T& top() const;

    // Removes and frees all stack nodes. Time Complexity: O(n)
    void clear();

    // Returns number of elements currently on stack. Time Complexity: O(1)
    size_t size() const;

    // Returns true if stack is empty. Time Complexity: O(1)
    bool empty() const;

private:
    struct Node {
        T data;
        Node* next;
        Node(const T& val, Node* nxt) : data(val), next(nxt) {}
    };

    Node* top_;
    size_t size_;

    void swap(Stack& other);
};

} // namespace ds
} // namespace gw

#include "Stack.tpp"

#endif // GROUTWATCH_DS_STACK_H
