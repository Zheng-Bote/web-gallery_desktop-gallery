---
feature: image-formats-heic
status: draft
archive-after:
touches:
  - include/ImageFormats.hpp
  - src/ImageFormats.cpp
  - include/rz_photo.hpp
  - src/rz_photo.cpp
  - include/picture_widget.h
  - src/picture_widget.cpp
  - src/ImageIndexer.cpp
  - src/ThumbnailDelegate.cpp
  - src/MetadataBackup.cpp
  - include/MetadataBackup.hpp
  - src/MainWindow.cpp
  - CMakeLists.txt
  - README.md
  - tests/**
  - docs/adr/0004-heic-heif-support.md
  - i18n/gallery_de.ts
  - i18n/gallery_en.ts
  - CHANGELOG.md
  - data/Prioritaetenliste.md
---

# PRD — Eingelesene Bildformate: JPG/JPEG, PNG, TIFF, BMP, HEIC/HEIF (`image-formats-heic`)

Paket 7 der Prioritätenliste (`data/Prioritaetenliste.md`, Punkt 3.4). Die Entscheidungen zu Plugin und Sidecar stehen in ADR 0004.

## Problem

- iPhones und viele Kameras speichern HEIC; die Galerie zeigt diese Bilder nicht an.
- Die Formatlisten sind an drei Stellen verstreut und widersprechen sich (`*.tif` fehlt im Indexer, Groß-/Kleinschreibung nur teilweise, WebP wird eingelesen, obwohl die Galerie WebP nur exportieren soll).

## Ziel

Die Galerie liest genau `*.jpg`, `*.jpeg`, `*.png`, `*.tif`, `*.tiff`, `*.bmp`, `*.heic`, `*.heif` (jede Schreibweise). Für HEIC/HEIF funktionieren Anzeige, Metadaten-Anzeige und alle Metadaten-Änderungen; geschrieben wird in ein XMP-Sidecar.

## Nutzer

- Fotografen mit Bildern von Smartphones und Kameras, die HEIC/HEIF speichern.

## Umfang

- Eine gemeinsame Formatdefinition für Lesen, Metadaten-Lesen und Metadaten-Schreiben (in der Datei oder per Sidecar).
- HEIC/HEIF: Vorschaubild, Einzelansicht und Export über das Qt-Plugin; Metadaten über Exiv2 lesen und per Sidecar `<Datei>.xmp` schreiben.
- Umbenennen nimmt das Sidecar mit; die Sicherung aus Paket 6 sichert das Sidecar.
- WebP wird nicht mehr eingelesen; vorhandene WebP-Einträge verschwinden beim nächsten Scan aus der Datenbank.
- README: Plugin-Voraussetzung je Plattform, Lizenzen.

## Nicht-Ziele

- Export nach HEIC/HEIF.
- AppImage- und Windows-Paketierung (das Repository hat dafür noch keine Skripte); dokumentiert wird die Voraussetzung.
- Schreiben von Metadaten in die HEIC-Datei selbst.

## Akzeptanzkriterien

- **AC-1** Der Indexer nimmt genau die acht Endungen auf, unabhängig von der Schreibweise (`IMG.HEIC`, `a.Tif`); andere Dateien (`*.webp`, `*.gif`) nicht.
- **AC-2** Nach einem Scan eines Ordners stehen dort keine WebP-Einträge mehr in der Datenbank.
- **AC-3** Ist ein HEIF-Plugin vorhanden, zeigen Galerie und Einzelansicht HEIC/HEIF-Bilder an; fehlt es, erscheint ein Platzhalter mit dem Hinweis auf das fehlende Plugin, und die Metadaten werden trotzdem angezeigt.
- **AC-4** Metadaten-Änderungen an einer HEIC/HEIF-Datei (Adress-Lookup, Default-Metadaten, Bearbeiten im `PictureWidget`) landen in `<Datei>.xmp`; die HEIC-Datei bleibt byteweise unverändert.
- **AC-5** Beim Lesen einer HEIC/HEIF-Datei überdecken Werte aus dem Sidecar die eingebetteten Werte; Galerie (Copyright, GPS), Einzelansicht und Karte zeigen die Werte aus dem Sidecar.
- **AC-6** Ändert sich nur das Sidecar, erkennt der inkrementelle Scan das Bild als geändert.
- **AC-7** Umbenennen einer HEIC/HEIF-Datei benennt ihr Sidecar mit um.
- **AC-8** Die Sicherung vor Massenänderungen sichert bei HEIC/HEIF das Sidecar (oder sein Fehlen); das Wiederherstellen stellt den vorherigen Zustand her, ein durch die Operation neu angelegtes Sidecar wird gelöscht.
- **AC-9** JPEG, PNG, TIFF und BMP verhalten sich wie bisher (Metadaten weiter in der Datei, sofern das Format sie trägt).
