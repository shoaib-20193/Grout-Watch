#ifndef GROUTWATCH_MODEL_DOMAIN_TYPES_H
#define GROUTWATCH_MODEL_DOMAIN_TYPES_H

#include "ds/DynamicArray.h"
#include <string>

namespace gw {
namespace model {

struct Genre {
    int id;
    std::string name;
    Genre() : id(0) {}
    Genre(int i, const std::string& n) : id(i), name(n) {}
};

struct Mood {
    int id;
    std::string name;
    Mood() : id(0) {}
    Mood(int i, const std::string& n) : id(i), name(n) {}
};

struct Actor {
    int id;
    std::string name;
    int birthYear;
    std::string country;
    std::string bio;
    Actor() : id(0), birthYear(0) {}
};

struct Director {
    int id;
    std::string name;
    int birthYear;
    std::string country;
    std::string bio;
    Director() : id(0), birthYear(0) {}
};

struct CastCredit {
    int actorId;
    std::string actorName;
    std::string characterName;
    int billingOrder;
    CastCredit() : actorId(0), billingOrder(0) {}
};

struct Movie {
    int id;
    std::string title;
    int releaseYear;
    int runtimeMinutes;
    double catalogRating;
    std::string language;
    std::string synopsis;
    std::string posterColor;

    ds::DynamicArray<int> genreIds;
    ds::DynamicArray<int> moodIds;
    ds::DynamicArray<int> directorIds;
    ds::DynamicArray<CastCredit> cast;

    Movie() : id(0), releaseYear(0), runtimeMinutes(0), catalogRating(0.0), posterColor("#1f3a5f") {}
};

struct PersonFilmCredit {
    int movieId;
    std::string movieTitle;
    int releaseYear;
    double catalogRating;
    std::string roleDetail; // Character name for actors, "Director" for directors
    PersonFilmCredit() : movieId(0), releaseYear(0), catalogRating(0.0) {}
};

struct User {
    int id;
    std::string username;
    std::string displayName;
    std::string bio;
    std::string avatarColor;
    std::string createdAt;
    User() : id(0), avatarColor("#3b82f6") {}
};

struct UserPreferences {
    int userId;
    ds::DynamicArray<int> preferredGenreIds;
    ds::DynamicArray<int> preferredMoodIds;
    ds::DynamicArray<int> preferredActorIds;
    ds::DynamicArray<int> preferredDirectorIds;
    bool hasDefaultMinRating;
    double defaultMinRating;
    bool hasDefaultMaxRuntime;
    int defaultMaxRuntime;
    int recentHistoryLimit;

    UserPreferences()
        : userId(0),
          hasDefaultMinRating(false),
          defaultMinRating(0.0),
          hasDefaultMaxRuntime(false),
          defaultMaxRuntime(0),
          recentHistoryLimit(20) {}
};

struct UserMovieRecord {
    int movieId;
    bool isWatched;
    bool isFavorite;
    bool hasPersonalRating;
    int personalRating; // 1..10 when hasPersonalRating is true
    std::string updatedAt;

    UserMovieRecord()
        : movieId(0),
          isWatched(false),
          isFavorite(false),
          hasPersonalRating(false),
          personalRating(0) {}
};

struct RecentEntry {
    int movieId;
    std::string viewedAt;

    RecentEntry() : movieId(0) {}
    RecentEntry(int id, const std::string& ts) : movieId(id), viewedAt(ts) {}

    bool operator==(const RecentEntry& other) const {
        return movieId == other.movieId;
    }
};

enum UndoActionType {
    UNDO_WATCHLIST_ADD = 1,
    UNDO_WATCHLIST_REMOVE = 2,
    UNDO_WATCHLIST_MOVE = 3,
    UNDO_NEXT_UP_ENQUEUE = 4,
    UNDO_NEXT_UP_REMOVE = 5,
    UNDO_NEXT_UP_DEQUEUE = 6,
    UNDO_SET_WATCHED = 7,
    UNDO_SET_FAVORITE = 8,
    UNDO_SET_RATING = 9
};

struct UndoRecord {
    UndoActionType type;
    int movieId;
    int previousPosition;
    int newPosition;
    bool previousBool;
    bool previousHasRating;
    int previousRating;

    UndoRecord()
        : type(UNDO_SET_WATCHED),
          movieId(0),
          previousPosition(-1),
          newPosition(-1),
          previousBool(false),
          previousHasRating(false),
          previousRating(0) {}
};

struct DiscoveryFilter {
    std::string searchQuery;
    ds::DynamicArray<int> genreIds;
    ds::DynamicArray<int> moodIds;
    ds::DynamicArray<int> actorIds;
    ds::DynamicArray<int> directorIds;
    bool hasMinRating;
    double minRating;
    bool hasMinRuntime;
    int minRuntime;
    bool hasMaxRuntime;
    int maxRuntime;
    std::string language;
    std::string watchedMode; // "all", "watched", "unwatched"
    std::string sortBy;      // "relevance", "rating_desc", "rating_asc", "title_asc", "year_desc", "year_asc", "runtime_asc", "runtime_desc"

    DiscoveryFilter()
        : hasMinRating(false),
          minRating(0.0),
          hasMinRuntime(false),
          minRuntime(0),
          hasMaxRuntime(false),
          maxRuntime(0),
          watchedMode("all"),
          sortBy("relevance") {}
};

struct DiscoveryResultItem {
    int movieId;
    int relevanceScore;
    DiscoveryResultItem() : movieId(0), relevanceScore(0) {}
    DiscoveryResultItem(int id, int score) : movieId(id), relevanceScore(score) {}
};

struct ConnectionStep {
    std::string kind; // "actor" or "movie"
    int entityId;
    std::string label;
    std::string detail; // Birth year/country or release year
    ConnectionStep() : entityId(0) {}
};

} // namespace model
} // namespace gw

#endif // GROUTWATCH_MODEL_DOMAIN_TYPES_H
