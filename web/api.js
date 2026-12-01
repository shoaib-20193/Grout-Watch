const Api = {
  async request(method, url, body = null) {
    const opts = {
      method,
      headers: { "Content-Type": "application/json" }
    };
    if (body !== null) {
      opts.body = JSON.stringify(body);
    }
    const res = await fetch(url, opts);
    const data = await res.json().catch(() => ({ ok: false, error: "Invalid server response" }));
    if (!res.ok) {
      const err = new Error(data.error || `HTTP ${res.status}`);
      err.status = res.status;
      err.payload = data;
      throw err;
    }
    return data;
  },

  getHealth() { return this.request("GET", "/api/health"); },
  getMetadata() { return this.request("GET", "/api/metadata"); },
  discover(params) {
    const qs = new URLSearchParams(params).toString();
    return this.request("GET", `/api/discover${qs ? "?" + qs : ""}`);
  },
  surprise(params) {
    const qs = new URLSearchParams(params).toString();
    return this.request("GET", `/api/discover/surprise${qs ? "?" + qs : ""}`);
  },
  getMovies() { return this.request("GET", "/api/movies"); },
  getMovie(id) { return this.request("GET", `/api/movies/${id}`); },
  getPeople(type, q = "") {
    const qs = new URLSearchParams({ type, q }).toString();
    return this.request("GET", `/api/people?${qs}`);
  },
  getActor(id) { return this.request("GET", `/api/people/actor/${id}`); },
  getDirector(id) { return this.request("GET", `/api/people/director/${id}`); },
  getConnection(actorA, actorB) {
    const qs = new URLSearchParams({ actor_a: actorA, actor_b: actorB }).toString();
    return this.request("GET", `/api/connections?${qs}`);
  },

  getUsers() { return this.request("GET", "/api/users"); },
  createUser(payload) { return this.request("POST", "/api/users", payload); },
  switchUser(userId) { return this.request("POST", "/api/users/switch", { user_id: userId }); },
  getProfile() { return this.request("GET", "/api/user/profile"); },
  updateProfile(payload) { return this.request("PUT", "/api/user/profile", payload); },
  updatePreferences(payload) { return this.request("PUT", "/api/user/preferences", payload); },

  getCollections() { return this.request("GET", "/api/user/collections"); },
  addWatchlist(movieId) { return this.request("POST", "/api/user/watchlist", { movie_id: movieId }); },
  removeWatchlist(movieId) { return this.request("DELETE", `/api/user/watchlist/${movieId}`); },
  reorderWatchlist(movieId, toPos) {
    return this.request("POST", "/api/user/watchlist/reorder", { movie_id: movieId, to_position: toPos });
  },

  enqueueNextUp(movieId) { return this.request("POST", "/api/user/next-up", { movie_id: movieId }); },
  removeNextUp(movieId) { return this.request("DELETE", `/api/user/next-up/${movieId}`); },
  processNextUp() { return this.request("POST", "/api/user/next-up/process", {}); },

  setWatched(movieId, watched) { return this.request("POST", "/api/user/watched", { movie_id: movieId, watched }); },
  setFavorite(movieId, favorite) { return this.request("POST", "/api/user/favorites", { movie_id: movieId, favorite }); },
  setRating(movieId, rating) { return this.request("POST", "/api/user/rating", { movie_id: movieId, rating }); },

  getRecent() { return this.request("GET", "/api/user/recent"); },
  recordRecent(movieId) { return this.request("POST", "/api/user/recent", { movie_id: movieId }); },
  deleteRecent(movieId) { return this.request("DELETE", `/api/user/recent/${movieId}`); },
  clearRecent() { return this.request("DELETE", "/api/user/recent"); },
  undo() { return this.request("POST", "/api/user/undo", {}); }
};
