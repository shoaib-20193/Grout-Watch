#include "CatalogRepo.h"

namespace gw {
namespace db {

CatalogRepo::CatalogRepo(Database& db) : db_(db) {}

void CatalogRepo::loadAllGenres(ds::DynamicArray<model::Genre>& outGenres) const {
    outGenres.clear();
    Statement stmt(db_.handle(), "SELECT id, name FROM genres ORDER BY name ASC;");
    while (stmt.stepRow()) {
        outGenres.pushBack(model::Genre(stmt.columnInt(0), stmt.columnText(1)));
    }
}

void CatalogRepo::loadAllMoods(ds::DynamicArray<model::Mood>& outMoods) const {
    outMoods.clear();
    Statement stmt(db_.handle(), "SELECT id, name FROM moods ORDER BY name ASC;");
    while (stmt.stepRow()) {
        outMoods.pushBack(model::Mood(stmt.columnInt(0), stmt.columnText(1)));
    }
}

void CatalogRepo::loadAllActors(ds::DynamicArray<model::Actor>& outActors) const {
    outActors.clear();
    Statement stmt(db_.handle(), "SELECT id, name, birth_year, country, bio FROM actors ORDER BY id ASC;");
    while (stmt.stepRow()) {
        model::Actor a;
        a.id = stmt.columnInt(0);
        a.name = stmt.columnText(1);
        a.birthYear = stmt.columnInt(2);
        a.country = stmt.columnText(3);
        a.bio = stmt.columnText(4);
        outActors.pushBack(a);
    }
}

void CatalogRepo::loadAllDirectors(ds::DynamicArray<model::Director>& outDirectors) const {
    outDirectors.clear();
    Statement stmt(db_.handle(), "SELECT id, name, birth_year, country, bio FROM directors ORDER BY id ASC;");
    while (stmt.stepRow()) {
        model::Director d;
        d.id = stmt.columnInt(0);
        d.name = stmt.columnText(1);
        d.birthYear = stmt.columnInt(2);
        d.country = stmt.columnText(3);
        d.bio = stmt.columnText(4);
        outDirectors.pushBack(d);
    }
}

void CatalogRepo::loadAllMovies(ds::DynamicArray<model::Movie>& outMovies,
                                const ds::HashTable<int, model::Actor>& actorMap) const {
    outMovies.clear();
    ds::HashTable<int, size_t> idToPos(127);

    {
        Statement stmt(db_.handle(),
                       "SELECT id, title, release_year, runtime_minutes, catalog_rating, language, synopsis, poster_color "
                       "FROM movies ORDER BY id ASC;");
        while (stmt.stepRow()) {
            model::Movie m;
            m.id = stmt.columnInt(0);
            m.title = stmt.columnText(1);
            m.releaseYear = stmt.columnInt(2);
            m.runtimeMinutes = stmt.columnInt(3);
            m.catalogRating = stmt.columnDouble(4);
            m.language = stmt.columnText(5);
            m.synopsis = stmt.columnText(6);
            m.posterColor = stmt.columnText(7);
            idToPos.insert(m.id, outMovies.size());
            outMovies.pushBack(m);
        }
    }

    {
        Statement stmt(db_.handle(), "SELECT movie_id, genre_id FROM movie_genres ORDER BY movie_id, genre_id;");
        while (stmt.stepRow()) {
            const size_t* pos = idToPos.find(stmt.columnInt(0));
            if (pos != nullptr) {
                outMovies[*pos].genreIds.pushBack(stmt.columnInt(1));
            }
        }
    }

    {
        Statement stmt(db_.handle(), "SELECT movie_id, mood_id FROM movie_moods ORDER BY movie_id, mood_id;");
        while (stmt.stepRow()) {
            const size_t* pos = idToPos.find(stmt.columnInt(0));
            if (pos != nullptr) {
                outMovies[*pos].moodIds.pushBack(stmt.columnInt(1));
            }
        }
    }

    {
        Statement stmt(db_.handle(), "SELECT movie_id, director_id FROM movie_directors ORDER BY movie_id, director_id;");
        while (stmt.stepRow()) {
            const size_t* pos = idToPos.find(stmt.columnInt(0));
            if (pos != nullptr) {
                outMovies[*pos].directorIds.pushBack(stmt.columnInt(1));
            }
        }
    }

    {
        Statement stmt(db_.handle(),
                       "SELECT movie_id, actor_id, character_name, billing_order "
                       "FROM movie_cast ORDER BY movie_id ASC, billing_order ASC, actor_id ASC;");
        while (stmt.stepRow()) {
            const size_t* pos = idToPos.find(stmt.columnInt(0));
            if (pos != nullptr) {
                model::CastCredit cc;
                cc.actorId = stmt.columnInt(1);
                const model::Actor* actor = actorMap.find(cc.actorId);
                cc.actorName = (actor != nullptr) ? actor->name : "";
                cc.characterName = stmt.columnText(2);
                cc.billingOrder = stmt.columnInt(3);
                outMovies[*pos].cast.pushBack(cc);
            }
        }
    }
}

} // namespace db
} // namespace gw
