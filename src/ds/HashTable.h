#ifndef GROUTWATCH_DS_HASH_TABLE_H
#define GROUTWATCH_DS_HASH_TABLE_H

#include "DynamicArray.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace gw {
namespace ds {

/**
 * @brief Custom hash functors (FNV-1a for strings, SplitMix64 mixing for integers).
 */
template <typename K>
struct HashFunc;

template <>
struct HashFunc<int> {
    size_t operator()(int key) const {
        uint64_t x = static_cast<uint64_t>(static_cast<uint32_t>(key));
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);
        return static_cast<size_t>(x);
    }
};

template <>
struct HashFunc<long long> {
    size_t operator()(long long key) const {
        uint64_t x = static_cast<uint64_t>(key);
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);
        return static_cast<size_t>(x);
    }
};

template <>
struct HashFunc<size_t> {
    size_t operator()(size_t key) const {
        uint64_t x = static_cast<uint64_t>(key);
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);
        return static_cast<size_t>(x);
    }
};

template <>
struct HashFunc<std::string> {
    size_t operator()(const std::string& key) const {
        // FNV-1a 64-bit hash
        uint64_t hash = 14695981039346656037ULL;
        for (size_t i = 0; i < key.size(); ++i) {
            hash ^= static_cast<unsigned char>(key[i]);
            hash *= 1099511628211ULL;
        }
        return static_cast<size_t>(hash);
    }
};

/**
 * @brief Separate-chaining hash table with dynamic rehashing at load factor > 0.75.
 * Used in GroutWatch for O(1) average lookup of movies, people, users, and records.
 */
template <typename K, typename V, typename H = HashFunc<K> >
class HashTable {
public:
    // Constructs an empty hash table with initial bucket count. Time Complexity: O(initialBuckets)
    explicit HashTable(size_t initialBuckets = 31);

    // Deep-copies all buckets and nodes from another hash table. Time Complexity: O(n + m)
    HashTable(const HashTable& other);

    // Assigns a deep copy of another hash table. Time Complexity: O(n + m)
    HashTable& operator=(const HashTable& other);

    // Releases all chained nodes and bucket array. Time Complexity: O(n + m)
    ~HashTable();

    // Inserts or updates (key, value); returns true if new key inserted. Time Complexity: O(1) avg, O(n) worst
    bool insert(const K& key, const V& value);

    // Removes key if present; returns true if removed. Time Complexity: O(1) avg, O(n) worst
    bool remove(const K& key);

    // Returns pointer to value for key or nullptr if missing. Time Complexity: O(1) avg, O(n) worst
    V* find(const K& key);

    // Returns const pointer to value for key or nullptr if missing. Time Complexity: O(1) avg, O(n) worst
    const V* find(const K& key) const;

    // Checks whether key exists in the table. Time Complexity: O(1) avg, O(n) worst
    bool contains(const K& key) const;

    // Appends all stored keys into outKeys. Time Complexity: O(n + m)
    void keys(DynamicArray<K>& outKeys) const;

    // Appends all stored values into outValues. Time Complexity: O(n + m)
    void values(DynamicArray<V>& outValues) const;

    // Removes all entries while preserving bucket array. Time Complexity: O(n + m)
    void clear();

    // Returns number of stored key-value entries. Time Complexity: O(1)
    size_t size() const;

    // Returns current number of hash buckets. Time Complexity: O(1)
    size_t bucketCount() const;

    // Returns current load factor (size / bucketCount). Time Complexity: O(1)
    double loadFactor() const;

    // Returns true if table contains zero entries. Time Complexity: O(1)
    bool empty() const;

private:
    struct EntryNode {
        K key;
        V value;
        EntryNode* next;
        EntryNode(const K& k, const V& v, EntryNode* n)
            : key(k), value(v), next(n) {}
    };

    EntryNode** buckets_;
    size_t bucketCount_;
    size_t size_;
    H hasher_;

    size_t bucketIndex(const K& key, size_t mod) const;
    void rehash(size_t newBucketCount);
    void swap(HashTable& other);
};

} // namespace ds
} // namespace gw

#include "HashTable.tpp"

#endif // GROUTWATCH_DS_HASH_TABLE_H
