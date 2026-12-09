---
feature: folder-watch-and-metadata-backup
status: draft
archive-after:
touches:
  - src/MainWindow.cpp
  - include/MainWindow.hpp
  - src/ImageIndexer.cpp
  - include/ImageIndexer.hpp
  - src/MetadataBackup.cpp
  - include/MetadataBackup.hpp
  - src/RestoreBackupDialog.cpp
  - include/RestoreBackupDialog.hpp
  - src/DatabaseManager.cpp
  - include/DatabaseManager.hpp
  - CMakeLists.txt
  - tests/**
  - docs/adr/0003-metadata-backup-store.md
  - i18n/gallery_de.ts
  - i18n/gallery_en.ts
  - CHANGELOG.md
  - README.md
  - data/Prioritaetenliste.md
---

# PRD — Ordner automatisch aktualisieren und Sicherung vor Massenänderungen (`folder-watch-and-metadata-backup`)

Paket 6 der Prioritätenliste (`data/Prioritaetenliste.md`, Punkte 4.1, 4.2 und 4.3). Die Entscheidung zum Sicherungsformat steht in ADR 0003.

## Problem

- Neue, geänderte oder gelöschte Bilder in einem geöffneten Ordner erscheinen erst, wenn der Nutzer den Ordner neu öffnet. Gelöschte Bilder bleiben sogar dauerhaft in der Datenbank.
- Adress-Lookup, Default-Metadaten und Umbenennen ändern viele Dateien auf einmal. Ein Fehlgriff (falsche Default-Werte, falscher Anbieter) lässt sich nicht rückgängig machen.

## Ziel

Die Galerie folgt Änderungen in geöffneten Ordnern selbst. Jede Massenänderung lässt sich vollständig rückgängig machen.

## Nutzer

- Alle Nutzer der Galerie, besonders bei Massenänderungen an vielen Bildern.

## Umfang

- Überwachung aller Ordner in der Navigation; neue, geänderte und gelöschte Bilder werden inkrementell nachgeführt.
- Inkrementeller Scan der wiederhergestellten Wurzelordner beim Start (ergänzt Paket 2).
- Sicherung von Exif, IPTC und XMP jeder betroffenen Datei vor Adress-Lookup, Default-Metadaten (Copyright, GPS, alle) und Umbenennen.
- Dialog zum Wiederherstellen einer Sicherung.
- Entfernte Unterordner rekursiver Wurzelordner bleiben über Neustarts entfernt (4.3).

## Nicht-Ziele

- Sicherung vor Änderungen im `PictureWidget` (Einzelbearbeitung) und vor Exporten (die Originale ändern sich dort nicht).
- Wiederherstellen einzelner Dateien aus einer Sicherung; wiederhergestellt wird eine Operation als Ganzes.
- Sicherung von HEIC/HEIF-Sidecars (kommt mit Paket 7, Punkt 3.4).
- Erkennen von Änderungen an Ort und Stelle (ohne Änderung des Ordners) ohne Scan; jede Datei einzeln zu überwachen stößt an die Grenze offener Dateien. Ein späterer manueller Re-Scan durch den Nutzer, der auch Dateien mit unveränderter Größe und Änderungszeit über einen Datei-Hash erkennt, ist ein eigenes Vorhaben.

## Akzeptanzkriterien

- **AC-1** Ein neues Bild in einem Ordner der Navigation erscheint innerhalb von 5 s in der Galerie, ohne Zutun des Nutzers.
- **AC-2** Ändert ein anderes Programm die Metadaten eines Bildes über eine temporäre Datei, die es danach an die Stelle des Bildes umbenennt (so arbeitet z. B. exiftool), zeigt die Galerie innerhalb von 5 s die neuen Werte (Copyright, GPS) und ein neues Vorschaubild. Ein Programm, das die Datei an Ort und Stelle überschreibt, ändert den Ordner nicht; diese Änderung zeigt die Galerie nach dem nächsten Scan des Ordners (Öffnen, Start, neue oder gelöschte Datei im Ordner).
- **AC-3** Ein gelöschtes oder verschobenes Bild verschwindet innerhalb von 5 s aus Galerie und Datenbank; das gilt auch für jeden Scan beim Öffnen eines Ordners.
- **AC-4** Beim Start werden die wiederhergestellten Wurzelordner im Hintergrund inkrementell gescannt; die Oberfläche bleibt bedienbar.
- **AC-5** Viele Änderungen in kurzer Zeit (z. B. 500 kopierte Dateien) werden zu wenigen Scans zusammengefasst; es läuft höchstens ein Scan gleichzeitig, und ein Scan aus der Überwachung bricht keinen vom Nutzer gestarteten Scan ab.
- **AC-6** „Album entfernen“ und „Clear Database Cache“ beenden die Überwachung der betroffenen Ordner und verwerfen deren ausstehende Scans.
- **AC-7** Vor Adress-Lookup, Default-Metadaten und Umbenennen wird jede betroffene Datei gesichert, bevor sie geändert wird. Schlägt die Sicherung einer Datei fehl, bleibt diese Datei unverändert und wird als fehlgeschlagen gemeldet.
- **AC-8** Nach dem Wiederherstellen hat jede Datei dieselben Exif-, IPTC- und XMP-Einträge (Schlüssel und Werte) wie vor der Operation.
- **AC-9** Ein Dialog listet die Sicherungen (Zeitpunkt, Operation, Zahl der Dateien). Das Wiederherstellen einer Sicherung stellt die Metadaten und bei Umbenennungen die alten Namen wieder her (sofern frei), aktualisiert Datenbank und Galerie und meldet übersprungene Dateien.
- **AC-10** Es bleiben die 20 neuesten Sicherungen erhalten; ältere werden beim Start einer neuen Operation gelöscht.
- **AC-11** Sicherung und Wiederherstellung laufen außerhalb des GUI-Threads.
- **AC-12** Ein per „Album entfernen“ entfernter Unterordner eines rekursiv geöffneten Wurzelordners erscheint nach einem Neustart, durch die Überwachung oder einen Scan nicht wieder. Öffnet der Nutzer diesen Ordner oder einen übergeordneten Ordner erneut, entfallen die Ausschlüsse darin.
