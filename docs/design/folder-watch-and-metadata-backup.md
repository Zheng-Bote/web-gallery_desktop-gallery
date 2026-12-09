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

# Tech Spec — Ordner automatisch aktualisieren und Sicherung vor Massenänderungen (`folder-watch-and-metadata-backup`)

Setzt das PRD `docs/prd/folder-watch-and-metadata-backup.md` um. Die Verfassung hat Vorrang; diese Tech Spec darf sie präzisieren, nie lockern. Format und Ort der Sicherung legt ADR 0003 fest.

Baut auf `lookup-robustness` (Test-Target, Abbruch-Flag im Lookup) und `navigation-persistence-and-safe-filter` (`GalleryModel`, `restoreRootFolders`) auf; umgesetzt wird nach deren Merge.

## Architektur

### Teil A: Überwachung (AC-1 bis AC-6)

**`ImageIndexer`** erhält Optionen und meldet geänderte Pfade:
- Konstruktor `ImageIndexer(const QString &folderPath, bool recursive = true)`. Ohne `recursive` iteriert `QDirIterator` ohne `Subdirectories`.
- Nach einem vollständigen (nicht abgebrochenen) Durchlauf löscht der Indexer im selben Transaktionsrahmen alle Zeilen im Scan-Bereich, deren Datei nicht gesehen wurde (AC-3). Scan-Bereich: nicht rekursiv `folder_path = :dir`; rekursiv `folder_path = :dir OR substr(folder_path, 1, length(:prefix)) = :prefix` mit `:prefix = dir + "/"` (kein `LIKE`, damit `%` und `_` in Pfaden keine Platzhalter sind). Gelöscht wird per gebundenem `DELETE … WHERE path = ?` für jede nicht gesehene Zeile aus `cachedFiles`, die im Scan-Bereich liegt.
- Neues Signal `filesChanged(QStringList paths)` vor `finished()`: alle neu eingefügten, aktualisierten und gelöschten Pfade.

**Scan-Warteschlange in `MainWindow`** ersetzt das direkte Starten:
- `struct ScanRequest { QString path; bool recursive; };` und `QList<ScanRequest> m_scanQueue`.
- `void enqueueScan(const QString &path, bool recursive, bool front)`: ein gleicher Pfad wird nicht doppelt eingereiht (ein rekursiver Eintrag überdeckt einen nicht rekursiven desselben Pfads); `front = true` für vom Nutzer gestartete Scans.
- `void startNextScan()`: startet den nächsten Eintrag, wenn kein Indexer läuft; wird nach `finished` und nach dem Einreihen aufgerufen. Es läuft immer höchstens ein Indexer (AC-5).
- `openSrcFolder()`/`openSrcFolderRekursive()` reihen mit `front = true` ein und brechen keinen laufenden Scan mehr ab. `runDbMaintenance()` bricht wie bisher den laufenden Scan ab und leert zusätzlich die Warteschlange für die betroffenen Pfade (Clear Cache: ganz).
- `restoreRootFolders()` reiht für jeden wiederhergestellten Wurzelordner einen Scan im gespeicherten Modus ein (AC-4).

**Überwachung:**
- `QFileSystemWatcher *m_folderWatcher`. Beim Aufbau des Baums (`addFolderToTree`, `addSubfoldersRecursively`) wird jeder Ordner mit `addPath` überwacht; beim Entfernen von Einträgen (`removeSelectedAlbums`, Clear Cache) werden die Ordner des Teilbaums mit `removePaths` entfernt (AC-6). Schlägt `addPaths` für Ordner fehl (z. B. inotify-Grenze), wird das einmal mit `qWarning()` protokolliert und in der Statuszeile gemeldet; die App läuft ohne Überwachung dieser Ordner weiter.
- `directoryChanged(dir)` sammelt `dir` in `QSet<QString> m_pendingDirs` und startet einen `QTimer` (single shot, 1500 ms, bei jedem Ereignis neu gestartet). Läuft er ab, wird je gesammeltem Ordner ein nicht rekursiver Scan eingereiht (`front = false`) (AC-5).
- Neue oder gelöschte Unterordner in einem rekursiv geöffneten Wurzelordner: Gehört `dir` zu einem rekursiven Teilbaum, werden die Kind-Einträge dieses Knotens im Baum mit dem Dateisystem abgeglichen (neue Unterordner einhängen und überwachen, verschwundene entfernen).
- Nach `filesChanged(paths)`: `QPixmapCache::remove("thumb_" + path)` je Pfad (AC-2); `onIndexerFinished()` ruft wie bisher `m_galleryModel->select()`.
- `QFileSystemWatcher` meldet für Ordner nur Änderungen ihrer Einträge (anlegen, löschen, umbenennen). Ein Schreiben an Ort und Stelle (auch Exiv2s eigenes `writeMetadata`) löst kein `directoryChanged` aus; der inkrementelle Scan erkennt es später an Größe oder Änderungszeit (AC-2, eingeschränkt). Einzelne Dateien werden bewusst nicht überwacht.
- Eigene Schreibvorgänge (Metadaten, Umbenennen) lösen ebenfalls Ereignisse aus; der inkrementelle Scan überspringt unveränderte Dateien, daher ist das gewollt und billig.

