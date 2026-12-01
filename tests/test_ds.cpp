#include "ds/DynamicArray.h"
#include "ds/DoublyLinkedList.h"
#include "ds/Stack.h"
#include "ds/Queue.h"
#include "ds/Deque.h"
#include "ds/AVLTree.h"
#include "ds/HashTable.h"
#include "ds/Graph.h"

#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace gw::ds;

namespace {

int g_liveObjects = 0;

struct TrackedItem {
    int id;
    std::string label;

    TrackedItem() : id(0), label() { ++g_liveObjects; }
    TrackedItem(int i, const std::string& lbl) : id(i), label(lbl) { ++g_liveObjects; }
    TrackedItem(const TrackedItem& other) : id(other.id), label(other.label) { ++g_liveObjects; }
    TrackedItem& operator=(const TrackedItem& other) {
        id = other.id;
        label = other.label;
        return *this;
    }
    ~TrackedItem() { --g_liveObjects; }

    bool operator==(const TrackedItem& other) const {
        return id == other.id && label == other.label;
    }
};

struct ConstantHash {
    size_t operator()(int) const { return 3; }
};

void testDynamicArray() {
    DynamicArray<int> emptyArr;
    assert(emptyArr.empty());
    assert(emptyArr.size() == 0);
    assert(emptyArr.indexOf(42) == -1);
    bool threw = false;
    try {
        emptyArr.popBack();
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);

    DynamicArray<int> arr;
    for (int i = 0; i < 20; ++i) {
        arr.pushBack(i * 10);
    }
    assert(arr.size() == 20);
    assert(arr.front() == 0);
    assert(arr.back() == 190);
    arr.insertAt(0, -5);
    arr.insertAt(10, 999);
    assert(arr[0] == -5);
    assert(arr[10] == 999);
    arr.removeAt(10);
    assert(arr.indexOf(999) == -1);

    // Copy semantics
    DynamicArray<int> copy(arr);
    copy[0] = 777;
    assert(arr[0] == -5);
    assert(copy[0] == 777);

    // Tracked lifetime check
    {
        DynamicArray<TrackedItem> tracked;
        tracked.pushBack(TrackedItem(1, "one"));
        tracked.pushBack(TrackedItem(2, "two"));
        tracked.insertAt(1, TrackedItem(3, "three"));
        tracked.removeAt(0);
        DynamicArray<TrackedItem> assigned;
        assigned = tracked;
        assert(assigned.size() == 2);
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] DynamicArray\n";
}

void testDoublyLinkedList() {
    DoublyLinkedList<int> list;
    assert(list.empty());
    assert(!list.removeValue(99));

    bool threw = false;
    try {
        list.popFront();
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);

    // Single element edge case
    list.pushBack(10);
    assert(list.size() == 1 && list.front() == 10 && list.back() == 10);
    assert(!list.moveIndex(0, 0)); // no-op
    list.popBack();
    assert(list.empty());

    // Build [1, 2, 3, 4]
    list.pushBack(2);
    list.pushFront(1);
    list.pushBack(4);
    list.insertAt(2, 3);
    assert(list.size() == 4);
    assert(list.at(0) == 1 && list.at(1) == 2 && list.at(2) == 3 && list.at(3) == 4);

    // Move tests across every direction
    assert(list.moveIndex(0, 3)); // [2, 3, 4, 1]
    assert(list.at(0) == 2 && list.at(3) == 1);
    assert(list.moveIndex(3, 1)); // [2, 1, 3, 4]
    assert(list.at(1) == 1 && list.at(2) == 3);
    assert(list.moveIndex(1, 2)); // [2, 3, 1, 4]
    assert(list.at(1) == 3 && list.at(2) == 1);
    assert(!list.moveIndex(2, 2)); // same index no-op

    // Remove missing & existing
    assert(!list.removeValue(999));
    assert(list.removeValue(1)); // [2, 3, 4]
    assert(list.size() == 3 && !list.contains(1));

    // Rule of Three
    DoublyLinkedList<int> copy(list);
    copy.pushBack(55);
    assert(list.size() == 3);
    assert(copy.size() == 4);

    {
        DoublyLinkedList<TrackedItem> tlist;
        tlist.pushBack(TrackedItem(1, "a"));
        tlist.pushFront(TrackedItem(2, "b"));
        tlist.moveIndex(0, 1);
        DoublyLinkedList<TrackedItem> tcopy;
        tcopy = tlist;
        tcopy.clear();
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] DoublyLinkedList\n";
}

void testStack() {
    Stack<std::string> s;
    assert(s.empty());
    std::string out;
    assert(!s.tryPop(out));

    s.push("first");
    s.push("second");
    s.push("third");
    assert(s.size() == 3);
    assert(s.top() == "third");

    // Copy must preserve exact LIFO order
    Stack<std::string> copy(s);
    assert(copy.tryPop(out) && out == "third");
    assert(copy.tryPop(out) && out == "second");
    assert(copy.tryPop(out) && out == "first");
    assert(!copy.tryPop(out));

    // Original untouched
    assert(s.size() == 3 && s.top() == "third");

    {
        Stack<TrackedItem> ts;
        ts.push(TrackedItem(1, "x"));
        ts.push(TrackedItem(2, "y"));
        Stack<TrackedItem> ts2;
        ts2 = ts;
        ts2.pop();
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] Stack\n";
}

void testQueue() {
    Queue<int> q;
    assert(q.empty());
    int val = 0;
    assert(!q.tryDequeue(val));

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    q.enqueue(40);
    assert(q.front() == 10 && q.back() == 40);

    // Remove middle and tail while preserving FIFO
    assert(!q.removeValue(999));
    assert(q.removeValue(20));
    assert(q.removeValue(40));
    DynamicArray<int> arr = q.toArray();
    assert(arr.size() == 2 && arr[0] == 10 && arr[1] == 30);

    Queue<int> copy(q);
    assert(copy.tryDequeue(val) && val == 10);
    assert(copy.tryDequeue(val) && val == 30);
    assert(q.size() == 2);

    {
        Queue<TrackedItem> tq;
        tq.enqueue(TrackedItem(1, "p"));
        tq.enqueue(TrackedItem(2, "q"));
        tq.removeValue(TrackedItem(1, "p"));
        Queue<TrackedItem> tq2;
        tq2 = tq;
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] Queue\n";
}

void testDeque() {
    Deque<int> d(4);
    assert(d.empty());

    // Force circular wrap-around and grow()
    d.pushFront(2);
    d.pushFront(1);
    d.pushBack(3);
    d.pushBack(4);
    d.pushFront(0); // triggers grow while wrapped
    d.pushBack(5);
    assert(d.size() == 6);
    for (int i = 0; i < 6; ++i) {
        assert(d.at(static_cast<size_t>(i)) == i);
    }

    // Move index to front
    d.moveIndexToFront(4); // moves 4 to front -> [4, 0, 1, 2, 3, 5]
    assert(d.front() == 4 && d.back() == 5);
    assert(d.removeValue(2));
    assert(d.size() == 5);

    d.popFront();
    d.popBack();
    assert(d.front() == 0 && d.back() == 3);

    Deque<int> copy(d);
    copy.pushFront(88);
    assert(d.front() == 0 && copy.front() == 88);

    {
        Deque<TrackedItem> td(2);
        td.pushFront(TrackedItem(1, "a"));
        td.pushBack(TrackedItem(2, "b"));
        td.pushFront(TrackedItem(3, "c"));
        Deque<TrackedItem> td2;
        td2 = td;
        td2.popBack();
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] Deque\n";
}

void testAVLTree() {
    AVLTree<int, std::string> tree;
    assert(tree.empty() && tree.isBalanced());
    assert(tree.find(10) == nullptr);
    assert(!tree.remove(10));

    // Trigger RR, LL, LR, RL rotations
    assert(tree.insert(10, "10"));
    assert(tree.insert(20, "20"));
    assert(tree.insert(30, "30")); // RR -> root 20
    assert(tree.isBalanced());

    assert(tree.insert(5, "5"));
    assert(tree.insert(3, "3"));   // LL
    assert(tree.isBalanced());

    assert(tree.insert(7, "7"));   // LR
    assert(tree.isBalanced());

    assert(tree.insert(25, "25"));
    assert(tree.insert(27, "27")); // RL
    assert(tree.isBalanced());

    // Duplicate key updates value without incrementing size
    size_t prevSize = tree.size();
    assert(!tree.insert(20, "twenty"));
    assert(tree.size() == prevSize);
    assert(*tree.find(20) == "twenty");

    // Range query [7, 25]
    DynamicArray<std::string> range;
    tree.rangeQuery(7, 25, range);
    assert(range.size() == 4); // 7, 10, 20, 25
    assert(range[0] == "7" && range[1] == "10" && range[2] == "twenty" && range[3] == "25");

    // Inverted range query
    DynamicArray<std::string> emptyRange;
    tree.rangeQuery(30, 10, emptyRange);
    assert(emptyRange.empty());

    // Deletions (leaf, 1-child, 2-child)
    assert(tree.remove(3));  // leaf
    assert(tree.isBalanced());
    assert(tree.remove(25)); // 1-child
    assert(tree.isBalanced());
    assert(tree.remove(20)); // 2-child
    assert(tree.isBalanced());
    assert(!tree.remove(999));

    // Stress insert & delete 200 keys
    AVLTree<int, int> stress;
    for (int i = 1; i <= 200; ++i) {
        stress.insert(i * 3 % 200 + i, i);
        assert(stress.isBalanced());
    }
    for (int i = 1; i <= 200; i += 2) {
        stress.remove(i * 3 % 200 + i);
        assert(stress.isBalanced());
    }

    // Copy independence
    AVLTree<int, std::string> treeCopy(tree);
    treeCopy.insert(100, "100");
    assert(!tree.contains(100));

    {
        AVLTree<int, TrackedItem> tt;
        for (int i = 1; i <= 30; ++i) {
            tt.insert(i, TrackedItem(i, "node"));
        }
        tt.remove(15);
        AVLTree<int, TrackedItem> tt2;
        tt2 = tt;
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] AVLTree\n";
}

void testHashTable() {
    HashTable<std::string, int> ht(7);
    assert(ht.empty());
    assert(ht.find("missing") == nullptr);
    assert(!ht.remove("missing"));

    // Insert enough items to trigger multiple rehashes
    for (int i = 0; i < 100; ++i) {
        std::ostringstream oss;
        oss << "movie_" << i;
        assert(ht.insert(oss.str(), i));
    }
    assert(ht.size() == 100);
    assert(ht.loadFactor() <= 0.75);

    // Update existing key
    assert(!ht.insert("movie_42", 4242));
    assert(*ht.find("movie_42") == 4242);
    assert(ht.size() == 100);

    // Collision chain removal (all keys map to bucket 3)
    HashTable<int, std::string, ConstantHash> collisions(11);
    collisions.insert(1, "a");
    collisions.insert(2, "b");
    collisions.insert(3, "c");
    assert(collisions.remove(2)); // middle of chain
    assert(collisions.remove(3)); // head of chain
    assert(collisions.remove(1)); // last in chain
    assert(collisions.empty());

    // Copy independence
    HashTable<std::string, int> copy(ht);
    copy.remove("movie_1");
    assert(ht.contains("movie_1"));
    assert(!copy.contains("movie_1"));

    {
        HashTable<int, TrackedItem> th(7);
        for (int i = 0; i < 40; ++i) {
            th.insert(i, TrackedItem(i, "val"));
        }
        th.remove(10);
        HashTable<int, TrackedItem> th2;
        th2 = th;
    }
    assert(g_liveObjects == 0);
    std::cout << "[PASS] HashTable\n";
}

void testGraph() {
    Graph g;
    assert(g.vertexCount() == 0 && g.edgeCount() == 0);

    // Bipartite graph: Actors (kind=1) <-> Movies (kind=2)
    g.addVertex("A:1", 1, 1, "Actor One");
    g.addVertex("A:2", 1, 2, "Actor Two");
    g.addVertex("A:3", 1, 3, "Actor Three");
    g.addVertex("A:4", 1, 4, "Actor Four");
    g.addVertex("A:5", 1, 5, "Isolated Actor");

    g.addVertex("M:10", 2, 10, "Movie Alpha");
    g.addVertex("M:11", 2, 11, "Movie Beta");
    g.addVertex("M:12", 2, 12, "Movie Gamma");

    g.addEdge("A:1", "M:10");
    g.addEdge("A:2", "M:10");
    // Duplicate edge should not increment edgeCount
    g.addEdge("A:2", "M:10");
    assert(g.edgeCount() == 2);

    g.addEdge("A:2", "M:11");
    g.addEdge("A:3", "M:11");
    g.addEdge("A:3", "M:12");
    g.addEdge("A:4", "M:12");

    // Direct co-stars: A:1 -> M:10 -> A:2
    DynamicArray<GraphVertex> path;
    assert(g.bfsShortestPath("A:1", "A:2", path));
    assert(path.size() == 3);
    assert(path[0].key == "A:1" && path[1].key == "M:10" && path[2].key == "A:2");

    // Multi-hop: A:1 -> M:10 -> A:2 -> M:11 -> A:3 -> M:12 -> A:4
    assert(g.bfsShortestPath("A:1", "A:4", path));
    assert(path.size() == 7);
    assert(path[0].key == "A:1" && path[6].key == "A:4");

    // Same actor
    assert(g.bfsShortestPath("A:1", "A:1", path));
    assert(path.size() == 1 && path[0].key == "A:1");

    // Disconnected actor
    assert(!g.bfsShortestPath("A:1", "A:5", path));
    assert(path.empty());

    // Invalid vertex ID
    assert(!g.hasVertex("A:999"));
    assert(!g.bfsShortestPath("A:1", "A:999", path));

    // Recursive DFS connected component
    DynamicArray<GraphVertex> comp;
    assert(g.dfsReachable("A:1", comp));
    assert(comp.size() == 7); // 4 actors + 3 movies
    assert(g.dfsReachable("A:5", comp));
    assert(comp.size() == 1);

    std::cout << "[PASS] Graph\n";
}

} // namespace

int main() {
    testDynamicArray();
    testDoublyLinkedList();
    testStack();
    testQueue();
    testDeque();
    testAVLTree();
    testHashTable();
    testGraph();
    assert(g_liveObjects == 0);
    std::cout << "All 8 custom data structure test suites passed with zero leaks.\n";
    return 0;
}
