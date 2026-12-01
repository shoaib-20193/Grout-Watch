# GroutWatch — Implementation Phases & Simple Architecture

> **Release Status:** `v1.0` — **Completed** (2026-12-01)
> All 6 phases are implemented, compiled cleanly with `-Wall -Wextra -Wpedantic` (zero STL container headers), and verified via `ctest` (`test_ds` + `test_app`) and live HTTP endpoint/static-asset checks.

## Core Principles

- **Zero bloatware:** Small, readable modules with direct responsibility.
- **No STL containers anywhere in C++:** No `<vector>`, `<list>`, `<stack>`, `<queue>`, `<deque>`, `<map>`, `<unordered_map>`, `<set>`, or `<unordered_set>`. Only permitted standard headers (`<string>`, `<iostream>`, `<fstream>`, `<sstream>`, C utilities), WinSock2, and SQLite 3 (`sqlite3.h`).
- **Separate Data Structures folder (`src/ds/`):** Every required structure is implemented from scratch as a clean, reusable class with Rule-of-Three memory management, documented public methods (what it does + Big-O time complexity), and standalone unit tests independent of SQLite/HTTP.

---

## Simple Architecture

```text
Browser UI (web/: HTML / CSS / Vanilla JS)
        │  HTTP + JSON
        ▼
C++ HTTP Server & Router (src/http/)
        │
        ▼
Services & In-Memory DS (src/service/)  ◄──► Custom Data Structures (src/ds/)
        │
        ▼
SQLite Repositories (src/db/)           ◄──► SQLite 3 Files (runtime_data/*.db)
```

### Folder Layout

- `src/ds/` — Pure custom data structures (no SQL, no HTTP, no JSON)
- `src/model/` — Plain domain structs (`DomainTypes.h`)
- `src/util/` — Minimal JSON parser/builder (`Json.h` / `Json.cpp`)
- `src/db/` — SQLite connection wrapper, schema/seed loader, catalog & user repositories
- `src/service/` — `CatalogIndex` (discovery, AVL runtime filter, Graph BFS) & `UserStateManager` (collections, recent history, undo)
- `src/http/` — Single-threaded `select()` WinSock2 HTTP server + REST API routes + static file serving
- `src/main.cpp` — CLI flags (`--port`, `--db`, `--web`, `--env`), startup load, server loop
- `data/` — `schema.sql` and `catalog_seed.sql` (curated catalog loaded via `fstream`)
- `web/` — Static frontend (HTML, CSS, vanilla JS)
- `tests/` — `test_ds.cpp` (standalone DS tests) and `test_app.cpp` (SQLite/service/HTTP tests on isolated test DB)

### Custom Data Structures (`src/ds/`)

| # | Structure | Files | Genuine Role in GroutWatch | Complexity Highlights |
|---:|---|---|---|---|
| 1 | `HashTable<K, V>` | `HashTable.h/.tpp` | Fast O(1) avg lookup by canonical ID for movies, actors, directors, genres, moods, users, and user movie records; graph visited tracking | Insert/Find/Remove: O(1) avg, O(n) worst |
| 2 | `AVLTree<K, V>` | `AVLTree.h/.tpp` | Movie runtime index & range queries (`min_runtime`..`max_runtime`), sorted traversal | Insert/Delete/Find: O(log n); Range: O(log n + k) |
| 3 | `DoublyLinkedList<T>` | `DoublyLinkedList.h/.tpp` | Ordered **Want-to-Watch / Watchlist** with arbitrary insert, remove, and position reordering | Push/Pop ends: O(1); Insert/Remove/Move at index: O(n) |
| 4 | `Queue<T>` | `Queue.h/.tpp` | **Next Up** FIFO playlist (`enqueue`, `dequeue`, remove preserving FIFO) & **Graph BFS** queue | Enqueue/Dequeue/Front: O(1) |
| 5 | `Stack<T>` | `Stack.h/.tpp` | LIFO **Undo** history for collection mutations (only pushed after DB commit; no-ops never pushed) | Push/Pop/Top: O(1) |
| 6 | `Deque<T>` | `Deque.h/.tpp` | Bounded **Recently Viewed** history (max 20 per user, move-to-front on revisit, evict oldest at back) | Push/Pop front & back: O(1); Move-to-front: O(n), n <= 20 |
| 7 | `Graph` | `Graph.h/.cpp` | Bipartite **Actor–Movie Graph** with BFS shortest-path connection finder & recursive DFS component exploration | Add edge: O(1) avg; BFS/DFS: O(V + E) |
| * | `DynamicArray<T>` | `DynamicArray.h/.tpp` | Internal resizable array helper replacing `std::vector` across backend/JSON/Graph | Index: O(1); Append: O(1) amortized |

