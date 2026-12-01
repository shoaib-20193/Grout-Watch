#ifndef GROUTWATCH_SERVICE_USER_STATE_MANAGER_H
#define GROUTWATCH_SERVICE_USER_STATE_MANAGER_H

#include "CatalogIndex.h"
#include "db/UserRepo.h"
#include "ds/Deque.h"
#include "ds/DoublyLinkedList.h"
#include "ds/DynamicArray.h"
#include "ds/HashTable.h"
#include "ds/Queue.h"
#include "ds/Stack.h"
#include "model/DomainTypes.h"
#include <string>

namespace gw {
namespace service {

struct MutationResult {
    bool ok;
    bool changed;
    int statusCode; // 200, 400, 404, 409, 500
    std::string message;
    MutationResult() : ok(true), changed(false), statusCode(200) {}
};

struct UndoResult {
    bool ok;
    bool undone;
    int statusCode;
    std::string message;
    std::string actionDescription;
    UndoResult() : ok(true), undone(false), statusCode(200) {}
};

/**
 * @brief Per-user in-memory collection state using custom DoublyLinkedList, Queue, Deque, Stack, and HashTable.
 */
struct UserSessionState {
    model::User user;
    model::UserPreferences preferences;
    ds::HashTable<int, model::UserMovieRecord> movieRecords;
    ds::DoublyLinkedList<int> watchlist;
    ds::Queue<int> nextUp;
    ds::Deque<model::RecentEntry> recentHistory;
    ds::Stack<model::UndoRecord> undoStack;

    UserSessionState() : movieRecords(63), recentHistory(24) {}
};

/**
 * @brief Coordinates SQLite persistence and custom in-memory DS state per user, including strict no-op-free Undo.
 */
class UserStateManager {
public:
    UserStateManager(db::UserRepo& userRepo, const CatalogIndex& catalog);

    void initialize();
    void reloadUserState(int userId);

    int activeUserId() const;
    bool setActiveUser(int userId, std::string& outError);
    void listUsers(ds::DynamicArray<model::User>& outUsers) const;
    bool createUser(const std::string& username, const std::string& displayName,
                    const std::string& bio, const std::string& avatarColor,
                    model::User& outUser, std::string& outError);

    const UserSessionState* getSession(int userId) const;
    UserSessionState* getMutableSession(int userId);

    MutationResult updateProfile(int userId, const std::string& displayName,
                                 const std::string& bio, const std::string& avatarColor);
    MutationResult updatePreferences(int userId, const model::UserPreferences& newPrefs);

    // Watchlist (DoublyLinkedList)
    MutationResult addToWatchlist(int userId, int movieId);
    MutationResult removeFromWatchlist(int userId, int movieId);
    MutationResult moveWatchlistItem(int userId, int movieId, int toPosition);

    // Next Up (Queue)
    MutationResult enqueueNextUp(int userId, int movieId);
    MutationResult removeFromNextUp(int userId, int movieId);
    MutationResult dequeueNextUp(int userId, int& outProcessedMovieId);

    // Watched, Favorite, Personal Rating (HashTable + SQLite)
    MutationResult setWatched(int userId, int movieId, bool watched);
    MutationResult setFavorite(int userId, int movieId, bool favorite);
    MutationResult setPersonalRating(int userId, int movieId, bool hasRating, int rating);

    // Recently Viewed (Deque, bounded by user's recentHistoryLimit)
    MutationResult recordRecentView(int userId, int movieId);
    MutationResult removeRecentView(int userId, int movieId);
    MutationResult clearRecentHistory(int userId);

    // Undo (Stack)
    UndoResult undoLast(int userId);

private:
    db::UserRepo& userRepo_;
    const CatalogIndex& catalog_;
    int activeUserId_;
    ds::HashTable<int, UserSessionState> sessions_;

    static std::string currentTimestamp();
    UserSessionState* requireSession(int userId, MutationResult& outRes);
    bool validateMovie(int movieId, MutationResult& outRes) const;
    model::UserMovieRecord getOrDefaultRecord(const UserSessionState& s, int movieId) const;
    void applyWatchedDB(int userId, UserSessionState& s, int movieId, bool watched);
    void applyFavoriteDB(int userId, UserSessionState& s, int movieId, bool favorite);
    void applyRatingDB(int userId, UserSessionState& s, int movieId, bool hasRating, int rating);
};

} // namespace service
} // namespace gw

#endif // GROUTWATCH_SERVICE_USER_STATE_MANAGER_H
