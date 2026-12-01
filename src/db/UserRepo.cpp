#include "UserRepo.h"
#include <stdexcept>

namespace gw {
namespace db {

UserRepo::UserRepo(Database& db) : db_(db) {}

void UserRepo::loadAllUsers(ds::DynamicArray<model::User>& outUsers) const {
    outUsers.clear();
    Statement stmt(db_.handle(),
                   "SELECT u.id, u.username, u.display_name, COALESCE(p.bio, ''), "
                   "COALESCE(p.avatar_color, '#3b82f6'), u.created_at "
                   "FROM users u LEFT JOIN user_profiles p ON u.id = p.user_id "
                   "ORDER BY u.id ASC;");
    while (stmt.stepRow()) {
        model::User u;
        u.id = stmt.columnInt(0);
        u.username = stmt.columnText(1);
        u.displayName = stmt.columnText(2);
        u.bio = stmt.columnText(3);
        u.avatarColor = stmt.columnText(4);
        u.createdAt = stmt.columnText(5);
        outUsers.pushBack(u);
    }
}

bool UserRepo::findUserById(int userId, model::User& outUser) const {
    Statement stmt(db_.handle(),
                   "SELECT u.id, u.username, u.display_name, COALESCE(p.bio, ''), "
                   "COALESCE(p.avatar_color, '#3b82f6'), u.created_at "
                   "FROM users u LEFT JOIN user_profiles p ON u.id = p.user_id "
                   "WHERE u.id = ?1;");
    stmt.bindInt(1, userId);
    if (!stmt.stepRow()) {
        return false;
    }
    outUser.id = stmt.columnInt(0);
    outUser.username = stmt.columnText(1);
    outUser.displayName = stmt.columnText(2);
    outUser.bio = stmt.columnText(3);
    outUser.avatarColor = stmt.columnText(4);
    outUser.createdAt = stmt.columnText(5);
    return true;
}

model::User UserRepo::createUser(const std::string& username, const std::string& displayName,
                                 const std::string& bio, const std::string& avatarColor) {
    if (username.empty() || displayName.empty()) {
        throw std::invalid_argument("Username and display name are required");
    }
    Transaction tx(db_.handle());
    int newUserId = 0;
    {
        Statement stmt(db_.handle(), "INSERT INTO users (username, display_name) VALUES (?1, ?2);");
        stmt.bindText(1, username);
        stmt.bindText(2, displayName);
        stmt.stepDone();
        newUserId = static_cast<int>(sqlite3_last_insert_rowid(db_.handle()));
    }
    {
        Statement stmt(db_.handle(), "INSERT INTO user_profiles (user_id, bio, avatar_color) VALUES (?1, ?2, ?3);");
        stmt.bindInt(1, newUserId);
        stmt.bindText(2, bio);
        stmt.bindText(3, avatarColor.empty() ? "#3b82f6" : avatarColor);
        stmt.stepDone();
    }
    {
        Statement stmt(db_.handle(), "INSERT INTO user_preferences (user_id, recent_history_limit) VALUES (?1, 20);");
        stmt.bindInt(1, newUserId);
        stmt.stepDone();
    }
    tx.commit();

    model::User created;
    findUserById(newUserId, created);
    return created;
}

void UserRepo::updateUserProfile(int userId, const std::string& displayName, const std::string& bio,
                                 const std::string& avatarColor) {
    if (displayName.empty()) {
        throw std::invalid_argument("Display name cannot be empty");
    }
    Transaction tx(db_.handle());
    {
        Statement stmt(db_.handle(), "UPDATE users SET display_name = ?1 WHERE id = ?2;");
        stmt.bindText(1, displayName);
        stmt.bindInt(2, userId);
        stmt.stepDone();
    }
    {
        Statement stmt(db_.handle(),
                       "INSERT INTO user_profiles (user_id, bio, avatar_color) VALUES (?1, ?2, ?3) "
                       "ON CONFLICT(user_id) DO UPDATE SET bio = excluded.bio, avatar_color = excluded.avatar_color;");
        stmt.bindInt(1, userId);
        stmt.bindText(2, bio);
        stmt.bindText(3, avatarColor.empty() ? "#3b82f6" : avatarColor);
        stmt.stepDone();
    }
    tx.commit();
}

model::UserPreferences UserRepo::loadPreferences(int userId) const {
    model::UserPreferences prefs;
    prefs.userId = userId;

    {
        Statement stmt(db_.handle(),
                       "SELECT default_min_rating, default_max_runtime, recent_history_limit "
                       "FROM user_preferences WHERE user_id = ?1;");
        stmt.bindInt(1, userId);
        if (stmt.stepRow()) {
            if (!stmt.isNull(0)) {
                prefs.hasDefaultMinRating = true;
                prefs.defaultMinRating = stmt.columnDouble(0);
            }
            if (!stmt.isNull(1)) {
                prefs.hasDefaultMaxRuntime = true;
                prefs.defaultMaxRuntime = stmt.columnInt(1);
            }
            prefs.recentHistoryLimit = stmt.columnInt(2);
            if (prefs.recentHistoryLimit <= 0) {
                prefs.recentHistoryLimit = 20;
            }
        }
    }

    {
        Statement stmt(db_.handle(), "SELECT genre_id FROM user_preferred_genres WHERE user_id = ?1 ORDER BY genre_id;");
        stmt.bindInt(1, userId);
        while (stmt.stepRow()) prefs.preferredGenreIds.pushBack(stmt.columnInt(0));
    }
    {
        Statement stmt(db_.handle(), "SELECT mood_id FROM user_preferred_moods WHERE user_id = ?1 ORDER BY mood_id;");
        stmt.bindInt(1, userId);
        while (stmt.stepRow()) prefs.preferredMoodIds.pushBack(stmt.columnInt(0));
    }
    {
        Statement stmt(db_.handle(), "SELECT actor_id FROM user_preferred_actors WHERE user_id = ?1 ORDER BY actor_id;");
        stmt.bindInt(1, userId);
        while (stmt.stepRow()) prefs.preferredActorIds.pushBack(stmt.columnInt(0));
    }
    {
        Statement stmt(db_.handle(), "SELECT director_id FROM user_preferred_directors WHERE user_id = ?1 ORDER BY director_id;");
        stmt.bindInt(1, userId);
        while (stmt.stepRow()) prefs.preferredDirectorIds.pushBack(stmt.columnInt(0));
    }

    return prefs;
}

void UserRepo::savePreferences(const model::UserPreferences& prefs) {
    int limit = (prefs.recentHistoryLimit > 0) ? prefs.recentHistoryLimit : 20;
    Transaction tx(db_.handle());

    {
        Statement stmt(db_.handle(),
                       "INSERT INTO user_preferences (user_id, default_min_rating, default_max_runtime, recent_history_limit) "
                       "VALUES (?1, ?2, ?3, ?4) "
                       "ON CONFLICT(user_id) DO UPDATE SET "
                       "default_min_rating = excluded.default_min_rating, "
                       "default_max_runtime = excluded.default_max_runtime, "
                       "recent_history_limit = excluded.recent_history_limit;");
        stmt.bindInt(1, prefs.userId);
        if (prefs.hasDefaultMinRating) stmt.bindDouble(2, prefs.defaultMinRating);
        else stmt.bindNull(2);
        if (prefs.hasDefaultMaxRuntime) stmt.bindInt(3, prefs.defaultMaxRuntime);
        else stmt.bindNull(3);
        stmt.bindInt(4, limit);
        stmt.stepDone();
    }

    {
        Statement del(db_.handle(), "DELETE FROM user_preferred_genres WHERE user_id = ?1;");
        del.bindInt(1, prefs.userId);
        del.stepDone();
        Statement ins(db_.handle(), "INSERT OR IGNORE INTO user_preferred_genres (user_id, genre_id) VALUES (?1, ?2);");
        for (size_t i = 0; i < prefs.preferredGenreIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, prefs.userId);
            ins.bindInt(2, prefs.preferredGenreIds[i]);
            ins.stepDone();
        }
    }
    {
        Statement del(db_.handle(), "DELETE FROM user_preferred_moods WHERE user_id = ?1;");
        del.bindInt(1, prefs.userId);
        del.stepDone();
        Statement ins(db_.handle(), "INSERT OR IGNORE INTO user_preferred_moods (user_id, mood_id) VALUES (?1, ?2);");
        for (size_t i = 0; i < prefs.preferredMoodIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, prefs.userId);
            ins.bindInt(2, prefs.preferredMoodIds[i]);
            ins.stepDone();
        }
    }
    {
        Statement del(db_.handle(), "DELETE FROM user_preferred_actors WHERE user_id = ?1;");
        del.bindInt(1, prefs.userId);
        del.stepDone();
        Statement ins(db_.handle(), "INSERT OR IGNORE INTO user_preferred_actors (user_id, actor_id) VALUES (?1, ?2);");
        for (size_t i = 0; i < prefs.preferredActorIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, prefs.userId);
            ins.bindInt(2, prefs.preferredActorIds[i]);
            ins.stepDone();
        }
    }
    {
        Statement del(db_.handle(), "DELETE FROM user_preferred_directors WHERE user_id = ?1;");
        del.bindInt(1, prefs.userId);
        del.stepDone();
        Statement ins(db_.handle(), "INSERT OR IGNORE INTO user_preferred_directors (user_id, director_id) VALUES (?1, ?2);");
        for (size_t i = 0; i < prefs.preferredDirectorIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, prefs.userId);
            ins.bindInt(2, prefs.preferredDirectorIds[i]);
            ins.stepDone();
        }
    }

    tx.commit();
}

