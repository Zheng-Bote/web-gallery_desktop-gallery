---
status: accepted
date: 2026-12-08
supersedes: []
references: [sdd.config.yaml, docs/adr/0001-sdd-governance.md]
---
<!-- DOCTOC SKIP -->

# ADR 0002 — sdd configuration: English output, layer threshold, build excludes

## Kontext

ADR 0001 introduced the `sdd` CLI with the defaults of `sdd adopt`, plus `build/**` in `exclude`. The review of PR #8 (issue #9) found three gaps in that configuration:

- `language: de` declares German as the language of a repository whose code, README, CHANGELOG and ADR content are English.
- `thresholds.layers` is empty, so the size threshold never applies: a change across UI, business logic and persistence needs no PRD or Tech Spec, although the constitution (`desktop-gallery.sdd`) defines exactly these three layers.
- `exclude` covers only `build/**`. Other build and tool output that can appear in the working tree (`build-*/`, `cmake-build-*/` from IDEs, `build_appimage/`, `AppDir/` from AppImage packaging, `.cache/` from clangd) is checked like project files. All of them are already in `.gitignore`, except `build-*/` and `cmake-build-*/`.

Adding `exclude` globs narrows what sdd checks, so rule SDD-012 treats it as a weakening and requires this ADR.

## Entscheidung

1. `language: en`, to declare the repository language.
2. `thresholds.layers` declares the three layers of the constitution as one glob each; with `min_layers_touched: 2`, a change touching two or more layers needs a PRD and Tech Spec:
   - Presentation: `{src,include}/{MainWindow,MapWindow,picture_widget,DefaultMetaWidget,GeocodingConfigDialog,ThumbnailDelegate,LoginDialog}.*` (sources, headers and `.ui` forms)
   - Business Logic: `{src,include}/{regeocode/**,ImageIndexer.*,rz_photo.*,UploadManager.*,GeoMetadata.*,EncryptedConfig.*}`
   - Persistence: `{src,include}/DatabaseManager.*`
3. `exclude` adds `build-*/**`, `cmake-build-*/**`, `build_appimage/**`, `AppDir/**` and `.cache/**`. They hold only generated or third-party files, never project sources or sdd artifacts.
4. Not changed for now: `tests.include` stays empty until the project has tests; `artifacts.architecture: docs/arc42.md` stays and gets its own issue.

## Konsequenzen

Positive:

- The configuration states the repository language correctly.
- Cross-layer changes need a PRD and Tech Spec, so the constitution's layer separation is visible in review.
- Build output no longer appears in checks and reports.

Negative:

- The sdd version in use (catalog v1.3.0) reads `language` but does not use it yet: gate messages and templates stay German (e.g. the headings `Kontext`, `Entscheidung`, `Konsequenzen`); artifact content is written in English.
- The layer globs list files by name. A new class in `src/` or `include/` belongs to no layer until it is added here, and this file needs an ADR for every change that weakens a check.
- Files in the excluded folders are never checked. A source file placed there by mistake goes unnoticed.

Constitution rules: none change.
