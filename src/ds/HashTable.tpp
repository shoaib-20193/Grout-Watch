#ifndef GROUTWATCH_DS_HASH_TABLE_TPP
#define GROUTWATCH_DS_HASH_TABLE_TPP

namespace gw {
namespace ds {

template <typename K, typename V, typename H>
HashTable<K, V, H>::HashTable(size_t initialBuckets)
    : buckets_(nullptr), bucketCount_(initialBuckets < 7 ? 7 : initialBuckets), size_(0), hasher_() {
    buckets_ = new EntryNode*[bucketCount_];
    for (size_t i = 0; i < bucketCount_; ++i) {
        buckets_[i] = nullptr;
    }
}

template <typename K, typename V, typename H>
HashTable<K, V, H>::HashTable(const HashTable& other)
    : buckets_(nullptr), bucketCount_(other.bucketCount_), size_(other.size_), hasher_(other.hasher_) {
    buckets_ = new EntryNode*[bucketCount_];
    for (size_t i = 0; i < bucketCount_; ++i) {
        buckets_[i] = nullptr;
        EntryNode* src = other.buckets_[i];
        EntryNode* tail = nullptr;
        while (src != nullptr) {
            EntryNode* cloned = new EntryNode(src->key, src->value, nullptr);
            if (tail == nullptr) {
                buckets_[i] = cloned;
            } else {
                tail->next = cloned;
            }
            tail = cloned;
            src = src->next;
        }
    }
}

template <typename K, typename V, typename H>
HashTable<K, V, H>& HashTable<K, V, H>::operator=(const HashTable& other) {
    if (this == &other) {
        return *this;
    }
    HashTable<K, V, H> copy(other);
    swap(copy);
    return *this;
}

template <typename K, typename V, typename H>
HashTable<K, V, H>::~HashTable() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
    bucketCount_ = 0;
}

template <typename K, typename V, typename H>
size_t HashTable<K, V, H>::bucketIndex(const K& key, size_t mod) const {
    return hasher_(key) % mod;
}

template <typename K, typename V, typename H>
void HashTable<K, V, H>::rehash(size_t newBucketCount) {
    EntryNode** nextBuckets = new EntryNode*[newBucketCount];
    for (size_t i = 0; i < newBucketCount; ++i) {
        nextBuckets[i] = nullptr;
    }
    for (size_t i = 0; i < bucketCount_; ++i) {
        EntryNode* cur = buckets_[i];
        while (cur != nullptr) {
            EntryNode* next = cur->next;
            size_t idx = bucketIndex(cur->key, newBucketCount);
            cur->next = nextBuckets[idx];
            nextBuckets[idx] = cur;
            cur = next;
        }
    }
    delete[] buckets_;
    buckets_ = nextBuckets;
    bucketCount_ = newBucketCount;
}

template <typename K, typename V, typename H>
bool HashTable<K, V, H>::insert(const K& key, const V& value) {
    size_t idx = bucketIndex(key, bucketCount_);
    EntryNode* cur = buckets_[idx];
    while (cur != nullptr) {
        if (cur->key == key) {
            cur->value = value;
            return false;
        }
        cur = cur->next;
    }
    if (static_cast<double>(size_ + 1) / static_cast<double>(bucketCount_) > 0.75) {
        rehash(bucketCount_ * 2 + 1);
        idx = bucketIndex(key, bucketCount_);
    }
    buckets_[idx] = new EntryNode(key, value, buckets_[idx]);
    ++size_;
    return true;
}

template <typename K, typename V, typename H>
bool HashTable<K, V, H>::remove(const K& key) {
    size_t idx = bucketIndex(key, bucketCount_);
    EntryNode* prev = nullptr;
    EntryNode* cur = buckets_[idx];
    while (cur != nullptr) {
        if (cur->key == key) {
            if (prev == nullptr) {
                buckets_[idx] = cur->next;
            } else {
                prev->next = cur->next;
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

template <typename K, typename V, typename H>
V* HashTable<K, V, H>::find(const K& key) {
    size_t idx = bucketIndex(key, bucketCount_);
    EntryNode* cur = buckets_[idx];
    while (cur != nullptr) {
        if (cur->key == key) {
            return &(cur->value);
        }
        cur = cur->next;
    }
    return nullptr;
}

template <typename K, typename V, typename H>
const V* HashTable<K, V, H>::find(const K& key) const {
    size_t idx = bucketIndex(key, bucketCount_);
    EntryNode* cur = buckets_[idx];
    while (cur != nullptr) {
        if (cur->key == key) {
            return &(cur->value);
        }
        cur = cur->next;
    }
    return nullptr;
}

template <typename K, typename V, typename H>
bool HashTable<K, V, H>::contains(const K& key) const {
    return find(key) != nullptr;
}

template <typename K, typename V, typename H>
void HashTable<K, V, H>::keys(DynamicArray<K>& outKeys) const {
    for (size_t i = 0; i < bucketCount_; ++i) {
        EntryNode* cur = buckets_[i];
        while (cur != nullptr) {
            outKeys.pushBack(cur->key);
            cur = cur->next;
        }
    }
}

template <typename K, typename V, typename H>
void HashTable<K, V, H>::values(DynamicArray<V>& outValues) const {
    for (size_t i = 0; i < bucketCount_; ++i) {
        EntryNode* cur = buckets_[i];
        while (cur != nullptr) {
            outValues.pushBack(cur->value);
            cur = cur->next;
        }
    }
}

template <typename K, typename V, typename H>
void HashTable<K, V, H>::clear() {
    for (size_t i = 0; i < bucketCount_; ++i) {
        EntryNode* cur = buckets_[i];
        while (cur != nullptr) {
            EntryNode* next = cur->next;
            delete cur;
            cur = next;
        }
        buckets_[i] = nullptr;
    }
    size_ = 0;
}

template <typename K, typename V, typename H>
size_t HashTable<K, V, H>::size() const {
    return size_;
}

template <typename K, typename V, typename H>
size_t HashTable<K, V, H>::bucketCount() const {
    return bucketCount_;
}

template <typename K, typename V, typename H>
double HashTable<K, V, H>::loadFactor() const {
    return (bucketCount_ == 0) ? 0.0 : static_cast<double>(size_) / static_cast<double>(bucketCount_);
}

template <typename K, typename V, typename H>
bool HashTable<K, V, H>::empty() const {
    return size_ == 0;
}

template <typename K, typename V, typename H>
void HashTable<K, V, H>::swap(HashTable& other) {
    EntryNode** tmpBuckets = buckets_;
    size_t tmpBucketCount = bucketCount_;
    size_t tmpSize = size_;
    buckets_ = other.buckets_;
    bucketCount_ = other.bucketCount_;
    size_ = other.size_;
    other.buckets_ = tmpBuckets;
    other.bucketCount_ = tmpBucketCount;
    other.size_ = tmpSize;
}

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_HASH_TABLE_TPP
