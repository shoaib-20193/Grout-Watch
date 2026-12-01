const VALID_TABS = ["discover", "explore", "mymovies", "people", "connections", "activity", "profile"];

const State = {
  activeTab: "discover",
  metadata: { genres: [], moods: [], actors: [], directors: [], languages: [] },
  users: [],
  activeUserId: 1,
  undoDepth: 0,
  discoverReqId: 0,
  peopleReqId: 0,
  discoverFilter: {
    q: "",
    genres: [],
    moods: [],
    actors: [],
    directors: [],
    min_rating: "",
    min_runtime: "",
    max_runtime: "",
    language: "all",
    watched: "all",
    sort: "relevance"
  },
  peopleTab: "actors",
  peopleQuery: "",
  myMoviesTab: "watchlist"
};

function formatActorOptionLabel(a) {
  const parts = [];
  if (a.country) parts.push(a.country);
  if (a.birth_year && a.birth_year > 0) parts.push(String(a.birth_year));
  const detail = parts.length ? ` — ${parts.join(", ")}` : "";
  return `${a.name}${detail} [ID #${a.id}]`;
}

function updateUndoBadge(depth) {
  if (typeof depth === "number") State.undoDepth = depth;
  const btn = document.getElementById("undoBtn");
  const badge = document.getElementById("undoCountBadge");
  badge.textContent = String(State.undoDepth);
  btn.disabled = State.undoDepth <= 0;
}

