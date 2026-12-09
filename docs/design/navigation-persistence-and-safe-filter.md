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

# Tech Spec — Navigation über Neustarts und Galerie-Filter mit gebundenen Parametern (`navigation-persistence-and-safe-filter`)

Setzt das PRD `docs/prd/navigation-persistence-and-safe-filter.md` um. Die Verfassung hat Vorrang; diese Tech Spec darf sie präzisieren, nie lockern.

Baut auf `lookup-robustness` auf (Qt-Test-Target unter `tests/`); der Branch wird nach dessen Merge auf `main` umgesetzt.

## Architektur

### Wurzelordner speichern (AC-1 bis AC-4)

- Gespeichert wird in der vorhandenen `QSettings`-Datei (`m_settings`, `desktop-gallery.ini`) als Array `Navigation/roots` mit den Schlüsseln `path` (absolut, `QDir::cleanPath`) und `recursive` (bool). Die Reihenfolge ist die Reihenfolge des Öffnens. Vor dem Schreiben wird `Navigation/roots` entfernt (`m_settings->remove`), sonst blieben Einträge über der neuen Länge in der INI stehen. Alle Vergleiche und das `Qt::UserRole` der Baumeinträge benutzen dieselbe Normalform `QDir::cleanPath(QDir(path).absolutePath())`, auch für aus der INI gelesene Pfade.
- Neue private Methoden in `MainWindow`:
  - `QList<RootFolder> loadRootFolders() const` und `void saveRootFolders(const QList<RootFolder> &roots)`, mit `struct RootFolder { QString path; bool recursive; };` in `MainWindow.hpp`.
  - `void rememberRootFolder(const QString &path, bool recursive)`: ersetzt einen vorhandenen Eintrag mit gleichem Pfad (Modus aktualisieren, Position behalten) oder hängt an.
  - `void forgetRootFolders(const QStringList &paths)`.
  - `void restoreRootFolders()`: wird im Konstruktor nach `createMenu()` aufgerufen; für jeden gespeicherten, existierenden Pfad `addFolderToTree(path, recursive, /*select=*/false)`. Kein `ImageIndexer`-Start. Nicht existierende Pfade werden übersprungen und nicht aus der Liste entfernt (AC-3).
- `addFolderToTree()` erhält den Parameter `bool select = true`; nur dann setzt es die aktuelle Auswahl und ruft `onFolderClicked()`. Existiert bereits ein Wurzeleintrag mit gleichem Pfad, wird er entfernt und an seiner Position neu aufgebaut (AC-2).
- `openSrcFolder()` / `openSrcFolderRekursive()` rufen `rememberRootFolder()`.
- `removeSelectedAlbums()` ruft `forgetRootFolders()` mit den Pfaden der entfernten Einträge, die Wurzeleinträge sind (`!index.parent().isValid()`).
- „Clear Database Cache“ ruft `saveRootFolders({})`.

### Galerie-Modell mit gebundenen Parametern (AC-5 bis AC-7)

- Neue Klasse `GalleryModel : public QSqlQueryModel` (`include/GalleryModel.hpp`, `src/GalleryModel.cpp`), nur lesend:
  - `void setFolder(const QString &folderPath)`: merkt den Pfad und ruft `select()`.
  - `void clearFolder()`: leert die Anzeige (kein Ordner gewählt) und ruft `select()`.
  - `bool select()`: führt `SELECT * FROM images WHERE folder_path = :folder` mit `prepare()`/`bindValue()` auf `DatabaseManager::instance().getDb()` aus und übergibt die Abfrage per `setQuery(std::move(query))`. Ohne Ordner führt es `SELECT * FROM images WHERE 1 = 0` aus: das Ergebnis ist leer, aber das Modell kennt die Spalten der Tabelle. `clear()` hinterließe `columnCount() == 0`, und `QListView::setModelColumn(2)` würde dann stillschweigend ignoriert (die Galerie zeigte die `id` statt `filename`). `clear()` nur, wenn die Abfrage fehlschlägt. Fehler werden mit `qWarning()` protokolliert.
  - `SELECT *` hält die Spaltenreihenfolge der Tabelle bei; die bestehenden Zugriffe per Spaltenindex (`1` = `path`, `8` = `copyright`, `9` = `gps_decimal`) und `setModelColumn(2)` bleiben gültig.
- `MainWindow::m_galleryModel` wird `GalleryModel *`. Ersetzungen:
  - `setTable("images"); setFilter("1 = 0"); select();` → `clearFolder()`.
  - `onFolderClicked()`: `setFolder(path)` statt String-Filter.
  - die beiden weiteren `setFilter("1 = 0")` → `clearFolder()`.
  - alle übrigen `select()`-Aufrufe bleiben.
- Neue Methode `bool DatabaseManager::updateSummary(const QString &path, const QString &copyright, const QString &gpsDecimal)` mit gebundenem `UPDATE images SET copyright = :cp, gps_decimal = :gps WHERE path = :path` auf der GUI-Thread-Verbindung. `MainWindow::onImageChanged()` ruft sie und danach `m_galleryModel->select()`; `match`/`setData`/`submitAll` entfallen.

## Schnittstellen

```cpp
class GalleryModel : public QSqlQueryModel {
  Q_OBJECT
public:
  explicit GalleryModel(QObject *parent = nullptr);
  void setFolder(const QString &folderPath);
  void clearFolder();
  bool select();
};

class DatabaseManager {
public:
  bool updateSummary(const QString &path, const QString &copyright,
                     const QString &gpsDecimal);
};
```

## Datenmodell

Kein Schemawechsel. Neuer Einstellungsblock in `desktop-gallery.ini`:

```ini
[Navigation]
roots\1\path=/Users/me/Pictures/2026
roots\1\recursive=true
roots\size=1
```

## Umsetzung der Akzeptanzkriterien

| AC | Umsetzung | Test |
|---|---|---|
| AC-1 | `restoreRootFolders`, `rememberRootFolder`, `Navigation/roots` | manuell, `tests/manual/navigation-persistence-and-safe-filter.md` |
| AC-2 | `rememberRootFolder`, `addFolderToTree` | manuell |
| AC-3 | `restoreRootFolders` | manuell |
| AC-4 | `removeSelectedAlbums`, Clear Cache | manuell |
| AC-5 | `GalleryModel::select` | `tests/test_gallery_model.cpp`: `setFolder_ac5_specialChars` (temporäre SQLite-Datenbank) |
| AC-6 | `DatabaseManager::updateSummary`, `onImageChanged` | `tests/test_gallery_model.cpp`: `updateSummary_ac6` |
| AC-7 | Entfall von `setFilter` | `tests/test_gallery_model.cpp`: Kommentar `AC-7` + Review (`grep -n setFilter src/` leer) |

Die Testdatei braucht eine eigene Datenbank. `DatabaseManager::init()` legt sie unter `QStandardPaths::CacheLocation` an; der Test ruft vorher `QStandardPaths::setTestModeEnabled(true)` und landet so in einem Testverzeichnis. `DatabaseManager` wird dafür nicht geändert.

## Sicherheit

Schließt den Rest von SEC-04: kein SQL mehr aus String-Verkettung mit Pfaden. Die Einstellungsdatei enthält nur Ordnerpfade.

## Offene Punkte

- Ein entfernter Unterordner eines rekursiven Wurzelordners erscheint nach einem Neustart wieder im Baum (ohne Bilder, bis er neu gescannt wird). Ausschlüsse zu speichern ist nicht Teil dieses Pakets; dafür gibt es Punkt 4.3 der Prioritätenliste (Paket 6).
