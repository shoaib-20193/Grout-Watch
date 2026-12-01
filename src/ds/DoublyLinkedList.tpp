#ifndef GROUTWATCH_DS_DOUBLY_LINKED_LIST_TPP
#define GROUTWATCH_DS_DOUBLY_LINKED_LIST_TPP

namespace gw {
namespace ds {

template <typename T>
DoublyLinkedList<T>::DoublyLinkedList()
    : head_(nullptr), tail_(nullptr), size_(0) {}

template <typename T>
DoublyLinkedList<T>::DoublyLinkedList(const DoublyLinkedList& other)
    : head_(nullptr), tail_(nullptr), size_(0) {
    Node* cur = other.head_;
    while (cur != nullptr) {
        pushBack(cur->data);
        cur = cur->next;
    }
}

template <typename T>
DoublyLinkedList<T>& DoublyLinkedList<T>::operator=(const DoublyLinkedList& other) {
    if (this == &other) {
        return *this;
    }
    DoublyLinkedList<T> copy(other);
    swap(copy);
    return *this;
}

template <typename T>
DoublyLinkedList<T>::~DoublyLinkedList() {
    clear();
}

template <typename T>
typename DoublyLinkedList<T>::Node* DoublyLinkedList<T>::nodeAt(size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("DoublyLinkedList index out of range");
    }
    if (index < size_ / 2) {
        Node* cur = head_;
        for (size_t i = 0; i < index; ++i) {
            cur = cur->next;
        }
        return cur;
    }
    Node* cur = tail_;
    for (size_t i = size_ - 1; i > index; --i) {
        cur = cur->prev;
    }
    return cur;
}

template <typename T>
void DoublyLinkedList<T>::detachNode(Node* node) {
    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        head_ = node->next;
    }
    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        tail_ = node->prev;
    }
    node->prev = nullptr;
    node->next = nullptr;
    --size_;
}

template <typename T>
void DoublyLinkedList<T>::insertBefore(Node* target, Node* node) {
    if (target == nullptr) {
        // Append to tail
        node->prev = tail_;
        node->next = nullptr;
        if (tail_ != nullptr) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
    } else {
        node->next = target;
        node->prev = target->prev;
        if (target->prev != nullptr) {
            target->prev->next = node;
        } else {
            head_ = node;
        }
        target->prev = node;
    }
    ++size_;
}

template <typename T>
void DoublyLinkedList<T>::pushFront(const T& value) {
    Node* node = new Node(value);
    insertBefore(head_, node);
}

template <typename T>
void DoublyLinkedList<T>::pushBack(const T& value) {
    Node* node = new Node(value);
    insertBefore(nullptr, node);
}

template <typename T>
void DoublyLinkedList<T>::popFront() {
    if (size_ == 0) {
        throw std::out_of_range("DoublyLinkedList::popFront on empty list");
    }
    Node* target = head_;
    detachNode(target);
    delete target;
}

template <typename T>
void DoublyLinkedList<T>::popBack() {
    if (size_ == 0) {
        throw std::out_of_range("DoublyLinkedList::popBack on empty list");
    }
    Node* target = tail_;
    detachNode(target);
    delete target;
}

template <typename T>
void DoublyLinkedList<T>::insertAt(size_t index, const T& value) {
    if (index > size_) {
        throw std::out_of_range("DoublyLinkedList::insertAt index out of range");
    }
    if (index == size_) {
        pushBack(value);
        return;
    }
    Node* target = nodeAt(index);
    Node* node = new Node(value);
    insertBefore(target, node);
}

template <typename T>
void DoublyLinkedList<T>::removeAt(size_t index) {
    Node* target = nodeAt(index);
    detachNode(target);
    delete target;
}

template <typename T>
bool DoublyLinkedList<T>::removeValue(const T& value) {
    Node* cur = head_;
    while (cur != nullptr) {
        if (cur->data == value) {
            detachNode(cur);
            delete cur;
            return true;
        }
        cur = cur->next;
    }
    return false;
}

template <typename T>
bool DoublyLinkedList<T>::moveIndex(size_t fromIndex, size_t toIndex) {
    if (fromIndex >= size_ || toIndex >= size_) {
        throw std::out_of_range("DoublyLinkedList::moveIndex index out of range");
    }
    if (fromIndex == toIndex) {
        return false;
    }
    Node* moving = nodeAt(fromIndex);
    detachNode(moving);
    if (toIndex == size_) {
        insertBefore(nullptr, moving);
    } else {
        Node* target = nodeAt(toIndex);
        insertBefore(target, moving);
    }
    return true;
}

template <typename T>
int DoublyLinkedList<T>::indexOf(const T& value) const {
    Node* cur = head_;
    size_t idx = 0;
    while (cur != nullptr) {
        if (cur->data == value) {
            return static_cast<int>(idx);
        }
        cur = cur->next;
        ++idx;
    }
    return -1;
}

template <typename T>
bool DoublyLinkedList<T>::contains(const T& value) const {
    return indexOf(value) != -1;
}

template <typename T>
T& DoublyLinkedList<T>::at(size_t index) {
    return nodeAt(index)->data;
}

template <typename T>
const T& DoublyLinkedList<T>::at(size_t index) const {
    return nodeAt(index)->data;
}

template <typename T>
T& DoublyLinkedList<T>::front() {
    if (head_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::front on empty list");
    }
    return head_->data;
}

template <typename T>
const T& DoublyLinkedList<T>::front() const {
    if (head_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::front on empty list");
    }
    return head_->data;
}

template <typename T>
T& DoublyLinkedList<T>::back() {
    if (tail_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::back on empty list");
    }
    return tail_->data;
}

template <typename T>
const T& DoublyLinkedList<T>::back() const {
    if (tail_ == nullptr) {
        throw std::out_of_range("DoublyLinkedList::back on empty list");
    }
    return tail_->data;
}

template <typename T>
void DoublyLinkedList<T>::clear() {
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
DynamicArray<T> DoublyLinkedList<T>::toArray() const {
    DynamicArray<T> out(size_);
    Node* cur = head_;
    while (cur != nullptr) {
        out.pushBack(cur->data);
        cur = cur->next;
    }
    return out;
}

template <typename T>
size_t DoublyLinkedList<T>::size() const {
    return size_;
}

template <typename T>
bool DoublyLinkedList<T>::empty() const {
    return size_ == 0;
}

template <typename T>
void DoublyLinkedList<T>::swap(DoublyLinkedList& other) {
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

#endif // GROUTWATCH_DS_DOUBLY_LINKED_LIST_TPP
