#include "ApiRoutes.h"
#include "util/Json.h"
#include <cstdlib>
#include <sstream>

namespace gw {
namespace http {

using util::JsonValue;

namespace {

bool parsePositiveInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    char* endPtr = nullptr;
    long val = std::strtol(s.c_str(), &endPtr, 10);
    if (endPtr == s.c_str() || *endPtr != '\0') return false;
    out = static_cast<int>(val);
    return true;
}

void parseIntListParam(const std::string& csv, ds::DynamicArray<int>& outIds) {
    outIds.clear();
    if (csv.empty()) return;
    size_t pos = 0;
    while (pos <= csv.size()) {
        size_t comma = csv.find(',', pos);
        std::string token = (comma == std::string::npos) ? csv.substr(pos) : csv.substr(pos, comma - pos);
        int id = 0;
        if (parsePositiveInt(token, id) && !outIds.contains(id)) {
            outIds.pushBack(id);
        }
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
}

int resolveUserId(const HttpRequest& req, const service::UserStateManager& users) {
    int uid = users.activeUserId();
    if (req.hasQueryParam("user_id")) {
        int parsed = 0;
        if (parsePositiveInt(req.queryParam("user_id"), parsed)) {
            uid = parsed;
        }
    }
    return uid;
}

JsonValue errorJson(int status, const std::string& msg) {
    JsonValue obj = JsonValue::makeObject();
    obj.set("ok", JsonValue::makeBool(false));
    obj.set("status", JsonValue::makeInt(status));
    obj.set("error", JsonValue::makeString(msg));
    return obj;
}

HttpResponse errorResp(int status, const std::string& msg) {
    return HttpResponse::json(status, errorJson(status, msg).dump());
}

JsonValue movieSummaryToJson(const model::Movie& m,
                             const service::CatalogIndex& catalog,
                             const service::UserSessionState* session,
                             int relevanceScore = -1) {
    JsonValue obj = JsonValue::makeObject();
    obj.set("id", JsonValue::makeInt(m.id));
    obj.set("title", JsonValue::makeString(m.title));
    obj.set("release_year", JsonValue::makeInt(m.releaseYear));
    obj.set("runtime_minutes", JsonValue::makeInt(m.runtimeMinutes));
    obj.set("catalog_rating", JsonValue::makeDouble(m.catalogRating));
    obj.set("language", JsonValue::makeString(m.language));
    obj.set("synopsis", JsonValue::makeString(m.synopsis));
    obj.set("poster_color", JsonValue::makeString(m.posterColor));

    std::ostringstream posterUrl;
    posterUrl << "/api/movies/" << m.id << "/poster.svg";
    obj.set("poster_url", JsonValue::makeString(posterUrl.str()));

    if (relevanceScore >= 0) {
        obj.set("relevance_score", JsonValue::makeInt(relevanceScore));
    }

    JsonValue gArr = JsonValue::makeArray();
    for (size_t i = 0; i < m.genreIds.size(); ++i) {
        const model::Genre* g = catalog.findGenre(m.genreIds[i]);
        if (g) {
            JsonValue go = JsonValue::makeObject();
            go.set("id", JsonValue::makeInt(g->id));
            go.set("name", JsonValue::makeString(g->name));
            gArr.push(go);
        }
    }
    obj.set("genres", gArr);

    JsonValue mArr = JsonValue::makeArray();
    for (size_t i = 0; i < m.moodIds.size(); ++i) {
        const model::Mood* md = catalog.findMood(m.moodIds[i]);
        if (md) {
            JsonValue mo = JsonValue::makeObject();
            mo.set("id", JsonValue::makeInt(md->id));
            mo.set("name", JsonValue::makeString(md->name));
            mArr.push(mo);
        }
    }
    obj.set("moods", mArr);

    JsonValue dArr = JsonValue::makeArray();
    for (size_t i = 0; i < m.directorIds.size(); ++i) {
        const model::Director* d = catalog.findDirector(m.directorIds[i]);
        if (d) {
            JsonValue dro = JsonValue::makeObject();
            dro.set("id", JsonValue::makeInt(d->id));
            dro.set("name", JsonValue::makeString(d->name));
            dArr.push(dro);
        }
    }
    obj.set("directors", dArr);

    // User-specific independent state
    JsonValue userState = JsonValue::makeObject();
    bool isWatched = false;
    bool isFavorite = false;
    bool hasRating = false;
    int personalRating = 0;
    bool inWatchlist = false;
    bool inNextUp = false;

    if (session != nullptr) {
        const model::UserMovieRecord* rec = session->movieRecords.find(m.id);
        if (rec != nullptr) {
            isWatched = rec->isWatched;
            isFavorite = rec->isFavorite;
            hasRating = rec->hasPersonalRating;
            personalRating = rec->personalRating;
        }
        inWatchlist = session->watchlist.contains(m.id);
        inNextUp = session->nextUp.contains(m.id);
    }

    userState.set("is_watched", JsonValue::makeBool(isWatched));
    userState.set("is_favorite", JsonValue::makeBool(isFavorite));
    userState.set("personal_rating", hasRating ? JsonValue::makeInt(personalRating) : JsonValue::makeNull());
    userState.set("in_watchlist", JsonValue::makeBool(inWatchlist));
    userState.set("in_next_up", JsonValue::makeBool(inNextUp));
    obj.set("user_state", userState);

    return obj;
}

std::string xmlEscape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out.push_back(c);
    }
    return out;
}

std::string truncateUtf8(const std::string& s, size_t maxChars) {
    size_t count = 0;
    size_t i = 0;
    while (i < s.size() && count < maxChars) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t step = 1;
        if ((c & 0x80) == 0) step = 1;
        else if ((c & 0xE0) == 0xC0) step = 2;
        else if ((c & 0xF0) == 0xE0) step = 3;
        else if ((c & 0xF8) == 0xF0) step = 4;
        if (i + step > s.size()) break;
        i += step;
        ++count;
    }
    if (i >= s.size()) return s;
    return s.substr(0, i) + "...";
}

