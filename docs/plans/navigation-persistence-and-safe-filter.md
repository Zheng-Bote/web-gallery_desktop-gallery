---
feature: navigation-persistence-and-safe-filter
status: draft
archive-after:
---

# Plan — Navigation über Neustarts und Galerie-Filter mit gebundenen Parametern (`navigation-persistence-and-safe-filter`)

Reihenfolge der Umsetzung. Jede Task nennt das Akzeptanzkriterium, auf das sie einzahlt.

## Tasks

- [x] AC-5 AC-7 `GalleryModel` (QSqlQueryModel mit gebundenem Ordner-Parameter); `MainWindow` darauf umstellen, alle `setFilter`-Aufrufe entfernen
- [x] AC-6 `DatabaseManager::updateSummary`; `MainWindow::onImageChanged` darauf umstellen
- [x] AC-1 AC-2 AC-3 `RootFolder`, `loadRootFolders`/`saveRootFolders`/`rememberRootFolder`/`restoreRootFolders`; `addFolderToTree(…, select)` ohne Doppeleinträge
- [x] AC-4 `forgetRootFolders` in „Album entfernen“; Liste leeren bei „Clear Database Cache“
- [x] AC-5 AC-6 AC-7 `tests/test_gallery_model.cpp` mit temporärer Datenbank
- [x] AC-1 AC-2 AC-3 AC-4 Manuelles Prüfprotokoll `tests/manual/navigation-persistence-and-safe-filter.md`
- [x] AC-1 AC-5 CHANGELOG, README; Punkte 1.3 und 1.4 in `data/Prioritaetenliste.md` abhaken
