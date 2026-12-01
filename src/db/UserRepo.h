#ifndef GROUTWATCH_DB_USER_REPO_H
#define GROUTWATCH_DB_USER_REPO_H

#include "Database.h"
#include "ds/DynamicArray.h"
#include "model/DomainTypes.h"
#include <string>

namespace gw {
namespace db {

/**
 * @brief Repository managing users, profiles, preferences, collections, and recent history in SQLite.
 */
class UserRepo {
public:
    explicit UserRepo(Database& db);

    void loadAllUsers(ds::DynamicArray<model::User>& outUsers) const;
    bool findUserById(int userId, model::User& outUser) const;
    model::User createUser(const std::string& username, const std::string& displayName,
                           const std::string& bio, const std::string& avatarColor);
    void updateUserProfile(int userId, const std::string& displayName, const std::string& bio,
                           const std::string& avatarColor);

    model::UserPreferences loadPreferences(int userId) const;
    void savePreferences(const model::UserPreferences& prefs);

    void loadUserMovieRecords(int userId, ds::DynamicArray<model::UserMovieRecord>& outRecords) const;
    void loadWatchlistOrder(int userId, ds::DynamicArray<int>& outMovieIds) const;
    void loadNextUpOrder(int userId, ds::DynamicArray<int>& outMovieIds) const;
    void loadRecentHistory(int userId, ds::DynamicArray<model::RecentEntry>& outRecent) const;

    // Collection mutations (all transactional)
    void replaceWatchlistOrder(int userId, const ds::DynamicArray<int>& orderedMovieIds);
    void replaceNextUpOrder(int userId, const ds::DynamicArray<int>& orderedMovieIds);
    void upsertMovieRecord(int userId, const model::UserMovieRecord& record);
    void replaceRecentHistory(int userId, const ds::DynamicArray<model::RecentEntry>& orderedRecent);

private:
    Database& db_;
};

} // namespace db
} // namespace gw

#endif // GROUTWATCH_DB_USER_REPO_H