void UserRepo::loadUserMovieRecords(int userId, ds::DynamicArray<model::UserMovieRecord>& outRecords) const {
    outRecords.clear();
    Statement stmt(db_.handle(),
                   "SELECT movie_id, is_watched, is_favorite, personal_rating, updated_at "
                   "FROM user_movie_records WHERE user_id = ?1;");
    stmt.bindInt(1, userId);
    while (stmt.stepRow()) {
        model::UserMovieRecord rec;
        rec.movieId = stmt.columnInt(0);
        rec.isWatched = stmt.columnInt(1) != 0;
        rec.isFavorite = stmt.columnInt(2) != 0;
        if (!stmt.isNull(3)) {
            rec.hasPersonalRating = true;
            rec.personalRating = stmt.columnInt(3);
        }
        rec.updatedAt = stmt.columnText(4);
        outRecords.pushBack(rec);
    }
}

void UserRepo::loadWatchlistOrder(int userId, ds::DynamicArray<int>& outMovieIds) const {
    outMovieIds.clear();
    Statement stmt(db_.handle(),
                   "SELECT movie_id FROM watchlist_order WHERE user_id = ?1 ORDER BY position ASC;");
    stmt.bindInt(1, userId);
    while (stmt.stepRow()) {
        outMovieIds.pushBack(stmt.columnInt(0));
    }
}

