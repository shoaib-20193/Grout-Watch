function esc(str) {
  return String(str == null ? "" : str)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

function showToast(message, kind = "ok") {
  const container = document.getElementById("toastContainer");
  const el = document.createElement("div");
  el.className = `toast ${kind}`;
  el.textContent = message;
  container.appendChild(el);
  setTimeout(() => { el.remove(); }, 3200);
}

function formatPersonSubline(country, birthYear, prefix = "") {
  const parts = [];
  if (country && String(country).trim()) parts.push(String(country).trim());
  if (birthYear && Number(birthYear) > 0) parts.push((prefix ? prefix + " " : "") + birthYear);
  return parts.join(", ");
}

const Modals = {
  open(html) {
    document.getElementById("modalBody").innerHTML = html;
    document.getElementById("modalBackdrop").classList.remove("hidden");
  },
  close() {
    document.getElementById("modalBackdrop").classList.add("hidden");
    document.getElementById("modalBody").innerHTML = "";
  },

  async openMovie(movieId, onStateChange, recordView = true) {
    try {
      if (recordView) {
        await Api.recordRecent(movieId);
      }
      const data = await Api.getMovie(movieId);
      const m = data.movie;
      const st = m.user_state;

      const genresHtml = m.genres.map(g => `<span class="badge">${esc(g.name)}</span>`).join(" ");
      const moodsHtml = m.moods.map(md => `<span class="badge badge-blue">${esc(md.name)}</span>`).join(" ");
      const directorsHtml = m.directors.map(d =>
        `<button class="chip" data-open-director="${d.id}">${esc(d.name)}</button>`
      ).join(" ");

      const castHtml = m.cast.map(c => {
        const sub = formatPersonSubline(c.country, c.birth_year);
        const charPart = c.character_name ? `as ${esc(c.character_name)}` : "";
        const subPart = sub ? `(${esc(sub)})` : "";
        const detailLine = [charPart, subPart].filter(Boolean).join(" ");
        return `
          <div class="list-row">
            <div class="list-row-main" data-open-actor="${c.actor_id}">
              <strong>${esc(c.actor_name)}</strong>
              ${detailLine ? `<span class="movie-meta">${detailLine}</span>` : ""}
            </div>
            <span class="badge">ID #${c.actor_id}</span>
          </div>
        `;
      }).join("");

      const relatedHtml = (m.related_movies || []).map(rm => `
        <div class="person-card" data-open-movie="${rm.id}">
          <strong>${esc(rm.title)}</strong>
          <div class="movie-meta">${rm.release_year} • ${rm.runtime_minutes} min • ★ ${rm.catalog_rating}</div>
        </div>
      `).join("");

      let ratingOptions = `<option value="">Unrated</option>`;
      for (let r = 1; r <= 10; r++) {
        ratingOptions += `<option value="${r}" ${st.personal_rating === r ? "selected" : ""}>${r} / 10</option>`;
      }

      this.open(`
        <div class="detail-hero">
          <img class="detail-poster" src="${esc(m.poster_url)}" alt="${esc(m.title)} poster" />
          <div>
            <h2 style="margin:0 0 6px;">${esc(m.title)}</h2>
            <div class="movie-meta" style="margin-bottom:10px;">
              ${m.release_year} • ${m.runtime_minutes} min • ${esc(m.language)} • Catalog ★ ${m.catalog_rating}
              ${st.personal_rating != null ? ` • <span class="badge badge-gold">Your Rating: ${st.personal_rating}/10</span>` : ""}
            </div>
            <p style="margin:0 0 12px;">${esc(m.synopsis)}</p>
            <div style="margin-bottom:8px;">${genresHtml} ${moodsHtml}</div>
            <div style="margin-bottom:12px;">
              <span class="movie-meta">Directors:</span> ${directorsHtml || "—"}
            </div>
            <div class="card-actions" style="margin-bottom:12px;">
              <button class="btn btn-sm ${st.in_watchlist ? "btn-active" : "btn-secondary"}" id="mdWatchlistBtn">
                ${st.in_watchlist ? "In Watchlist (Remove)" : "+ Watchlist"}
              </button>
              <button class="btn btn-sm ${st.in_next_up ? "btn-active" : "btn-secondary"}" id="mdNextUpBtn">
                ${st.in_next_up ? "In Next Up (Remove)" : "+ Next Up"}
              </button>
              <button class="btn btn-sm ${st.is_watched ? "btn-active" : "btn-secondary"}" id="mdWatchedBtn">
                ${st.is_watched ? "Watched ✓" : "Mark Watched"}
              </button>
              <button class="btn btn-sm ${st.is_favorite ? "btn-fav" : "btn-secondary"}" id="mdFavBtn">
                ${st.is_favorite ? "♥ Favorited" : "♡ Favorite"}
              </button>
            </div>
            <div style="display:flex;align-items:center;gap:8px;flex-wrap:wrap;">
              <label style="font-size:12px;color:var(--muted);">Personal Rating:</label>
              <select id="mdRatingSelect">${ratingOptions}</select>
            </div>
          </div>
        </div>

        <h3 class="panel-title">Cast</h3>
        <div class="list-stack" style="margin-bottom:16px;">${castHtml || "<div class='movie-meta'>No cast listed.</div>"}</div>

        <h3 class="panel-title">Related Movies (Graph + Similarity)</h3>
        <div class="people-grid">${relatedHtml || "<div class='movie-meta'>No related movies found.</div>"}</div>
      `);

      const body = document.getElementById("modalBody");
      const runAction = async (fn) => {
        try {
          const res = await fn();
          showToast(res.message);
          if (typeof updateUndoBadge === "function") updateUndoBadge(res.undo_depth);
          await this.openMovie(m.id, onStateChange, false);
          if (onStateChange) await onStateChange(res.undo_depth);
        } catch (err) {
          showToast(err.message, "error");
        }
      };

      body.querySelector("#mdWatchlistBtn").onclick = () =>
        runAction(() => (st.in_watchlist ? Api.removeWatchlist(m.id) : Api.addWatchlist(m.id)));
      body.querySelector("#mdNextUpBtn").onclick = () =>
        runAction(() => (st.in_next_up ? Api.removeNextUp(m.id) : Api.enqueueNextUp(m.id)));
      body.querySelector("#mdWatchedBtn").onclick = () =>
        runAction(() => Api.setWatched(m.id, !st.is_watched));
      body.querySelector("#mdFavBtn").onclick = () =>
        runAction(() => Api.setFavorite(m.id, !st.is_favorite));
      body.querySelector("#mdRatingSelect").onchange = (e) => {
        const val = e.target.value ? Number(e.target.value) : null;
        runAction(() => Api.setRating(m.id, val));
      };
      body.querySelectorAll("[data-open-actor]").forEach(el => {
        el.onclick = () => this.openPerson("actor", Number(el.dataset.openActor), onStateChange);
      });
      body.querySelectorAll("[data-open-director]").forEach(el => {
        el.onclick = () => this.openPerson("director", Number(el.dataset.openDirector), onStateChange);
      });
      body.querySelectorAll("[data-open-movie]").forEach(el => {
        el.onclick = () => this.openMovie(Number(el.dataset.openMovie), onStateChange, true);
      });
      if (recordView && onStateChange) await onStateChange();
    } catch (err) {
      showToast(err.message, "error");
    }
  },

  async openPerson(role, id, onStateChange) {
    try {
      const data = role === "director" ? await Api.getDirector(id) : await Api.getActor(id);
      const p = data.person;
      const metaSub = formatPersonSubline(p.country, p.birth_year, "Born");
      const filmsHtml = (p.filmography || []).map(f => `
        <div class="list-row">
          <div class="list-row-main" data-open-movie="${f.movie_id}">
            <strong>${esc(f.movie_title)}</strong>
            <span class="movie-meta">${f.release_year} • ★ ${f.catalog_rating}${f.role_detail ? " • " + esc(f.role_detail) : ""}</span>
          </div>
          <button class="btn btn-sm btn-secondary" data-open-movie="${f.movie_id}">Open Movie</button>
        </div>
      `).join("");

      this.open(`
        <div style="margin-bottom:14px;">
          <span class="badge badge-blue">${p.role === "director" ? "Director" : "Actor"} #${p.id}</span>
          <h2 style="margin:8px 0 4px;">${esc(p.name)}</h2>
          ${metaSub ? `<div class="movie-meta">${esc(metaSub)}</div>` : ""}
          ${p.bio ? `<p style="margin-top:10px;">${esc(p.bio)}</p>` : ""}
        </div>
        <h3 class="panel-title">Filmography (${(p.filmography || []).length})</h3>
        <div class="list-stack">${filmsHtml || "<div class='movie-meta'>No movies recorded.</div>"}</div>
      `);

      document.getElementById("modalBody").querySelectorAll("[data-open-movie]").forEach(el => {
        el.onclick = () => this.openMovie(Number(el.dataset.openMovie), onStateChange, true);
      });
    } catch (err) {
      showToast(err.message, "error");
    }
  }
};