### Teil B: Sicherung und Wiederherstellung (AC-7 bis AC-11)

**`MetadataBackup`** (`include/MetadataBackup.hpp`, `src/MetadataBackup.cpp`, Business-Logik, ohne Widgets):

```cpp
class MetadataBackup {
public:
  enum class Operation { AddressLookup, DefaultCopyright, DefaultGps, DefaultAll, Rename };

  /// Creates <root>/<yyyyMMdd-HHmmss>-<operation>/ and prunes old backups
  /// so that at most `keep` operations remain (including the new one).
  static std::expected<MetadataBackup, QString>
  begin(Operation op, const QString &root, int keep = 20);

  /// Thread-safe. Writes NNNNNN.exv with the Exif, IPTC and XMP blocks of
  /// `path` and appends {"file": path, "exv": "NNNNNN.exv"} to manifest.jsonl.
  bool backupMetadata(const QString &path);

  /// Thread-safe. Appends {"file": newPath, "renamedFrom": oldPath}.
  bool recordRename(const QString &oldPath, const QString &newPath);

  struct Info { QString dir; Operation op; QDateTime time; int files; };
  static QList<Info> list(const QString &root);   // newest first

  struct RestoreResult { int restored; QStringList skipped; QStringList changedPaths; };
  /// Restores one operation. Metadata entries: image->setExifData/
  /// setIptcData/setXmpData from the .exv, then writeMetadata(). Rename
  /// entries: rename newPath back to renamedFrom if newPath exists and
  /// renamedFrom does not. Entries are processed in reverse order.
  static RestoreResult restore(const QString &backupDir);
};
```

- `root` ist `QStandardPaths::writableLocation(AppDataLocation) + "/backups"`; `MainWindow` übergibt ihn, damit Tests ein Testverzeichnis nutzen können.
- `MetadataBackup` ist verschiebbar und hält Zähler und Manifest-Schreibzugriff hinter einem `std::shared_ptr<State>` mit `std::mutex`, damit Worker-Lambdas eine Kopie halten können.
- `manifest.jsonl` wird je Eintrag mit `QFile::Append` geöffnet, geschrieben und geschlossen (absturzsicher). Die erste Zeile ist ein Kopf `{"operation": "...", "time": "ISO-8601"}`.
- Für `Info::files` zählt `list()` die Zeilen ohne Kopf.

**Einbindung in die Operationen (AC-7):**
- `writeDefaultCopyrightToSelection`, `writeDefaultGpsToSelection`, `writeAllDefaultsToSelection`, `processNextRegeocodeLookup`: `MetadataBackup::begin(...)` im GUI-Thread vor dem Start des Workers (Fehler → Meldung, Operation startet nicht). Der Worker ruft `backupMetadata(path)` unmittelbar vor `writeAllMetadata`; bei `false` wird die Datei übersprungen und als fehlgeschlagen gezählt.
- `renameSelectedImages`: der Worker ruft nach erfolgreichem `renameImageToTimestamp()` `recordRename(old, new)`. Schlägt `recordRename` fehl, wird die Datei sofort zurückbenannt und als fehlgeschlagen gezählt.

**Wiederherstellen (AC-9, AC-11):**
- Neuer Dialog `RestoreBackupDialog` (`include/RestoreBackupDialog.hpp`, `src/RestoreBackupDialog.cpp`, Presentation): Tabelle aus `MetadataBackup::list()` (Zeitpunkt, Operation mit `tr()`-Bezeichnung, Dateien), Knöpfe „Wiederherstellen“ und „Schließen“. Menüeintrag „Sicherung wiederherstellen…“ im Metadaten-Menü.
- „Wiederherstellen“ fragt nach Bestätigung und ruft `MetadataBackup::restore()` per `QtConcurrent::run`; danach in `MainWindow`: `DatabaseManager::deleteFolders` ist nicht nötig, stattdessen werden die Ordner der `changedPaths` als Scans eingereiht (nicht rekursiv), die Vorschaubilder dieser Pfade aus `QPixmapCache` entfernt und eine Meldung mit `restored` und `skipped` angezeigt.
- Eine wiederhergestellte Sicherung bleibt erhalten (erneutes Wiederherstellen ist harmlos).

