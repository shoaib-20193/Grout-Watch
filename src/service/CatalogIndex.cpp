#include "CatalogIndex.h"
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace gw {
namespace service {

CatalogIndex::CatalogIndex()
    : moviesById_(127),
      actorsById_(127),
      directorsById_(31),
      genresById_(31),
      moodsById_(31) {}

std::string CatalogIndex::toLower(const std::string& s) {
    std::string out(s);
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

bool CatalogIndex::containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return toLower(haystack).find(toLower(needle)) != std::string::npos;
}

std::string CatalogIndex::actorGraphKey(int actorId) {
    std::ostringstream oss;
    oss << "A:" << actorId;
    return oss.str();
}

std::string CatalogIndex::movieGraphKey(int movieId) {
    std::ostringstream oss;
    oss << "M:" << movieId;
    return oss.str();
}

void CatalogIndex::loadFromRepo(const db::CatalogRepo& repo) {
    moviesById_.clear();
    actorsById_.clear();
    directorsById_.clear();
    genresById_.clear();
    moodsById_.clear();
    allMovies_.clear();
    allActors_.clear();
    allDirectors_.clear();
    allGenres_.clear();
    allMoods_.clear();
    allLanguages_.clear();
    runtimeIndex_.clear();
    actorMovieGraph_.clear();

    repo.loadAllGenres(allGenres_);
    for (size_t i = 0; i < allGenres_.size(); ++i) {
        genresById_.insert(allGenres_[i].id, allGenres_[i]);
    }

    repo.loadAllMoods(allMoods_);
    for (size_t i = 0; i < allMoods_.size(); ++i) {
        moodsById_.insert(allMoods_[i].id, allMoods_[i]);
    }

    repo.loadAllActors(allActors_);
    for (size_t i = 0; i < allActors_.size(); ++i) {
        actorsById_.insert(allActors_[i].id, allActors_[i]);
        actorMovieGraph_.addVertex(actorGraphKey(allActors_[i].id), 1, allActors_[i].id, allActors_[i].name);
    }

    repo.loadAllDirectors(allDirectors_);
    for (size_t i = 0; i < allDirectors_.size(); ++i) {
        directorsById_.insert(allDirectors_[i].id, allDirectors_[i]);
    }

    repo.loadAllMovies(allMovies_, actorsById_);
    ds::HashTable<std::string, bool> seenLang(31);
    for (size_t i = 0; i < allMovies_.size(); ++i) {
        const model::Movie& m = allMovies_[i];
        moviesById_.insert(m.id, m);

        if (!m.language.empty() && !seenLang.contains(m.language)) {
            seenLang.insert(m.language, true);
            allLanguages_.pushBack(m.language);
        }

        // Index runtime in AVLTree
        ds::DynamicArray<int>* bucket = runtimeIndex_.find(m.runtimeMinutes);
        if (bucket != nullptr) {
            bucket->pushBack(m.id);
        } else {
            ds::DynamicArray<int> arr;
            arr.pushBack(m.id);
            runtimeIndex_.insert(m.runtimeMinutes, arr);
        }

        // Build bipartite Actor-Movie Graph edges from database cast
        std::string mKey = movieGraphKey(m.id);
        actorMovieGraph_.addVertex(mKey, 2, m.id, m.title);
        for (size_t c = 0; c < m.cast.size(); ++c) {
            actorMovieGraph_.addEdge(actorGraphKey(m.cast[c].actorId), mKey);
        }
    }
}

const model::Movie* CatalogIndex::findMovie(int movieId) const { return moviesById_.find(movieId); }
const model::Actor* CatalogIndex::findActor(int actorId) const { return actorsById_.find(actorId); }
const model::Director* CatalogIndex::findDirector(int directorId) const { return directorsById_.find(directorId); }
const model::Genre* CatalogIndex::findGenre(int genreId) const { return genresById_.find(genreId); }
const model::Mood* CatalogIndex::findMood(int moodId) const { return moodsById_.find(moodId); }

const ds::DynamicArray<model::Movie>& CatalogIndex::allMovies() const { return allMovies_; }
const ds::DynamicArray<model::Actor>& CatalogIndex::allActors() const { return allActors_; }
const ds::DynamicArray<model::Director>& CatalogIndex::allDirectors() const { return allDirectors_; }
const ds::DynamicArray<model::Genre>& CatalogIndex::allGenres() const { return allGenres_; }
const ds::DynamicArray<model::Mood>& CatalogIndex::allMoods() const { return allMoods_; }
const ds::DynamicArray<std::string>& CatalogIndex::allLanguages() const { return allLanguages_; }

void CatalogIndex::discover(const model::DiscoveryFilter& filter,
                            const ds::HashTable<int, model::UserMovieRecord>* userRecords,
                            ds::DynamicArray<model::DiscoveryResultItem>& outResults) const {
    outResults.clear();

    // Candidate IDs: use AVLTree runtime range query when runtime bounds are given
    ds::DynamicArray<int> candidateIds;
    if (filter.hasMinRuntime || filter.hasMaxRuntime) {
        int lo = filter.hasMinRuntime ? filter.minRuntime : 0;
        int hi = filter.hasMaxRuntime ? filter.maxRuntime : 100000;
        if (lo > hi) {
            return;
        }
        ds::DynamicArray<ds::DynamicArray<int> > buckets;
        runtimeIndex_.rangeQuery(lo, hi, buckets);
        for (size_t b = 0; b < buckets.size(); ++b) {
            for (size_t j = 0; j < buckets[b].size(); ++j) {
                candidateIds.pushBack(buckets[b][j]);
            }
        }
    } else {
        for (size_t i = 0; i < allMovies_.size(); ++i) {
            candidateIds.pushBack(allMovies_[i].id);
        }
    }

    std::string qLower = toLower(filter.searchQuery);
    std::string langLower = toLower(filter.language);

    for (size_t i = 0; i < candidateIds.size(); ++i) {
        const model::Movie* m = moviesById_.find(candidateIds[i]);
        if (m == nullptr) continue;

        // Genuine exclusion filters
        if (filter.hasMinRating && m->catalogRating < filter.minRating) {
            continue;
        }
        if (!langLower.empty() && langLower != "all" && toLower(m->language) != langLower) {
            continue;
        }
        if (filter.watchedMode == "watched" || filter.watchedMode == "unwatched") {
            bool isWatched = false;
            if (userRecords != nullptr) {
                const model::UserMovieRecord* rec = userRecords->find(m->id);
                if (rec != nullptr) isWatched = rec->isWatched;
            }
            if (filter.watchedMode == "watched" && !isWatched) continue;
            if (filter.watchedMode == "unwatched" && isWatched) continue;
        }

        std::string titleLower = toLower(m->title);
        if (!qLower.empty() && titleLower.find(qLower) == std::string::npos) {
            continue;
        }

        // Soft relevance scoring: genre, mood, actor, director influence ranking without excluding
        int score = static_cast<int>(m->catalogRating * 10.0 + 0.5);
        if (!qLower.empty()) {
            if (titleLower == qLower) score += 200;
            else if (titleLower.find(qLower) == 0) score += 100;
            else score += 40;
        }

        for (size_t g = 0; g < filter.genreIds.size(); ++g) {
            if (m->genreIds.contains(filter.genreIds[g])) {
                score += 30;
            }
        }
        for (size_t md = 0; md < filter.moodIds.size(); ++md) {
            if (m->moodIds.contains(filter.moodIds[md])) {
                score += 25;
            }
        }
        for (size_t d = 0; d < filter.directorIds.size(); ++d) {
            if (m->directorIds.contains(filter.directorIds[d])) {
                score += 35;
            }
        }
        for (size_t a = 0; a < filter.actorIds.size(); ++a) {
            bool hasActor = false;
            for (size_t c = 0; c < m->cast.size(); ++c) {
                if (m->cast[c].actorId == filter.actorIds[a]) {
                    hasActor = true;
                    break;
                }
            }
            if (hasActor) {
                score += 35;
            }
        }

        outResults.pushBack(model::DiscoveryResultItem(m->id, score));
    }

    sortResults(outResults, filter.sortBy.empty() ? "relevance" : filter.sortBy);
}

bool CatalogIndex::comesBefore(const model::DiscoveryResultItem& a,
                               const model::DiscoveryResultItem& b,
                               const std::string& sortBy) const {
    const model::Movie* ma = moviesById_.find(a.movieId);
    const model::Movie* mb = moviesById_.find(b.movieId);
    if (ma == nullptr || mb == nullptr) return a.movieId < b.movieId;

    if (sortBy == "rating_desc") {
        if (ma->catalogRating != mb->catalogRating) return ma->catalogRating > mb->catalogRating;
    } else if (sortBy == "rating_asc") {
        if (ma->catalogRating != mb->catalogRating) return ma->catalogRating < mb->catalogRating;
    } else if (sortBy == "title_asc") {
        std::string ta = toLower(ma->title);
        std::string tb = toLower(mb->title);
        if (ta != tb) return ta < tb;
    } else if (sortBy == "year_desc") {
        if (ma->releaseYear != mb->releaseYear) return ma->releaseYear > mb->releaseYear;
    } else if (sortBy == "year_asc") {
        if (ma->releaseYear != mb->releaseYear) return ma->releaseYear < mb->releaseYear;
    } else if (sortBy == "runtime_asc") {
        if (ma->runtimeMinutes != mb->runtimeMinutes) return ma->runtimeMinutes < mb->runtimeMinutes;
    } else if (sortBy == "runtime_desc") {
        if (ma->runtimeMinutes != mb->runtimeMinutes) return ma->runtimeMinutes > mb->runtimeMinutes;
    } else {
        // Default: relevance descending, then catalog rating descending
        if (a.relevanceScore != b.relevanceScore) return a.relevanceScore > b.relevanceScore;
        if (ma->catalogRating != mb->catalogRating) return ma->catalogRating > mb->catalogRating;
    }
    return ma->id < mb->id;
}

void CatalogIndex::mergeSortResults(ds::DynamicArray<model::DiscoveryResultItem>& items,
                                    ds::DynamicArray<model::DiscoveryResultItem>& scratch,
                                    size_t left, size_t right, const std::string& sortBy) const {
    if (right - left <= 1) {
        return;
    }
    size_t mid = left + (right - left) / 2;
    mergeSortResults(items, scratch, left, mid, sortBy);
    mergeSortResults(items, scratch, mid, right, sortBy);

    size_t i = left;
    size_t j = mid;
    size_t k = left;
    while (i < mid && j < right) {
        if (comesBefore(items[i], items[j], sortBy)) {
            scratch[k++] = items[i++];
        } else {
            scratch[k++] = items[j++];
        }
    }
    while (i < mid) scratch[k++] = items[i++];
    while (j < right) scratch[k++] = items[j++];
    for (size_t idx = left; idx < right; ++idx) {
        items[idx] = scratch[idx];
    }
}

void CatalogIndex::sortResults(ds::DynamicArray<model::DiscoveryResultItem>& items, const std::string& sortBy) const {
    if (items.size() <= 1) return;
    ds::DynamicArray<model::DiscoveryResultItem> scratch;
    scratch.resize(items.size());
    mergeSortResults(items, scratch, 0, items.size(), sortBy);
}

bool CatalogIndex::surpriseMe(const model::DiscoveryFilter& filter,
                              const ds::HashTable<int, model::UserMovieRecord>* userRecords,
                              int& outMovieId) const {
    ds::DynamicArray<model::DiscoveryResultItem> results;
    model::DiscoveryFilter f = filter;
    f.sortBy = "relevance";
    discover(f, userRecords, results);
    if (results.empty()) {
        return false;
    }
    // Prefer top half of relevance-ranked candidates so preferences influence surprise picks
    size_t poolSize = (results.size() > 6) ? (results.size() / 2) : results.size();
    size_t chosen = static_cast<size_t>(std::rand()) % poolSize;
    outMovieId = results[chosen].movieId;
    return true;
}

void CatalogIndex::getRelatedMovies(int movieId, size_t limit, ds::DynamicArray<model::Movie>& outRelated) const {
    outRelated.clear();
    const model::Movie* target = findMovie(movieId);
    if (target == nullptr || limit == 0) {
        return;
    }

    // Use Graph 2-hop actor neighbors as strong co-star signal
    ds::HashTable<int, int> scoreByMovie(63);
    ds::DynamicArray<ds::GraphVertex> castVertices;
    if (actorMovieGraph_.neighbors(movieGraphKey(movieId), castVertices)) {
        for (size_t i = 0; i < castVertices.size(); ++i) {
            ds::DynamicArray<ds::GraphVertex> actorMovies;
            if (actorMovieGraph_.neighbors(castVertices[i].key, actorMovies)) {
                for (size_t j = 0; j < actorMovies.size(); ++j) {
                    int candId = actorMovies[j].entityId;
                    if (candId == movieId) continue;
                    int* cur = scoreByMovie.find(candId);
                    if (cur != nullptr) *cur += 20;
                    else scoreByMovie.insert(candId, 20);
                }
            }
        }
    }

    ds::DynamicArray<model::DiscoveryResultItem> scored;
    for (size_t i = 0; i < allMovies_.size(); ++i) {
        const model::Movie& cand = allMovies_[i];
        if (cand.id == movieId) continue;

        int score = 0;
        const int* actorBonus = scoreByMovie.find(cand.id);
        if (actorBonus != nullptr) score += *actorBonus;

        for (size_t g = 0; g < target->genreIds.size(); ++g) {
            if (cand.genreIds.contains(target->genreIds[g])) score += 12;
        }
        for (size_t md = 0; md < target->moodIds.size(); ++md) {
            if (cand.moodIds.contains(target->moodIds[md])) score += 10;
        }
        for (size_t d = 0; d < target->directorIds.size(); ++d) {
            if (cand.directorIds.contains(target->directorIds[d])) score += 25;
        }
        if (score > 0) {
            scored.pushBack(model::DiscoveryResultItem(cand.id, score));
        }
    }

    sortResults(scored, "relevance");
    size_t count = (scored.size() < limit) ? scored.size() : limit;
    for (size_t i = 0; i < count; ++i) {
        const model::Movie* m = findMovie(scored[i].movieId);
        if (m != nullptr) outRelated.pushBack(*m);
    }
}

void CatalogIndex::searchActors(const std::string& query, ds::DynamicArray<model::Actor>& outActors) const {
    outActors.clear();
    for (size_t i = 0; i < allActors_.size(); ++i) {
        if (containsIgnoreCase(allActors_[i].name, query)) {
            outActors.pushBack(allActors_[i]);
        }
    }
}

void CatalogIndex::searchDirectors(const std::string& query, ds::DynamicArray<model::Director>& outDirectors) const {
    outDirectors.clear();
    for (size_t i = 0; i < allDirectors_.size(); ++i) {
        if (containsIgnoreCase(allDirectors_[i].name, query)) {
            outDirectors.pushBack(allDirectors_[i]);
        }
    }
}

void CatalogIndex::getActorFilmography(int actorId, ds::DynamicArray<model::PersonFilmCredit>& outCredits) const {
    outCredits.clear();
    ds::DynamicArray<ds::GraphVertex> movieNodes;
    if (!actorMovieGraph_.neighbors(actorGraphKey(actorId), movieNodes)) {
        return;
    }
    for (size_t i = 0; i < movieNodes.size(); ++i) {
        const model::Movie* m = findMovie(movieNodes[i].entityId);
        if (m == nullptr) continue;
        model::PersonFilmCredit credit;
        credit.movieId = m->id;
        credit.movieTitle = m->title;
        credit.releaseYear = m->releaseYear;
        credit.catalogRating = m->catalogRating;
        for (size_t c = 0; c < m->cast.size(); ++c) {
            if (m->cast[c].actorId == actorId) {
                credit.roleDetail = m->cast[c].characterName;
                break;
            }
        }
        outCredits.pushBack(credit);
    }
}

void CatalogIndex::getDirectorFilmography(int directorId, ds::DynamicArray<model::PersonFilmCredit>& outCredits) const {
    outCredits.clear();
    for (size_t i = 0; i < allMovies_.size(); ++i) {
        if (allMovies_[i].directorIds.contains(directorId)) {
            model::PersonFilmCredit credit;
            credit.movieId = allMovies_[i].id;
            credit.movieTitle = allMovies_[i].title;
            credit.releaseYear = allMovies_[i].releaseYear;
            credit.catalogRating = allMovies_[i].catalogRating;
            credit.roleDetail = "Director";
            outCredits.pushBack(credit);
        }
    }
}

void CatalogIndex::findActorConnection(int actorIdA,
                                       int actorIdB,
                                       bool& outActorAMissing,
                                       bool& outActorBMissing,
                                       bool& outConnected,
                                       ds::DynamicArray<model::ConnectionStep>& outSteps,
                                       int& outMovieHops) const {
    outSteps.clear();
    outMovieHops = 0;
    outConnected = false;
    outActorAMissing = !actorsById_.contains(actorIdA);
    outActorBMissing = !actorsById_.contains(actorIdB);
    if (outActorAMissing || outActorBMissing) {
        return;
    }

    ds::DynamicArray<ds::GraphVertex> path;
    if (!actorMovieGraph_.bfsShortestPath(actorGraphKey(actorIdA), actorGraphKey(actorIdB), path)) {
        return;
    }

    outConnected = true;
    outMovieHops = static_cast<int>((path.size() > 0 ? path.size() - 1 : 0) / 2);
    for (size_t i = 0; i < path.size(); ++i) {
        model::ConnectionStep step;
        if (path[i].kind == 1) {
            step.kind = "actor";
            step.entityId = path[i].entityId;
            const model::Actor* a = findActor(path[i].entityId);
            step.label = a ? a->name : path[i].label;
            if (a) {
                std::ostringstream oss;
                oss << a->country;
                if (a->birthYear > 0) oss << " (" << a->birthYear << ")";
                step.detail = oss.str();
            }
        } else {
            step.kind = "movie";
            step.entityId = path[i].entityId;
            const model::Movie* m = findMovie(path[i].entityId);
            step.label = m ? m->title : path[i].label;
            if (m) {
                std::ostringstream oss;
                oss << m->releaseYear;
                step.detail = oss.str();
            }
        }
        outSteps.pushBack(step);
    }
}

size_t CatalogIndex::graphVertexCount() const { return actorMovieGraph_.vertexCount(); }
size_t CatalogIndex::graphEdgeCount() const { return actorMovieGraph_.edgeCount(); }
size_t CatalogIndex::avlRuntimeBucketCount() const { return runtimeIndex_.size(); }

} // namespace service
} // namespace gw