---

## Development Phases (`v1.0` Summary)

### Phase 1 — Toolchain, CMake & Project Skeleton `[COMPLETED]`
- [x] Verify MinGW-w64 GCC 14.2.0 (`-std=c++11`), CMake 3.30.4, Ninja, WinSock2, and SQLite 3 (`sqlite3.h` + `libsqlite3.a`).
- [x] Set up reproducible `CMakeLists.txt` (finds SQLite via toolchain `../opt`, `SQLITE3_ROOT`, or `find_package(SQLite3)`).
- [x] Establish clean directory layout and separate runtime DB paths (`app`, `dev`, `test`).

### Phase 2 — Custom Data Structures (`src/ds/`) & Standalone Tests `[COMPLETED]`
- [x] Implement `DynamicArray`, `DoublyLinkedList`, `Stack`, `Queue`, `Deque`, `AVLTree`, `HashTable`, and `Graph` in `src/ds/`.
- [x] Enforce Rule-of-Three (destructor, copy constructor, copy assignment), recursion in `AVLTree` and `Graph` DFS, iteration where appropriate, and docstrings with Big-O complexity on every public method.
- [x] Build and pass `tests/test_ds.cpp` covering empty state, single item, duplicates, missing-item removal, AVL rotations/deletions, hash collisions/rehash, deque capacity cap, graph BFS/DFS edge cases, and live-object leak checks.

### Phase 3 — SQLite Schema, Seed Catalog & Repository Layer (`data/`, `src/db/`) `[COMPLETED]`
- [x] Create normalized SQLite schema (`data/schema.sql`) with `PRAGMA foreign_keys = ON`, schema version table, and indexes.
- [x] Curate realistic seed dataset (`data/catalog_seed.sql`): 48 movies, 60 actors (including duplicate-name `"Chris Evans"` `#12` & `#57` and disconnected pair `#59` & `#60`), 16 directors, 14 genres, 8 moods, and 2 initial local users.
- [x] Implement `Database`, `CatalogRepo`, and `UserRepo` using parameterized SQL and transactions.
- [x] Ensure test DB reset verifies path safety (`safeRemoveTestDatabase`) and never touches app/dev DBs.

### Phase 4 — Core Backend & First Vertical Slice (`src/util/`, `src/service/`, `src/http/`) `[COMPLETED]`
- [x] Implement minimal `Json` parser/serializer (backed by `DynamicArray`).
- [x] Implement `CatalogIndex` loading catalog into `HashTable`, `AVLTree`, and `Graph` at startup.
- [x] Implement single-threaded `select()` WinSock2 `HttpServer` serving static files from `web/` and JSON API endpoints.
- [x] Vertical slice check: start server -> probe `/api/health`, `/api/discover`, and `/` static HTML over HTTP.

### Phase 5 — Full Application Features & Frontend Pages (`src/service/`, `src/http/`, `web/`) `[COMPLETED]`
- [x] **Discover:** relevance ranking (genre/mood/actor/director boost without silent exclusion), hard filters (title search, `min_rating`, `AVLTree` runtime range, language, watched status), sorting, clear filters, Surprise Me, and explicit opt-in preference ranking.
- [x] **Movie Details & Related Movies:** full metadata, cast/characters, directors, SVG poster (`/api/movies/:id/poster.svg`), user state badges, related movies.
- [x] **My Movies:** independent Watchlist (`DoublyLinkedList` with reorder), Next Up (`Queue` FIFO + process next), Watched, Favorites, Personal Ratings (1–10 separate from catalog rating).
- [x] **Undo:** `Stack` with strict no-op suppression and DB-before-push invariant + reload recovery fallback.
- [x] **People & Actor Connections:** browse/search actors & directors (empty search shows all), person filmographies, bipartite `Graph` BFS shortest path with canonical IDs and invalid-ID vs disconnected distinction.
- [x] **Profile, Preferences & Recently Viewed:** local user switch/create, per-user preferences, bounded `Deque` (20 items) persisted in SQLite.

### Phase 6 — Verification, Automated Tests & Documentation `[COMPLETED]`
- [x] Implement and run `tests/test_app.cpp` (DB persistence across restart, undo no-op/reorder restoration, recent history cap/move-to-front, Graph BFS correctness, isolation of test DB).
- [x] Verify live HTTP workflows and static frontend asset serving (`/` and `/api/*`). *(Live interactive browser click-through pending manual user launch via `.\build\groutwatch_server.exe --port 8090 --env app`.)*
- [x] Finalize `README.md` with build, run, test instructions, user guide, and complexity/DS overview.
