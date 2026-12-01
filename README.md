# GroutWatch — Personalized Movie Discovery & Tracking Platform

GroutWatch is a C++11 desktop-browser movie discovery, people exploration, and personal tracking application built around **self-implemented data structures** (in `src/ds/`) and **SQLite 3** persistence, with **zero C++ STL containers**.

---

## Architecture

- **`src/ds/`** — Standalone, reusable custom data structures (no STL containers, no SQL, no HTTP):
  - `HashTable<K, V>` (`HashTable.h/.tpp`) — Separate chaining with FNV-1a string hashing & SplitMix64 integer mixing; $O(1)$ average lookup for movies, actors, directors, genres, moods, users, and user movie records.
  - `AVLTree<K, V>` (`AVLTree.h/.tpp`) — Recursive self-balancing BST indexing movie runtimes for $O(\log n + k)$ range queries (`min_runtime`..`max_runtime`).
  - `DoublyLinkedList<T>` (`DoublyLinkedList.h/.tpp`) — Ordered **Want to Watch / Watchlist** supporting position-preserving insert, remove, and reorder.
  - `Queue<T>` (`Queue.h/.tpp`) — Linked FIFO queue powering **Next Up** (`enqueue`, `dequeue`, FIFO-preserving remove) and **Graph BFS**.
  - `Stack<T>` (`Stack.h/.tpp`) — Linked LIFO **Undo** stack (pushes only after successful SQLite commit; suppresses no-ops).
  - `Deque<T>` (`Deque.h/.tpp`) — Circular-buffer **Recently Viewed** history (bounded to user's configurable limit, default 20, move-to-front on revisit, pop-back eviction).
  - `Graph` (`Graph.h/.cpp`) — Undirected bipartite Actor–Movie adjacency-list graph with BFS shortest path (`Queue`) and recursive DFS reachability.
  - `DynamicArray<T>` (`DynamicArray.h/.tpp`) — Contiguous resizable array helper used across the project instead of `std::vector`.
- **`src/model/`** — Plain domain structs (`DomainTypes.h`).
- **`src/util/`** — Minimal JSON parser/builder (`Json.h/.cpp`).
- **`src/db/`** — SQLite 3 RAII connection, transaction guard, schema/seed loader (`Database`), and parameterized repositories (`CatalogRepo`, `UserRepo`).
- **`src/service/`** — `CatalogIndex` (in-memory indexes, discovery scoring, Graph BFS) and `UserStateManager` (per-user DS state, SQLite sync, Undo).
- **`src/http/`** — Single-threaded `select()` WinSock2 HTTP/1.1 server (`HttpServer`) and REST API (`ApiRoutes`).
- **`data/`** — `schema.sql` and `catalog_seed.sql` (48 movies, 60 actors, 16 directors, 14 genres, 8 moods, 2 local users).
- **`web/`** — Static HTML, CSS, and vanilla JS frontend.
- **`tests/`** — Independent DS unit tests (`test_ds.cpp`) and end-to-end DB/service/API integration tests (`test_app.cpp`).

---

## Build Instructions

Prerequisites: CMake 3.16+, Ninja (or Make/Visual Studio), C++11 compiler (MinGW-w64 GCC 14.2.0 tested), and SQLite 3 development header/library (`sqlite3.h` + `libsqlite3`).

```powershell
# Configure (auto-discovers SQLite3 from toolchain opt/ or pass -DSQLITE3_ROOT=...)
cmake -B build -G Ninja

# Build all libraries, server, and test executables
cmake --build build
```

---

## Run Tests

```powershell
# Run standalone Data Structures tests and isolated App Integration tests
ctest --test-dir build --output-on-failure
```

Tests run against `runtime_data/groutwatch_test.db` and clean up safely without touching `runtime_data/groutwatch_app.db`.

---

## Run the Application

Run from the project root directory:

```powershell
.\build\groutwatch_server.exe --port 8090 --env app
```

Then open **http://127.0.0.1:8090** in your browser.

Optional flags:
- `--port <num>` (default `8090`)
- `--env app|dev|test` (selects separate SQLite file under `runtime_data/`)
- `--db <path>` (explicit SQLite file path)
- `--web <dir>` (default `web`)

---

## Quick User Guide

1. **Discover:** Search titles, apply hard filters (`Min Rating`, `Min/Max Runtime` powered by `AVLTree`, `Language`, `Watched`), boost ranking via genres/moods/actors/directors without hiding unmatched films, use **Apply My Preferences**, **Clear Filters**, or **Surprise Me**.
2. **Movie Details:** Click any movie card to view full metadata, cast, directors, SVG poster, related movies, and manage your independent **Watchlist**, **Next Up**, **Watched**, **Favorite**, and **Personal Rating (1–10)** states. Viewing records automatically in **Recently Viewed**.
3. **My Movies:** Manage **Want to Watch** (reorder up/down), **Next Up** (process next FIFO item), **Watched**, **Favorites**, and **My Ratings**. Click **Undo** in the top bar anytime to revert actual collection changes.
4. **People:** Switch between **Actors** and **Directors** and search by name (empty shows all); click any person for bio and filmography.
5. **Connections:** Pick two actors by canonical ID (disambiguating identical names such as the two *Chris Evans* entries `#12` and `#57`) to compute the shortest movie-actor path via bipartite `Graph` BFS.
6. **Activity & Profile:** Inspect/delete/clear Recently Viewed (`Deque`), switch or create local user profiles, and save per-user discovery preferences and history limit.
