#ifndef GROUTWATCH_DS_STACK_TPP
#define GROUTWATCH_DS_STACK_TPP

namespace gw {
namespace ds {

template <typename T>
Stack<T>::Stack() : top_(nullptr), size_(0) {}

template <typename T>
Stack<T>::Stack(const Stack& other) : top_(nullptr), size_(0) {
    Node* src = other.top_;
    Node* tail = nullptr;
    while (src != nullptr) {
        Node* copyNode = new Node(src->data, nullptr);
        if (top_ == nullptr) {
            top_ = copyNode;
        } else {
            tail->next = copyNode;
        }
        tail = copyNode;
        ++size_;
        src = src->next;
    }
}

template <typename T>
Stack<T>& Stack<T>::operator=(const Stack& other) {
    if (this == &other) {
        return *this;
    }
    Stack<T> copy(other);
    swap(copy);
    return *this;
}

template <typename T>
Stack<T>::~Stack() {
    clear();
}

template <typename T>
void Stack<T>::push(const T& value) {
    top_ = new Node(value, top_);
    ++size_;
}

template <typename T>
void Stack<T>::pop() {
    if (top_ == nullptr) {
        throw std::out_of_range("Stack::pop on empty stack");
    }
    Node* victim = top_;
    top_ = top_->next;
    delete victim;
    --size_;
}

template <typename T>
bool Stack<T>::tryPop(T& out) {
    if (top_ == nullptr) {
        return false;
    }
    out = top_->data;
    pop();
    return true;
}

template <typename T>
T& Stack<T>::top() {
    if (top_ == nullptr) {
        throw std::out_of_range("Stack::top on empty stack");
    }
    return top_->data;
}

template <typename T>
const T& Stack<T>::top() const {
    if (top_ == nullptr) {
        throw std::out_of_range("Stack::top on empty stack");
    }
    return top_->data;
}

template <typename T>
void Stack<T>::clear() {
    Node* cur = top_;
    while (cur != nullptr) {
        Node* next = cur->next;
        delete cur;
        cur = next;
    }
    top_ = nullptr;
    size_ = 0;
}

template <typename T>
size_t Stack<T>::size() const {
    return size_;
}

template <typename T>
bool Stack<T>::empty() const {
    return size_ == 0;
}

template <typename T>
void Stack<T>::swap(Stack& other) {
    Node* tmpTop = top_;
    size_t tmpSize = size_;
    top_ = other.top_;
    size_ = other.size_;
    other.top_ = tmpTop;
    other.size_ = tmpSize;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_STACK_TPP