HttpResponse buildPosterSvg(const model::Movie& m, const service::CatalogIndex& catalog) {
    std::string primaryGenre = "Cinema";
    if (!m.genreIds.empty()) {
        const model::Genre* g = catalog.findGenre(m.genreIds[0]);
        if (g) primaryGenre = g->name;
    }
    std::string directorLine = "";
    if (!m.directorIds.empty()) {
        const model::Director* d = catalog.findDirector(m.directorIds[0]);
        if (d) directorLine = d->name;
    }

    std::ostringstream svg;
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 300 440\">"
        << "<defs><linearGradient id=\"bg\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"1\">"
        << "<stop offset=\"0%\" stop-color=\"" << xmlEscape(m.posterColor) << "\"/>"
        << "<stop offset=\"100%\" stop-color=\"#0b1120\"/></linearGradient></defs>"
        << "<rect width=\"300\" height=\"440\" rx=\"16\" fill=\"url(#bg)\"/>"
        << "<circle cx=\"235\" cy=\"88\" r=\"68\" fill=\"rgba(255,255,255,0.06)\"/>"
        << "<circle cx=\"65\" cy=\"330\" r=\"95\" fill=\"rgba(255,255,255,0.04)\"/>"
        << "<rect x=\"22\" y=\"22\" width=\"96\" height=\"26\" rx=\"13\" fill=\"rgba(255,255,255,0.16)\"/>"
        << "<text x=\"70\" y=\"39\" text-anchor=\"middle\" fill=\"#f8fafc\" font-family=\"Segoe UI,sans-serif\" font-size=\"12\" font-weight=\"600\">"
        << xmlEscape(primaryGenre) << "</text>"
        << "<rect x=\"226\" y=\"22\" width=\"52\" height=\"26\" rx=\"13\" fill=\"#f59e0b\"/>"
        << "<text x=\"252\" y=\"39\" text-anchor=\"middle\" fill=\"#111827\" font-family=\"Segoe UI,sans-serif\" font-size=\"12\" font-weight=\"700\">"
        << m.catalogRating << "</text>"
        << "<text x=\"24\" y=\"315\" fill=\"rgba(255,255,255,0.72)\" font-family=\"Segoe UI,sans-serif\" font-size=\"13\">"
        << m.releaseYear << " • " << m.runtimeMinutes << "m</text>"
        << "<text x=\"24\" y=\"352\" fill=\"#ffffff\" font-family=\"Segoe UI,sans-serif\" font-size=\"22\" font-weight=\"700\">"
        << xmlEscape(truncateUtf8(m.title, 21)) << "</text>"
        << "<text x=\"24\" y=\"384\" fill=\"rgba(255,255,255,0.75)\" font-family=\"Segoe UI,sans-serif\" font-size=\"13\">"
        << xmlEscape(directorLine) << "</text>"
        << "<text x=\"24\" y=\"416\" fill=\"rgba(255,255,255,0.48)\" font-family=\"Segoe UI,sans-serif\" font-size=\"11\" letter-spacing=\"2\">GROUTWATCH</text>"
        << "</svg>";
    return HttpResponse::text(200, "image/svg+xml", svg.str());
}

model::DiscoveryFilter parseDiscoveryFilter(const HttpRequest& req, std::string& outError) {
    model::DiscoveryFilter f;
    f.searchQuery = req.queryParam("q");
    parseIntListParam(req.queryParam("genres"), f.genreIds);
    parseIntListParam(req.queryParam("moods"), f.moodIds);
    parseIntListParam(req.queryParam("actors"), f.actorIds);
    parseIntListParam(req.queryParam("directors"), f.directorIds);

    if (req.hasQueryParam("min_rating") && !req.queryParam("min_rating").empty()) {
        std::string s = req.queryParam("min_rating");
        char* endPtr = nullptr;
        double val = std::strtod(s.c_str(), &endPtr);
        if (endPtr == s.c_str() || *endPtr != '\0' || val < 0.0 || val > 10.0) {
            outError = "min_rating must be between 0 and 10";
            return f;
        }
        f.hasMinRating = true;
        f.minRating = val;
    }
    if (req.hasQueryParam("min_runtime") && !req.queryParam("min_runtime").empty()) {
        int val = 0;
        if (!parsePositiveInt(req.queryParam("min_runtime"), val) || val < 0) {
            outError = "min_runtime must be a non-negative integer";
            return f;
        }
        f.hasMinRuntime = true;
        f.minRuntime = val;
    }
    if (req.hasQueryParam("max_runtime") && !req.queryParam("max_runtime").empty()) {
        int val = 0;
        if (!parsePositiveInt(req.queryParam("max_runtime"), val) || val <= 0) {
            outError = "max_runtime must be a positive integer";
            return f;
        }
        f.hasMaxRuntime = true;
        f.maxRuntime = val;
    }
    if (f.hasMinRuntime && f.hasMaxRuntime && f.minRuntime > f.maxRuntime) {
        outError = "min_runtime cannot exceed max_runtime";
        return f;
    }
    f.language = req.queryParam("language");
    std::string w = req.queryParam("watched");
    if (!w.empty()) f.watchedMode = w;
    std::string srt = req.queryParam("sort");
    if (!srt.empty()) f.sortBy = srt;
    return f;
}

