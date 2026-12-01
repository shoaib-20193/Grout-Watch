# Catalog Data Sources & Licensing

All expanded catalog entries in `catalog_expansion.sql` are built offline from public-domain datasets with zero external runtime API calls:

1. **HuggingFace `Pablinho/movies-dataset` (`9000plus.csv`)**
   - **License:** CC0 1.0 Universal (Public Domain Dedication)
   - **Source:** https://huggingface.co/datasets/Pablinho/movies-dataset
   - **Fields used:** Movie titles, release dates/years, overviews/synopses, community average ratings (`Vote_Average`), original languages, and base genres (`Science Fiction` normalized to existing `Sci-Fi`).

2. **Wikidata Query Service (`https://query.wikidata.org/sparql`)**
   - **License:** CC0 1.0 Universal (Public Domain Dedication)
   - **Source:** https://www.wikidata.org/wiki/Wikidata:Licensing
   - **Fields used:** Canonical film entity Q-IDs (`P31=Q11424`), runtimes (`P2047`), verified directors (`P57`), cast members (`P161`) with character roles (`P453`), genres (`P136`), and actor/director birth years (`P569`), countries (`P27`), and short descriptions (`schema:description`).

## Completeness & Accuracy Notes
- Existing starter catalog IDs (`movies` 1–48, `actors` 1–60, `directors` 1–16, `genres` 1–14, `moods` 1–8) and all user tables are preserved untouched.
- Matched overlapping people (e.g. Leonardo DiCaprio, Song Kang-ho, Chris Evans `1981 USA` vs `1966 UK`, Bong Joon-ho, David Fincher) are linked by canonical entity/birth-year rather than duplicated.
- Optional character names, birth years, countries, or bios absent in Wikidata are left empty (`""` / `0`) rather than guessed or fabricated.
- Subjective moods (`1..17`) are inferred from verified genres, release era, and overview tone keywords for personalized discovery ranking.