function renderMovieCard(m, onRefresh) {
  const st = m.user_state || {};
  const gNames = (m.genres || []).slice(0, 2).map(g => g.name).join(", ");
  const badges = [];
  if (st.is_watched) badges.push(`<span class="badge badge-green">Watched</span>`);
  if (st.is_favorite) badges.push(`<span class="badge badge-pink">Favorite</span>`);
  if (st.personal_rating != null) badges.push(`<span class="badge badge-gold">You: ${st.personal_rating}/10</span>`);

  const card = document.createElement("article");
  card.className = "movie-card";
  card.innerHTML = `
    <div class="movie-poster-wrap" data-open="${m.id}">
      <img src="${esc(m.poster_url)}" alt="${esc(m.title)} poster" loading="lazy" />
    </div>
    <div class="movie-card-body">
      <div class="movie-title" data-open="${m.id}">${esc(m.title)}</div>
      <div class="movie-meta">${m.release_year} • ${m.runtime_minutes}m • ★ ${m.catalog_rating} • ${esc(m.language)}</div>
      <div class="movie-meta">${esc(gNames)}</div>
      <div class="card-badges">${badges.join("")}</div>
      <div class="card-actions">
        <button class="btn btn-sm ${st.in_watchlist ? "btn-active" : "btn-secondary"}" data-act="wl">
          ${st.in_watchlist ? "✓ Watchlist" : "+ Watchlist"}
        </button>
        <button class="btn btn-sm ${st.in_next_up ? "btn-active" : "btn-secondary"}" data-act="nu">
          ${st.in_next_up ? "✓ Next Up" : "+ Next Up"}
        </button>
        <button class="btn btn-sm ${st.is_favorite ? "btn-fav" : "btn-secondary"}" data-act="fav">
          ${st.is_favorite ? "♥" : "♡"}
        </button>
      </div>
    </div>
  `;

  card.querySelectorAll("[data-open]").forEach(el => {
    el.onclick = () => Modals.openMovie(m.id, async (d) => {
      if (typeof d === "number") updateUndoBadge(d);
      await onRefresh();
    });
  });

  const handleCardAction = async (fn) => {
    try {
      const res = await fn();
      updateUndoBadge(res.undo_depth);
      showToast(res.message);
      await onRefresh();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  card.querySelector('[data-act="wl"]').onclick = () =>
    handleCardAction(() => (st.in_watchlist ? Api.removeWatchlist(m.id) : Api.addWatchlist(m.id)));
  card.querySelector('[data-act="nu"]').onclick = () =>
    handleCardAction(() => (st.in_next_up ? Api.removeNextUp(m.id) : Api.enqueueNextUp(m.id)));
  card.querySelector('[data-act="fav"]').onclick = () =>
    handleCardAction(() => Api.setFavorite(m.id, !st.is_favorite));

  return card;
}

function buildDiscoverParams() {
  const f = State.discoverFilter;
  const p = {};
  if (f.q.trim()) p.q = f.q.trim();
  if (f.genres.length) p.genres = f.genres.join(",");
  if (f.moods.length) p.moods = f.moods.join(",");
  if (f.actors.length) p.actors = f.actors.join(",");
  if (f.directors.length) p.directors = f.directors.join(",");
  if (f.min_rating !== "") p.min_rating = f.min_rating;
  if (f.min_runtime !== "") p.min_runtime = f.min_runtime;
  if (f.max_runtime !== "") p.max_runtime = f.max_runtime;
  if (f.language && f.language !== "all") p.language = f.language;
  if (f.watched && f.watched !== "all") p.watched = f.watched;
  if (f.sort) p.sort = f.sort;
  return p;
}

async function renderDiscover() {
  const root = document.getElementById("view-discover");
  const f = State.discoverFilter;

  const genreChips = State.metadata.genres.map(g =>
    `<button class="chip ${f.genres.includes(g.id) ? "selected" : ""}" data-genre="${g.id}">${esc(g.name)}</button>`
  ).join("");
  const moodChips = State.metadata.moods.map(md =>
    `<button class="chip ${f.moods.includes(md.id) ? "selected" : ""}" data-mood="${md.id}">${esc(md.name)}</button>`
  ).join("");

  const langOptions = [`<option value="all">All Languages</option>`]
    .concat(State.metadata.languages.map(l => `<option value="${esc(l)}" ${f.language === l ? "selected" : ""}>${esc(l)}</option>`))
    .join("");
  const actorOptions = [`<option value="">Any Actor (Ranking Boost)</option>`]
    .concat(State.metadata.actors.map(a =>
      `<option value="${a.id}" ${f.actors.length === 1 && f.actors[0] === a.id ? "selected" : ""}>${esc(formatActorOptionLabel(a))}</option>`
    ))
    .join("");
  const dirOptions = [`<option value="">Any Director (Ranking Boost)</option>`]
    .concat(State.metadata.directors.map(d =>
      `<option value="${d.id}" ${f.directors.length === 1 && f.directors[0] === d.id ? "selected" : ""}>${esc(d.name)}</option>`
    ))
    .join("");

  const multiPrefNote = (f.actors.length > 1 || f.directors.length > 1)
    ? `<div class="movie-meta" style="margin-bottom:8px;">Active multi-person ranking boost: ${f.actors.length} actor(s), ${f.directors.length} director(s).</div>`
    : "";

  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>Discover Movies</h1>
        <p>Genres, moods, actors &amp; directors rank results by relevance; rating, runtime (AVL range), language &amp; watched status filter strictly.</p>
      </div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;">
        <button id="applySavedPrefsBtn" class="btn btn-secondary btn-sm">Apply My Preferences</button>
        <button id="clearFiltersBtn" class="btn btn-secondary btn-sm">Clear Filters</button>
        <button id="surpriseBtn" class="btn btn-gold btn-sm">Surprise Me</button>
      </div>
    </div>

    <div class="panel">
      <div class="form-grid" style="margin-bottom:12px;">
        <label class="field">Search Title
          <input id="fSearch" type="text" value="${esc(f.q)}" placeholder="e.g. Inception, Parasite..." />
        </label>
        <label class="field">Min Rating
          <input id="fMinRating" type="number" min="0" max="10" step="0.1" value="${esc(f.min_rating)}" placeholder="e.g. 7.5" />
        </label>
        <label class="field">Min Runtime (min)
          <input id="fMinRuntime" type="number" min="0" max="400" value="${esc(f.min_runtime)}" placeholder="e.g. 90" />
        </label>
        <label class="field">Max Runtime (min)
          <input id="fMaxRuntime" type="number" min="1" max="400" value="${esc(f.max_runtime)}" placeholder="e.g. 150" />
        </label>
        <label class="field">Language
          <select id="fLang">${langOptions}</select>
        </label>
        <label class="field">Watched Status
          <select id="fWatched">
            <option value="all" ${f.watched === "all" ? "selected" : ""}>All</option>
            <option value="unwatched" ${f.watched === "unwatched" ? "selected" : ""}>Unwatched Only</option>
            <option value="watched" ${f.watched === "watched" ? "selected" : ""}>Watched Only</option>
          </select>
        </label>
        <label class="field">Sort By
          <select id="fSort">
            <option value="relevance" ${f.sort === "relevance" ? "selected" : ""}>Relevance</option>
            <option value="rating_desc" ${f.sort === "rating_desc" ? "selected" : ""}>Rating (High to Low)</option>
            <option value="rating_asc" ${f.sort === "rating_asc" ? "selected" : ""}>Rating (Low to High)</option>
            <option value="title_asc" ${f.sort === "title_asc" ? "selected" : ""}>Title (A-Z)</option>
            <option value="year_desc" ${f.sort === "year_desc" ? "selected" : ""}>Newest First</option>
            <option value="year_asc" ${f.sort === "year_asc" ? "selected" : ""}>Oldest First</option>
            <option value="runtime_asc" ${f.sort === "runtime_asc" ? "selected" : ""}>Shortest First</option>
            <option value="runtime_desc" ${f.sort === "runtime_desc" ? "selected" : ""}>Longest First</option>
          </select>
        </label>
        <label class="field">Preferred Actor
          <select id="fActor">${actorOptions}</select>
        </label>
        <label class="field">Preferred Director
          <select id="fDirector">${dirOptions}</select>
        </label>
      </div>
      ${multiPrefNote}
      <div style="margin-bottom:10px;">
        <div class="movie-meta" style="margin-bottom:5px;">Genres (OR boost ranking):</div>
        <div class="chip-group">${genreChips}</div>
      </div>
      <div>
        <div class="movie-meta" style="margin-bottom:5px;">Moods (OR boost ranking):</div>
        <div class="chip-group">${moodChips}</div>
      </div>
    </div>

    <div id="discoverError"></div>
    <div id="discoverCount" class="movie-meta" style="margin-bottom:10px;"></div>
    <div id="discoverGrid" class="movie-grid"></div>
  `;

  const loadResults = async () => {
    const reqId = ++State.discoverReqId;
    const errDiv = document.getElementById("discoverError");
    const grid = document.getElementById("discoverGrid");
    const count = document.getElementById("discoverCount");
    if (!errDiv || !grid || !count) return;
    errDiv.innerHTML = "";
    try {
      const data = await Api.discover(buildDiscoverParams());
      if (reqId !== State.discoverReqId) return;
      count.textContent = `Showing ${data.total} movie${data.total === 1 ? "" : "s"}`;
      grid.innerHTML = "";
      if (data.movies.length === 0) {
        grid.innerHTML = `<div class="empty-state" style="grid-column:1/-1;">No movies match your strict filters. Try loosening minimum rating, runtime range, or search text.</div>`;
        return;
      }
      data.movies.forEach(mv => grid.appendChild(renderMovieCard(mv, loadResults)));
    } catch (err) {
      if (reqId !== State.discoverReqId) return;
      count.textContent = "";
      errDiv.innerHTML = `<div class="error-banner">${esc(err.message)}</div>`;
      grid.innerHTML = "";
    }
  };

  root.querySelector("#fSearch").oninput = (e) => { f.q = e.target.value; loadResults(); };
  root.querySelector("#fMinRating").oninput = (e) => { f.min_rating = e.target.value; loadResults(); };
  root.querySelector("#fMinRuntime").oninput = (e) => { f.min_runtime = e.target.value; loadResults(); };
  root.querySelector("#fMaxRuntime").oninput = (e) => { f.max_runtime = e.target.value; loadResults(); };
  root.querySelector("#fLang").onchange = (e) => { f.language = e.target.value; loadResults(); };
  root.querySelector("#fWatched").onchange = (e) => { f.watched = e.target.value; loadResults(); };
  root.querySelector("#fSort").onchange = (e) => { f.sort = e.target.value; loadResults(); };
  root.querySelector("#fActor").onchange = (e) => { f.actors = e.target.value ? [Number(e.target.value)] : []; loadResults(); };
  root.querySelector("#fDirector").onchange = (e) => { f.directors = e.target.value ? [Number(e.target.value)] : []; loadResults(); };

  root.querySelectorAll("[data-genre]").forEach(btn => {
    btn.onclick = () => {
      const id = Number(btn.dataset.genre);
      if (f.genres.includes(id)) f.genres = f.genres.filter(x => x !== id);
      else f.genres.push(id);
      renderDiscover();
    };
  });
  root.querySelectorAll("[data-mood]").forEach(btn => {
    btn.onclick = () => {
      const id = Number(btn.dataset.mood);
      if (f.moods.includes(id)) f.moods = f.moods.filter(x => x !== id);
      else f.moods.push(id);
      renderDiscover();
    };
  });

  root.querySelector("#clearFiltersBtn").onclick = () => {
    State.discoverFilter = {
      q: "", genres: [], moods: [], actors: [], directors: [],
      min_rating: "", min_runtime: "", max_runtime: "",
      language: "all", watched: "all", sort: "relevance"
    };
    renderDiscover();
  };

  root.querySelector("#applySavedPrefsBtn").onclick = async () => {
    try {
      const prof = await Api.getProfile();
      const prefs = prof.preferences;
      State.discoverFilter.genres = [...(prefs.preferred_genre_ids || [])];
      State.discoverFilter.moods = [...(prefs.preferred_mood_ids || [])];
      State.discoverFilter.actors = [...(prefs.preferred_actor_ids || [])];
      State.discoverFilter.directors = [...(prefs.preferred_director_ids || [])];
      State.discoverFilter.min_rating = prefs.default_min_rating != null ? String(prefs.default_min_rating) : "";
      State.discoverFilter.max_runtime = prefs.default_max_runtime != null ? String(prefs.default_max_runtime) : "";
      showToast("Applied your saved preferences to Discover controls");
      renderDiscover();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  root.querySelector("#surpriseBtn").onclick = async () => {
    try {
      const data = await Api.surprise(buildDiscoverParams());
      if (!data.found || !data.movie) {
        showToast("No movie matched your current constraints for Surprise Me", "error");
        return;
      }
      Modals.openMovie(data.movie.id, async (d) => {
        if (typeof d === "number") updateUndoBadge(d);
        await loadResults();
      });
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  await loadResults();
}

async function renderExplore() {
  const root = document.getElementById("view-explore");
  const data = await Api.getMovies();
  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>Explore Catalog</h1>
        <p>Full curated offline catalog (${data.total} films) indexed in custom HashTable, AVLTree, and Bipartite Graph.</p>
      </div>
    </div>
    <div id="exploreGrid" class="movie-grid"></div>
  `;
  const grid = document.getElementById("exploreGrid");
  data.movies.forEach(mv => grid.appendChild(renderMovieCard(mv, renderExplore)));
}

async function renderMyMovies() {
  const root = document.getElementById("view-mymovies");
  const data = await Api.getCollections();
  updateUndoBadge(data.undo_depth);

  const tab = State.myMoviesTab;
  const counts = {
    watchlist: data.watchlist.length,
    next_up: data.next_up.length,
    watched: data.watched.length,
    favorites: data.favorites.length,
    ratings: data.ratings.length
  };

  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>My Movies</h1>
        <p>Independent user-specific collections backed by DoublyLinkedList, Queue, HashTable, Stack Undo, and SQLite.</p>
      </div>
    </div>

    <div class="subtabs">
      <button class="btn btn-sm ${tab === "watchlist" ? "" : "btn-secondary"}" data-mtab="watchlist">Want to Watch (${counts.watchlist})</button>
      <button class="btn btn-sm ${tab === "next_up" ? "" : "btn-secondary"}" data-mtab="next_up">Next Up Queue (${counts.next_up})</button>
      <button class="btn btn-sm ${tab === "watched" ? "" : "btn-secondary"}" data-mtab="watched">Watched (${counts.watched})</button>
      <button class="btn btn-sm ${tab === "favorites" ? "" : "btn-secondary"}" data-mtab="favorites">Favorites (${counts.favorites})</button>
      <button class="btn btn-sm ${tab === "ratings" ? "" : "btn-secondary"}" data-mtab="ratings">My Ratings (${counts.ratings})</button>
    </div>

    <div id="myMoviesBody" class="panel"></div>
  `;

  root.querySelectorAll("[data-mtab]").forEach(b => {
    b.onclick = () => { State.myMoviesTab = b.dataset.mtab; renderMyMovies(); };
  });

  const runMut = async (fn) => {
    try {
      const res = await fn();
      updateUndoBadge(res.undo_depth);
      showToast(res.message);
      await renderMyMovies();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  const body = document.getElementById("myMoviesBody");

  if (tab === "watchlist") {
    if (data.watchlist.length === 0) {
      body.innerHTML = `<div class="empty-state">Your Want to Watch list is empty. Add movies from Discover or Movie Details.</div>`;
      return;
    }
    body.innerHTML = `<div class="panel-title">Ordered Watchlist (DoublyLinkedList)</div><div class="list-stack" id="wlStack"></div>`;
    const stack = document.getElementById("wlStack");
    data.watchlist.forEach((m, idx) => {
      const row = document.createElement("div");
      row.className = "list-row";
      row.innerHTML = `
        <div class="list-row-main" data-open="${m.id}">
          <span class="rank-num">${idx + 1}</span>
          <div>
            <strong>${esc(m.title)}</strong>
            <div class="movie-meta">${m.release_year} • ${m.runtime_minutes}m • ★ ${m.catalog_rating}</div>
          </div>
        </div>
        <div style="display:flex;gap:6px;flex-wrap:wrap;">
          <button class="btn btn-sm btn-secondary" data-up="${m.id}" ${idx === 0 ? "disabled" : ""}>↑ Up</button>
          <button class="btn btn-sm btn-secondary" data-down="${m.id}" ${idx === data.watchlist.length - 1 ? "disabled" : ""}>↓ Down</button>
          <button class="btn btn-sm btn-danger" data-rem="${m.id}">Remove</button>
        </div>
      `;
      row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderMyMovies);
      row.querySelector("[data-up]").onclick = () => runMut(() => Api.reorderWatchlist(m.id, idx - 1));
      row.querySelector("[data-down]").onclick = () => runMut(() => Api.reorderWatchlist(m.id, idx + 1));
      row.querySelector("[data-rem]").onclick = () => runMut(() => Api.removeWatchlist(m.id));
      stack.appendChild(row);
    });
  } else if (tab === "next_up") {
    body.innerHTML = `
      <div style="display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;gap:10px;flex-wrap:wrap;">
        <div class="panel-title" style="margin:0;">Next Up Queue (FIFO Queue)</div>
        <button id="processNextBtn" class="btn btn-sm btn-gold" ${data.next_up.length === 0 ? "disabled" : ""}>Process Next Movie</button>
      </div>
      <div id="nuStack" class="list-stack"></div>
    `;
    document.getElementById("processNextBtn").onclick = async () => {
      try {
        const res = await Api.processNextUp();
        updateUndoBadge(res.undo_depth);
        const title = res.processed_movie ? res.processed_movie.title : "movie";
        showToast(`Processed from Next Up: ${title}`);
        await renderMyMovies();
      } catch (err) {
        showToast(err.message, "error");
      }
    };
    const stack = document.getElementById("nuStack");
    if (data.next_up.length === 0) {
      stack.innerHTML = `<div class="empty-state">Your Next Up queue is empty.</div>`;
      return;
    }
    data.next_up.forEach((m, idx) => {
      const row = document.createElement("div");
      row.className = "list-row";
      row.innerHTML = `
        <div class="list-row-main" data-open="${m.id}">
          <span class="rank-num">${idx === 0 ? "NEXT" : idx + 1}</span>
          <div>
            <strong>${esc(m.title)}</strong>
            <div class="movie-meta">${m.release_year} • ${m.runtime_minutes}m</div>
          </div>
        </div>
        <button class="btn btn-sm btn-danger" data-rem="${m.id}">Remove</button>
      `;
      row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderMyMovies);
      row.querySelector("[data-rem]").onclick = () => runMut(() => Api.removeNextUp(m.id));
      stack.appendChild(row);
    });
  } else if (tab === "watched") {
    if (data.watched.length === 0) {
      body.innerHTML = `<div class="empty-state">No movies marked watched yet.</div>`;
      return;
    }
    body.innerHTML = `<div class="panel-title">Watched Movies</div><div class="list-stack" id="wStack"></div>`;
    const stack = document.getElementById("wStack");
    data.watched.forEach(m => {
      const row = document.createElement("div");
      row.className = "list-row";
      row.innerHTML = `
        <div class="list-row-main" data-open="${m.id}">
          <strong>${esc(m.title)}</strong>
          <span class="movie-meta">${m.release_year} • Catalog ★ ${m.catalog_rating}</span>
        </div>
        <button class="btn btn-sm btn-danger" data-unwatch="${m.id}">Mark Unwatched</button>
      `;
      row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderMyMovies);
      row.querySelector("[data-unwatch]").onclick = () => runMut(() => Api.setWatched(m.id, false));
      stack.appendChild(row);
    });
  } else if (tab === "favorites") {
    if (data.favorites.length === 0) {
      body.innerHTML = `<div class="empty-state">No favorite movies yet.</div>`;
      return;
    }
    body.innerHTML = `<div class="panel-title">Favorites</div><div class="list-stack" id="fStack"></div>`;
    const stack = document.getElementById("fStack");
    data.favorites.forEach(m => {
      const row = document.createElement("div");
      row.className = "list-row";
      row.innerHTML = `
        <div class="list-row-main" data-open="${m.id}">
          <strong>${esc(m.title)}</strong>
          <span class="movie-meta">${m.release_year} • Catalog ★ ${m.catalog_rating}</span>
        </div>
        <button class="btn btn-sm btn-danger" data-unfav="${m.id}">Remove Favorite</button>
      `;
      row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderMyMovies);
      row.querySelector("[data-unfav]").onclick = () => runMut(() => Api.setFavorite(m.id, false));
      stack.appendChild(row);
    });
  } else {
    if (data.ratings.length === 0) {
      body.innerHTML = `<div class="empty-state">No personal ratings saved yet.</div>`;
      return;
    }
    body.innerHTML = `<div class="panel-title">Your Personal Ratings (Independent of Catalog Rating)</div><div class="list-stack" id="rStack"></div>`;
    const stack = document.getElementById("rStack");
    data.ratings.forEach(m => {
      const st = m.user_state;
      let opts = `<option value="">Clear Rating</option>`;
      for (let r = 1; r <= 10; r++) {
        opts += `<option value="${r}" ${st.personal_rating === r ? "selected" : ""}>${r}/10</option>`;
      }
      const row = document.createElement("div");
      row.className = "list-row";
      row.innerHTML = `
        <div class="list-row-main" data-open="${m.id}">
          <strong>${esc(m.title)}</strong>
          <span class="movie-meta">Catalog ★ ${m.catalog_rating}</span>
        </div>
        <div style="display:flex;align-items:center;gap:8px;">
          <span class="badge badge-gold">Yours: ${st.personal_rating}/10</span>
          <select data-rate="${m.id}">${opts}</select>
        </div>
      `;
      row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderMyMovies);
      row.querySelector("[data-rate]").onchange = (e) => {
        const val = e.target.value ? Number(e.target.value) : null;
        runMut(() => Api.setRating(m.id, val));
      };
      stack.appendChild(row);
    });
  }
}

async function renderPeople() {
  const root = document.getElementById("view-people");
  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>People Explorer</h1>
        <p>Browse and search actors and directors. Click any person to inspect their bio and filmography.</p>
      </div>
    </div>
    <div class="panel" style="display:flex;gap:10px;align-items:center;flex-wrap:wrap;">
      <button class="btn btn-sm ${State.peopleTab === "actors" ? "" : "btn-secondary"}" id="pActorsBtn">Actors</button>
      <button class="btn btn-sm ${State.peopleTab === "directors" ? "" : "btn-secondary"}" id="pDirectorsBtn">Directors</button>
      <input id="pSearch" type="text" style="flex:1;min-width:200px;" value="${esc(State.peopleQuery)}" placeholder="Search by name (empty shows all)..." />
    </div>
    <div id="peopleCount" class="movie-meta" style="margin-bottom:10px;"></div>
    <div id="peopleGrid" class="people-grid"></div>
  `;

  const loadPeople = async () => {
    const reqId = ++State.peopleReqId;
    const countEl = document.getElementById("peopleCount");
    const grid = document.getElementById("peopleGrid");
    if (!countEl || !grid) return;
    try {
      const data = await Api.getPeople(State.peopleTab, State.peopleQuery);
      if (reqId !== State.peopleReqId) return;
      countEl.textContent = `Showing ${data.total} ${State.peopleTab}`;
      grid.innerHTML = "";
      if (data.people.length === 0) {
        grid.innerHTML = `<div class="empty-state" style="grid-column:1/-1;">No matching ${State.peopleTab} found.</div>`;
        return;
      }
      data.people.forEach(p => {
        const card = document.createElement("div");
        card.className = "person-card";
        const metaParts = [];
        if (p.country) metaParts.push(p.country);
        if (p.birth_year && p.birth_year > 0) metaParts.push("b. " + p.birth_year);
        metaParts.push(`${p.movie_count} film${p.movie_count === 1 ? "" : "s"}`);
        card.innerHTML = `
          <div style="display:flex;justify-content:space-between;align-items:center;">
            <strong>${esc(p.name)}</strong>
            <span class="badge">#${p.id}</span>
          </div>
          <div class="movie-meta" style="margin:4px 0;">${esc(metaParts.join(" • "))}</div>
          ${p.bio ? `<div class="movie-meta">${esc(p.bio)}</div>` : ""}
        `;
        card.onclick = () => Modals.openPerson(p.role, p.id, () => {});
        grid.appendChild(card);
      });
    } catch (err) {
      if (reqId !== State.peopleReqId) return;
      grid.innerHTML = `<div class="error-banner" style="grid-column:1/-1;">${esc(err.message)}</div>`;
    }
  };

  document.getElementById("pActorsBtn").onclick = () => { State.peopleTab = "actors"; renderPeople(); };
  document.getElementById("pDirectorsBtn").onclick = () => { State.peopleTab = "directors"; renderPeople(); };
  document.getElementById("pSearch").oninput = (e) => { State.peopleQuery = e.target.value; loadPeople(); };

  await loadPeople();
}

async function renderConnections() {
  const root = document.getElementById("view-connections");
  const buildActorOptions = (filterText, selectedId) => {
    const q = filterText.trim().toLowerCase();
    const filtered = q
      ? State.metadata.actors.filter(a => a.name.toLowerCase().includes(q) || String(a.id) === q)
      : State.metadata.actors;
    if (filtered.length === 0) {
      return `<option value="">No matching actors</option>`;
    }
    return filtered.map(a =>
      `<option value="${a.id}" ${String(a.id) === String(selectedId) ? "selected" : ""}>${esc(formatActorOptionLabel(a))}</option>`
    ).join("");
  };

  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>Actor Connections</h1>
        <p>Discover shortest paths across the bipartite Actor–Movie Graph using BFS and canonical actor IDs.</p>
      </div>
    </div>

    <div class="panel">
      <div class="form-grid" style="margin-bottom:12px;">
        <div class="field">
          <label class="field">Filter Actor A
            <input id="connFilterA" type="text" placeholder="Type name or ID..." />
          </label>
          <select id="connA"></select>
          <label class="field" style="margin-top:4px;">Or Canonical ID A
            <input id="connIdA" type="number" value="1" />
          </label>
        </div>
        <div class="field">
          <label class="field">Filter Actor B
            <input id="connFilterB" type="text" placeholder="Type name or ID..." />
          </label>
          <select id="connB"></select>
          <label class="field" style="margin-top:4px;">Or Canonical ID B
            <input id="connIdB" type="number" value="24" />
          </label>
        </div>
      </div>
      <div style="display:flex;gap:8px;flex-wrap:wrap;align-items:center;">
        <button id="findConnBtn" class="btn">Find Shortest Connection</button>
        <button id="demoSameNameBtn" class="btn btn-secondary btn-sm">Demo Duplicate Name (#12 vs #57)</button>
        <button id="demoDisconnectedBtn" class="btn btn-secondary btn-sm">Demo Disconnected (#1 vs #59)</button>
      </div>
    </div>

    <div id="connResult"></div>
  `;

  const filterA = document.getElementById("connFilterA");
  const filterB = document.getElementById("connFilterB");
  const selA = document.getElementById("connA");
  const selB = document.getElementById("connB");
  const idA = document.getElementById("connIdA");
  const idB = document.getElementById("connIdB");

  selA.innerHTML = buildActorOptions("", "1");
  selB.innerHTML = buildActorOptions("", State.metadata.actors.length > 23 ? "24" : "1");
  idA.value = selA.value;
  idB.value = selB.value;

  filterA.oninput = () => {
    selA.innerHTML = buildActorOptions(filterA.value, idA.value);
    if (selA.value) idA.value = selA.value;
  };
  filterB.oninput = () => {
    selB.innerHTML = buildActorOptions(filterB.value, idB.value);
    if (selB.value) idB.value = selB.value;
  };
  selA.onchange = () => { idA.value = selA.value; };
  selB.onchange = () => { idB.value = selB.value; };

  const runQuery = async () => {
    const out = document.getElementById("connResult");
    try {
      const data = await Api.getConnection(idA.value.trim(), idB.value.trim());
      if (!data.connected) {
        out.innerHTML = `
          <div class="panel">
            <strong>No Connection Found</strong>
            <p class="movie-meta">${esc(data.message)}</p>
          </div>
        `;
        return;
      }
      const chainHtml = data.steps.map((st, idx) => `
        ${idx > 0 ? `<span class="path-arrow">→</span>` : ""}
        <div class="path-node ${st.kind}" data-kind="${st.kind}" data-id="${st.id}">
          <div class="badge ${st.kind === "movie" ? "badge-gold" : "badge-blue"}">${st.kind === "movie" ? "Movie" : "Actor #" + st.id}</div>
          <div style="font-weight:700;margin-top:4px;">${esc(st.label)}</div>
          <div class="movie-meta">${esc(st.detail)}</div>
        </div>
      `).join("");

      out.innerHTML = `
        <div class="panel">
          <div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px;">
            <strong>Connection Found: ${data.distance} movie hop${data.distance === 1 ? "" : "s"}</strong>
            <span class="badge badge-green">BFS Shortest Path</span>
          </div>
          <div class="path-chain">${chainHtml}</div>
        </div>
      `;
      out.querySelectorAll(".path-node").forEach(el => {
        el.onclick = () => {
          const id = Number(el.dataset.id);
          if (el.dataset.kind === "movie") Modals.openMovie(id, () => {});
          else Modals.openPerson("actor", id, () => {});
        };
      });
    } catch (err) {
      out.innerHTML = `<div class="error-banner">${esc(err.message)}</div>`;
    }
  };

  document.getElementById("findConnBtn").onclick = runQuery;
  document.getElementById("demoSameNameBtn").onclick = () => {
    filterA.value = ""; filterB.value = "";
    selA.innerHTML = buildActorOptions("", "12");
    selB.innerHTML = buildActorOptions("", "57");
    idA.value = "12"; idB.value = "57";
    runQuery();
  };
  document.getElementById("demoDisconnectedBtn").onclick = () => {
    filterA.value = ""; filterB.value = "";
    selA.innerHTML = buildActorOptions("", "1");
    selB.innerHTML = buildActorOptions("", "59");
    idA.value = "1"; idB.value = "59";
    runQuery();
  };
  await runQuery();
}

async function renderActivity() {
  const root = document.getElementById("view-activity");
  const data = await Api.getRecent();
  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>Recently Viewed Activity</h1>
        <p>Bounded Deque (current user limit: ${data.limit} movies). Revisiting a movie moves it to the front.</p>
      </div>
      <button id="clearRecentBtn" class="btn btn-danger btn-sm" ${data.items.length === 0 ? "disabled" : ""}>Clear All History</button>
    </div>
    <div class="panel" id="recentPanel"></div>
  `;

  document.getElementById("clearRecentBtn").onclick = async () => {
    try {
      const res = await Api.clearRecent();
      showToast(res.message);
      await renderActivity();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  const panel = document.getElementById("recentPanel");
  if (data.items.length === 0) {
    panel.innerHTML = `<div class="empty-state">No recently viewed movies yet. Open any movie's details to record viewing history.</div>`;
    return;
  }

  panel.innerHTML = `<div class="list-stack" id="recentStack"></div>`;
  const stack = document.getElementById("recentStack");
  data.items.forEach((item, idx) => {
    const m = item.movie;
    const row = document.createElement("div");
    row.className = "list-row";
    row.innerHTML = `
      <div class="list-row-main" data-open="${m.id}">
        <span class="rank-num">${idx + 1}</span>
        <div>
          <strong>${esc(m.title)}</strong>
          <div class="movie-meta">${m.release_year} • Viewed at ${esc(item.viewed_at)}</div>
        </div>
      </div>
      <button class="btn btn-sm btn-danger" data-del="${m.id}">Remove</button>
    `;
    row.querySelector("[data-open]").onclick = () => Modals.openMovie(m.id, renderActivity);
    row.querySelector("[data-del]").onclick = async () => {
      try {
        const res = await Api.deleteRecent(m.id);
        showToast(res.message);
        await renderActivity();
      } catch (err) {
        showToast(err.message, "error");
      }
    };
    stack.appendChild(row);
  });
}

async function renderProfile() {
  const root = document.getElementById("view-profile");
  const prof = await Api.getProfile();
  const u = prof.user;
  const pr = prof.preferences;
  updateUndoBadge(prof.undo_depth);

  let prefActors = [...(pr.preferred_actor_ids || [])];
  let prefDirectors = [...(pr.preferred_director_ids || [])];

  const gChips = State.metadata.genres.map(g =>
    `<button class="chip ${(pr.preferred_genre_ids || []).includes(g.id) ? "selected" : ""}" data-pg="${g.id}">${esc(g.name)}</button>`
  ).join("");
  const mChips = State.metadata.moods.map(md =>
    `<button class="chip ${(pr.preferred_mood_ids || []).includes(md.id) ? "selected" : ""}" data-pm="${md.id}">${esc(md.name)}</button>`
  ).join("");

  const actorAddOpts = State.metadata.actors.map(a =>
    `<option value="${a.id}">${esc(formatActorOptionLabel(a))}</option>`
  ).join("");
  const dirAddOpts = State.metadata.directors.map(d =>
    `<option value="${d.id}">${esc(d.name)} [ID #${d.id}]</option>`
  ).join("");

  root.innerHTML = `
    <div class="page-header">
      <div>
        <h1>Profile &amp; Preferences</h1>
        <p>Local profile and discovery preferences for <strong>${esc(u.display_name)}</strong> (@${esc(u.username)}).</p>
      </div>
    </div>

    <div class="panel">
      <div class="panel-title">Edit Active Profile</div>
      <div class="form-grid" style="margin-bottom:10px;">
        <label class="field">Display Name
          <input id="profName" type="text" value="${esc(u.display_name)}" />
        </label>
        <label class="field">Avatar Accent Color
          <input id="profColor" type="text" value="${esc(u.avatar_color)}" />
        </label>
        <label class="field" style="grid-column:1/-1;">Bio
          <input id="profBio" type="text" value="${esc(u.bio)}" />
        </label>
      </div>
      <button id="saveProfileBtn" class="btn btn-sm">Save Profile</button>
    </div>

    <div class="panel">
      <div class="panel-title">Saved Discovery Preferences</div>
      <p class="movie-meta" style="margin-top:0;">Saved per user. They do not silently override explicit Discover filters unless you click "Apply My Preferences".</p>
      <div style="margin-bottom:10px;">
        <div class="movie-meta" style="margin-bottom:5px;">Preferred Genres:</div>
        <div class="chip-group">${gChips}</div>
      </div>
      <div style="margin-bottom:12px;">
        <div class="movie-meta" style="margin-bottom:5px;">Preferred Moods:</div>
        <div class="chip-group">${mChips}</div>
      </div>
      <div class="form-grid" style="margin-bottom:12px;">
        <div>
          <div class="movie-meta" style="margin-bottom:5px;">Preferred Actors:</div>
          <div style="display:flex;gap:6px;margin-bottom:6px;">
            <select id="prefActorSel" style="flex:1;">${actorAddOpts}</select>
            <button id="addPrefActorBtn" class="btn btn-sm btn-secondary" type="button">Add</button>
          </div>
          <div id="prefActorChips" class="chip-group"></div>
        </div>
        <div>
          <div class="movie-meta" style="margin-bottom:5px;">Preferred Directors:</div>
          <div style="display:flex;gap:6px;margin-bottom:6px;">
            <select id="prefDirSel" style="flex:1;">${dirAddOpts}</select>
            <button id="addPrefDirBtn" class="btn btn-sm btn-secondary" type="button">Add</button>
          </div>
          <div id="prefDirChips" class="chip-group"></div>
        </div>
      </div>
      <div class="form-grid" style="margin-bottom:12px;">
        <label class="field">Default Min Rating
          <input id="prefMinRating" type="number" step="0.1" min="0" max="10" value="${pr.default_min_rating != null ? pr.default_min_rating : ""}" />
        </label>
        <label class="field">Default Max Runtime (min)
          <input id="prefMaxRuntime" type="number" min="1" max="400" value="${pr.default_max_runtime != null ? pr.default_max_runtime : ""}" />
        </label>
        <label class="field">Recent History Limit
          <input id="prefRecentLimit" type="number" min="1" max="100" value="${pr.recent_history_limit || 20}" />
        </label>
      </div>
      <button id="savePrefsBtn" class="btn btn-sm">Save Preferences</button>
    </div>

    <div class="panel">
      <div class="panel-title">Create New Local Profile</div>
      <div class="form-grid" style="margin-bottom:10px;">
        <label class="field">Username
          <input id="newUsername" type="text" placeholder="e.g. zara" />
        </label>
        <label class="field">Display Name
          <input id="newDisplayName" type="text" placeholder="e.g. Zara Khan" />
        </label>
        <label class="field">Bio
          <input id="newBio" type="text" placeholder="Short bio" />
        </label>
      </div>
      <button id="createUserBtn" class="btn btn-sm btn-secondary">Create &amp; Switch User</button>
    </div>
  `;

  const renderPeoplePrefChips = () => {
    const aWrap = document.getElementById("prefActorChips");
    const dWrap = document.getElementById("prefDirChips");
    aWrap.innerHTML = prefActors.map(id => {
      const a = State.metadata.actors.find(x => x.id === id);
      return `<button class="chip selected" data-rem-pa="${id}">${esc(a ? a.name : "#" + id)} &times;</button>`;
    }).join("") || `<span class="movie-meta">None selected</span>`;
    dWrap.innerHTML = prefDirectors.map(id => {
      const d = State.metadata.directors.find(x => x.id === id);
      return `<button class="chip selected" data-rem-pd="${id}">${esc(d ? d.name : "#" + id)} &times;</button>`;
    }).join("") || `<span class="movie-meta">None selected</span>`;

    aWrap.querySelectorAll("[data-rem-pa]").forEach(b => {
      b.onclick = () => {
        const id = Number(b.dataset.remPa);
        prefActors = prefActors.filter(x => x !== id);
        renderPeoplePrefChips();
      };
    });
    dWrap.querySelectorAll("[data-rem-pd]").forEach(b => {
      b.onclick = () => {
        const id = Number(b.dataset.remPd);
        prefDirectors = prefDirectors.filter(x => x !== id);
        renderPeoplePrefChips();
      };
    });
  };
  renderPeoplePrefChips();

  document.getElementById("addPrefActorBtn").onclick = () => {
    const id = Number(document.getElementById("prefActorSel").value);
    if (id && !prefActors.includes(id)) {
      prefActors.push(id);
      renderPeoplePrefChips();
    }
  };
  document.getElementById("addPrefDirBtn").onclick = () => {
    const id = Number(document.getElementById("prefDirSel").value);
    if (id && !prefDirectors.includes(id)) {
      prefDirectors.push(id);
      renderPeoplePrefChips();
    }
  };

  root.querySelectorAll("[data-pg]").forEach(b => b.onclick = () => b.classList.toggle("selected"));
  root.querySelectorAll("[data-pm]").forEach(b => b.onclick = () => b.classList.toggle("selected"));

  document.getElementById("saveProfileBtn").onclick = async () => {
    try {
      await Api.updateProfile({
        display_name: document.getElementById("profName").value.trim(),
        bio: document.getElementById("profBio").value.trim(),
        avatar_color: document.getElementById("profColor").value.trim()
      });
      await refreshUsersDropdown();
      showToast("Profile updated");
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  document.getElementById("savePrefsBtn").onclick = async () => {
    try {
      const gIds = Array.from(root.querySelectorAll("[data-pg].selected")).map(el => Number(el.dataset.pg));
      const mIds = Array.from(root.querySelectorAll("[data-pm].selected")).map(el => Number(el.dataset.pm));
      const mr = document.getElementById("prefMinRating").value;
      const rt = document.getElementById("prefMaxRuntime").value;
      const rl = Number(document.getElementById("prefRecentLimit").value || 20);
      await Api.updatePreferences({
        preferred_genre_ids: gIds,
        preferred_mood_ids: mIds,
        preferred_actor_ids: prefActors,
        preferred_director_ids: prefDirectors,
        default_min_rating: mr !== "" ? Number(mr) : null,
        default_max_runtime: rt !== "" ? Number(rt) : null,
        recent_history_limit: rl
      });
      showToast("Preferences saved");
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  document.getElementById("createUserBtn").onclick = async () => {
    try {
      const username = document.getElementById("newUsername").value.trim();
      const display_name = document.getElementById("newDisplayName").value.trim();
      const bio = document.getElementById("newBio").value.trim();
      await Api.createUser({ username, display_name, bio, switch_to: true });
      await refreshUsersDropdown();
      showToast(`Switched to new profile ${display_name}`);
      renderProfile();
    } catch (err) {
      showToast(err.message, "error");
    }
  };
}

function navigateToTab(tab, updateHash = true) {
  const target = VALID_TABS.includes(tab) ? tab : "discover";
  State.activeTab = target;
  if (updateHash && window.location.hash !== `#${target}`) {
    window.location.hash = `#${target}`;
    return;
  }
  renderCurrentTab();
}

async function renderCurrentTab() {
  document.querySelectorAll(".nav-btn").forEach(btn => {
    btn.classList.toggle("active", btn.dataset.tab === State.activeTab);
  });
  document.querySelectorAll(".view").forEach(v => {
    v.classList.toggle("active", v.id === `view-${State.activeTab}`);
  });

  try {
    if (State.activeTab === "discover") await renderDiscover();
    else if (State.activeTab === "explore") await renderExplore();
    else if (State.activeTab === "mymovies") await renderMyMovies();
    else if (State.activeTab === "people") await renderPeople();
    else if (State.activeTab === "connections") await renderConnections();
    else if (State.activeTab === "activity") await renderActivity();
    else if (State.activeTab === "profile") await renderProfile();
  } catch (err) {
    showToast(`Failed to load view: ${err.message}`, "error");
  }
}

async function refreshUsersDropdown() {
  const data = await Api.getUsers();
  State.users = data.users;
  State.activeUserId = data.active_user_id;
  const sel = document.getElementById("activeUserSelect");
  sel.innerHTML = State.users.map(u =>
    `<option value="${u.id}" ${u.id === State.activeUserId ? "selected" : ""}>${esc(u.display_name)}</option>`
  ).join("");
  const prof = await Api.getProfile();
  updateUndoBadge(prof.undo_depth);
}

async function init() {
  State.metadata = await Api.getMetadata();
  await refreshUsersDropdown();

  const initialHash = window.location.hash.replace(/^#/, "");
  if (VALID_TABS.includes(initialHash)) {
    State.activeTab = initialHash;
  } else {
    history.replaceState(null, "", "#discover");
  }

  document.querySelectorAll(".nav-btn").forEach(btn => {
    btn.onclick = () => navigateToTab(btn.dataset.tab, true);
  });
  document.getElementById("brandHome").onclick = () => navigateToTab("discover", true);

  window.addEventListener("hashchange", () => {
    Modals.close();
    const h = window.location.hash.replace(/^#/, "");
    navigateToTab(VALID_TABS.includes(h) ? h : "discover", false);
  });

  document.getElementById("activeUserSelect").onchange = async (e) => {
    try {
      await Api.switchUser(Number(e.target.value));
      const prof = await Api.getProfile();
      updateUndoBadge(prof.undo_depth);
      showToast(`Switched user to ${prof.user.display_name}`);
      await renderCurrentTab();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  document.getElementById("undoBtn").onclick = async () => {
    try {
      const res = await Api.undo();
      updateUndoBadge(res.undo_depth);
      showToast(res.message, res.undone ? "ok" : "error");
      await renderCurrentTab();
    } catch (err) {
      showToast(err.message, "error");
    }
  };

  document.getElementById("modalCloseBtn").onclick = () => Modals.close();
  document.getElementById("modalBackdrop").onclick = (e) => {
    if (e.target.id === "modalBackdrop") Modals.close();
  };
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") Modals.close();
  });

  await renderCurrentTab();
}

init().catch(err => {
  showToast(`Startup error: ${err.message}`, "error");
});
