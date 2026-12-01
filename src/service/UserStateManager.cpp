#include "UserStateManager.h"
#include <ctime>
#include <stdexcept>

namespace gw {
namespace service {

UserStateManager::UserStateManager(db::UserRepo& userRepo, const CatalogIndex& catalog)
    : userRepo_(userRepo), catalog_(catalog), activeUserId_(0), sessions_(17) {}

std::string UserStateManager::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* gmt = std::gmtime(&now);
    char buf[32];
    if (gmt != nullptr && std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", gmt) > 0) {
        return std::string(buf);
    }
    return "2026-12-01 00:00:00";
}

void UserStateManager::initialize() {
    sessions_.clear();
    activeUserId_ = 0;

    ds::DynamicArray<model::User> users;
    userRepo_.loadAllUsers(users);
    if (users.empty()) {
        model::User created = userRepo_.createUser("default", "Default Viewer", "Local GroutWatch viewer", "#3b82f6");
        users.pushBack(created);
    }

    for (size_t i = 0; i < users.size(); ++i) {
        reloadUserState(users[i].id);
        if (activeUserId_ == 0) {
            activeUserId_ = users[i].id;
        }
    }
}

void UserStateManager::reloadUserState(int userId) {
    model::User u;
    if (!userRepo_.findUserById(userId, u)) {
        return;
    }

    UserSessionState state;
    state.user = u;
    state.preferences = userRepo_.loadPreferences(userId);

    ds::DynamicArray<model::UserMovieRecord> records;
    userRepo_.loadUserMovieRecords(userId, records);
    for (size_t i = 0; i < records.size(); ++i) {
        state.movieRecords.insert(records[i].movieId, records[i]);
    }

    ds::DynamicArray<int> wl;
    userRepo_.loadWatchlistOrder(userId, wl);
    for (size_t i = 0; i < wl.size(); ++i) {
        state.watchlist.pushBack(wl[i]);
    }

    ds::DynamicArray<int> nu;
    userRepo_.loadNextUpOrder(userId, nu);
    for (size_t i = 0; i < nu.size(); ++i) {
        state.nextUp.enqueue(nu[i]);
    }

    ds::DynamicArray<model::RecentEntry> rh;
    userRepo_.loadRecentHistory(userId, rh);
    size_t limit = static_cast<size_t>(state.preferences.recentHistoryLimit > 0 ? state.preferences.recentHistoryLimit : 20);
    for (size_t i = 0; i < rh.size() && i < limit; ++i) {
        state.recentHistory.pushBack(rh[i]);
    }

    // Preserve existing undo stack if reloading after an in-memory sync fallback
    UserSessionState* existing = sessions_.find(userId);
    if (existing != nullptr) {
        state.undoStack = existing->undoStack;
    }

    sessions_.insert(userId, state);
}

int UserStateManager::activeUserId() const {
    return activeUserId_;
}

bool UserStateManager::setActiveUser(int userId, std::string& outError) {
    if (!sessions_.contains(userId)) {
        reloadUserState(userId);
        if (!sessions_.contains(userId)) {
            outError = "User not found";
            return false;
        }
    }
    activeUserId_ = userId;
    return true;
}

void UserStateManager::listUsers(ds::DynamicArray<model::User>& outUsers) const {
    userRepo_.loadAllUsers(outUsers);
}

bool UserStateManager::createUser(const std::string& username, const std::string& displayName,
                                  const std::string& bio, const std::string& avatarColor,
                                  model::User& outUser, std::string& outError) {
    if (username.empty() || displayName.empty()) {
        outError = "Username and display name are required";
        return false;
    }
    try {
        outUser = userRepo_.createUser(username, displayName, bio, avatarColor);
        reloadUserState(outUser.id);
        return true;
    } catch (const std::exception& ex) {
        outError = ex.what();
        return false;
    }
}

const UserSessionState* UserStateManager::getSession(int userId) const {
    return sessions_.find(userId);
}

UserSessionState* UserStateManager::getMutableSession(int userId) {
    return sessions_.find(userId);
}

UserSessionState* UserStateManager::requireSession(int userId, MutationResult& outRes) {
    UserSessionState* s = sessions_.find(userId);
    if (s == nullptr) {
        outRes.ok = false;
        outRes.statusCode = 404;
        outRes.message = "User not found";
    }
    return s;
}

bool UserStateManager::validateMovie(int movieId, MutationResult& outRes) const {
    if (catalog_.findMovie(movieId) == nullptr) {
        outRes.ok = false;
        outRes.statusCode = 404;
        outRes.message = "Movie not found";
        return false;
    }
    return true;
}

model::UserMovieRecord UserStateManager::getOrDefaultRecord(const UserSessionState& s, int movieId) const {
    const model::UserMovieRecord* found = s.movieRecords.find(movieId);
    if (found != nullptr) {
        return *found;
    }
    model::UserMovieRecord emptyRec;
    emptyRec.movieId = movieId;
    return emptyRec;
}

MutationResult UserStateManager::updateProfile(int userId, const std::string& displayName,
                                               const std::string& bio, const std::string& avatarColor) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr) return res;

    if (displayName.empty()) {
        res.ok = false;
        res.statusCode = 400;
        res.message = "Display name cannot be empty";
        return res;
    }
    try {
        userRepo_.updateUserProfile(userId, displayName, bio, avatarColor);
        s->user.displayName = displayName;
        s->user.bio = bio;
        if (!avatarColor.empty()) s->user.avatarColor = avatarColor;
        res.changed = true;
        res.message = "Profile updated";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::updatePreferences(int userId, const model::UserPreferences& newPrefs) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr) return res;

    model::UserPreferences clean = newPrefs;
    clean.userId = userId;
    if (clean.recentHistoryLimit <= 0) {
        clean.recentHistoryLimit = 20;
    }
    try {
        userRepo_.savePreferences(clean);
        s->preferences = clean;
        // Trim in-memory recent history if user lowered limit
        bool trimmed = false;
        while (s->recentHistory.size() > static_cast<size_t>(clean.recentHistoryLimit)) {
            s->recentHistory.popBack();
            trimmed = true;
        }
        if (trimmed) {
            userRepo_.replaceRecentHistory(userId, s->recentHistory.toArray());
        }
        res.changed = true;
        res.message = "Preferences saved";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::addToWatchlist(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    if (s->watchlist.contains(movieId)) {
        res.changed = false;
        res.message = "Movie is already in Watchlist";
        return res;
    }

    ds::DynamicArray<int> nextOrder = s->watchlist.toArray();
    nextOrder.pushBack(movieId);

    try {
        userRepo_.replaceWatchlistOrder(userId, nextOrder);
        try {
            s->watchlist.pushBack(movieId);
            model::UndoRecord rec;
            rec.type = model::UNDO_WATCHLIST_ADD;
            rec.movieId = movieId;
            rec.newPosition = static_cast<int>(s->watchlist.size() - 1);
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Added to Watchlist";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::removeFromWatchlist(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    int prevPos = s->watchlist.indexOf(movieId);
    if (prevPos < 0) {
        res.changed = false;
        res.message = "Movie is not in Watchlist";
        return res;
    }

    ds::DynamicArray<int> nextOrder = s->watchlist.toArray();
    nextOrder.removeAt(static_cast<size_t>(prevPos));

    try {
        userRepo_.replaceWatchlistOrder(userId, nextOrder);
        try {
            s->watchlist.removeAt(static_cast<size_t>(prevPos));
            model::UndoRecord rec;
            rec.type = model::UNDO_WATCHLIST_REMOVE;
            rec.movieId = movieId;
            rec.previousPosition = prevPos;
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Removed from Watchlist";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::moveWatchlistItem(int userId, int movieId, int toPosition) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    int fromPos = s->watchlist.indexOf(movieId);
    if (fromPos < 0) {
        res.ok = false;
        res.statusCode = 404;
        res.message = "Movie is not in Watchlist";
        return res;
    }
    if (toPosition < 0 || static_cast<size_t>(toPosition) >= s->watchlist.size()) {
        res.ok = false;
        res.statusCode = 400;
        res.message = "Target position out of bounds";
        return res;
    }
    if (fromPos == toPosition) {
        res.changed = false;
        res.message = "Movie is already at that position";
        return res;
    }

    ds::DoublyLinkedList<int> copyList(s->watchlist);
    copyList.moveIndex(static_cast<size_t>(fromPos), static_cast<size_t>(toPosition));
    ds::DynamicArray<int> nextOrder = copyList.toArray();

    try {
        userRepo_.replaceWatchlistOrder(userId, nextOrder);
        try {
            s->watchlist.moveIndex(static_cast<size_t>(fromPos), static_cast<size_t>(toPosition));
            model::UndoRecord rec;
            rec.type = model::UNDO_WATCHLIST_MOVE;
            rec.movieId = movieId;
            rec.previousPosition = fromPos;
            rec.newPosition = toPosition;
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Watchlist reordered";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::enqueueNextUp(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    if (s->nextUp.contains(movieId)) {
        res.changed = false;
        res.message = "Movie is already in Next Up";
        return res;
    }

    ds::DynamicArray<int> nextOrder = s->nextUp.toArray();
    nextOrder.pushBack(movieId);

    try {
        userRepo_.replaceNextUpOrder(userId, nextOrder);
        try {
            s->nextUp.enqueue(movieId);
            model::UndoRecord rec;
            rec.type = model::UNDO_NEXT_UP_ENQUEUE;
            rec.movieId = movieId;
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Added to Next Up queue";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::removeFromNextUp(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    ds::DynamicArray<int> current = s->nextUp.toArray();
    int pos = current.indexOf(movieId);
    if (pos < 0) {
        res.changed = false;
        res.message = "Movie is not in Next Up";
        return res;
    }

    current.removeAt(static_cast<size_t>(pos));
    try {
        userRepo_.replaceNextUpOrder(userId, current);
        try {
            s->nextUp.removeValue(movieId);
            model::UndoRecord rec;
            rec.type = model::UNDO_NEXT_UP_REMOVE;
            rec.movieId = movieId;
            rec.previousPosition = pos;
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Removed from Next Up";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::dequeueNextUp(int userId, int& outProcessedMovieId) {
    outProcessedMovieId = 0;
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr) return res;

    if (s->nextUp.empty()) {
        res.changed = false;
        res.message = "Next Up queue is empty";
        return res;
    }

    int frontMovie = s->nextUp.front();
    ds::DynamicArray<int> nextOrder = s->nextUp.toArray();
    nextOrder.removeAt(0);

    try {
        userRepo_.replaceNextUpOrder(userId, nextOrder);
        try {
            s->nextUp.tryDequeue(outProcessedMovieId);
            model::UndoRecord rec;
            rec.type = model::UNDO_NEXT_UP_DEQUEUE;
            rec.movieId = frontMovie;
            rec.previousPosition = 0;
            s->undoStack.push(rec);
        } catch (...) {
            reloadUserState(userId);
            throw;
        }
        res.changed = true;
        res.message = "Processed next movie from queue";
    } catch (const std::exception& ex) {
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

void UserStateManager::applyWatchedDB(int userId, UserSessionState& s, int movieId, bool watched) {
    model::UserMovieRecord nextRec = getOrDefaultRecord(s, movieId);
    nextRec.isWatched = watched;
    nextRec.updatedAt = currentTimestamp();
    userRepo_.upsertMovieRecord(userId, nextRec);
    if (!nextRec.isWatched && !nextRec.isFavorite && !nextRec.hasPersonalRating) {
        s.movieRecords.remove(movieId);
    } else {
        s.movieRecords.insert(movieId, nextRec);
    }
}

void UserStateManager::applyFavoriteDB(int userId, UserSessionState& s, int movieId, bool favorite) {
    model::UserMovieRecord nextRec = getOrDefaultRecord(s, movieId);
    nextRec.isFavorite = favorite;
    nextRec.updatedAt = currentTimestamp();
    userRepo_.upsertMovieRecord(userId, nextRec);
    if (!nextRec.isWatched && !nextRec.isFavorite && !nextRec.hasPersonalRating) {
        s.movieRecords.remove(movieId);
    } else {
        s.movieRecords.insert(movieId, nextRec);
    }
}

void UserStateManager::applyRatingDB(int userId, UserSessionState& s, int movieId, bool hasRating, int rating) {
    model::UserMovieRecord nextRec = getOrDefaultRecord(s, movieId);
    nextRec.hasPersonalRating = hasRating;
    nextRec.personalRating = hasRating ? rating : 0;
    nextRec.updatedAt = currentTimestamp();
    userRepo_.upsertMovieRecord(userId, nextRec);
    if (!nextRec.isWatched && !nextRec.isFavorite && !nextRec.hasPersonalRating) {
        s.movieRecords.remove(movieId);
    } else {
        s.movieRecords.insert(movieId, nextRec);
    }
}

MutationResult UserStateManager::setWatched(int userId, int movieId, bool watched) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    model::UserMovieRecord cur = getOrDefaultRecord(*s, movieId);
    if (cur.isWatched == watched) {
        res.changed = false;
        res.message = watched ? "Movie is already marked watched" : "Movie is already unwatched";
        return res;
    }

    try {
        applyWatchedDB(userId, *s, movieId, watched);
        model::UndoRecord undo;
        undo.type = model::UNDO_SET_WATCHED;
        undo.movieId = movieId;
        undo.previousBool = cur.isWatched;
        s->undoStack.push(undo);
        res.changed = true;
        res.message = watched ? "Marked as watched" : "Marked as unwatched";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::setFavorite(int userId, int movieId, bool favorite) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    model::UserMovieRecord cur = getOrDefaultRecord(*s, movieId);
    if (cur.isFavorite == favorite) {
        res.changed = false;
        res.message = favorite ? "Movie is already in favorites" : "Movie is not in favorites";
        return res;
    }

    try {
        applyFavoriteDB(userId, *s, movieId, favorite);
        model::UndoRecord undo;
        undo.type = model::UNDO_SET_FAVORITE;
        undo.movieId = movieId;
        undo.previousBool = cur.isFavorite;
        s->undoStack.push(undo);
        res.changed = true;
        res.message = favorite ? "Added to favorites" : "Removed from favorites";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::setPersonalRating(int userId, int movieId, bool hasRating, int rating) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    if (hasRating && (rating < 1 || rating > 10)) {
        res.ok = false;
        res.statusCode = 400;
        res.message = "Personal rating must be between 1 and 10";
        return res;
    }

    model::UserMovieRecord cur = getOrDefaultRecord(*s, movieId);
    if (cur.hasPersonalRating == hasRating && (!hasRating || cur.personalRating == rating)) {
        res.changed = false;
        res.message = "Personal rating is unchanged";
        return res;
    }

    try {
        applyRatingDB(userId, *s, movieId, hasRating, rating);
        model::UndoRecord undo;
        undo.type = model::UNDO_SET_RATING;
        undo.movieId = movieId;
        undo.previousHasRating = cur.hasPersonalRating;
        undo.previousRating = cur.personalRating;
        s->undoStack.push(undo);
        res.changed = true;
        res.message = hasRating ? "Personal rating saved" : "Personal rating cleared";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::recordRecentView(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr || !validateMovie(movieId, res)) return res;

    size_t limit = static_cast<size_t>(s->preferences.recentHistoryLimit > 0 ? s->preferences.recentHistoryLimit : 20);
    ds::Deque<model::RecentEntry> nextDeque(s->recentHistory);

    std::string nowTs = currentTimestamp();
    model::RecentEntry target(movieId, nowTs);
    int existingIdx = nextDeque.indexOf(target);
    if (existingIdx >= 0) {
        nextDeque.at(static_cast<size_t>(existingIdx)).viewedAt = nowTs;
        nextDeque.moveIndexToFront(static_cast<size_t>(existingIdx));
    } else {
        nextDeque.pushFront(target);
    }
    while (nextDeque.size() > limit) {
        nextDeque.popBack();
    }

    try {
        userRepo_.replaceRecentHistory(userId, nextDeque.toArray());
        s->recentHistory = nextDeque;
        res.changed = true;
        res.message = "Recorded recent view";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::removeRecentView(int userId, int movieId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr) return res;

    model::RecentEntry probe(movieId, "");
    int idx = s->recentHistory.indexOf(probe);
    if (idx < 0) {
        res.changed = false;
        res.message = "Movie not found in recent history";
        return res;
    }

    ds::Deque<model::RecentEntry> nextDeque(s->recentHistory);
    nextDeque.removeAt(static_cast<size_t>(idx));

    try {
        userRepo_.replaceRecentHistory(userId, nextDeque.toArray());
        s->recentHistory = nextDeque;
        res.changed = true;
        res.message = "Removed from recent history";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

MutationResult UserStateManager::clearRecentHistory(int userId) {
    MutationResult res;
    UserSessionState* s = requireSession(userId, res);
    if (s == nullptr) return res;

    if (s->recentHistory.empty()) {
        res.changed = false;
        res.message = "Recent history is already empty";
        return res;
    }

    try {
        ds::DynamicArray<model::RecentEntry> emptyArr;
        userRepo_.replaceRecentHistory(userId, emptyArr);
        s->recentHistory.clear();
        res.changed = true;
        res.message = "Cleared recent history";
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

UndoResult UserStateManager::undoLast(int userId) {
    UndoResult res;
    UserSessionState* s = sessions_.find(userId);
    if (s == nullptr) {
        res.ok = false;
        res.statusCode = 404;
        res.message = "User not found";
        return res;
    }
    if (s->undoStack.empty()) {
        res.undone = false;
        res.message = "Nothing to undo";
        return res;
    }

    model::UndoRecord rec = s->undoStack.top();
    try {
        switch (rec.type) {
            case model::UNDO_WATCHLIST_ADD: {
                ds::DoublyLinkedList<int> nextList(s->watchlist);
                nextList.removeValue(rec.movieId);
                userRepo_.replaceWatchlistOrder(userId, nextList.toArray());
                s->watchlist = nextList;
                res.actionDescription = "Reverted adding movie to Watchlist";
                break;
            }
            case model::UNDO_WATCHLIST_REMOVE: {
                ds::DoublyLinkedList<int> nextList(s->watchlist);
                size_t insertPos = static_cast<size_t>(rec.previousPosition);
                if (insertPos > nextList.size()) insertPos = nextList.size();
                nextList.insertAt(insertPos, rec.movieId);
                userRepo_.replaceWatchlistOrder(userId, nextList.toArray());
                s->watchlist = nextList;
                res.actionDescription = "Restored removed movie to Watchlist";
                break;
            }
            case model::UNDO_WATCHLIST_MOVE: {
                ds::DoublyLinkedList<int> nextList(s->watchlist);
                int curIdx = nextList.indexOf(rec.movieId);
                if (curIdx >= 0 && rec.previousPosition >= 0 &&
                    static_cast<size_t>(rec.previousPosition) < nextList.size()) {
                    nextList.moveIndex(static_cast<size_t>(curIdx), static_cast<size_t>(rec.previousPosition));
                }
                userRepo_.replaceWatchlistOrder(userId, nextList.toArray());
                s->watchlist = nextList;
                res.actionDescription = "Restored Watchlist order";
                break;
            }
            case model::UNDO_NEXT_UP_ENQUEUE: {
                ds::Queue<int> nextQ(s->nextUp);
                nextQ.removeValue(rec.movieId);
                userRepo_.replaceNextUpOrder(userId, nextQ.toArray());
                s->nextUp = nextQ;
                res.actionDescription = "Reverted adding movie to Next Up";
                break;
            }
            case model::UNDO_NEXT_UP_REMOVE:
            case model::UNDO_NEXT_UP_DEQUEUE: {
                ds::DynamicArray<int> arr = s->nextUp.toArray();
                size_t insertPos = (rec.type == model::UNDO_NEXT_UP_DEQUEUE)
                                       ? 0
                                       : static_cast<size_t>(rec.previousPosition);
                if (insertPos > arr.size()) insertPos = arr.size();
                if (!arr.contains(rec.movieId)) {
                    arr.insertAt(insertPos, rec.movieId);
                }
                userRepo_.replaceNextUpOrder(userId, arr);
                ds::Queue<int> restored;
                for (size_t i = 0; i < arr.size(); ++i) restored.enqueue(arr[i]);
                s->nextUp = restored;
                res.actionDescription = (rec.type == model::UNDO_NEXT_UP_DEQUEUE)
                                            ? "Restored processed movie to front of Next Up"
                                            : "Restored removed movie to Next Up";
                break;
            }
            case model::UNDO_SET_WATCHED: {
                applyWatchedDB(userId, *s, rec.movieId, rec.previousBool);
                res.actionDescription = rec.previousBool ? "Restored watched status" : "Reverted watched status";
                break;
            }
            case model::UNDO_SET_FAVORITE: {
                applyFavoriteDB(userId, *s, rec.movieId, rec.previousBool);
                res.actionDescription = rec.previousBool ? "Restored favorite status" : "Reverted favorite status";
                break;
            }
            case model::UNDO_SET_RATING: {
                applyRatingDB(userId, *s, rec.movieId, rec.previousHasRating, rec.previousRating);
                res.actionDescription = "Restored previous personal rating";
                break;
            }
        }
        s->undoStack.pop();
        res.undone = true;
        res.message = res.actionDescription;
    } catch (const std::exception& ex) {
        reloadUserState(userId);
        res.ok = false;
        res.statusCode = 500;
        res.message = ex.what();
    }
    return res;
}

} // namespace service
} // namespace gw
