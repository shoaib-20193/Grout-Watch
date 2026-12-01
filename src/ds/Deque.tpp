#ifndef GROUTWATCH_DS_DEQUE_TPP
#define GROUTWATCH_DS_DEQUE_TPP

namespace gw {
namespace ds {

template <typename T>
Deque<T>::Deque(size_t initialCapacity)
    : buffer_(nullptr), head_(0), size_(0), capacity_(initialCapacity) {
    if (capacity_ > 0) {
        buffer_ = new T[capacity_];
    }
}

template <typename T>
Deque<T>::Deque(const Deque& other)
    : buffer_(nullptr), head_(0), size_(other.size_), capacity_(other.size_ > 0 ? other.size_ : 8) {
    buffer_ = new T[capacity_];
    for (size_t i = 0; i < size_; ++i) {
        buffer_[i] = other.at(i);
    }
}

template <typename T>
Deque<T>& Deque<T>::operator=(const Deque& other) {
    if (this == &other) {
        return *this;
    }
    Deque<T> copy(other);
    swap(copy);
    return *this;
}

template <typename T>
Deque<T>::~Deque() {
    delete[] buffer_;
    buffer_ = nullptr;
    head_ = 0;
    size_ = 0;
    capacity_ = 0;
}

template <typename T>
void Deque<T>::grow() {
    size_t nextCap = (capacity_ == 0) ? 8 : capacity_ * 2;
    T* nextBuf = new T[nextCap];
    for (size_t i = 0; i < size_; ++i) {
        nextBuf[i] = buffer_[(head_ + i) % capacity_];
    }
    delete[] buffer_;
    buffer_ = nextBuf;
    head_ = 0;
    capacity_ = nextCap;
}

template <typename T>
void Deque<T>::pushFront(const T& value) {
    if (size_ == capacity_) {
        grow();
    }
    head_ = (head_ + capacity_ - 1) % capacity_;
    buffer_[head_] = value;
    ++size_;
}

template <typename T>
void Deque<T>::pushBack(const T& value) {
    if (size_ == capacity_) {
        grow();
    }
    buffer_[(head_ + size_) % capacity_] = value;
    ++size_;
}

template <typename T>
void Deque<T>::popFront() {
    if (size_ == 0) {
        throw std::out_of_range("Deque::popFront on empty deque");
    }
    buffer_[head_] = T();
    head_ = (head_ + 1) % capacity_;
    --size_;
}

template <typename T>
void Deque<T>::popBack() {
    if (size_ == 0) {
        throw std::out_of_range("Deque::popBack on empty deque");
    }
    --size_;
    buffer_[(head_ + size_) % capacity_] = T();
}

template <typename T>
void Deque<T>::removeAt(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Deque::removeAt index out of range");
    }
    for (size_t i = index; i + 1 < size_; ++i) {
        at(i) = at(i + 1);
    }
    popBack();
}

template <typename T>
bool Deque<T>::removeValue(const T& value) {
    int idx = indexOf(value);
    if (idx < 0) {
        return false;
    }
    removeAt(static_cast<size_t>(idx));
    return true;
}

template <typename T>
void Deque<T>::moveIndexToFront(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Deque::moveIndexToFront index out of range");
    }
    if (index == 0) {
        return;
    }
    T target = at(index);
    for (size_t i = index; i > 0; --i) {
        at(i) = at(i - 1);
    }
    at(0) = target;
}

template <typename T>
T& Deque<T>::at(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("Deque::at index out of range");
    }
    return buffer_[(head_ + index) % capacity_];
}

template <typename T>
const T& Deque<T>::at(size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("Deque::at index out of range");
    }
    return buffer_[(head_ + index) % capacity_];
}

template <typename T>
T& Deque<T>::front() {
    if (size_ == 0) {
        throw std::out_of_range("Deque::front on empty deque");
    }
    return buffer_[head_];
}

template <typename T>
const T& Deque<T>::front() const {
    if (size_ == 0) {
        throw std::out_of_range("Deque::front on empty deque");
    }
    return buffer_[head_];
}

template <typename T>
T& Deque<T>::back() {
    if (size_ == 0) {
        throw std::out_of_range("Deque::back on empty deque");
    }
    return buffer_[(head_ + size_ - 1) % capacity_];
}

template <typename T>
const T& Deque<T>::back() const {
    if (size_ == 0) {
        throw std::out_of_range("Deque::back on empty deque");
    }
    return buffer_[(head_ + size_ - 1) % capacity_];
}

template <typename T>
int Deque<T>::indexOf(const T& value) const {
    for (size_t i = 0; i < size_; ++i) {
        if (at(i) == value) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

template <typename T>
bool Deque<T>::contains(const T& value) const {
    return indexOf(value) != -1;
}

template <typename T>
DynamicArray<T> Deque<T>::toArray() const {
    DynamicArray<T> out(size_);
    for (size_t i = 0; i < size_; ++i) {
        out.pushBack(at(i));
    }
    return out;
}

template <typename T>
void Deque<T>::clear() {
    for (size_t i = 0; i < size_; ++i) {
        buffer_[(head_ + i) % capacity_] = T();
    }
    head_ = 0;
    size_ = 0;
}

template <typename T>
size_t Deque<T>::size() const {
    return size_;
}

template <typename T>
size_t Deque<T>::capacity() const {
    return capacity_;
}

template <typename T>
bool Deque<T>::empty() const {
    return size_ == 0;
}

template <typename T>
void Deque<T>::swap(Deque& other) {
    T* tmpBuf = buffer_;
    size_t tmpHead = head_;
    size_t tmpSize = size_;
    size_t tmpCap = capacity_;
    buffer_ = other.buffer_;
    head_ = other.head_;
    size_ = other.size_;
    capacity_ = other.capacity_;
    other.buffer_ = tmpBuf;
    other.head_ = tmpHead;
    other.size_ = tmpSize;
    other.capacity_ = tmpCap;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_DEQUE_TPP
