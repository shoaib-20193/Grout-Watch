#ifndef GROUTWATCH_DS_QUEUE_TPP
#define GROUTWATCH_DS_QUEUE_TPP

namespace gw {
namespace ds {

template <typename T>
Queue<T>::Queue() : head_(nullptr), tail_(nullptr), size_(0) {}

template <typename T>
Queue<T>::Queue(const Queue& other) : head_(nullptr), tail_(nullptr), size_(0) {
    Node* cur = other.head_;
    while (cur != nullptr) {
        enqueue(cur->data);
        cur = cur->next;
    }
}

template <typename T>
Queue<T>& Queue<T>::operator=(const Queue& other) {
    if (this == &other) {
        return *this;
    }
    Queue<T> copy(other);
    swap(copy);
    return *this;
}

template <typename T>
Queue<T>::~Queue() {
    clear();
}

template <typename T>
void Queue<T>::enqueue(const T& value) {
    Node* node = new Node(value);
    if (tail_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++size_;
}

template <typename T>
void Queue<T>::dequeue() {
    if (head_ == nullptr) {
        throw std::out_of_range("Queue::dequeue on empty queue");
    }
    Node* victim = head_;
    head_ = head_->next;
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
    delete victim;
    --size_;
}

template <typename T>
bool Queue<T>::tryDequeue(T& out) {
    if (head_ == nullptr) {
        return false;
    }
    out = head_->data;
    dequeue();
    return true;
}

template <typename T>
bool Queue<T>::removeValue(const T& value) {
    Node* prev = nullptr;
    Node* cur = head_;
    while (cur != nullptr) {
        if (cur->data == value) {
            if (prev == nullptr) {
                head_ = cur->next;
            } else {
                prev->next = cur->next;
            }
            if (cur == tail_) {
                tail_ = prev;
            }
            delete cur;
            --size_;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

template <typename T>
bool Queue<T>::contains(const T& value) const {
    Node* cur = head_;
    while (cur != nullptr) {
        if (cur->data == value) {
            return true;
        }
        cur = cur->next;
    }
    return false;
}

template <typename T>
T& Queue<T>::front() {
    if (head_ == nullptr) {
        throw std::out_of_range("Queue::front on empty queue");
    }
    return head_->data;
}

template <typename T>
const T& Queue<T>::front() const {
    if (head_ == nullptr) {
        throw std::out_of_range("Queue::front on empty queue");
    }
    return head_->data;
}

template <typename T>
T& Queue<T>::back() {
    if (tail_ == nullptr) {
        throw std::out_of_range("Queue::back on empty queue");
    }
    return tail_->data;
}

template <typename T>
const T& Queue<T>::back() const {
    if (tail_ == nullptr) {
        throw std::out_of_range("Queue::back on empty queue");
    }
    return tail_->data;
}

template <typename T>
DynamicArray<T> Queue<T>::toArray() const {
    DynamicArray<T> out(size_);
    Node* cur = head_;
    while (cur != nullptr) {
        out.pushBack(cur->data);
        cur = cur->next;
    }
    return out;
}

template <typename T>
void Queue<T>::clear() {
    Node* cur = head_;
    while (cur != nullptr) {
        Node* next = cur->next;
        delete cur;
        cur = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

template <typename T>
size_t Queue<T>::size() const {
    return size_;
}

template <typename T>
bool Queue<T>::empty() const {
    return size_ == 0;
}

template <typename T>
void Queue<T>::swap(Queue& other) {
    Node* tmpHead = head_;
    Node* tmpTail = tail_;
    size_t tmpSize = size_;
    head_ = other.head_;
    tail_ = other.tail_;
    size_ = other.size_;
    other.head_ = tmpHead;
    other.tail_ = tmpTail;
    other.size_ = tmpSize;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_QUEUE_TPP
