<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [Prioritätenliste: Robustheit, Qualitätssicherung & Erweiterungen (`desktop-gallery`)](#priorit%C3%A4tenliste-robustheit-qualit%C3%A4tssicherung--erweiterungen-desktop-gallery)
  - [🔴 Priorität 1: Robustheit im Alltag (kleine, konkrete Fixes)](#-priorit%C3%A4t-1-robustheit-im-alltag-kleine-konkrete-fixes)
  - [🟠 Priorität 2: Qualitätssicherung](#-priorit%C3%A4t-2-qualit%C3%A4tssicherung)
  - [🟡 Priorität 3: Erweiterungen mit hohem Nutzen](#-priorit%C3%A4t-3-erweiterungen-mit-hohem-nutzen)
  - [🟢 Priorität 4: Komfort](#-priorit%C3%A4t-4-komfort)
  - [Empfohlene Reihenfolge der Features](#empfohlene-reihenfolge-der-features)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->

# Prioritätenliste: Robustheit, Qualitätssicherung & Erweiterungen (`desktop-gallery`)

**Stand:** 2026-12-06, ergänzt 2026-12-08 um 3.4 und 3.5 (ersetzt die abgeschlossene Liste zur Analyse „Sicherheit, Stabilität & Performance“; deren Befunde STAB-01…07, SEC-01…04 und PERF-01…05 sind umgesetzt und im `CHANGELOG.md` dokumentiert).
**Ziel:** Strukturierte, schrittweise Abarbeitung gemäß der Verfassung `desktop-gallery.sdd` und dem sdd-Ablauf (ADR 0001).

---

## 🔴 Priorität 1: Robustheit im Alltag (kleine, konkrete Fixes)

- [x] **1.1 Speicherort von `quota_status.json`**
  - **Problem:** `quota-file` ist ein relativer Pfad und landet im aktuellen Arbeitsverzeichnis – je nach Start im Repo, in `/` oder in einem schreibgeschützten DMG-/AppImage-Verzeichnis.
  - **Betroffene Dateien:** `src/regeocode/re_geocode_core.cpp`, ggf. `src/MainWindow.cpp`
  - **Maßnahme:** Relative `quota-file`-Pfade gegen `QStandardPaths::AppDataLocation` auflösen; absolute Pfade unverändert lassen.

- [x] **1.2 Adress-Lookup abbrechbar machen**
  - **Problem:** Ein Batch-Lookup läuft mit `slowdown` leicht viele Minuten und kann nur durch Beenden der App gestoppt werden.
  - **Betroffene Dateien:** `include/MainWindow.hpp`, `src/MainWindow.cpp`
  - **Maßnahme:** Fortschrittsdialog mit „Abbrechen“ und atomarem Abbruch-Flag (analog `ImageIndexer::cancel()`); laufenden Lookup beim Beenden der App abbrechen. Dabei auch die offene Abbruch-Logik beim Upload umsetzen (`// Todo: Cancel logic`).

- [x] **1.3 Navigation über Neustarts erhalten**
  - **Problem:** Die SQLite-Datenbank bleibt erhalten, der Ordnerbaum nicht – nach dem Start ist die Navigation leer, obwohl die Einträge indiziert sind.
  - **Betroffene Dateien:** `include/MainWindow.hpp`, `src/MainWindow.cpp`
  - **Maßnahme:** Geöffnete Wurzelordner (inkl. „rekursiv“) in `QSettings` speichern und beim Start wiederherstellen; „Album entfernen“ und „Clear Database Cache“ aktualisieren die gespeicherte Liste.

- [x] **1.4 Galerie-Filter ohne String-Konkatenation (Rest von SEC-04)**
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

- [x] **3.3 Lokale Sprache für alle Länder** (`specs/features/geonames-country-info`)
  - **Umgesetzt:** Sprache des lokalen Lookups und `Xmp.photoshop.Continent` kommen aus der mitgelieferten GeoNames-Datei `countryInfo.txt`.
  - **Abgleich `reverse-geocoder` (Rust):** erledigt mit reverse-geocoder PR #2 (2026-12-09); beide Tools schreiben wieder dieselben Werte für Kontinent und lokale Sprache.

- [ ] **3.4 Eingelesene Bildformate: JPG/JPEG, PNG, TIFF, BMP, HEIC/HEIF**
  - **Ziel:** Die Galerie liest genau diese Formate ein: `*.jpg`, `*.jpeg`, `*.png`, `*.tif`, `*.tiff`, `*.bmp`, `*.heic`, `*.heif`, unabhängig von Groß-/Kleinschreibung.
  - **Stand:** Der `ImageIndexer` liest heute `jpg`, `jpeg`, `png`, `webp`, `tiff` und `bmp` (nur klein oder ganz groß geschrieben); `*.tif` und HEIC/HEIF fehlen. Weitere Formatlisten stehen in `Photo::allSupportedTypes` und `Photo::metaSupportedTypes` (`include/rz_photo.hpp`) und in `PictureWidget::validMetaImageTypes` (`include/picture_widget.h`); alle enthalten noch `webp`, keine enthält HEIC/HEIF.
  - **Maßnahme:** Alle Formatlisten auf eine gemeinsame Definition zurückführen und anpassen, dabei Lesen und Schreiben von Metadaten getrennt angeben; WebP wird nicht mehr eingelesen (der WebP-Export bleibt). Bereits indizierte WebP-Einträge beim nächsten Scan aus dem Cache entfernen.
  - **Plugin:** Qt 6 liest HEIC/HEIF nicht von Haus aus. Genutzt wird das `qt-heic-image-plugin` (basiert auf libheif); damit lassen sich HEIC/HEIF-Dateien in Qt- und KDE-Anwendungen lesen und schreiben. Es ist eine neue Abhängigkeit und braucht ein ADR.
  - **Zu klären:**
    - Bau und Mitlieferung von Plugin und libheif je Plattform (Linux/AppImage, macOS/DMG, Windows).
    - Exiv2 liest Metadaten aus HEIF (BMFF-Unterstützung), schreibt sie aber nicht. Adress-Lookup, Default-Metadaten und das Bearbeiten der Metadaten im `PictureWidget` brauchen für HEIC/HEIF einen anderen Weg, z. B. ein XMP-Sidecar (vgl. 4.2). Das Umbenennen liest nur den Aufnahmezeitpunkt und ist nicht betroffen; gibt es Sidecars, muss es sie mit umbenennen.
  - **Betroffene Dateien:** `src/ImageIndexer.cpp`, `include/rz_photo.hpp`, `include/picture_widget.h`, ggf. `CMakeLists.txt`, Packaging (AppImage, DMG, Windows)

- [ ] **3.5 Funktionen aus den Rust-Projekten nutzen bzw. übernehmen**
  - **Ziel:** Funktionen und Features aus den folgenden Projekten werden nach Möglichkeit genutzt oder übernommen. Details sind zu klären.
    - `wasm_geo-host`: Medienverarbeitung als Pipeline (Anreicherung, Geolokalisierung, Tagging, Duplikaterkennung, Wetter, OCR u. a.).
    - `photo_desc`: lokale Bildbeschreibung und Schlagwörter (JSON) mit Ollama Vision-Language-Modellen.
    - `PhotoPersons`: lokale Gesichtserkennung; Gesichter finden, gruppieren, Personen benennen.
  - **Zu klären:** welche Funktionen konkret; Integrationsweg (Aufruf als CLI, Bibliothek über FFI, gemeinsame Datenbank oder nur gemeinsames Metadatenformat in XMP/IPTC); Verhalten ohne installierte Rust-Tools; Plattformen. Jede Integration ist eine neue Abhängigkeit oder ein neuer Prozess und braucht ein ADR.

---

## 🟢 Priorität 4: Komfort

- [x] **4.1 Ordner automatisch aktualisieren**
  - **Maßnahme:** `QFileSystemWatcher` für geöffnete Ordner; neue oder geänderte Bilder inkrementell nachindizieren.

- [x] **4.2 Sicherung vor Massenänderungen**
  - **Maßnahme:** Vor Adress-Lookup, Default-Metadaten und Umbenennen die bisherigen Metadaten sichern (Exiv2-`.exv` im Benutzerprofil, ADR 0003); Wiederherstellen ermöglichen.

- [x] **4.3 Entfernte Unterordner bleiben entfernt**
  - **Problem:** Wird ein Unterordner eines rekursiv geöffneten Wurzelordners per „Album entfernen“ entfernt, erscheint er nach einem Neustart wieder im Baum (Paket 2). Mit 4.1 (Scan beim Start, Überwachung) wäre er sogar samt Bildern wieder da.
  - **Maßnahme:** Entfernte Unterordner als Ausschlüsse in `QSettings` speichern; Baumaufbau, Überwachung und Scans überspringen sie. Öffnet der Nutzer einen Ordner erneut, entfallen die Ausschlüsse in diesem Ordner.
  - **Einordnung:** Gehört zu Paket 6, weil erst 4.1 das Problem spürbar macht.

- [ ] **4.4 Manueller Re-Scan mit Datei-Hash**
  - **Problem:** Die Überwachung (4.1) sieht nur Änderungen an den Einträgen eines Ordners. Überschreibt ein anderes Programm ein Bild an Ort und Stelle, erkennt die App das erst beim nächsten Scan, und nur wenn sich Größe oder Änderungszeit geändert haben (PRD `folder-watch-and-metadata-backup`, AC-2 eingeschränkt).
  - **Maßnahme:** Ein vom Nutzer ausgelöster Re-Scan eines Ordners, der zusätzlich einen Datei-Hash vergleicht und so auch Änderungen mit unveränderter Größe und Änderungszeit erkennt.

---

## Empfohlene Reihenfolge der Features

Jedes Paket startet mit `sdd new --feature <slug>` (PRD, Tech Spec, Plan); der Slug steht in der Tabelle.

| Arbeitspaket | Enthaltene Punkte | Feature-Slug |
| :--- | :--- | :--- |
| **Paket 1** | 1.1, 1.2 | `lookup-robustness` |
| **Paket 2** | 1.3, 1.4 | `navigation-persistence-and-safe-filter` |
| **Paket 3** | 2.1, 2.2 | `tests-and-ci` |
| **Paket 4** | 3.1 | `gpx-geotagging` |
| **Paket 5** | 3.2 (3.3 erledigt) | `location-filter-and-local-language` |
| **Paket 6** | 4.1, 4.2, 4.3 | `folder-watch-and-metadata-backup` |
| **Paket 7** | 3.4 | `image-formats-heic` |
| **Paket 8** | 3.5 | `rust-tools-integration` (erst nach Klärung der Details) |
