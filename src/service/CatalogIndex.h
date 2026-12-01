#ifndef GROUTWATCH_SERVICE_CATALOG_INDEX_H
#define GROUTWATCH_SERVICE_CATALOG_INDEX_H

#include "db/CatalogRepo.h"
#include "ds/AVLTree.h"
#include "ds/DynamicArray.h"
#include "ds/Graph.h"
#include "ds/HashTable.h"
#include "model/DomainTypes.h"
#include <string>

namespace gw {
namespace service {

/**
 * @brief In-memory catalog index backed by custom HashTable, AVLTree, and bipartite Graph.
 */
class CatalogIndex {
public:
    CatalogIndex();

    // Loads catalog data from SQLite repository and constructs HashTables, AVLTree, and Graph.
    void loadFromRepo(const db::CatalogRepo& repo);

    // Lookup helpers using custom HashTable
    const model::Movie* findMovie(int movieId) const;
    const model::Actor* findActor(int actorId) const;
    const model::Director* findDirector(int directorId) const;
    const model::Genre* findGenre(int genreId) const;
    const model::Mood* findMood(int moodId) const;

    const ds::DynamicArray<model::Movie>& allMovies() const;
    const ds::DynamicArray<model::Actor>& allActors() const;
    const ds::DynamicArray<model::Director>& allDirectors() const;
    const ds::DynamicArray<model::Genre>& allGenres() const;
    const ds::DynamicArray<model::Mood>& allMoods() const;
    const ds::DynamicArray<std::string>& allLanguages() const;

    // Discovery using AVLTree runtime range query + hard exclusion filters + soft preference ranking.
    void discover(const model::DiscoveryFilter& filter,
                  const ds::HashTable<int, model::UserMovieRecord>* userRecords,
                  ds::DynamicArray<model::DiscoveryResultItem>& outResults) const;

    // Picks a random movie matching hard constraints (weighted toward higher relevance).
    bool surpriseMe(const model::DiscoveryFilter& filter,
                    const ds::HashTable<int, model::UserMovieRecord>* userRecords,
                    int& outMovieId) const;

    // Computes related movies using bipartite Graph neighbors + shared genres/moods/directors.
    void getRelatedMovies(int movieId, size_t limit, ds::DynamicArray<model::Movie>& outRelated) const;

    // People browsing/searching (empty query returns all).
    void searchActors(const std::string& query, ds::DynamicArray<model::Actor>& outActors) const;
    void searchDirectors(const std::string& query, ds::DynamicArray<model::Director>& outDirectors) const;

    // Filmography lookups.
    void getActorFilmography(int actorId, ds::DynamicArray<model::PersonFilmCredit>& outCredits) const;
    void getDirectorFilmography(int directorId, ds::DynamicArray<model::PersonFilmCredit>& outCredits) const;

    // Bipartite Graph BFS shortest-path connection between two canonical actor IDs.
    void findActorConnection(int actorIdA,
                             int actorIdB,
                             bool& outActorAMissing,
                             bool& outActorBMissing,
                             bool& outConnected,
                             ds::DynamicArray<model::ConnectionStep>& outSteps,
                             int& outMovieHops) const;

    // Stats for diagnostics / UI
    size_t graphVertexCount() const;
    size_t graphEdgeCount() const;
    size_t avlRuntimeBucketCount() const;

private:
    ds::HashTable<int, model::Movie> moviesById_;
    ds::HashTable<int, model::Actor> actorsById_;
    ds::HashTable<int, model::Director> directorsById_;
    ds::HashTable<int, model::Genre> genresById_;
    ds::HashTable<int, model::Mood> moodsById_;

    ds::DynamicArray<model::Movie> allMovies_;
    ds::DynamicArray<model::Actor> allActors_;
    ds::DynamicArray<model::Director> allDirectors_;
    ds::DynamicArray<model::Genre> allGenres_;
    ds::DynamicArray<model::Mood> allMoods_;
    ds::DynamicArray<std::string> allLanguages_;

    ds::AVLTree<int, ds::DynamicArray<int> > runtimeIndex_;
    ds::Graph actorMovieGraph_;

    static std::string toLower(const std::string& s);
    static bool containsIgnoreCase(const std::string& haystack, const std::string& needle);
    static std::string actorGraphKey(int actorId);
    static std::string movieGraphKey(int movieId);
    void sortResults(ds::DynamicArray<model::DiscoveryResultItem>& items, const std::string& sortBy) const;
    void mergeSortResults(ds::DynamicArray<model::DiscoveryResultItem>& items,
                          ds::DynamicArray<model::DiscoveryResultItem>& scratch,
                          size_t left, size_t right, const std::string& sortBy) const;
    bool comesBefore(const model::DiscoveryResultItem& a,
                     const model::DiscoveryResultItem& b,
                     const std::string& sortBy) const;
};

} // namespace service
} // namespace gw

#endif // GROUTWATCH_SERVICE_CATALOG_INDEX_H
