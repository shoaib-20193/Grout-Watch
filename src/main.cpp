#include "db/CatalogRepo.h"
#include "db/Database.h"
#include "db/UserRepo.h"
#include "http/ApiRoutes.h"
#include "http/HttpServer.h"
#include "service/CatalogIndex.h"
#include "service/UserStateManager.h"

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    std::string host = "127.0.0.1";
    int port = 8090;
    std::string env = "app";
    std::string dbPath = "";
    std::string webDir = "web";
    std::string schemaPath = "data/schema.sql";
    std::string seedPath = "data/catalog_seed.sql";
    std::string expansionPath = "data/catalog_expansion.sql";
    std::string importOnlyPath = "";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--env" && i + 1 < argc) {
            env = argv[++i];
        } else if (arg == "--db" && i + 1 < argc) {
            dbPath = argv[++i];
        } else if (arg == "--web" && i + 1 < argc) {
            webDir = argv[++i];
        } else if (arg == "--schema" && i + 1 < argc) {
            schemaPath = argv[++i];
        } else if (arg == "--seed" && i + 1 < argc) {
            seedPath = argv[++i];
        } else if (arg == "--expansion" && i + 1 < argc) {
            expansionPath = argv[++i];
        } else if (arg == "--import" && i + 1 < argc) {
            importOnlyPath = argv[++i];
        } else if (arg == "--help") {
            std::cout << "Usage: groutwatch_server [--port 8090] [--env app|dev|test] [--db path] [--web dir] [--import file]\n";
            return 0;
        }
    }

    if (dbPath.empty()) {
        if (env == "dev") dbPath = "runtime_data/groutwatch_dev.db";
        else if (env == "test") dbPath = "runtime_data/groutwatch_test.db";
        else dbPath = "runtime_data/groutwatch_app.db";
    }

    try {
        gw::db::Database database;
        database.open(dbPath);
        database.initializeSchemaAndSeed(schemaPath, seedPath);

        if (!importOnlyPath.empty()) {
            bool applied = database.applyIdempotentCatalog(importOnlyPath);
            if (!applied) {
                std::cerr << "Import file not found or empty: " << importOnlyPath << "\n";
                return 1;
            }
            gw::db::CatalogRepo catRepo(database);
            gw::service::CatalogIndex idx;
            idx.loadFromRepo(catRepo);
            std::cout << "Idempotent import succeeded: " << importOnlyPath << "\n"
                      << "  Catalog totals -> movies: " << idx.allMovies().size()
                      << ", actors: " << idx.allActors().size()
                      << ", directors: " << idx.allDirectors().size()
                      << ", genres: " << idx.allGenres().size()
                      << ", moods: " << idx.allMoods().size() << "\n";
            return 0;
        }

        database.applyIdempotentCatalog(expansionPath);

        gw::db::CatalogRepo catalogRepo(database);
        gw::db::UserRepo userRepo(database);

        gw::service::CatalogIndex catalogIndex;
        catalogIndex.loadFromRepo(catalogRepo);

        gw::service::UserStateManager userManager(userRepo, catalogIndex);
        userManager.initialize();

        gw::http::ApiContext apiContext(catalogIndex, userManager);
        gw::http::HttpServer server(host, port, webDir);
        server.setApiHandler(&gw::http::handleApiRoute, &apiContext);

        if (!server.start()) {
            std::cerr << "Unable to start HTTP server on " << host << ":" << port << "\n";
            return 1;
        }

        std::cout << "GroutWatch server listening on http://" << host << ":" << port << "\n"
                  << "  Environment: " << env << " | Database: " << dbPath << "\n"
                  << "  Loaded " << catalogIndex.allMovies().size() << " movies, "
                  << catalogIndex.allActors().size() << " actors, "
                  << catalogIndex.graphVertexCount() << " graph vertices, "
                  << catalogIndex.graphEdgeCount() << " graph edges.\n";
        std::cout.flush();

        server.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal startup error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
