---
feature: lookup-robustness
status: draft
archive-after:
touches:
  - src/MainWindow.cpp
  - include/MainWindow.hpp
  - src/regeocode/re_geocode_core.cpp
  - include/regeocode/re_geocode_core.hpp
  - src/regeocode/http_client.cpp
  - include/regeocode/http_client.hpp
  - src/regeocode/quota_manager.cpp
  - include/regeocode/quota_manager.hpp
  - src/UploadManager.cpp
  - include/UploadManager.hpp
  - CMakeLists.txt
  - tests/**
  - i18n/gallery_de.ts
  - i18n/gallery_en.ts
  - README.md
  - CHANGELOG.md
  - data/Prioritaetenliste.md
---

# PRD — Lookup robustness: quota file location and cancellable lookup/upload (`lookup-robustness`)

Paket 1 der Prioritätenliste (`data/Prioritaetenliste.md`, Punkte 1.1 und 1.2).

## Problem

- `quota_status.json` ist ein relativer Pfad und landet im aktuellen Arbeitsverzeichnis: je nach Start im Repository, in `/` oder in einem schreibgeschützten DMG-/AppImage-Verzeichnis. Dort geht der Quota-Stand verloren oder kann nicht geschrieben werden.
- Ein Batch-Adress-Lookup läuft mit `slowdown` leicht viele Minuten und lässt sich nur durch Beenden der App stoppen. Beim Beenden wartet die App höchstens 3 s auf laufende Worker; der Lookup-Worker hält einen rohen `MainWindow`-Zeiger und kann danach auf das zerstörte Fenster zugreifen.
- Der Upload zeigt einen „Abbrechen“-Knopf, der nichts bewirkt (`// Todo: Cancel logic`).

## Ziel

Der Quota-Stand liegt an einem festen, beschreibbaren Ort. Adress-Lookup und Upload lassen sich jederzeit abbrechen; der Abbruch greift sofort, auch beim Beenden der App.

## Nutzer

- Fotografen, die viele Bilder per Adress-Lookup anreichern oder hochladen.

## Umfang

- Relative `quota-file`-Pfade werden gegen `QStandardPaths::AppDataLocation` aufgelöst; absolute Pfade bleiben unverändert. Keine Migration einer vorhandenen Datei aus dem Arbeitsverzeichnis.
- Fortschrittsdialog mit „Abbrechen“ für den Adress-Lookup; der Abbruch unterbricht auch das Warten zwischen Anfragen (`slowdown`) und eine laufende HTTP-Anfrage.
- Abbruch des Lookups beim Beenden der App, ohne Zugriff auf das zerstörte Fenster.
- Abbruch des Uploads während Login und Upload.
- Ein minimales Qt-Test-Target (`ctest`) für die automatisch prüfbaren Kriterien.

## Nicht-Ziele

- Überarbeitung des Upload-Ablaufs (`// TODO` bei `MainWindow::uploadSelectedImages`), außer der Abbruch-Logik.
- Zurückrollen bereits geschriebener Metadaten nach einem Abbruch (siehe Prioritätenliste 4.2).
- CI-Build und der volle Testumfang aus Paket 3 (`tests-and-ci`).

## Akzeptanzkriterien

- **AC-1** Ist `quota-file` nicht gesetzt, leer oder relativ, liegt die Quota-Datei unter `QStandardPaths::writableLocation(AppDataLocation)`; das Verzeichnis wird bei Bedarf angelegt.
- **AC-2** Ein absoluter `quota-file`-Pfad wird unverändert verwendet.
- **AC-3** Wird der Abbruch angefordert, endet das Warten auf den `slowdown`-Takt innerhalb von 1 s und eine laufende HTTP-Anfrage innerhalb von 2 s (curl prüft den Abbruch bei ruhender Verbindung nur etwa einmal pro Sekunde); der Geocoder meldet den Abbruch, nicht einen Fehler.
- **AC-4** Der Adress-Lookup zeigt einen Fortschrittsdialog (verarbeitet / gesamt) mit „Abbrechen“. Nach „Abbrechen“ wird keine weitere Datei bearbeitet; die Statuszeile meldet den Abbruch mit der Zahl der verarbeiteten Bilder, die Galerie wird aktualisiert, bereits geschriebene Metadaten bleiben erhalten. Es erscheint kein Fehlerdialog.
- **AC-5** Wird die App während eines Lookups beendet, wird der Lookup abgebrochen; der Worker greift nicht mehr auf das Hauptfenster zu.
- **AC-6** Solange ein Lookup läuft, startet ein zweiter nicht; die Aktion meldet, dass bereits ein Lookup läuft.
- **AC-7** „Abbrechen“ beim Upload bricht die laufende Anfrage (Login oder Upload) ab und sendet keine weitere Datei. Der Abbruch löst weder einen Token-Refresh noch eine Fehlermeldung aus; die App meldet „Upload abgebrochen“.
