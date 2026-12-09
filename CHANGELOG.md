<!-- DOCTOC SKIP -->

# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to Semantic Versioning.

## [Unreleased]

### Added

- **HEIC/HEIF and Shared Image Formats (`image-formats-heic`):** The gallery reads exactly `.jpg`, `.jpeg`, `.png`, `.tif`, `.tiff`, `.bmp`, `.heic` and `.heif`, in any case, through one shared format definition (`ImageFormats`). HEIC/HEIF pixels are decoded by the Qt HEIF plugin; metadata is read with Exiv2 and every write (address lookup, default metadata, detail editor) goes to the XMP sidecar `<file>.<extension>.xmp`, leaving the image byte-identical. Sidecar values override embedded values on read. Without the HEIF plugin thumbnails and the viewer show a `HEIF plugin missing` placeholder and exports skip the affected files, while the metadata stays available. Renaming moves the sidecar, and the metadata backup stores the sidecar (or its absence) and restores it.
- **Folder Watching and Metadata Backups:** Open folders are watched with `QFileSystemWatcher`; new, changed and deleted images are reconciled incrementally after a 1.5 s debounce, with at most one scan at a time, and the images of restored root folders are rescanned on start. Removed subfolders of recursive roots stay excluded across restarts. Before address lookup, default metadata writes (copyright, GPS, all) and timestamp renaming, every affected file's Exif, IPTC and XMP blocks are stored as Exiv2 `.exv` files under `<AppDataLocation>/backups/<timestamp>-<operation>` with a `manifest.jsonl`; the 20 newest operations are kept and a failed backup skips that file unchanged. **Metadata > Restore Backup...** lists the stored operations and restores one as a whole, including old file names, off the GUI thread.
- **Persistent Navigation and Safe Gallery Filter:** Opened root folders, their recursive mode and their order are stored in `desktop-gallery.ini` (`Navigation/roots`) and restored after a restart; their images are shown from the SQLite cache without a new scan. **Remove Album** and **Clear Database Cache** keep the saved list in sync. The gallery now reads through a read-only `GalleryModel` (`QSqlQueryModel`) with a bound folder parameter, and `DatabaseManager::updateSummary()` writes edited Copyright/GPS with a prepared `UPDATE`; the last SQL string built from user data is gone.
- **Lookup Robustness:** The geocoding quota state (`quota_status.json`) is now stored in the platform application data directory (`QStandardPaths::AppDataLocation`) instead of the current working directory; an absolute `quota-file` path stays unchanged. Address lookups show a progress dialog and can be cancelled while waiting for the rate limit or during a running HTTP request, including when the app is closed while a lookup is running. The upload cancel button now aborts the running login, token refresh or upload request without triggering a token refresh or an error message.
- **Accurate Geo Metadata:** The address lookup writes the field set of the Crow reverse-geocoder photo CLI: `Xmp.dc.AddressEnglish`, `AddressLocal`, `CountryCode`; `Xmp.photoshop.Country`, `CountryCode`, `State`, `City`, `Continent`, `Cca2`, `Cca3`, `Capital`, `Timezone`, `FlagUnicode`, `CountryLocal`, `StateLocal`, `CityLocal`; and `Iptc.Application2.CountryCode`, `CountryName`, `ProvinceState`, `City`. Country details come from the bundled `countries.json` ([mledoze/countries](https://github.com/mledoze/countries), ODbL) and `emoji_flags.json`. All geocoding adapters now return country, state and city; the dual-language lookup keeps the local details.
- **Encrypted Geocoding Configuration Editor:** New **Settings > Geocoding...** dialog to edit any number of `type = geocoding` API entries (system-generated read-only section name, free-text adapter name, provider, URI, masked API key, daily limit, timeout, slowdown). Providers (response adapters: Nominatim, Google, OpenCage, Bing) are registered in one place, `regeocode::create_adapters()`; INI entries select them via the new `Provider` key, legacy files fall back to `Adapter`. The new per-API `slowdown` key (seconds, default `1`) enforces a minimum interval between requests, e.g. for the Nominatim usage policy. The configuration is stored encrypted (Argon2id key derivation, AES-256-GCM, file extension `.geoenc`) at a user-chosen path; plaintext INI files can be imported. Non-geocoding sections are preserved and strategy lists follow renamed or removed entries. Requires OpenSSL 3.2 or newer.
- **Remove Album:** The folder navigation supports multi-selection and a **Remove Album...** context menu action (with confirmation) that removes the selected albums including all subfolders from the navigation and their image entries from the SQLite cache. Files on disk are not touched.
- **Spec-Driven Development with sdd:** The project is checked with the `sdd` CLI. `sdd.config.yaml` uses the existing SpecDD constitution `desktop-gallery.sdd` and declares its grammar via `constitution_sections`, so the baseline `.sdd/baseline.json` is empty; the new `sdd` workflow runs `sdd gate pre-merge` on every pull request. `.specdd/bootstrap.project.md` describes the sdd workflow, and the feature issue template follows the sdd workflow. New features start with `sdd new --feature <slug>`; the existing specs under `specs/features/` are unchanged.

### Changed

- **Read Formats:** WebP is no longer read or indexed (WebP export stays), and `*.tif` is now read as well. Both follow from the single format definition in `ImageFormats`; existing WebP rows disappear from the cache on the next scan.
- **Continent and Local Language from GeoNames:** `Xmp.photoshop.Continent` now holds the geographic continent (e.g. `North America` instead of the `countries.json` region `Americas`), and the local-language lookup uses the most spoken language of every country instead of a fixed table of 16 countries (e.g. Dutch for Belgium, Polish for Poland). Both come from the bundled GeoNames `countryInfo.txt` ([GeoNames](https://www.geonames.org/), CC BY 4.0); no network request is made. The Crow reverse-geocoder does not yet use this data, so its `Continent` and local address can differ.
- **Location Metadata Refresh:** Before writing, the lookup removes all fields of the set and the obsolete `Xmp.dc.address_english`, `address_local`, `country_code` and `timezone`, so no stale value remains. The **Default API (Nominatim)** lookup now uses the same flow (bundled `default-geocoding.ini`, incl. `slowdown`) and no longer writes `Iptc.Application2.SubLocation`, `Xmp.iptc.Location`, `Xmp.iptc.CountryCode` or the creator contact address fields.
- **Address Lookup:** Uses only the decrypted encrypted geocoding configuration and asks for its password once per session. The plaintext **Set Regeocode INI Path...** action was replaced by **Geocoding...**; the INI comments are not preserved when saving.
- **Clear Database Cache:** Now also empties the folder navigation, resets the `AUTOINCREMENT` sequence, compacts the database via `VACUUM`, and runs off the GUI thread on a dedicated SQLite connection.
- **Table of Contents:** The doctoc action only updates tracked `README*.md` files, so it no longer inserts a table of contents above the YAML frontmatter of sdd artifacts.
- **sdd configuration:** `sdd.config.yaml` sets `language: en` and declares the three layers (Presentation, Business Logic, Persistence); a change that touches two of them needs a PRD and Tech Spec. More build output folders are excluded from the checks.
- **CI hardening:** The `sdd` workflow pins its actions to commit SHAs. The doctoc action passes README paths safely and no longer declares unused inputs.

### Removed

- **GitHub Spec Kit:** Removed `.github/spec-kit/` and the SpecDD/Spec Kit integration, AI workflow and SDD how-to documents; feature work now follows the sdd workflow.
- **v1.1.0 dependency reports:** Removed the outdated `docs/sbom_linux_v1.1.0.json` and `docs/depdiscover_linux_v1.1.0.*`.

## [1.2.0] - 2026-10-31

### Added

- **AVIF Export (Quality 75):** Added single-size and multi-size (`Original`, `480`, `680`/`640`, `800`, `1024`, `1280`) AVIF export in both `MainWindow` (`AVIF Export` menu and context menu) and `PictureWidget` (`export to AVIF` toolbar menu) using `QImageWriter("avif")` with automatic fallback to `Magick++` (ImageMagick 7).
- **Persistent SQLite Metadata Cache (`PERF-02`):** Retained `gallery_cache.db` across restarts with incremental `file_mtime` / `file_size` checks in `ImageIndexer` and an explicit **Clear Database Cache...** action in the Settings menu.
- **SpecDD & GitHub Spec Kit Integration:** Added `.specdd/` bootstrap configuration, `desktop-gallery.sdd`, `AGENTS.md`, `GEMINI.md`, `CLAUDE.md`, `.github/spec-kit/`, and feature specifications under `specs/features/`.
- **German Translations (`i18n`):** Added German translations for AVIF export actions and dialogs.

### Changed

- **C++ Standard:** Upgraded CMake build configuration (`cmake_minimum_required(VERSION 3.25)`) to **C++26** on Linux and **C++23** on Windows/macOS.
- **Single-Pass Exiv2 & Image I/O (`PERF-01`):** Implemented `Photo::readSummary()`, consolidated `Photo::writeToAllCopyrightOwner()` into a single write pass, and decoded source images once per multi-size WebP/AVIF export.
- **Asynchronous Bulk Operations (`PERF-04`, `STAB-03`, `STAB-05`):** Moved batch reverse geocoding (`processNextRegeocodeLookup`), bulk metadata writes, bulk timestamp renaming, and `PictureWidget` WebP/AVIF exports off the GUI thread using `QtConcurrent::run` and batched SQLite transactions (`db.transaction()` / `db.commit()`).
- **Smooth Viewer Resizing (`PERF-05`):** Updated `PictureWidget::resizeEvent()` to use `Qt::FastTransformation` during interactive resizing and debounced `Qt::SmoothTransformation` via a 100 ms single-shot `QTimer`.

### Fixed

- **Thread-Safety & Stability (`STAB-01`, `STAB-02`, `STAB-04`, `STAB-06`, `STAB-07`):**
  - Decoupled background Exiv2 metadata reading from GUI-thread `QTableWidget` population in `PictureWidget`.
  - Added `QPointer` lifetime guards, EXIF auto-orientation (`setAutoTransform(true)`), and in-flight deduplication (`m_loadingCacheKeys`) in `ThumbnailDelegate`.
  - Removed unsafe `PRAGMA journal_mode = MEMORY` / `synchronous = OFF` overrides in `ImageIndexer`, added `PRAGMA busy_timeout = 5000`, and added cooperative cancellation on re-scan/shutdown.
  - Replaced `std::localtime` with thread-safe `localtime_r` / `localtime_s` in `QuotaManager` and initialized `curl_global_init()` deterministically in `main()`.
  - Fixed `QMenu` and `QPixmap` ownership in `PictureWidget`.
- **Security Hardening (`SEC-01`, `SEC-02`, `SEC-03`, `SEC-04`):**
  - Escaped filenames and serialized marker payloads via `QJsonDocument` in `MapWindow` and `PictureWidget` to prevent DOM-XSS in `QWebEngineView`.
  - Removed plaintext credential caching in `UploadManager`, sanitized multipart `Content-Disposition` filenames, and added an unencrypted HTTP warning before non-localhost uploads.
  - Pinned `inifile-cpp` to an immutable commit hash in `CMakeLists.txt` and added Subresource Integrity (`integrity` / `crossorigin`) attributes for Leaflet 1.9.4 CDN assets.

## [1.1.0] - 2026-03-08

### Added

- Integrated regeocode libraries for geocoding and timezone lookup
- Menu item to set the path to desktop-gallery_regeocode.ini
- User prompt and API selection in the menu
- Saving address_english, address_local, country_code, timezone_id, local_time, gmt_offset as XMP metadata in the image

### Fixed

- Synchronization of function signatures and bugfixes in implementation

### Changed

- Project version updated to 1.1.0

## [Unreleased]

### Changed

- The API strategy for regeocode lookups is now dynamically loaded from the INI configuration ([strategies]->default) and no longer hardcoded.
- The quota file ([config]->quota-file) is correctly loaded from the INI and passed to the QuotaManager.
- Bugfixes: More robust INI parsing logic, correct type conversion and section checking.

### Fixed

- Compilation errors due to incorrect method calls and type conversions in INI parsing resolved.

## [0.2.0] - 2026-03-07

### Added

- **SDPX Headers:** Added missing MIT License SPDX headers to all C++ source (`.cpp`) and header (`.hpp`) files in `src/` and `include/`.
- **Doxygen Documentation:** Standardized file-level comments in all C++ files over to professional Doxygen English comments, replacing older German and English comments.
- **Architecture Diagrams:** Added a comprehensive suite of architectural diagrams (Mermaid) to `docs/architecture/`, including:
  - Bounded Contexts, Class, Sequence, Activity, State, Component, Deployment, Use Case, Entity Relationship, Flowcharts, Information Flow, and Decomposition diagrams.
- **macOS Installer:** Added a `create_dmg.sh` script to automatically generate a drag-and-drop `.dmg` installer for macOS using `macdeployqt` and `CPack`.
- **macOS Native Integration:** App bundle is now ad-hoc signed to prevent "Killed: 9" security crashes on ARM64, and native macOS menus are properly initialized with English fallbacks to prevent them from being hidden by the OS.
- **CI/CD:** Added GitHub Actions workflow (`quality_security.yml`) for automated C++ Static Analysis (CodeQL, Cppcheck, Clang-Tidy) and Security/SBOM scanning (CycloneDX, cve-bin-tool).
- **CHANGELOG:** Introduced standard `CHANGELOG.md` file to track project history.

### Changed

- **README:** Updated `README.md` to reference the newly generated architectural documentation.
