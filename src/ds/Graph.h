#ifndef GROUTWATCH_DS_GRAPH_H
#define GROUTWATCH_DS_GRAPH_H

#include "DynamicArray.h"
#include "HashTable.h"
#include <cstddef>
#include <string>

namespace gw {
namespace ds {

/**
 * @brief Vertex descriptor inside the undirected graph.
 */
struct GraphVertex {
    std::string key;
    int kind;       // Application-defined vertex kind (e.g., actor vs movie)
    int entityId;   // Canonical entity ID
    std::string label;

    GraphVertex() : kind(0), entityId(0) {}
    GraphVertex(const std::string& k, int knd, int eid, const std::string& lbl)
        : key(k), kind(knd), entityId(eid), label(lbl) {}
};

/**
 * @brief Undirected adjacency-list graph with BFS shortest path and recursive DFS.
 * Used in GroutWatch as a bipartite Actor-Movie graph for connection discovery.
 */
class Graph {
public:
    // Constructs an empty graph. Time Complexity: O(1)
    Graph();

    // Adds or updates a vertex by unique string key; returns dense index. Time Complexity: O(1) avg
    int addVertex(const std::string& key, int kind, int entityId, const std::string& label);

    // Checks if a vertex key exists in the graph. Time Complexity: O(1) avg
    bool hasVertex(const std::string& key) const;

    // Retrieves vertex metadata by key; returns false if missing. Time Complexity: O(1) avg
    bool getVertex(const std::string& key, GraphVertex& outVertex) const;

    // Adds an undirected edge between keyA and keyB (ignores duplicates); returns false if either key missing. Time Complexity: O(deg(A) + deg(B))
    bool addEdge(const std::string& keyA, const std::string& keyB);

    // Finds shortest path from startKey to targetKey via BFS using custom Queue.
    // Returns false if either vertex is missing or no path exists. Time Complexity: O(V + E)
    bool bfsShortestPath(const std::string& startKey, const std::string& targetKey, DynamicArray<GraphVertex>& outPath) const;

    // Collects all vertices reachable from startKey via recursive DFS. Time Complexity: O(V + E)
    bool dfsReachable(const std::string& startKey, DynamicArray<GraphVertex>& outComponent) const;

    // Collects immediate neighbors of key. Time Complexity: O(deg(key))
    bool neighbors(const std::string& key, DynamicArray<GraphVertex>& outNeighbors) const;

    // Removes all vertices and edges. Time Complexity: O(V + E)
    void clear();

    // Returns total number of vertices. Time Complexity: O(1)
    size_t vertexCount() const;

    // Returns total number of undirected edges. Time Complexity: O(1)
    size_t edgeCount() const;

private:
    DynamicArray<GraphVertex> vertices_;
    DynamicArray<DynamicArray<int> > adj_;
    HashTable<std::string, int> keyToIndex_;
    size_t edgeCount_;

    void dfsVisitRec(int idx, DynamicArray<bool>& visited, DynamicArray<GraphVertex>& outComponent) const;
};

} // namespace ds
} // namespace gw

#endif // GROUTWATCH_DS_GRAPH_H
