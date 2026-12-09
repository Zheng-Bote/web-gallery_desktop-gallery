---
feature: image-formats-heic
status: draft
archive-after:
---

# Plan — Eingelesene Bildformate: JPG/JPEG, PNG, TIFF, BMP, HEIC/HEIF (`image-formats-heic`)

Reihenfolge der Umsetzung. Jede Task nennt das Akzeptanzkriterium, auf das sie einzahlt.

## Tasks

- [x] AC-1 AC-9 `ImageFormats`; `Photo`, `PictureWidget`, `ImageIndexer` darauf umstellen, alte Listen entfernen
- [x] AC-2 Indexer-Test für das Verschwinden von WebP-Einträgen
- [x] AC-4 AC-5 AC-9 `MetadataHandle` (Überlagerung beim Lesen, Sidecar beim Schreiben); alle Exiv2-Zugriffe in `rz_photo.cpp` und `picture_widget.cpp` umstellen
- [x] AC-6 `file_mtime` aus Bild und Sidecar im `ImageIndexer`
- [x] AC-7 Sidecar beim Umbenennen mitnehmen
- [x] AC-8 `MetadataBackup`: Sidecar sichern und wiederherstellen
- [x] AC-3 Platzhalter ohne Plugin in `ThumbnailDelegate` und `PictureWidget`; Start-Protokoll der HEIF-Unterstützung
- [x] AC-1 AC-2 AC-4 AC-5 AC-6 AC-7 AC-8 AC-9 Tests (`tests/test_image_formats.cpp`, `tests/test_metadata_handle.cpp`, Erweiterungen in `test_image_indexer.cpp`, `test_metadata_backup.cpp`) mit Test-HEIC unter `tests/data/`
- [x] AC-3 Manuelles Prüfprotokoll `tests/manual/image-formats-heic.md` (macOS mit `qmacheif`, Linux mit und ohne Plugin)
- [x] AC-3 AC-4 README (Formate, Plugin je Plattform, Sidecar-Konvention, Lizenzen), CHANGELOG, Übersetzungen; Punkt 3.4 in `data/Prioritaetenliste.md` abhaken
