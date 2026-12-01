#ifndef GROUTWATCH_DS_DYNAMIC_ARRAY_TPP
#define GROUTWATCH_DS_DYNAMIC_ARRAY_TPP

namespace gw {
namespace ds {

template <typename T>
DynamicArray<T>::DynamicArray(size_t initialCapacity)
    : data_(nullptr), size_(0), capacity_(initialCapacity) {
    if (capacity_ > 0) {
        data_ = new T[capacity_];
    }
}

template <typename T>
DynamicArray<T>::DynamicArray(const DynamicArray& other)
    : data_(nullptr), size_(other.size_), capacity_(other.size_) {
    if (capacity_ > 0) {
        data_ = new T[capacity_];
        for (size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray& other) {
    if (this == &other) {
        return *this;
    }
    DynamicArray<T> copy(other);
    swap(copy);
    return *this;
}

template <typename T>
DynamicArray<T>::~DynamicArray() {
    delete[] data_;
    data_ = nullptr;
    size_ = 0;
    capacity_ = 0;
}

template <typename T>
void DynamicArray<T>::pushBack(const T& value) {
    if (size_ == capacity_) {
        size_t nextCap = (capacity_ == 0) ? 4 : capacity_ * 2;
        reserve(nextCap);
    }
    data_[size_] = value;
    ++size_;
}

template <typename T>
void DynamicArray<T>::popBack() {
    if (size_ == 0) {
        throw std::out_of_range("DynamicArray::popBack on empty array");
    }
    --size_;
    data_[size_] = T();
}

template <typename T>
void DynamicArray<T>::insertAt(size_t index, const T& value) {
    if (index > size_) {
        throw std::out_of_range("DynamicArray::insertAt index out of range");
    }
    if (size_ == capacity_) {
        size_t nextCap = (capacity_ == 0) ? 4 : capacity_ * 2;
        reserve(nextCap);
    }
    for (size_t i = size_; i > index; --i) {
        data_[i] = data_[i - 1];
    }
    data_[index] = value;
    ++size_;
}

template <typename T>
void DynamicArray<T>::removeAt(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("DynamicArray::removeAt index out of range");
    }
    for (size_t i = index; i + 1 < size_; ++i) {
        data_[i] = data_[i + 1];
    }
    --size_;
    data_[size_] = T();
}

template <typename T>
void DynamicArray<T>::clear() {
    for (size_t i = 0; i < size_; ++i) {
        data_[i] = T();
    }
    size_ = 0;
}

template <typename T>
void DynamicArray<T>::reserve(size_t newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }
    T* nextData = new T[newCapacity];
    for (size_t i = 0; i < size_; ++i) {
        nextData[i] = data_[i];
    }
    delete[] data_;
    data_ = nextData;
    capacity_ = newCapacity;
}

template <typename T>
void DynamicArray<T>::resize(size_t newSize) {
    if (newSize > capacity_) {
        reserve(newSize);
    }
    if (newSize > size_) {
        for (size_t i = size_; i < newSize; ++i) {
            data_[i] = T();
        }
    } else {
        for (size_t i = newSize; i < size_; ++i) {
            data_[i] = T();
        }
    }
    size_ = newSize;
}

template <typename T>
T& DynamicArray<T>::operator[](size_t index) {
    return data_[index];
}

template <typename T>
const T& DynamicArray<T>::operator[](size_t index) const {
    return data_[index];
}

template <typename T>
T& DynamicArray<T>::at(size_t index) {
    if (index >= size_) {
        throw std::out_of_range("DynamicArray::at index out of range");
    }
    return data_[index];
}

template <typename T>
const T& DynamicArray<T>::at(size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("DynamicArray::at index out of range");
    }
    return data_[index];
}

template <typename T>
T& DynamicArray<T>::front() {
    if (size_ == 0) {
        throw std::out_of_range("DynamicArray::front on empty array");
    }
    return data_[0];
}

template <typename T>
const T& DynamicArray<T>::front() const {
    if (size_ == 0) {
        throw std::out_of_range("DynamicArray::front on empty array");
    }
    return data_[0];
}

template <typename T>
T& DynamicArray<T>::back() {
    if (size_ == 0) {
        throw std::out_of_range("DynamicArray::back on empty array");
    }
    return data_[size_ - 1];
}

template <typename T>
const T& DynamicArray<T>::back() const {
    if (size_ == 0) {
        throw std::out_of_range("DynamicArray::back on empty array");
    }
    return data_[size_ - 1];
}

template <typename T>
bool DynamicArray<T>::contains(const T& value) const {
    return indexOf(value) != -1;
}

template <typename T>
int DynamicArray<T>::indexOf(const T& value) const {
    for (size_t i = 0; i < size_; ++i) {
        if (data_[i] == value) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

template <typename T>
size_t DynamicArray<T>::size() const {
    return size_;
}

template <typename T>
size_t DynamicArray<T>::capacity() const {
    return capacity_;
}

template <typename T>
bool DynamicArray<T>::empty() const {
    return size_ == 0;
}

template <typename T>
void DynamicArray<T>::swap(DynamicArray& other) {
    T* tmpData = data_;
    size_t tmpSize = size_;
    size_t tmpCap = capacity_;
    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;
    other.data_ = tmpData;
    other.size_ = tmpSize;
    other.capacity_ = tmpCap;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_DYNAMIC_ARRAY_TPP
