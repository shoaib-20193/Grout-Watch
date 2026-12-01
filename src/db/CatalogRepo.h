#ifndef GROUTWATCH_DB_CATALOG_REPO_H
#define GROUTWATCH_DB_CATALOG_REPO_H

#include "Database.h"
#include "ds/DynamicArray.h"
#include "ds/HashTable.h"
#include "model/DomainTypes.h"

namespace gw {
namespace db {

/**
 * @brief Read-only repository loading normalized catalog entities and relationships from SQLite.
 */
class CatalogRepo {
public:
    explicit CatalogRepo(Database& db);

    void loadAllGenres(ds::DynamicArray<model::Genre>& outGenres) const;
    void loadAllMoods(ds::DynamicArray<model::Mood>& outMoods) const;
    void loadAllActors(ds::DynamicArray<model::Actor>& outActors) const;
    void loadAllDirectors(ds::DynamicArray<model::Director>& outDirectors) const;
    void loadAllMovies(ds::DynamicArray<model::Movie>& outMovies,
                       const ds::HashTable<int, model::Actor>& actorMap) const;

private:
    Database& db_;
};

} // namespace db
} // namespace gw

#endif // GROUTWATCH_DB_CATALOG_REPO_H
