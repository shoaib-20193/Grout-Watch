#include "Graph.h"
#include "Queue.h"

namespace gw {
namespace ds {

Graph::Graph() : edgeCount_(0) {}

int Graph::addVertex(const std::string& key, int kind, int entityId, const std::string& label) {
    int* existing = keyToIndex_.find(key);
    if (existing != nullptr) {
        vertices_[static_cast<size_t>(*existing)].kind = kind;
        vertices_[static_cast<size_t>(*existing)].entityId = entityId;
        vertices_[static_cast<size_t>(*existing)].label = label;
        return *existing;
    }
    int idx = static_cast<int>(vertices_.size());
    vertices_.pushBack(GraphVertex(key, kind, entityId, label));
    adj_.pushBack(DynamicArray<int>());
    keyToIndex_.insert(key, idx);
    return idx;
}

bool Graph::hasVertex(const std::string& key) const {
    return keyToIndex_.contains(key);
}

bool Graph::getVertex(const std::string& key, GraphVertex& outVertex) const {
    const int* idx = keyToIndex_.find(key);
    if (idx == nullptr) {
        return false;
    }
    outVertex = vertices_[static_cast<size_t>(*idx)];
    return true;
}

bool Graph::addEdge(const std::string& keyA, const std::string& keyB) {
    const int* idxA = keyToIndex_.find(keyA);
    const int* idxB = keyToIndex_.find(keyB);
    if (idxA == nullptr || idxB == nullptr || *idxA == *idxB) {
        return false;
    }
    int a = *idxA;
    int b = *idxB;
    if (adj_[static_cast<size_t>(a)].contains(b)) {
        return true; // Edge already exists; ignore duplicate
    }
    adj_[static_cast<size_t>(a)].pushBack(b);
    adj_[static_cast<size_t>(b)].pushBack(a);
    ++edgeCount_;
    return true;
}

bool Graph::bfsShortestPath(const std::string& startKey, const std::string& targetKey, DynamicArray<GraphVertex>& outPath) const {
    outPath.clear();
    const int* startPtr = keyToIndex_.find(startKey);
    const int* targetPtr = keyToIndex_.find(targetKey);
    if (startPtr == nullptr || targetPtr == nullptr) {
        return false;
    }

    int start = *startPtr;
    int target = *targetPtr;
    if (start == target) {
        outPath.pushBack(vertices_[static_cast<size_t>(start)]);
        return true;
    }

    size_t n = vertices_.size();
    DynamicArray<bool> visited;
    DynamicArray<int> parent;
    visited.resize(n);
    parent.resize(n);
    for (size_t i = 0; i < n; ++i) {
        visited[i] = false;
        parent[i] = -1;
    }

    Queue<int> q;
    visited[static_cast<size_t>(start)] = true;
    q.enqueue(start);

    bool found = false;
    while (!q.empty()) {
        int cur = 0;
        q.tryDequeue(cur);
        const DynamicArray<int>& nbrs = adj_[static_cast<size_t>(cur)];
        for (size_t i = 0; i < nbrs.size(); ++i) {
            int nxt = nbrs[i];
            if (!visited[static_cast<size_t>(nxt)]) {
                visited[static_cast<size_t>(nxt)] = true;
                parent[static_cast<size_t>(nxt)] = cur;
                if (nxt == target) {
                    found = true;
                    break;
                }
                q.enqueue(nxt);
            }
        }
        if (found) {
            break;
        }
    }

    if (!found) {
        return false;
    }

    DynamicArray<int> reversed;
    for (int v = target; v != -1; v = parent[static_cast<size_t>(v)]) {
        reversed.pushBack(v);
    }
    for (size_t i = reversed.size(); i > 0; --i) {
        outPath.pushBack(vertices_[static_cast<size_t>(reversed[i - 1])]);
    }
    return true;
}

void Graph::dfsVisitRec(int idx, DynamicArray<bool>& visited, DynamicArray<GraphVertex>& outComponent) const {
    visited[static_cast<size_t>(idx)] = true;
    outComponent.pushBack(vertices_[static_cast<size_t>(idx)]);
    const DynamicArray<int>& nbrs = adj_[static_cast<size_t>(idx)];
    for (size_t i = 0; i < nbrs.size(); ++i) {
        int nxt = nbrs[i];
        if (!visited[static_cast<size_t>(nxt)]) {
            dfsVisitRec(nxt, visited, outComponent);
        }
    }
}

bool Graph::dfsReachable(const std::string& startKey, DynamicArray<GraphVertex>& outComponent) const {
    outComponent.clear();
    const int* startPtr = keyToIndex_.find(startKey);
    if (startPtr == nullptr) {
        return false;
    }
    DynamicArray<bool> visited;
    visited.resize(vertices_.size());
    for (size_t i = 0; i < visited.size(); ++i) {
        visited[i] = false;
    }
    dfsVisitRec(*startPtr, visited, outComponent);
    return true;
}

bool Graph::neighbors(const std::string& key, DynamicArray<GraphVertex>& outNeighbors) const {
    outNeighbors.clear();
    const int* idxPtr = keyToIndex_.find(key);
    if (idxPtr == nullptr) {
        return false;
    }
    const DynamicArray<int>& nbrs = adj_[static_cast<size_t>(*idxPtr)];
    for (size_t i = 0; i < nbrs.size(); ++i) {
        outNeighbors.pushBack(vertices_[static_cast<size_t>(nbrs[i])]);
    }
    return true;
}

void Graph::clear() {
    vertices_.clear();
    adj_.clear();
    keyToIndex_.clear();
    edgeCount_ = 0;
}

size_t Graph::vertexCount() const {
    return vertices_.size();
}

size_t Graph::edgeCount() const {
    return edgeCount_;
}

} // namespace ds
} // namespace gw