### Teil C: Ausschlüsse entfernter Unterordner (AC-12)

- Neuer Einstellungsblock `Navigation/excluded` (Liste absoluter, bereinigter Pfade) neben `Navigation/roots` aus Paket 2; Methoden `loadExcludedFolders()`, `saveExcludedFolders()` in `MainWindow`, gehalten in `QStringList m_excludedFolders`.
- `removeSelectedAlbums()`: entfernte Einträge, die keine Wurzel sind, kommen in die Liste.
- `bool isExcluded(const QString &path) const`: wahr, wenn `path` gleich einem Ausschluss ist oder darunter liegt (Vergleich mit angehängtem `/`, kein Präfix-Fehler bei `/a/b` gegen `/a/bc`).
- `addSubfoldersRecursively()`, der Baumabgleich der Überwachung und `enqueueScan()` überspringen ausgeschlossene Pfade. Der rekursive `ImageIndexer` erhält die Ausschlüsse als `QStringList` (Konstruktorparameter `excluded`) und überspringt Dateien darunter; das Löschen nicht gesehener Zeilen lässt die schon von „Album entfernen“ gelöschten Zeilen unberührt.
- `openSrcFolder()`/`openSrcFolderRekursive()` entfernen alle Ausschlüsse gleich dem geöffneten Pfad oder darunter.
- „Clear Database Cache“ leert auch die Ausschlüsse.

## Datenmodell

- Kein Schemawechsel in SQLite; neu sind nur `DELETE`-Anweisungen im Indexer.
- Dateisystem: `<AppDataLocation>/backups/<yyyyMMdd-HHmmss>-<operation>/manifest.jsonl` und `NNNNNN.exv` (ADR 0003). `<operation>` ist `address-lookup`, `default-copyright`, `default-gps`, `default-all` oder `rename`. Zwei Operationen in derselben Sekunde erhalten das Suffix `-2`, `-3`, ….

## Umsetzung der Akzeptanzkriterien

| AC | Umsetzung | Test |
|---|---|---|
| AC-1 | Watcher, Debounce, Scan-Warteschlange | manuell, `tests/manual/folder-watch-and-metadata-backup.md` |
| AC-2 | `filesChanged`, `QPixmapCache::remove` | manuell |
| AC-3 | Löschen nicht gesehener Zeilen im `ImageIndexer` | `tests/test_image_indexer.cpp`: `removesMissing_ac3`, `prefixWithPercent_ac3` |
| AC-4 | `restoreRootFolders` reiht Scans ein | manuell |
| AC-5 | `enqueueScan`/`startNextScan`, Debounce | `tests/test_scan_queue.cpp` nur falls die Warteschlange als eigene Klasse entsteht, sonst manuell |
| AC-6 | `removePaths`, Warteschlange leeren | manuell |
| AC-7 | `backupMetadata`/`recordRename` vor der Änderung | `tests/test_metadata_backup.cpp`: `backupFailureSkipsFile_ac7` |
| AC-8 | `.exv`-Sicherung, `restore` | `tests/test_metadata_backup.cpp`: `roundTrip_ac8` (JPEG mit Exif, IPTC, XMP aus `QImage` + Exiv2 erzeugt; ändern; wiederherstellen; Schlüssel/Werte vergleichen) |
| AC-9 | `restore` (Rename rückwärts), `RestoreBackupDialog` | `tests/test_metadata_backup.cpp`: `restoreRename_ac9`, `restoreSkipsMissing_ac9`; Dialog manuell |
| AC-10 | Aufräumen in `begin` | `tests/test_metadata_backup.cpp`: `keepsNewest20_ac10` |
| AC-11 | Worker/`QtConcurrent` | Review + manuell |
| AC-12 | `m_excludedFolders`, `isExcluded`, Indexer-Parameter `excluded` | `tests/test_image_indexer.cpp`: `skipsExcluded_ac12`; Neustart manuell |

## Sicherheit

- Sicherungen enthalten Metadaten der Bilder, darunter GPS-Koordinaten. Sie liegen im Benutzerprofil (`AppDataLocation`), nicht neben den Bildern; Verzeichnisse werden mit den Standardrechten des Benutzers angelegt.
- Pfade aus `manifest.jsonl` werden beim Wiederherstellen nur als Ziele innerhalb der Einträge verwendet; Umbenennen überschreibt nie eine vorhandene Datei.
- Alle neuen SQL-Anweisungen sind gebunden.

## Präzisierungen nach dem Review