void UserRepo::loadNextUpOrder(int userId, ds::DynamicArray<int>& outMovieIds) const {
    outMovieIds.clear();
    Statement stmt(db_.handle(),
                   "SELECT movie_id FROM next_up_order WHERE user_id = ?1 ORDER BY position ASC;");
    stmt.bindInt(1, userId);
    while (stmt.stepRow()) {
        outMovieIds.pushBack(stmt.columnInt(0));
    }
}

void UserRepo::loadRecentHistory(int userId, ds::DynamicArray<model::RecentEntry>& outRecent) const {
    outRecent.clear();
    Statement stmt(db_.handle(),
                   "SELECT movie_id, viewed_at FROM recent_history WHERE user_id = ?1 ORDER BY position ASC;");
    stmt.bindInt(1, userId);
    while (stmt.stepRow()) {
        outRecent.pushBack(model::RecentEntry(stmt.columnInt(0), stmt.columnText(1)));
    }
}

void UserRepo::replaceWatchlistOrder(int userId, const ds::DynamicArray<int>& orderedMovieIds) {
    Transaction tx(db_.handle());
    {
        Statement del(db_.handle(), "DELETE FROM watchlist_order WHERE user_id = ?1;");
        del.bindInt(1, userId);
        del.stepDone();
    }
    {
        Statement ins(db_.handle(), "INSERT INTO watchlist_order (user_id, movie_id, position) VALUES (?1, ?2, ?3);");
        for (size_t i = 0; i < orderedMovieIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, userId);
            ins.bindInt(2, orderedMovieIds[i]);
            ins.bindInt(3, static_cast<int>(i));
            ins.stepDone();
        }
    }
    tx.commit();
}

