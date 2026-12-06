<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [Prioritätenliste: Robustheit, Qualitätssicherung & Erweiterungen (`desktop-gallery`)](#priorit%C3%A4tenliste-robustheit-qualit%C3%A4tssicherung--erweiterungen-desktop-gallery)
  - [🔴 Priorität 1: Robustheit im Alltag (kleine, konkrete Fixes)](#-priorit%C3%A4t-1-robustheit-im-alltag-kleine-konkrete-fixes)
  - [🟠 Priorität 2: Qualitätssicherung](#-priorit%C3%A4t-2-qualit%C3%A4tssicherung)
  - [🟡 Priorität 3: Erweiterungen mit hohem Nutzen](#-priorit%C3%A4t-3-erweiterungen-mit-hohem-nutzen)
  - [🟢 Priorität 4: Komfort](#-priorit%C3%A4t-4-komfort)
  - [Empfohlene Reihenfolge für Spec Kit Features (`/speckit.specify`)](#empfohlene-reihenfolge-f%C3%BCr-spec-kit-features-speckitspecify)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->

# Prioritätenliste: Robustheit, Qualitätssicherung & Erweiterungen (`desktop-gallery`)

**Stand:** 2026-12-06 (ersetzt die abgeschlossene Liste zur Analyse „Sicherheit, Stabilität & Performance“; deren Befunde STAB-01…07, SEC-01…04 und PERF-01…05 sind umgesetzt und im `CHANGELOG.md` dokumentiert).
**Ziel:** Strukturierte, schrittweise Abarbeitung gemäß SpecDD (`desktop-gallery.sdd`) und GitHub Spec Kit.

---

## 🔴 Priorität 1: Robustheit im Alltag (kleine, konkrete Fixes)

- [ ] **1.1 Speicherort von `quota_status.json`**
  - **Problem:** `quota-file` ist ein relativer Pfad und landet im aktuellen Arbeitsverzeichnis – je nach Start im Repo, in `/` oder in einem schreibgeschützten DMG-/AppImage-Verzeichnis.
  - **Betroffene Dateien:** `src/regeocode/re_geocode_core.cpp`, ggf. `src/MainWindow.cpp`
  - **Maßnahme:** Relative `quota-file`-Pfade gegen `QStandardPaths::AppDataLocation` auflösen; absolute Pfade unverändert lassen.

- [ ] **1.2 Adress-Lookup abbrechbar machen**
  - **Problem:** Ein Batch-Lookup läuft mit `slowdown` leicht viele Minuten und kann nur durch Beenden der App gestoppt werden.
  - **Betroffene Dateien:** `include/MainWindow.hpp`, `src/MainWindow.cpp`
  - **Maßnahme:** Fortschrittsdialog mit „Abbrechen“ und atomarem Abbruch-Flag (analog `ImageIndexer::cancel()`); laufenden Lookup beim Beenden der App abbrechen. Dabei auch die offene Abbruch-Logik beim Upload umsetzen (`// Todo: Cancel logic`).

- [ ] **1.3 Navigation über Neustarts erhalten**
  - **Problem:** Die SQLite-Datenbank bleibt erhalten, der Ordnerbaum nicht – nach dem Start ist die Navigation leer, obwohl die Einträge indiziert sind.
  - **Betroffene Dateien:** `include/MainWindow.hpp`, `src/MainWindow.cpp`
  - **Maßnahme:** Geöffnete Wurzelordner (inkl. „rekursiv“) in `QSettings` speichern und beim Start wiederherstellen; „Album entfernen“ und „Clear Database Cache“ aktualisieren die gespeicherte Liste.

- [ ] **1.4 Galerie-Filter ohne String-Konkatenation (Rest von SEC-04)**
  - **Problem:** `MainWindow::onFolderClicked()` baut den SQL-Filter per String (mit Escaping von `'`); die Root-Spec fordert prepared statements für alle SQLite-Zugriffe.
  - **Betroffene Dateien:** `src/MainWindow.cpp`, ggf. `desktop-gallery.sdd`
  - **Maßnahme:** Auf ein Modell mit gebundenen Parametern umstellen (z. B. `QSqlQueryModel` mit `prepare()`/`bindValue()`) oder die Ausnahme für `QSqlTableModel::setFilter()` bewusst in der Spec festhalten.

---

## 🟠 Priorität 2: Qualitätssicherung

- [ ] **2.1 Automatisierte Tests (`ctest`)**
  - **Maßnahme:** Test-Target mit Qt Test anlegen; Startumfang: `EncryptedConfig` (Round-Trip, falsches Passwort, Manipulation, Parametergrenzen), `GeocodingConfigDialog` (Namensgenerierung, Provider-Validierung, Strategien), `ReverseGeocoder::throttle` (`slowdown`), `GeoMetadata` (Feld-Mapping, Entfernen veralteter Felder) und die Adapter-Parser.
  - **Betroffene Dateien:** `CMakeLists.txt`, neues Verzeichnis `tests/`

- [ ] **2.2 CI-Build für Linux, macOS und Windows**
  - **Maßnahme:** GitHub-Actions-Workflow, der baut und `ctest` ausführt; prüft insbesondere die Verfügbarkeit von OpenSSL ≥ 3.2 (Argon2id) auf allen Plattformen.
  - **Betroffene Dateien:** `.github/workflows/`

---

## 🟡 Priorität 3: Erweiterungen mit hohem Nutzen

- [ ] **3.1 Geotagging per GPX-Track**
  - **Nutzen:** Bilder ohne GPS erhalten Koordinaten über die Aufnahmezeit aus einem GPX-Track – Voraussetzung dafür, dass der Adress-Lookup auch für diese Bilder funktioniert.
  - **Maßnahme:** GPX importieren, Zeitzonen-/Kamera-Zeitversatz einstellbar, Trackpunkte interpolieren, Vorschau auf der Karte, GPS-EXIF schreiben.

- [ ] **3.2 Galerie nach Ort filtern**
  - **Nutzen:** Land, Bundesland und Stadt stehen in den Metadaten; Filtern oder Gruppieren der Galerie (z. B. „alle Bilder aus Bayern“).
  - **Maßnahme:** Ortsfelder als Spalten in `images` (Schema-Migration wie bei `file_mtime`), vom `ImageIndexer` und nach dem Adress-Lookup aktualisiert.

- [ ] **3.3 Lokale Sprache für alle Länder (gemeinsam mit `reverse-geocoder`)**
  - **Problem:** `language_from_country` kennt nur 16 Länder; für alle anderen ist der „lokale“ Lookup englisch.
  - **Maßnahme:** Sprache aus `languages` in `countries.json` ableiten – in beiden Projekten identisch, damit beide Tools gleiche Metadaten schreiben.

---

## 🟢 Priorität 4: Komfort

- [ ] **4.1 Ordner automatisch aktualisieren**
  - **Maßnahme:** `QFileSystemWatcher` für geöffnete Ordner; neue oder geänderte Bilder inkrementell nachindizieren.

- [ ] **4.2 Sicherung vor Massenänderungen**
  - **Maßnahme:** Vor Adress-Lookup, Default-Metadaten und Umbenennen die bisherigen Metadaten als XMP-Sidecar sichern; Wiederherstellen ermöglichen.

---

## Empfohlene Reihenfolge für Spec Kit Features (`/speckit.specify`)

| Arbeitspaket | Enthaltene Punkte | Vorgeschlagener Feature-Name (`specs/features/...`) |
| :--- | :--- | :--- |
| **Paket 1** | 1.1, 1.2 | `lookup-robustness` |
| **Paket 2** | 1.3, 1.4 | `navigation-persistence-and-safe-filter` |
| **Paket 3** | 2.1, 2.2 | `tests-and-ci` |
| **Paket 4** | 3.1 | `gpx-geotagging` |
| **Paket 5** | 3.2, 3.3 | `location-filter-and-local-language` |
| **Paket 6** | 4.1, 4.2 | `folder-watch-and-metadata-backup` |
