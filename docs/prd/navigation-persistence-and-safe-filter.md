---
feature: navigation-persistence-and-safe-filter
status: draft
archive-after:
touches:
  - src/MainWindow.cpp
  - include/MainWindow.hpp
  - src/GalleryModel.cpp
  - include/GalleryModel.hpp
  - src/DatabaseManager.cpp
  - include/DatabaseManager.hpp
  - CMakeLists.txt
  - tests/**
  - CHANGELOG.md
  - README.md
  - data/Prioritaetenliste.md
  - specs/features/geonames-country-info/geonames-country-info.sdd
---

# PRD — Navigation über Neustarts und Galerie-Filter mit gebundenen Parametern (`navigation-persistence-and-safe-filter`)

Paket 2 der Prioritätenliste (`data/Prioritaetenliste.md`, Punkte 1.3 und 1.4).

## Problem

- Die SQLite-Datenbank bleibt über Neustarts erhalten, der Ordnerbaum nicht: Nach dem Start ist die Navigation leer, obwohl die Bilder indiziert sind. Der Nutzer muss jeden Ordner neu öffnen und neu scannen lassen.
- `MainWindow::onFolderClicked()` baut den Galerie-Filter als SQL-String (`folder_path = '…'` mit Escaping von `'`). Die Verfassung verlangt gebundene Parameter (`QSqlQuery::prepare`) für alle SQLite-Zugriffe.

## Ziel

Nach einem Neustart zeigt die Navigation dieselben Wurzelordner wie beim Beenden. Die Galerie liest und schreibt die Datenbank nur noch über gebundene Parameter.

## Nutzer

- Alle Nutzer der Galerie.

## Umfang

- Geöffnete Wurzelordner samt Modus („rekursiv“ ja/nein) in den Einstellungen speichern und beim Start wiederherstellen.
- „Album entfernen“ und „Clear Database Cache“ aktualisieren die gespeicherte Liste.
- Galerie-Modell mit gebundenen Parametern für das Lesen; die eine Schreibstelle (Copyright/GPS nach Bearbeitung im `PictureWidget`) als gebundenes `UPDATE` in `DatabaseManager`.

## Nicht-Ziele

- Neu-Indizieren der wiederhergestellten Ordner beim Start und Überwachen auf Änderungen (Paket 6, Punkt 4.1).
- Speichern des zuletzt gewählten Ordners, der Baum-Aufklappung oder der Auswahl.
- Ausschlüsse einzelner Unterordner eines rekursiven Wurzelordners über Neustarts (siehe Tech Spec, offene Punkte).

## Akzeptanzkriterien

- **AC-1** Ein geöffneter Wurzelordner (normal oder rekursiv) steht nach einem Neustart wieder in der Navigation, im selben Modus und in derselben Reihenfolge; seine Bilder werden aus der Datenbank angezeigt, ohne neuen Scan.
- **AC-2** Wird derselbe Ordner erneut geöffnet, entsteht kein zweiter Eintrag, weder in der Navigation noch in der gespeicherten Liste; der Modus wird auf den zuletzt gewählten aktualisiert.
- **AC-3** Existiert ein gespeicherter Wurzelordner beim Start nicht (z. B. abgezogenes Laufwerk), wird er nicht angezeigt, bleibt aber gespeichert und erscheint wieder, sobald er existiert.
- **AC-4** „Album entfernen“ auf einem Wurzelordner entfernt ihn aus der gespeicherten Liste; „Clear Database Cache“ leert die Liste.
- **AC-5** Der Galerie-Filter nach Ordner verwendet einen gebundenen Parameter; Ordnernamen mit `'`, `"`, `%`, `_` und `;` zeigen genau die Bilder dieses Ordners.
- **AC-6** Nach dem Bearbeiten von Copyright oder GPS im `PictureWidget` zeigt die Galerie die neuen Werte; die Datenbank wird über ein gebundenes `UPDATE` geschrieben.
- **AC-7** Im Quellcode gibt es keinen SQL-Ausdruck mehr, der aus Nutzerdaten per String-Verkettung gebaut wird (`setFilter` mit Pfaden entfällt).