**Lebenszyklus des Indexers (AC-5).** `ImageIndexer` ist ein `QObject` des GUI-Threads und darf nicht im Worker-Thread gelöscht werden. Daher `setAutoDelete(false)`; `finished` wird mit `QObject::deleteLater` des Indexers verbunden und mit einem Lambda auf `this` (`Qt::QueuedConnection`), das nur dann `m_activeIndexer = nullptr` setzt und `startNextScan()` aufruft, wenn `m_activeIndexer == indexer` gilt. `m_activeIndexer` ist ein roher Zeiger, der nur im GUI-Thread gelesen und geschrieben wird; das Objekt lebt bis zu seinem `deleteLater`, daher ist `cancel()` immer gültig.

**Abgebrochener Scan.** Vor dem Löschblock prüft der Indexer das Abbruch-Flag noch einmal; ist es gesetzt, verwirft er die Transaktion (`rollback()`) statt sie zu bestätigen und sendet kein `filesChanged`. So schreibt ein von `runDbMaintenance()` abgebrochener Scan keine gerade gelöschten Zeilen zurück.

**Neue Unterordner (AC-1).** `syncWatchedChildren()` reiht für jeden neu eingehängten Unterordner einen rekursiven Scan ein (`enqueueScan(child, true, false)`), wie für verschwundene. Ist ein verschwundener Ordner ein rekursiver Wurzelordner, wird er rekursiv gescannt.

**Wirkungsbereich eines Ausschlusses (AC-12).** Ein Ausschluss `E` gilt für einen Pfad `P` nur, wenn `P` gleich `E` ist oder darunter liegt **und** der Wurzelordner der Navigation, zu dem `P` gehört, oberhalb von `E` liegt. Ein Wurzelordner, den der Nutzer selbst unterhalb von `E` öffnet, ist also nicht ausgeschlossen, und der Ausschluss `E` bleibt für den übergeordneten Wurzelordner bestehen. `Navigation/excluded` wird wie `Navigation/roots` als Array (`beginWriteArray`, vorher `remove`) gespeichert. Der Indexer erhält nur die Ausschlüsse unterhalb des gescannten Ordners und lässt beim Löschen nicht gesehener Zeilen alle Pfade unter einem Ausschluss unberührt: Diese Zeilen hat „Album entfernen“ schon gelöscht, und vorhandene gehören zu einem Wurzelordner, den der Nutzer darunter geöffnet hat.

**Überwachte Ordner.** `MainWindow` führt die überwachten Pfade in einem `QSet<QString>` (kein `directories()` je Ordner); `removePaths` nur mit nicht leerer Liste. Die Warnung bei erreichter Grenze erscheint nach dem Scan-Status (bzw. nach dem Laden der Sprache beim Start) und wird nicht sofort überschrieben; „Clear Database Cache“ setzt sie zurück. Die Statuszeile meldet „Scan complete.“ erst, wenn die Warteschlange leer ist.

**Sicherungsnamen (AC-10).** Die Endung `-N` wird über alle Sicherungen derselben Sekunde vergeben, unabhängig von der Operation, und das Aufräumen in `begin()` löscht nie das gerade angelegte Verzeichnis. `countManifestEntries()` zählt nur Zeilen, die gültiges JSON mit `file` sind. Ist `manifest.jsonl` nicht lesbar, meldet `restore()` das als Fehler (Sicherung übersprungen, Meldung an den Nutzer).

**Worker der Massenoperationen.** Die Worker von Umbenennen und den drei Default-Metadaten-Aktionen benutzen `QCoreApplication::instance()` als Kontext von `invokeMethod` und werten `safeThis` nur im GUI-Thread aus, wie der Adress-Lookup (Paket 1).

## Anschluss an den gemergten Code

- Pfade (Ausschlüsse, Watcher, Warteschlange) benutzen die Normalform `normalizedPath()` aus `MainWindow.cpp` (Paket 2), wie `Navigation/roots`.
- `removeSelectedAlbums()` unterscheidet schon Wurzeln (`!index.parent().isValid()`) für `forgetRootFolders`; die übrigen entfernten Einträge sind die Ausschlüsse aus Teil C.
- Der Adress-Lookup (Paket 1) ist abbrechbar: `begin()` läuft im GUI-Thread nach dem Belegen von `m_geoCancel` und vor dem Start des Workers; schlägt `begin()` fehl, wird `m_geoCancel` wie auf jedem anderen frühen Ausstieg zurückgesetzt. Eine Datei, deren Lookup per `CancelledError` endet, wurde gesichert, aber nicht geändert; das ist harmlos.
- Fortschrittsdialoge werden programmatisch mit `reset()` geschlossen, nie mit `close()` (Paket 1).

## Offene Punkte

- Keine. ADR 0003 ist angenommen; die Layer-Globs für `MetadataBackup` und `RestoreBackupDialog` stehen seit ADR 0005 in `sdd.config.yaml`.
