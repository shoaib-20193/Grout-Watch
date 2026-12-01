#include "db/CatalogRepo.h"
#include "db/Database.h"
#include "db/UserRepo.h"
#include "http/ApiRoutes.h"
#include "service/CatalogIndex.h"
#include "service/UserStateManager.h"
#include "util/Json.h"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace gw;

namespace {

const char* kTestDb = "runtime_data/groutwatch_test.db";

void testDatabaseSafetyAndForeignKeys() {
    // Refuses to remove non-test database paths
    bool refused = false;
    try {
        db::Database::safeRemoveTestDatabase("runtime_data/groutwatch_app.db");
    } catch (const std::runtime_error&) {
        refused = true;
    }
    assert(refused);

    db::Database::safeRemoveTestDatabase(kTestDb);

    db::Database database;
    database.open(kTestDb);
    database.initializeSchemaAndSeed("data/schema.sql", "data/catalog_seed.sql");

    // Verify foreign key enforcement blocks orphan inserts
    bool fkFailed = false;
    try {
        database.execScript("INSERT INTO movie_genres (movie_id, genre_id) VALUES (99999, 1);");
    } catch (const std::runtime_error&) {
        fkFailed = true;
    }
    assert(fkFailed);
    std::cout << "[PASS] DatabaseSafetyAndForeignKeys\n";
}

void testCatalogAndGraphAlgorithms() {
    db::Database database;
    database.open(kTestDb);
    db::CatalogRepo repo(database);
    service::CatalogIndex catalog;
    catalog.loadFromRepo(repo);

    assert(catalog.allMovies().size() == 48);
    assert(catalog.allActors().size() == 60);
    assert(catalog.allDirectors().size() == 16);
    assert(catalog.allGenres().size() == 14);
    assert(catalog.allMoods().size() == 8);

    // AVLTree runtime range query [90, 110]
    model::DiscoveryFilter rtFilter;
    rtFilter.hasMinRuntime = true;
    rtFilter.minRuntime = 90;
    rtFilter.hasMaxRuntime = true;
    rtFilter.maxRuntime = 110;
    ds::DynamicArray<model::DiscoveryResultItem> rtRes;
    catalog.discover(rtFilter, nullptr, rtRes);
    assert(!rtRes.empty());
    for (size_t i = 0; i < rtRes.size(); ++i) {
        const model::Movie* mv = catalog.findMovie(rtRes[i].movieId);
        assert(mv != nullptr);
        assert(mv->runtimeMinutes >= 90 && mv->runtimeMinutes <= 110);
    }

    // Soft ranking rule: genre selection ranks matches higher WITHOUT excluding non-matches
    model::DiscoveryFilter genreFilter;
    genreFilter.genreIds.pushBack(8); // Animation
    ds::DynamicArray<model::DiscoveryResultItem> allRanked;
    catalog.discover(genreFilter, nullptr, allRanked);
    assert(allRanked.size() == 48);
    const model::Movie* topMovie = catalog.findMovie(allRanked[0].movieId);
    assert(topMovie != nullptr && topMovie->genreIds.contains(8));

    // Strict filter: minRating excludes lower-rated films
    model::DiscoveryFilter ratingFilter;
    ratingFilter.hasMinRating = true;
    ratingFilter.minRating = 8.6;
    ds::DynamicArray<model::DiscoveryResultItem> highRated;
    catalog.discover(ratingFilter, nullptr, highRated);
    assert(highRated.size() > 0 && highRated.size() < 48);
    for (size_t i = 0; i < highRated.size(); ++i) {
        assert(catalog.findMovie(highRated[i].movieId)->catalogRating >= 8.6);
    }

    // People browsing: empty search returns all actors and directors
    ds::DynamicArray<model::Actor> allActs;
    catalog.searchActors("", allActs);
    assert(allActs.size() == 60);
    ds::DynamicArray<model::Director> allDirs;
    catalog.searchDirectors("", allDirs);
    assert(allDirs.size() == 16);

    // Duplicate display name canonical ID verification (Chris Evans #12 vs #57)
    const model::Actor* usChris = catalog.findActor(12);
    const model::Actor* ukChris = catalog.findActor(57);
    assert(usChris != nullptr && ukChris != nullptr);
    assert(usChris->name == "Chris Evans" && ukChris->name == "Chris Evans");
    assert(usChris->country == "USA" && ukChris->country == "UK");

    // Bipartite Graph BFS shortest path tests
    bool missA = false, missB = false, conn = false;
    int hops = 0;
    ds::DynamicArray<model::ConnectionStep> steps;

    // 1. Direct co-stars: DiCaprio (1) & Tom Hardy (4) in Inception (1)
    catalog.findActorConnection(1, 4, missA, missB, conn, steps, hops);
    assert(!missA && !missB && conn && hops == 1);
    assert(steps.size() == 3 && steps[1].kind == "movie" && steps[1].entityId == 1);

    // 2. Multi-hop: Chris Evans US (12) -> Chris Evans UK (57) via Knives Out (35) -> Daniel Craig (31) -> Glass Onion (36)
    catalog.findActorConnection(12, 57, missA, missB, conn, steps, hops);
    assert(!missA && !missB && conn && hops == 2);
    assert(steps.size() == 5);

    // 3. Same actor: distance 0
    catalog.findActorConnection(1, 1, missA, missB, conn, steps, hops);
    assert(!missA && !missB && conn && hops == 0 && steps.size() == 1);

    // 4. Disconnected valid actor: DiCaprio (1) vs Tariq Mahmood (59)
    catalog.findActorConnection(1, 59, missA, missB, conn, steps, hops);
    assert(!missA && !missB && !conn && steps.empty());

    // 5. Invalid actor ID distinguished from disconnected
    catalog.findActorConnection(1, 99999, missA, missB, conn, steps, hops);
    assert(!missA && missB && !conn);

    std::cout << "[PASS] CatalogAndGraphAlgorithms\n";
}

void testCollectionsUndoRecentAndPersistence() {
    {
        db::Database database;
        database.open(kTestDb);
        db::CatalogRepo catRepo(database);
        db::UserRepo userRepo(database);
        service::CatalogIndex catalog;
        catalog.loadFromRepo(catRepo);

        service::UserStateManager um(userRepo, catalog);
        um.initialize();

        // Use User 2 (Sana) which starts clean
        std::string err;
        assert(um.setActiveUser(2, err));
        int uid = 2;

        // 1. Watchlist ordered DoublyLinkedList + no-op + undo
        assert(um.addToWatchlist(uid, 10).changed);
        assert(um.addToWatchlist(uid, 20).changed);
        assert(um.addToWatchlist(uid, 30).changed);
        size_t depthBeforeNoOp = um.getSession(uid)->undoStack.size();
        assert(!um.addToWatchlist(uid, 20).changed); // duplicate add = no-op
        assert(um.getSession(uid)->undoStack.size() == depthBeforeNoOp);

        assert(!um.moveWatchlistItem(uid, 10, 0).changed); // move to same position = no-op
        assert(um.getSession(uid)->undoStack.size() == depthBeforeNoOp);

        assert(um.moveWatchlistItem(uid, 30, 0).changed); // [30, 10, 20]
        assert(um.getSession(uid)->watchlist.at(0) == 30);

        service::UndoResult undo1 = um.undoLast(uid); // revert move -> [10, 20, 30]
        assert(undo1.undone);
        assert(um.getSession(uid)->watchlist.at(0) == 10);
        assert(um.getSession(uid)->watchlist.at(2) == 30);

        // 2. Next Up FIFO Queue + process + undo
        assert(um.enqueueNextUp(uid, 5).changed);
        assert(um.enqueueNextUp(uid, 6).changed);
        assert(um.enqueueNextUp(uid, 7).changed);
        int processed = 0;
        assert(um.dequeueNextUp(uid, processed).changed);
        assert(processed == 5);
        assert(um.getSession(uid)->nextUp.front() == 6);
        assert(um.undoLast(uid).undone); // restores 5 to front
        assert(um.getSession(uid)->nextUp.front() == 5);

        // 3. Independent Watched / Favorite / Rating + no-ops
        assert(um.setWatched(uid, 10, true).changed);
        size_t d1 = um.getSession(uid)->undoStack.size();
        assert(!um.setWatched(uid, 10, true).changed); // already watched = no-op
        assert(um.getSession(uid)->undoStack.size() == d1);

        assert(!um.setFavorite(uid, 10, false).changed); // removing nonexistent favorite = no-op
        assert(um.getSession(uid)->undoStack.size() == d1);
        assert(um.setFavorite(uid, 10, true).changed);
        assert(!um.setFavorite(uid, 10, true).changed); // adding existing favorite = no-op

        assert(!um.setPersonalRating(uid, 10, true, 15).ok); // invalid range 1..10
        assert(um.setPersonalRating(uid, 10, true, 9).changed);
        size_t d2 = um.getSession(uid)->undoStack.size();
        assert(!um.setPersonalRating(uid, 10, true, 9).changed); // same value = no-op
        assert(um.getSession(uid)->undoStack.size() == d2);

        // 4. Recent History bounded Deque (limit 20) + move-to-front
        for (int m = 1; m <= 22; ++m) {
            assert(um.recordRecentView(uid, m).changed);
        }
        assert(um.getSession(uid)->recentHistory.size() == 20);
        assert(um.getSession(uid)->recentHistory.front().movieId == 22);
        assert(um.getSession(uid)->recentHistory.back().movieId == 3); // 1 and 2 evicted

        // Revisiting movie 5 moves it to front without duplicate
        assert(um.recordRecentView(uid, 5).changed);
        assert(um.getSession(uid)->recentHistory.size() == 20);
        assert(um.getSession(uid)->recentHistory.front().movieId == 5);
    }

    // Re-open database from disk to verify persistence across restart
    {
        db::Database database;
        database.open(kTestDb);
        db::CatalogRepo catRepo(database);
        db::UserRepo userRepo(database);
        service::CatalogIndex catalog;
        catalog.loadFromRepo(catRepo);
        service::UserStateManager um(userRepo, catalog);
        um.initialize();

        const service::UserSessionState* s = um.getSession(2);
        assert(s != nullptr);
        assert(s->watchlist.size() == 3);
        assert(s->watchlist.at(0) == 10 && s->watchlist.at(2) == 30);
        assert(s->nextUp.size() == 3 && s->nextUp.front() == 5);
        assert(s->recentHistory.size() == 20 && s->recentHistory.front().movieId == 5);
        const model::UserMovieRecord* rec = s->movieRecords.find(10);
        assert(rec != nullptr && rec->isWatched && rec->isFavorite && rec->hasPersonalRating && rec->personalRating == 9);
    }

    std::cout << "[PASS] CollectionsUndoRecentAndPersistence\n";
}

void testHttpApiRoutes() {
    db::Database database;
    database.open(kTestDb);
    db::CatalogRepo catRepo(database);
    db::UserRepo userRepo(database);
    service::CatalogIndex catalog;
    catalog.loadFromRepo(catRepo);
    service::UserStateManager um(userRepo, catalog);
    um.initialize();
    http::ApiContext ctx(catalog, um);

    // Health
    {
        http::HttpRequest req;
        req.method = "GET";
        req.path = "/api/health";
        http::HttpResponse res = http::handleApiRoute(req, &ctx);
        assert(res.statusCode == 200);
        util::JsonValue j;
        std::string err;
        assert(util::JsonValue::parse(res.body, j, err));
        assert(j.getBool("ok") && j.getInt("movies") == 48);
    }

    // Invalid actor ID vs disconnected actor
    {
        http::HttpRequest req;
        req.method = "GET";
        req.path = "/api/connections";
        req.queryString = "actor_a=1&actor_b=9999";
        http::HttpResponse res = http::handleApiRoute(req, &ctx);
        assert(res.statusCode == 404);
    }
    {
        http::HttpRequest req;
        req.method = "GET";
        req.path = "/api/connections";
        req.queryString = "actor_a=1&actor_b=59";
        http::HttpResponse res = http::handleApiRoute(req, &ctx);
        assert(res.statusCode == 200);
        util::JsonValue j;
        std::string err;
        assert(util::JsonValue::parse(res.body, j, err));
        assert(j.getBool("ok") && !j.getBool("connected"));
    }

    // Invalid rating input returns 400
    {
        http::HttpRequest req;
        req.method = "POST";
        req.path = "/api/user/rating";
        req.body = "{\"movie_id\":1,\"rating\":11}";
        http::HttpResponse res = http::handleApiRoute(req, &ctx);
        assert(res.statusCode == 400);
    }

    std::cout << "[PASS] HttpApiRoutes\n";
}

} // namespace

int main() {
    testDatabaseSafetyAndForeignKeys();
    testCatalogAndGraphAlgorithms();
    testCollectionsUndoRecentAndPersistence();
    testHttpApiRoutes();
    db::Database::safeRemoveTestDatabase(kTestDb);
    std::cout << "All GroutWatch integration tests passed.\n";
    return 0;
}