void UserRepo::replaceNextUpOrder(int userId, const ds::DynamicArray<int>& orderedMovieIds) {
    Transaction tx(db_.handle());
    {
        Statement del(db_.handle(), "DELETE FROM next_up_order WHERE user_id = ?1;");
        del.bindInt(1, userId);
        del.stepDone();
    }
    {
        Statement ins(db_.handle(), "INSERT INTO next_up_order (user_id, movie_id, position) VALUES (?1, ?2, ?3);");
        for (size_t i = 0; i < orderedMovieIds.size(); ++i) {
            ins.reset();
            ins.bindInt(1, userId);
            ins.bindInt(2, orderedMovieIds[i]);
            ins.bindInt(3, static_cast<int>(i));
            ins.stepDone();
        }
    }
    tx.commit();
}

void UserRepo::upsertMovieRecord(int userId, const model::UserMovieRecord& record) {
    Transaction tx(db_.handle());
    if (!record.isWatched && !record.isFavorite && !record.hasPersonalRating) {
        Statement del(db_.handle(), "DELETE FROM user_movie_records WHERE user_id = ?1 AND movie_id = ?2;");
        del.bindInt(1, userId);
        del.bindInt(2, record.movieId);
        del.stepDone();
    } else {
        Statement stmt(db_.handle(),
                       "INSERT INTO user_movie_records (user_id, movie_id, is_watched, is_favorite, personal_rating, updated_at) "
                       "VALUES (?1, ?2, ?3, ?4, ?5, CURRENT_TIMESTAMP) "
                       "ON CONFLICT(user_id, movie_id) DO UPDATE SET "
                       "is_watched = excluded.is_watched, "
                       "is_favorite = excluded.is_favorite, "
                       "personal_rating = excluded.personal_rating, "
                       "updated_at = CURRENT_TIMESTAMP;");
        stmt.bindInt(1, userId);
        stmt.bindInt(2, record.movieId);
        stmt.bindInt(3, record.isWatched ? 1 : 0);
        stmt.bindInt(4, record.isFavorite ? 1 : 0);
        if (record.hasPersonalRating) {
            stmt.bindInt(5, record.personalRating);
        } else {
            stmt.bindNull(5);
        }
        stmt.stepDone();
    }
    tx.commit();
}

void UserRepo::replaceRecentHistory(int userId, const ds::DynamicArray<model::RecentEntry>& orderedRecent) {
    Transaction tx(db_.handle());
    {
        Statement del(db_.handle(), "DELETE FROM recent_history WHERE user_id = ?1;");
        del.bindInt(1, userId);
        del.stepDone();
    }
    {
        Statement ins(db_.handle(),
                      "INSERT INTO recent_history (user_id, movie_id, position, viewed_at) VALUES (?1, ?2, ?3, ?4);");
        for (size_t i = 0; i < orderedRecent.size(); ++i) {
            ins.reset();
            ins.bindInt(1, userId);
            ins.bindInt(2, orderedRecent[i].movieId);
            ins.bindInt(3, static_cast<int>(i));
            ins.bindText(4, orderedRecent[i].viewedAt);
            ins.stepDone();
        }
    }
    tx.commit();
}

} // namespace db
} // namespace gw
