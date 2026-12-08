---
name: Feature (sdd)
about: Propose a feature, geocoding adapter, metadata mapping rule, UI enhancement or other change, managed with sdd.
title: 'feat: '
labels: ''
assignees: ''
---
<!-- DOCTOC SKIP -->

## Intent
*What should change, and why? Keep it to a few sentences.*

## Feature slug
*Kebab-case slug for `sdd new --feature <slug>`, e.g. `cancellable-lookup`. Leave empty for a small change without PRD.*

## Scope
*Which components does this touch (UI / Widgets, ImageIndexer, Photo/Exiv2, Regeocode, UploadManager, DatabaseManager, build, CI, docs)? List the paths you expect to change; they become `touches:` in the PRD.*

## Constitution check (`desktop-gallery.sdd`)
- [ ] **Architecture & Threading:** MVC layering is kept; the Qt GUI thread is never blocked by heavy I/O or network calls.
- [ ] **Security:** no hardcoded API keys or tokens; SQLite queries use prepared statements (`QSqlQuery::prepare`).
- [ ] **Data Model:** SQLite schema in `DatabaseManager` and EXIF/IPTC/XMP synchronisation via `Photo` stay intact.
- [ ] **Standards:** SPDX MIT headers, English code comments, `tr()` for UI strings, C++26 (Linux) / C++23 (Windows, macOS).
- [ ] **ADR:** a new dependency, service, storage layer, protocol, security or deployment model has an ADR in `docs/adr/` first.

## Acceptance criteria
*Each criterion gets an id and at least one test that names it, e.g. `// <slug> AC-1: <what the test checks>`.*

- [ ] AC-1: …
- [ ] AC-2: …

## Definition of done
- [ ] PRD, Tech Spec and Plan exist (`sdd new --feature <slug>`), if the change needs them.
- [ ] `sdd gate pre-merge` passes locally and in CI.
- [ ] CHANGELOG.md, README and developer docs are up to date.