JsonValue mutationRespJson(const service::MutationResult& res, int undoDepth) {
    JsonValue obj = JsonValue::makeObject();
    obj.set("ok", JsonValue::makeBool(res.ok));
    obj.set("changed", JsonValue::makeBool(res.changed));
    obj.set("message", JsonValue::makeString(res.message));
    obj.set("undo_depth", JsonValue::makeInt(undoDepth));
    return obj;
}

JsonValue preferencesToJson(const model::UserPreferences& prefs) {
    JsonValue obj = JsonValue::makeObject();
    obj.set("user_id", JsonValue::makeInt(prefs.userId));

    JsonValue ga = JsonValue::makeArray();
    for (size_t i = 0; i < prefs.preferredGenreIds.size(); ++i) ga.push(JsonValue::makeInt(prefs.preferredGenreIds[i]));
    obj.set("preferred_genre_ids", ga);

    JsonValue ma = JsonValue::makeArray();
    for (size_t i = 0; i < prefs.preferredMoodIds.size(); ++i) ma.push(JsonValue::makeInt(prefs.preferredMoodIds[i]));
    obj.set("preferred_mood_ids", ma);

    JsonValue aa = JsonValue::makeArray();
    for (size_t i = 0; i < prefs.preferredActorIds.size(); ++i) aa.push(JsonValue::makeInt(prefs.preferredActorIds[i]));
    obj.set("preferred_actor_ids", aa);

    JsonValue da = JsonValue::makeArray();
    for (size_t i = 0; i < prefs.preferredDirectorIds.size(); ++i) da.push(JsonValue::makeInt(prefs.preferredDirectorIds[i]));
    obj.set("preferred_director_ids", da);

    obj.set("default_min_rating", prefs.hasDefaultMinRating ? JsonValue::makeDouble(prefs.defaultMinRating) : JsonValue::makeNull());
    obj.set("default_max_runtime", prefs.hasDefaultMaxRuntime ? JsonValue::makeInt(prefs.defaultMaxRuntime) : JsonValue::makeNull());
    obj.set("recent_history_limit", JsonValue::makeInt(prefs.recentHistoryLimit));
    return obj;
}

JsonValue userToJson(const model::User& u) {
    JsonValue obj = JsonValue::makeObject();
    obj.set("id", JsonValue::makeInt(u.id));
    obj.set("username", JsonValue::makeString(u.username));
    obj.set("display_name", JsonValue::makeString(u.displayName));
    obj.set("bio", JsonValue::makeString(u.bio));
    obj.set("avatar_color", JsonValue::makeString(u.avatarColor));
    obj.set("created_at", JsonValue::makeString(u.createdAt));
    return obj;
}

} // namespace

