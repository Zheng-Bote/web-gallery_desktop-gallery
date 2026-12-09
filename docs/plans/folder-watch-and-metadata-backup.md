---
feature: folder-watch-and-metadata-backup
status: draft
archive-after:
---

# Plan — Ordner automatisch aktualisieren und Sicherung vor Massenänderungen (`folder-watch-and-metadata-backup`)

Reihenfolge der Umsetzung. Jede Task nennt das Akzeptanzkriterium, auf das sie einzahlt.

## Tasks

- [ ] AC-3 `ImageIndexer`: Option `recursive`, Löschen nicht gesehener Zeilen im Scan-Bereich, Signal `filesChanged`
- [ ] AC-3 `tests/test_image_indexer.cpp`
- [ ] AC-4 AC-5 Scan-Warteschlange in `MainWindow` (`enqueueScan`, `startNextScan`); Öffnen, Wartung und Start darauf umstellen
- [ ] AC-1 AC-2 AC-6 `QFileSystemWatcher` mit Debounce, Baumabgleich für rekursive Wurzeln, `QPixmapCache` aktualisieren, Überwachung beim Entfernen beenden
- [ ] AC-12 Ausschlüsse (`Navigation/excluded`), `isExcluded`, Indexer-Parameter `excluded`; Test `skipsExcluded_ac12`
- [ ] AC-7 AC-8 AC-10 `MetadataBackup` (`begin`, `backupMetadata`, `recordRename`, Aufräumen)
- [ ] AC-7 Sicherung in Default-Metadaten, Adress-Lookup und Umbenennen einbinden
- [ ] AC-8 AC-9 AC-11 `MetadataBackup::list`/`restore`, `RestoreBackupDialog`, Menüeintrag
- [ ] AC-7 AC-8 AC-9 AC-10 `tests/test_metadata_backup.cpp`
- [ ] AC-1 AC-2 AC-4 AC-5 AC-6 AC-9 AC-11 Manuelles Prüfprotokoll `tests/manual/folder-watch-and-metadata-backup.md`
- [ ] AC-1 AC-9 Übersetzungen, CHANGELOG, README (Überwachung, Sicherungsort, Wiederherstellen); Punkte 4.1, 4.2 und 4.3 in `data/Prioritaetenliste.md` abhaken