HttpResponse handleApiRoute(const HttpRequest& req, void* userData) {
    ApiContext* ctx = static_cast<ApiContext*>(userData);
    if (ctx == nullptr) {
        return errorResp(500, "Missing API context");
    }
    service::CatalogIndex& catalog = ctx->catalog;
    service::UserStateManager& users = ctx->users;

    const std::string& p = req.path;
    const std::string& m = req.method;

    // 1. Health & diagnostics
    if (m == "GET" && p == "/api/health") {
        JsonValue obj = JsonValue::makeObject();
        obj.set("ok", JsonValue::makeBool(true));
        obj.set("movies", JsonValue::makeInt(static_cast<long long>(catalog.allMovies().size())));
        obj.set("actors", JsonValue::makeInt(static_cast<long long>(catalog.allActors().size())));
        obj.set("directors", JsonValue::makeInt(static_cast<long long>(catalog.allDirectors().size())));
        obj.set("graph_vertices", JsonValue::makeInt(static_cast<long long>(catalog.graphVertexCount())));
        obj.set("graph_edges", JsonValue::makeInt(static_cast<long long>(catalog.graphEdgeCount())));
        obj.set("avl_runtime_buckets", JsonValue::makeInt(static_cast<long long>(catalog.avlRuntimeBucketCount())));
        obj.set("active_user_id", JsonValue::makeInt(users.activeUserId()));
        return HttpResponse::json(200, obj.dump());
    }

    // 2. Metadata for filters & pickers
    if (m == "GET" && p == "/api/metadata") {
        JsonValue obj = JsonValue::makeObject();
        obj.set("ok", JsonValue::makeBool(true));

        JsonValue genres = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allGenres().size(); ++i) {
            JsonValue g = JsonValue::makeObject();
            g.set("id", JsonValue::makeInt(catalog.allGenres()[i].id));
            g.set("name", JsonValue::makeString(catalog.allGenres()[i].name));
            genres.push(g);
        }
        obj.set("genres", genres);

        JsonValue moods = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allMoods().size(); ++i) {
            JsonValue md = JsonValue::makeObject();
            md.set("id", JsonValue::makeInt(catalog.allMoods()[i].id));
            md.set("name", JsonValue::makeString(catalog.allMoods()[i].name));
            moods.push(md);
        }
        obj.set("moods", moods);

        JsonValue actors = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allActors().size(); ++i) {
            const model::Actor& a = catalog.allActors()[i];
            JsonValue ao = JsonValue::makeObject();
            ao.set("id", JsonValue::makeInt(a.id));
            ao.set("name", JsonValue::makeString(a.name));
            ao.set("birth_year", JsonValue::makeInt(a.birthYear));
            ao.set("country", JsonValue::makeString(a.country));
            actors.push(ao);
        }
        obj.set("actors", actors);

        JsonValue directors = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allDirectors().size(); ++i) {
            const model::Director& d = catalog.allDirectors()[i];
            JsonValue dro = JsonValue::makeObject();
            dro.set("id", JsonValue::makeInt(d.id));
            dro.set("name", JsonValue::makeString(d.name));
            dro.set("birth_year", JsonValue::makeInt(d.birthYear));
            dro.set("country", JsonValue::makeString(d.country));
            directors.push(dro);
        }
        obj.set("directors", directors);

        JsonValue langs = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allLanguages().size(); ++i) {
            langs.push(JsonValue::makeString(catalog.allLanguages()[i]));
        }
        obj.set("languages", langs);
        return HttpResponse::json(200, obj.dump());
    }

    // 3. Discover & Surprise Me
    if (m == "GET" && p == "/api/discover") {
        std::string err;
        model::DiscoveryFilter filter = parseDiscoveryFilter(req, err);
        if (!err.empty()) return errorResp(400, err);

        int uid = resolveUserId(req, users);
        const service::UserSessionState* session = users.getSession(uid);
        ds::DynamicArray<model::DiscoveryResultItem> results;
        catalog.discover(filter, session ? &(session->movieRecords) : nullptr, results);

        JsonValue arr = JsonValue::makeArray();
        for (size_t i = 0; i < results.size(); ++i) {
            const model::Movie* mv = catalog.findMovie(results[i].movieId);
            if (mv) arr.push(movieSummaryToJson(*mv, catalog, session, results[i].relevanceScore));
        }
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("total", JsonValue::makeInt(static_cast<long long>(arr.arraySize())));
        resp.set("movies", arr);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "GET" && p == "/api/discover/surprise") {
        std::string err;
        model::DiscoveryFilter filter = parseDiscoveryFilter(req, err);
        if (!err.empty()) return errorResp(400, err);

        int uid = resolveUserId(req, users);
        const service::UserSessionState* session = users.getSession(uid);
        int pickedId = 0;
        bool found = catalog.surpriseMe(filter, session ? &(session->movieRecords) : nullptr, pickedId);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("found", JsonValue::makeBool(found));
        if (found) {
            const model::Movie* mv = catalog.findMovie(pickedId);
            resp.set("movie", mv ? movieSummaryToJson(*mv, catalog, session) : JsonValue::makeNull());
        } else {
            resp.set("movie", JsonValue::makeNull());
        }
        return HttpResponse::json(200, resp.dump());
    }

    // 4. Movies catalog & details
    if (m == "GET" && p == "/api/movies") {
        int uid = resolveUserId(req, users);
        const service::UserSessionState* session = users.getSession(uid);
        JsonValue arr = JsonValue::makeArray();
        for (size_t i = 0; i < catalog.allMovies().size(); ++i) {
            arr.push(movieSummaryToJson(catalog.allMovies()[i], catalog, session));
        }
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("total", JsonValue::makeInt(static_cast<long long>(arr.arraySize())));
        resp.set("movies", arr);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "GET" && p.compare(0, 12, "/api/movies/") == 0) {
        std::string tail = p.substr(12);
        if (tail.size() > 11 && tail.compare(tail.size() - 11, 11, "/poster.svg") == 0) {
            int movieId = 0;
            if (!parsePositiveInt(tail.substr(0, tail.size() - 11), movieId)) {
                return errorResp(400, "Invalid movie ID");
            }
            const model::Movie* mv = catalog.findMovie(movieId);
            if (mv == nullptr) return errorResp(404, "Movie not found");
            return buildPosterSvg(*mv, catalog);
        }

        int movieId = 0;
        if (!parsePositiveInt(tail, movieId)) {
            return errorResp(400, "Invalid movie ID");
        }
        const model::Movie* mv = catalog.findMovie(movieId);
        if (mv == nullptr) return errorResp(404, "Movie not found");

        int uid = resolveUserId(req, users);
        if (req.queryParam("track") == "1") {
            users.recordRecentView(uid, movieId);
        }
        const service::UserSessionState* session = users.getSession(uid);

        JsonValue movieJson = movieSummaryToJson(*mv, catalog, session);
        JsonValue castArr = JsonValue::makeArray();
        for (size_t i = 0; i < mv->cast.size(); ++i) {
            JsonValue co = JsonValue::makeObject();
            co.set("actor_id", JsonValue::makeInt(mv->cast[i].actorId));
            co.set("actor_name", JsonValue::makeString(mv->cast[i].actorName));
            co.set("character_name", JsonValue::makeString(mv->cast[i].characterName));
            co.set("billing_order", JsonValue::makeInt(mv->cast[i].billingOrder));
            const model::Actor* actor = catalog.findActor(mv->cast[i].actorId);
            if (actor) {
                co.set("birth_year", JsonValue::makeInt(actor->birthYear));
                co.set("country", JsonValue::makeString(actor->country));
            }
            castArr.push(co);
        }
        movieJson.set("cast", castArr);

        ds::DynamicArray<model::Movie> related;
        catalog.getRelatedMovies(movieId, 6, related);
        JsonValue relArr = JsonValue::makeArray();
        for (size_t i = 0; i < related.size(); ++i) {
            relArr.push(movieSummaryToJson(related[i], catalog, session));
        }
        movieJson.set("related_movies", relArr);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("movie", movieJson);
        return HttpResponse::json(200, resp.dump());
    }

    // 5. People exploration
    if (m == "GET" && p == "/api/people") {
        std::string type = req.queryParam("type");
        if (type.empty()) type = "actors";
        std::string q = req.queryParam("q");

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("type", JsonValue::makeString(type));

        JsonValue arr = JsonValue::makeArray();
        if (type == "directors") {
            ds::DynamicArray<model::Director> dirs;
            catalog.searchDirectors(q, dirs);
            for (size_t i = 0; i < dirs.size(); ++i) {
                ds::DynamicArray<model::PersonFilmCredit> credits;
                catalog.getDirectorFilmography(dirs[i].id, credits);
                JsonValue o = JsonValue::makeObject();
                o.set("id", JsonValue::makeInt(dirs[i].id));
                o.set("name", JsonValue::makeString(dirs[i].name));
                o.set("role", JsonValue::makeString("director"));
                o.set("birth_year", JsonValue::makeInt(dirs[i].birthYear));
                o.set("country", JsonValue::makeString(dirs[i].country));
                o.set("bio", JsonValue::makeString(dirs[i].bio));
                o.set("movie_count", JsonValue::makeInt(static_cast<long long>(credits.size())));
                arr.push(o);
            }
        } else if (type == "actors") {
            ds::DynamicArray<model::Actor> acts;
            catalog.searchActors(q, acts);
            for (size_t i = 0; i < acts.size(); ++i) {
                ds::DynamicArray<model::PersonFilmCredit> credits;
                catalog.getActorFilmography(acts[i].id, credits);
                JsonValue o = JsonValue::makeObject();
                o.set("id", JsonValue::makeInt(acts[i].id));
                o.set("name", JsonValue::makeString(acts[i].name));
                o.set("role", JsonValue::makeString("actor"));
                o.set("birth_year", JsonValue::makeInt(acts[i].birthYear));
                o.set("country", JsonValue::makeString(acts[i].country));
                o.set("bio", JsonValue::makeString(acts[i].bio));
                o.set("movie_count", JsonValue::makeInt(static_cast<long long>(credits.size())));
                arr.push(o);
            }
        } else {
            return errorResp(400, "Invalid people type; expected 'actors' or 'directors'");
        }
        resp.set("people", arr);
        resp.set("total", JsonValue::makeInt(static_cast<long long>(arr.arraySize())));
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "GET" && p.compare(0, 18, "/api/people/actor/") == 0) {
        int actorId = 0;
        if (!parsePositiveInt(p.substr(18), actorId)) return errorResp(400, "Invalid actor ID");
        const model::Actor* a = catalog.findActor(actorId);
        if (!a) return errorResp(404, "Actor not found");

        ds::DynamicArray<model::PersonFilmCredit> credits;
        catalog.getActorFilmography(actorId, credits);
        JsonValue filmArr = JsonValue::makeArray();
        for (size_t i = 0; i < credits.size(); ++i) {
            JsonValue fo = JsonValue::makeObject();
            fo.set("movie_id", JsonValue::makeInt(credits[i].movieId));
            fo.set("movie_title", JsonValue::makeString(credits[i].movieTitle));
            fo.set("release_year", JsonValue::makeInt(credits[i].releaseYear));
            fo.set("catalog_rating", JsonValue::makeDouble(credits[i].catalogRating));
            fo.set("role_detail", JsonValue::makeString(credits[i].roleDetail));
            filmArr.push(fo);
        }
        JsonValue person = JsonValue::makeObject();
        person.set("id", JsonValue::makeInt(a->id));
        person.set("name", JsonValue::makeString(a->name));
        person.set("role", JsonValue::makeString("actor"));
        person.set("birth_year", JsonValue::makeInt(a->birthYear));
        person.set("country", JsonValue::makeString(a->country));
        person.set("bio", JsonValue::makeString(a->bio));
        person.set("filmography", filmArr);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("person", person);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "GET" && p.compare(0, 21, "/api/people/director/") == 0) {
        int dirId = 0;
        if (!parsePositiveInt(p.substr(21), dirId)) return errorResp(400, "Invalid director ID");
        const model::Director* d = catalog.findDirector(dirId);
        if (!d) return errorResp(404, "Director not found");

        ds::DynamicArray<model::PersonFilmCredit> credits;
        catalog.getDirectorFilmography(dirId, credits);
        JsonValue filmArr = JsonValue::makeArray();
        for (size_t i = 0; i < credits.size(); ++i) {
            JsonValue fo = JsonValue::makeObject();
            fo.set("movie_id", JsonValue::makeInt(credits[i].movieId));
            fo.set("movie_title", JsonValue::makeString(credits[i].movieTitle));
            fo.set("release_year", JsonValue::makeInt(credits[i].releaseYear));
            fo.set("catalog_rating", JsonValue::makeDouble(credits[i].catalogRating));
            fo.set("role_detail", JsonValue::makeString(credits[i].roleDetail));
            filmArr.push(fo);
        }
        JsonValue person = JsonValue::makeObject();
        person.set("id", JsonValue::makeInt(d->id));
        person.set("name", JsonValue::makeString(d->name));
        person.set("role", JsonValue::makeString("director"));
        person.set("birth_year", JsonValue::makeInt(d->birthYear));
        person.set("country", JsonValue::makeString(d->country));
        person.set("bio", JsonValue::makeString(d->bio));
        person.set("filmography", filmArr);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("person", person);
        return HttpResponse::json(200, resp.dump());
    }

    // 6. Actor connections (bipartite Graph BFS)
    if (m == "GET" && p == "/api/connections") {
        int idA = 0;
        int idB = 0;
        if (!parsePositiveInt(req.queryParam("actor_a"), idA) ||
            !parsePositiveInt(req.queryParam("actor_b"), idB)) {
            return errorResp(400, "Valid integer actor_a and actor_b parameters are required");
        }

        bool missingA = false;
        bool missingB = false;
        bool connected = false;
        int hops = 0;
        ds::DynamicArray<model::ConnectionStep> steps;
        catalog.findActorConnection(idA, idB, missingA, missingB, connected, steps, hops);

        if (missingA || missingB) {
            JsonValue err = JsonValue::makeObject();
            err.set("ok", JsonValue::makeBool(false));
            err.set("invalid_actor_id", JsonValue::makeBool(true));
            err.set("missing_actor_a", JsonValue::makeBool(missingA));
            err.set("missing_actor_b", JsonValue::makeBool(missingB));
            std::ostringstream msg;
            if (missingA && missingB) msg << "Both actor IDs do not exist";
            else if (missingA) msg << "Actor A ID (" << idA << ") does not exist";
            else msg << "Actor B ID (" << idB << ") does not exist";
            err.set("error", JsonValue::makeString(msg.str()));
            return HttpResponse::json(404, err.dump());
        }

        const model::Actor* a = catalog.findActor(idA);
        const model::Actor* b = catalog.findActor(idB);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("connected", JsonValue::makeBool(connected));
        resp.set("distance", connected ? JsonValue::makeInt(hops) : JsonValue::makeNull());

        JsonValue ao = JsonValue::makeObject();
        ao.set("id", JsonValue::makeInt(a->id));
        ao.set("name", JsonValue::makeString(a->name));
        ao.set("birth_year", JsonValue::makeInt(a->birthYear));
        ao.set("country", JsonValue::makeString(a->country));
        resp.set("actor_a", ao);

        JsonValue bo = JsonValue::makeObject();
        bo.set("id", JsonValue::makeInt(b->id));
        bo.set("name", JsonValue::makeString(b->name));
        bo.set("birth_year", JsonValue::makeInt(b->birthYear));
        bo.set("country", JsonValue::makeString(b->country));
        resp.set("actor_b", bo);

        JsonValue sArr = JsonValue::makeArray();
        for (size_t i = 0; i < steps.size(); ++i) {
            JsonValue st = JsonValue::makeObject();
            st.set("kind", JsonValue::makeString(steps[i].kind));
            st.set("id", JsonValue::makeInt(steps[i].entityId));
            st.set("label", JsonValue::makeString(steps[i].label));
            st.set("detail", JsonValue::makeString(steps[i].detail));
            sArr.push(st);
        }
        resp.set("steps", sArr);
        if (!connected) {
            resp.set("message", JsonValue::makeString(
                "No movie connection path exists between " + a->name + " and " + b->name + "."));
        }
        return HttpResponse::json(200, resp.dump());
    }

    // 7. Users & Profile/Preferences
    if (m == "GET" && p == "/api/users") {
        ds::DynamicArray<model::User> all;
        users.listUsers(all);
        JsonValue arr = JsonValue::makeArray();
        for (size_t i = 0; i < all.size(); ++i) arr.push(userToJson(all[i]));

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("active_user_id", JsonValue::makeInt(users.activeUserId()));
        resp.set("users", arr);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "POST" && p == "/api/users") {
        JsonValue body;
        std::string parseErr;
        if (!JsonValue::parse(req.body, body, parseErr) || !body.isObject()) {
            return errorResp(400, "Invalid JSON payload");
        }
        std::string username = body.getString("username");
        std::string displayName = body.getString("display_name");
        std::string bio = body.getString("bio");
        std::string color = body.getString("avatar_color", "#3b82f6");

        model::User created;
        std::string err;
        if (!users.createUser(username, displayName, bio, color, created, err)) {
            return errorResp(400, err);
        }
        if (body.getBool("switch_to", true)) {
            std::string swErr;
            users.setActiveUser(created.id, swErr);
        }
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("user", userToJson(created));
        resp.set("active_user_id", JsonValue::makeInt(users.activeUserId()));
        return HttpResponse::json(201, resp.dump());
    }

    if (m == "POST" && p == "/api/users/switch") {
        JsonValue body;
        std::string parseErr;
        if (!JsonValue::parse(req.body, body, parseErr) || !body.isObject()) {
            return errorResp(400, "Invalid JSON payload");
        }
        int targetId = static_cast<int>(body.getInt("user_id", 0));
        std::string err;
        if (!users.setActiveUser(targetId, err)) {
            return errorResp(404, err);
        }
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("active_user_id", JsonValue::makeInt(users.activeUserId()));
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "GET" && p == "/api/user/profile") {
        int uid = resolveUserId(req, users);
        const service::UserSessionState* session = users.getSession(uid);
        if (!session) return errorResp(404, "User not found");

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("user", userToJson(session->user));
        resp.set("preferences", preferencesToJson(session->preferences));
        resp.set("undo_depth", JsonValue::makeInt(static_cast<long long>(session->undoStack.size())));
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "PUT" && p == "/api/user/profile") {
        JsonValue body;
        std::string parseErr;
        if (!JsonValue::parse(req.body, body, parseErr) || !body.isObject()) {
            return errorResp(400, "Invalid JSON payload");
        }
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.updateProfile(
            uid,
            body.getString("display_name"),
            body.getString("bio"),
            body.getString("avatar_color", "#3b82f6"));
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("user", s ? userToJson(s->user) : JsonValue::makeNull());
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "PUT" && p == "/api/user/preferences") {
        JsonValue body;
        std::string parseErr;
        if (!JsonValue::parse(req.body, body, parseErr) || !body.isObject()) {
            return errorResp(400, "Invalid JSON payload");
        }
        int uid = resolveUserId(req, users);
        model::UserPreferences prefs;
        prefs.userId = uid;
        const JsonValue* ga = body.get("preferred_genre_ids");
        if (ga && ga->isArray()) {
            for (size_t i = 0; i < ga->arraySize(); ++i) prefs.preferredGenreIds.pushBack(static_cast<int>(ga->arrayAt(i).asInt()));
        }
        const JsonValue* ma = body.get("preferred_mood_ids");
        if (ma && ma->isArray()) {
            for (size_t i = 0; i < ma->arraySize(); ++i) prefs.preferredMoodIds.pushBack(static_cast<int>(ma->arrayAt(i).asInt()));
        }
        const JsonValue* aa = body.get("preferred_actor_ids");
        if (aa && aa->isArray()) {
            for (size_t i = 0; i < aa->arraySize(); ++i) prefs.preferredActorIds.pushBack(static_cast<int>(aa->arrayAt(i).asInt()));
        }
        const JsonValue* da = body.get("preferred_director_ids");
        if (da && da->isArray()) {
            for (size_t i = 0; i < da->arraySize(); ++i) prefs.preferredDirectorIds.pushBack(static_cast<int>(da->arrayAt(i).asInt()));
        }
        const JsonValue* mr = body.get("default_min_rating");
        if (mr && mr->isNumber()) {
            prefs.hasDefaultMinRating = true;
            prefs.defaultMinRating = mr->asDouble();
        }
        const JsonValue* rt = body.get("default_max_runtime");
        if (rt && rt->isNumber()) {
            prefs.hasDefaultMaxRuntime = true;
            prefs.defaultMaxRuntime = static_cast<int>(rt->asInt());
        }
        int limit = static_cast<int>(body.getInt("recent_history_limit", 20));
        prefs.recentHistoryLimit = (limit > 0) ? limit : 20;

        service::MutationResult res = users.updatePreferences(uid, prefs);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("preferences", s ? preferencesToJson(s->preferences) : JsonValue::makeNull());
        return HttpResponse::json(200, resp.dump());
    }

    // 8. Collections (My Movies)
    if (m == "GET" && p == "/api/user/collections") {
        int uid = resolveUserId(req, users);
        const service::UserSessionState* s = users.getSession(uid);
        if (!s) return errorResp(404, "User not found");

        JsonValue watchlistArr = JsonValue::makeArray();
        ds::DynamicArray<int> wlIds = s->watchlist.toArray();
        for (size_t i = 0; i < wlIds.size(); ++i) {
            const model::Movie* mv = catalog.findMovie(wlIds[i]);
            if (mv) {
                JsonValue item = movieSummaryToJson(*mv, catalog, s);
                item.set("position", JsonValue::makeInt(static_cast<long long>(i)));
                watchlistArr.push(item);
            }
        }

        JsonValue nextUpArr = JsonValue::makeArray();
        ds::DynamicArray<int> nuIds = s->nextUp.toArray();
        for (size_t i = 0; i < nuIds.size(); ++i) {
            const model::Movie* mv = catalog.findMovie(nuIds[i]);
            if (mv) {
                JsonValue item = movieSummaryToJson(*mv, catalog, s);
                item.set("position", JsonValue::makeInt(static_cast<long long>(i)));
                nextUpArr.push(item);
            }
        }

        JsonValue watchedArr = JsonValue::makeArray();
        JsonValue favArr = JsonValue::makeArray();
        JsonValue ratedArr = JsonValue::makeArray();
        ds::DynamicArray<model::UserMovieRecord> recs;
        s->movieRecords.values(recs);
        for (size_t i = 0; i < recs.size(); ++i) {
            const model::Movie* mv = catalog.findMovie(recs[i].movieId);
            if (!mv) continue;
            if (recs[i].isWatched) watchedArr.push(movieSummaryToJson(*mv, catalog, s));
            if (recs[i].isFavorite) favArr.push(movieSummaryToJson(*mv, catalog, s));
            if (recs[i].hasPersonalRating) ratedArr.push(movieSummaryToJson(*mv, catalog, s));
        }

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("user_id", JsonValue::makeInt(uid));
        resp.set("undo_depth", JsonValue::makeInt(static_cast<long long>(s->undoStack.size())));
        resp.set("watchlist", watchlistArr);
        resp.set("next_up", nextUpArr);
        resp.set("watched", watchedArr);
        resp.set("favorites", favArr);
        resp.set("ratings", ratedArr);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "POST" && p == "/api/user/watchlist") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        int uid = resolveUserId(req, users);
        int movieId = static_cast<int>(body.getInt("movie_id", 0));
        service::MutationResult res = users.addToWatchlist(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "DELETE" && p.compare(0, 20, "/api/user/watchlist/") == 0) {
        int movieId = 0;
        if (!parsePositiveInt(p.substr(20), movieId)) return errorResp(400, "Invalid movie ID");
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.removeFromWatchlist(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "POST" && p == "/api/user/watchlist/reorder") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        const JsonValue* mvNode = body.get("movie_id");
        const JsonValue* posNode = body.get("to_position");
        if (!mvNode || !mvNode->isNumber() || !posNode || !posNode->isNumber()) {
            return errorResp(400, "movie_id and to_position are required");
        }
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.moveWatchlistItem(uid, static_cast<int>(mvNode->asInt()), static_cast<int>(posNode->asInt()));
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "POST" && p == "/api/user/next-up") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        int uid = resolveUserId(req, users);
        int movieId = static_cast<int>(body.getInt("movie_id", 0));
        service::MutationResult res = users.enqueueNextUp(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "DELETE" && p.compare(0, 18, "/api/user/next-up/") == 0) {
        int movieId = 0;
        if (!parsePositiveInt(p.substr(18), movieId)) return errorResp(400, "Invalid movie ID");
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.removeFromNextUp(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "POST" && p == "/api/user/next-up/process") {
        int uid = resolveUserId(req, users);
        int processedId = 0;
        service::MutationResult res = users.dequeueNextUp(uid, processedId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        JsonValue resp = mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0);
        if (processedId > 0) {
            const model::Movie* mv = catalog.findMovie(processedId);
            resp.set("processed_movie", mv ? movieSummaryToJson(*mv, catalog, s) : JsonValue::makeNull());
        } else {
            resp.set("processed_movie", JsonValue::makeNull());
        }
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "POST" && p == "/api/user/watched") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        const JsonValue* wNode = body.get("watched");
        if (!wNode || !wNode->isBool()) return errorResp(400, "Boolean 'watched' field is required");
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.setWatched(uid, static_cast<int>(body.getInt("movie_id", 0)), wNode->asBool());
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "POST" && p == "/api/user/favorites") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        const JsonValue* fNode = body.get("favorite");
        if (!fNode || !fNode->isBool()) return errorResp(400, "Boolean 'favorite' field is required");
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.setFavorite(uid, static_cast<int>(body.getInt("movie_id", 0)), fNode->asBool());
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "POST" && p == "/api/user/rating") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        int uid = resolveUserId(req, users);
        int movieId = static_cast<int>(body.getInt("movie_id", 0));
        const JsonValue* rNode = body.get("rating");
        bool hasRating = (rNode != nullptr && !rNode->isNull());
        int rating = 0;
        if (hasRating) {
            if (!rNode->isNumber()) return errorResp(400, "rating must be an integer 1..10 or null");
            rating = static_cast<int>(rNode->asInt());
        }
        service::MutationResult res = users.setPersonalRating(uid, movieId, hasRating, rating);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    // 9. Recently Viewed (Deque)
    if (m == "GET" && p == "/api/user/recent") {
        int uid = resolveUserId(req, users);
        const service::UserSessionState* s = users.getSession(uid);
        if (!s) return errorResp(404, "User not found");

        ds::DynamicArray<model::RecentEntry> items = s->recentHistory.toArray();
        JsonValue arr = JsonValue::makeArray();
        for (size_t i = 0; i < items.size(); ++i) {
            const model::Movie* mv = catalog.findMovie(items[i].movieId);
            if (!mv) continue;
            JsonValue entry = JsonValue::makeObject();
            entry.set("viewed_at", JsonValue::makeString(items[i].viewedAt));
            entry.set("movie", movieSummaryToJson(*mv, catalog, s));
            arr.push(entry);
        }
        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("limit", JsonValue::makeInt(s->preferences.recentHistoryLimit));
        resp.set("items", arr);
        return HttpResponse::json(200, resp.dump());
    }

    if (m == "POST" && p == "/api/user/recent") {
        JsonValue body;
        std::string err;
        if (!JsonValue::parse(req.body, body, err) || !body.isObject()) return errorResp(400, "Invalid JSON payload");
        int uid = resolveUserId(req, users);
        int movieId = static_cast<int>(body.getInt("movie_id", 0));
        service::MutationResult res = users.recordRecentView(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "DELETE" && p == "/api/user/recent") {
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.clearRecentHistory(uid);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    if (m == "DELETE" && p.compare(0, 17, "/api/user/recent/") == 0) {
        int movieId = 0;
        if (!parsePositiveInt(p.substr(17), movieId)) return errorResp(400, "Invalid movie ID");
        int uid = resolveUserId(req, users);
        service::MutationResult res = users.removeRecentView(uid, movieId);
        if (!res.ok) return errorResp(res.statusCode, res.message);
        const service::UserSessionState* s = users.getSession(uid);
        return HttpResponse::json(200, mutationRespJson(res, s ? static_cast<int>(s->undoStack.size()) : 0).dump());
    }

    // 10. Undo (Stack)
    if (m == "POST" && p == "/api/user/undo") {
        int uid = resolveUserId(req, users);
        service::UndoResult ures = users.undoLast(uid);
        if (!ures.ok) return errorResp(ures.statusCode, ures.message);
        const service::UserSessionState* s = users.getSession(uid);

        JsonValue resp = JsonValue::makeObject();
        resp.set("ok", JsonValue::makeBool(true));
        resp.set("undone", JsonValue::makeBool(ures.undone));
        resp.set("message", JsonValue::makeString(ures.message));
        resp.set("undo_depth", JsonValue::makeInt(s ? static_cast<long long>(s->undoStack.size()) : 0));
        return HttpResponse::json(200, resp.dump());
    }

    return errorResp(404, "API endpoint not found");
}

} // namespace http
} // namespace gw
