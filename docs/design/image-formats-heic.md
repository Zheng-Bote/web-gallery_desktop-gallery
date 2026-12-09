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

# Tech Spec — Eingelesene Bildformate: JPG/JPEG, PNG, TIFF, BMP, HEIC/HEIF (`image-formats-heic`)

Setzt das PRD `docs/prd/image-formats-heic.md` um. Die Verfassung hat Vorrang; diese Tech Spec darf sie präzisieren, nie lockern. Grundlage ist ADR 0004 (und ADR 0003 für die Sicherung).

Baut auf `folder-watch-and-metadata-backup` auf (Löschen nicht gesehener Zeilen im Indexer, `MetadataBackup`); umgesetzt wird nach dessen Merge.

## Architektur

### Gemeinsame Formatdefinition (AC-1, AC-9)

Neues Modul `include/ImageFormats.hpp` / `src/ImageFormats.cpp` (Business-Logik, ohne Widgets):

```cpp
namespace ImageFormats {
enum class MetadataWrite { None, InFile, Sidecar };

/// Lower-case suffixes the gallery reads: jpg jpeg png tif tiff bmp heic heif.
const QStringList &readableSuffixes();
/// Name filters for QDir/QDirIterator ("*.jpg", ...); used with
/// QDir::Files and case-insensitive matching.
QStringList nameFilters();
bool isReadable(const QString &path);              // by suffix, any case
bool hasMetadataRead(const QString &path);         // all readable formats except bmp
MetadataWrite metadataWrite(const QString &path);  // heic/heif -> Sidecar; jpg jpeg png tif tiff -> InFile; bmp -> None
QString sidecarPath(const QString &path);          // path + ".xmp"
bool canDecode(const QString &path);               // QImageReader::supportedImageFormats() contains the format
}
```

- `Photo::allSupportedTypes`, `Photo::metaSupportedTypes` und `PictureWidget::validMetaImageTypes` entfallen; `Photo::isValidImageType()`/`hasMetadataSupport()` und `PictureWidget::checkValidMetaImg()` rufen `ImageFormats`.
- `ImageIndexer` nutzt `ImageFormats::nameFilters()`; `QDirIterator` mit `QDir::Files` filtert Namen ohne `QDir::CaseSensitive` unabhängig von der Schreibweise. Die bisherige doppelte Großschreib-Liste entfällt. WebP-Einträge verschwinden durch das Löschen nicht gesehener Zeilen aus Paket 6 (AC-2).
- Der WebP-Export (`convertImage`, …) bleibt unverändert; er prüft nur, ob die Quelle lesbar ist.

### Metadaten-Zugriff mit Sidecar (AC-4, AC-5)

Neue Klasse in `rz_photo` (öffentlich im Header `include/rz_photo.hpp`, damit Tests `open()`/`save()` direkt prüfen; einziger Nutzer im Produktivcode ist `Photo`):

```cpp
class MetadataHandle {
public:
  /// Opens the image (read) and, for MetadataWrite::Sidecar, the sidecar if it
  /// exists; overlays the sidecar's XMP onto the image's XMP and, via
  /// Exiv2::copyXmpToExif / copyXmpToIptc, onto Exif and IPTC.
  static std::unique_ptr<MetadataHandle> open(const QString &path);
  Exiv2::ExifData &exifData();
  Exiv2::IptcData &iptcData();
  Exiv2::XmpData &xmpData();
  /// InFile: image->writeMetadata(). Sidecar: copyExifToXmp/copyIptcToXmp into
  /// the XMP set and write it to sidecarPath(path) via an Exiv2 XMP sidecar
  /// image (ImageFactory::create(ImageType::xmp, ...)). The image file is not
  /// opened for writing. None: throws.
  void save();
};
```

- Alle Stellen in `src/rz_photo.cpp`, die heute `ImageFactory::open(...)` + `readMetadata()` (+ `writeMetadata()`) nutzen, verwenden `MetadataHandle::open(...)` und `save()`. Lesen in `src/picture_widget.cpp` (Metadaten-Tabellen) ebenso; Schreiben im `PictureWidget` läuft schon über `Photo`.
- `Photo::readSummary()` (Indexer, Galerie) liest damit auch das Sidecar (AC-5).
- Geschrieben wird das Sidecar atomar: in `<sidecar>.tmp` schreiben, dann `QFile::rename` über das alte (bei vorhandenem Ziel vorher entfernen, unter Windows nötig) – oder `QSaveFile` beim Kopieren der von Exiv2 erzeugten Datei.

### Index, Umbenennen, Sicherung (AC-6 bis AC-8)

- `ImageIndexer`: für `MetadataWrite::Sidecar` gilt als `file_mtime` das Maximum aus Bild und Sidecar (AC-6). Sidecars selbst werden nicht als Bilder aufgenommen (Endung `.xmp`).
- `Photo::renameImageToTimestamp()`: existiert `sidecarPath(alt)`, wird es nach `sidecarPath(neu)` umbenannt; schlägt das fehl, wird das Bild zurückbenannt und `false` geliefert (AC-7).
- `MetadataBackup::backupMetadata(path)`: für `Sidecar`-Formate wird statt `.exv` eine Kopie `NNNNNN.xmp` des Sidecars abgelegt; Manifest-Eintrag `{"file": path, "sidecar": "NNNNNN.xmp"}` bzw. `{"file": path, "sidecar": null}`, wenn keines existierte. `restore()` kopiert die Sicherung zurück bzw. löscht das Sidecar bei `null` (AC-8). `recordRename` bleibt; das Zurückbenennen nimmt das Sidecar mit.

### Anzeige ohne Plugin (AC-3)

- `ThumbnailDelegate` und `PictureWidget`: liefert `QImageReader` kein Bild und ist `ImageFormats::canDecode(path)` falsch, wird ein Platzhalter (Icon + `tr("HEIF plugin missing")`) gezeichnet. Metadaten-Tabellen funktionieren unabhängig davon.
- Beim Start wird einmal protokolliert (`qInfo()`), ob `heic`/`heif` in `QImageReader::supportedImageFormats()` stehen.

### Plattformen und Bau

- macOS: `qmacheif` gehört zu Qt Image Formats und wird von `macdeployqt` mitgeliefert; `create_dmg.sh` braucht keine Änderung. Prüfen, dass `libqmacheif.dylib` im Bundle unter `Contents/PlugIns/imageformats/` liegt.
- Linux/Windows: README beschreibt das Plugin als Laufzeitvoraussetzung (Paket `qt6-heic-image-plugin` bzw. `kimageformats` mit HEIF, oder Bau aus `github.com/novomesk/qt-heic-image-plugin` mit libheif) und die LGPL-Lizenzen. `CMakeLists.txt` ändert sich nur für die neuen Quellen und Tests.

## Schnittstellen

Siehe oben: `ImageFormats`, `MetadataHandle`; Manifest-Erweiterung `sidecar` in `MetadataBackup` (ADR 0003, ADR 0004).

## Datenmodell

- Kein Schemawechsel. `file_mtime` von HEIC/HEIF-Zeilen kann vom Sidecar stammen.
- Dateisystem: Sidecar `<Bild>.<endung>.xmp` neben dem Bild; Sicherungen zusätzlich `NNNNNN.xmp`.

## Umsetzung der Akzeptanzkriterien

| AC | Umsetzung | Test |
|---|---|---|
| AC-1 | `ImageFormats`, `ImageIndexer` | `tests/test_image_formats.cpp`: `readable_ac1` |
| AC-2 | Indexer-Löschlauf (Paket 6) mit neuen Filtern | `tests/test_image_indexer.cpp`: `dropsWebp_ac2` |
| AC-3 | Platzhalter in `ThumbnailDelegate`/`PictureWidget` | manuell, `tests/manual/image-formats-heic.md` (mit und ohne Plugin) |
| AC-4 | `MetadataHandle::save` (Sidecar) | `tests/test_metadata_handle.cpp`: `heicWritesSidecar_ac4` (prüft SHA-256 der HEIC-Datei vor/nach) |
| AC-5 | `MetadataHandle::open` (Überlagerung) | `tests/test_metadata_handle.cpp`: `sidecarOverrides_ac5` |
| AC-6 | `file_mtime` = max(Bild, Sidecar) | `tests/test_image_indexer.cpp`: `sidecarChange_ac6` |
| AC-7 | `renameImageToTimestamp` | `tests/test_metadata_handle.cpp`: `renameMovesSidecar_ac7` |
| AC-8 | `MetadataBackup` mit Sidecar | `tests/test_metadata_backup.cpp`: `heicSidecarRoundTrip_ac8`, `heicNoSidecarRestore_ac8` |
| AC-9 | `MetadataWrite::InFile` unverändert | `tests/test_metadata_handle.cpp`: `jpegInFile_ac9` |

Test-HEIC: eine kleine Datei unter `tests/data/` (z. B. mit `heif-enc` aus einem 16×16-PNG erzeugt, mit Exif); sie braucht zum Lesen der Metadaten kein Qt-Plugin, nur Exiv2.

## Sicherheit

- Sidecars enthalten dieselben Metadaten (auch GPS) wie sonst die Bilddatei; sie liegen neben dem Bild mit den Rechten des Ordners.
- Pfade für Sidecars werden nur durch Anhängen von `.xmp` gebildet; kein Pfad aus Dateiinhalten.
- Keine neue Bibliothek im App-Prozess außer dem optionalen Qt-Plugin (ADR 0004).

## Präzisierungen nach dem Review

**Lesen (`open`, AC-5).** `copyXmpToExif`/`copyXmpToIptc` werden nur auf das XMP des Sidecars angewendet, nicht auf das mit dem eingebetteten XMP zusammengeführte; eingebettetes XMP verdrängt also kein eingebettetes Exif. Danach hält `MetadataHandle` einen Schnappschuss der drei Blöcke (Exif, IPTC, XMP) und das XMP des Sidecars (leer, wenn keines existiert).

**Schreiben ins Sidecar (`save`, AC-4).** Ins Sidecar geht nur, was sich seit `open()` (bzw. seit dem letzten `save()` desselben Handles) geändert hat, damit unveränderte eingebettete Werte keine Änderung überschreiben. Verglichen wird im XMP-Raum, Schlüssel für Schlüssel mit der vollständigen Werteliste (mehrwertige Schlüssel wie `Xmp.dc.subject` als Ganzes):
1. Ausgangspunkt ist das XMP des Sidecars.
2. Exif und IPTC: Der vollständige Schnappschuss und der vollständige aktuelle Stand werden je mit `copyExifToXmp`/`copyIptcToXmp` in ein eigenes XMP abgebildet (so entstehen GPS-Werte mit ihren Ref-Einträgen und mehrwertige Schlüssel korrekt). Jeder Schlüssel, dessen Werteliste sich zwischen beiden Abbildungen unterscheidet, wird im Ausgangs-XMP durch alle aktuellen Werte ersetzt; jeder Schlüssel, der nur in der Abbildung des Schnappschusses vorkommt, wird entfernt.
3. XMP: ebenso zwischen Schnappschuss und aktuellem XMP, zuletzt angewendet; ausdrückliche XMP-Änderungen haben Vorrang.
4. Ein eingebetteter Wert bleibt bestehen, wenn er entfernt wird (siehe „Löschen von Werten bei HEIC/HEIF“).
5. Geschrieben wird atomar mit `QSaveFile` (XMP-Paket über `Exiv2::XmpParser::encode`), ohne das alte Sidecar vorher zu löschen; ebenso das Zurückkopieren in `MetadataBackup::restore`. Bleibt nach dem Abgleich kein XMP-Eintrag übrig, wird das Sidecar gelöscht statt leer geschrieben (eine leere Datei kann Exiv2 nicht öffnen); dann gelten wieder die eingebetteten Werte.
6. Nach erfolgreichem Schreiben werden Schnappschüsse und das Sidecar-XMP des Handles auf den geschriebenen Stand gesetzt, sodass ein weiteres `save()` nur neue Änderungen überträgt.

**Anzeigetext von XMP-Werten.** `LangAlt`-Werte (z. B. `Xmp.dc.rights`) liefern für Galerie, Einzelansicht und `readSummary()` den Eintrag `x-default` (sonst den ersten), ohne das Präfix `lang="x-default"`.

**`canDecode`.** Entscheidet ohne Datei-I/O nach der Endung (Aliasse `jpg`→`jpeg`, `tif`→`tiff`; für `heic` und `heif` genügt, dass eines der beiden unterstützt wird) gegen `QImageReader::supportedImageFormats()`. Eine defekte oder fehlende Datei ist kein „HEIF plugin missing“; der Platzhalter erscheint nur, wenn das Format nicht unterstützt wird.

**Umbenennen und Sicherung.** Schlägt nach dem Umbenennen `recordRename` fehl, werden Bild und Sidecar zurückbenannt. `backupMetadata` schlägt für eine fehlende HEIC/HEIF-Datei fehl wie für jede andere. Der `exv`-Zweig von `restore` schreibt nur Dateien mit `MetadataWrite::InFile`. Nach dem Schreiben von Metadaten speichert `MainWindow` als `file_mtime` dasselbe Maximum aus Bild und Sidecar wie der Indexer (eine gemeinsame Hilfsfunktion).

**Drehen.** Für HEIC/HEIF ist das Drehen im `PictureWidget` gesperrt (Hinweis statt `QImage::save()`): Es würde die Datei neu kodieren und widerspräche ADR 0004 (die Datei bleibt unverändert).

**Worker.** Auch die Export-Worker in `MainWindow` und die Worker im `PictureWidget`, die dieser Branch ändert, benutzen `QCoreApplication::instance()` als `invokeMethod`-Kontext und prüfen ihren `QPointer` nur im GUI-Thread.

## Anschluss an den gemergten Code

- **Überwachung (Paket 6):** Das Sidecar wird über eine temporäre Datei und `rename` geschrieben; das ändert den Ordner, also meldet der Watcher die Änderung, und der Scan erkennt sie über `file_mtime` = max(Bild, Sidecar) (AC-6). `.xmp`-Dateien sind keine Bilder und tauchen in `filesChanged` nur über ihr Bild auf: Der Indexer meldet den Bildpfad.
- **Löschen nicht gesehener Zeilen (Paket 6):** Mit den neuen Filtern sieht der Indexer `*.webp` nicht mehr; deren Zeilen löscht der vorhandene Löschlauf (AC-2). Er läuft nur nach vollständigen Scans und spart ausgeschlossene Bereiche aus.
- **Sicherung (Paket 6):** `MetadataBackup::backupMetadata` und `restore` unterscheiden nach `ImageFormats::metadataWrite(path)`. Für `Sidecar` gilt der Abschnitt „Index, Umbenennen, Sicherung“; der Manifest-Eintrag hat dann `sidecar` statt `exv`. `countManifestEntries()` zählt Zeilen mit `file` unabhängig davon. Beim Zurückbenennen (`renamedFrom`) wird ein vorhandenes Sidecar mitgenommen.
- **Löschen von Werten bei HEIC/HEIF:** Ein Wert, der eingebettet in der HEIC-Datei steht, lässt sich über das Sidecar überschreiben, aber nicht entfernen; beim nächsten Lesen erscheint er wieder. Das ist eine Folge von ADR 0004 (die Datei bleibt unverändert) und wird im README genannt.
- **Worker und Dialoge:** Neue Worker nutzen `QCoreApplication::instance()` als `invokeMethod`-Kontext; Fortschrittsdialoge werden mit `reset()` geschlossen (Paket 1).

## Entscheidungen

- **Export ohne Plugin:** Fehlt das HEIF-Plugin (`ImageFormats::canDecode(path)` falsch), ist der Export für diese Datei gesperrt: Die Export-Aktionen melden für sie „HEIF plugin missing“ und überspringen sie, statt mit einem Dekodierfehler abzubrechen.
- **Test-HEIC:** `tests/data/sample.heic` (16×16, 648 Byte) enthält `Exif.Image.Copyright = "Test Copyright"` und `Exif.Image.Artist = "Tester"`. Erzeugt aus einem PNG: `sips -s format jpeg a.png --out a.jpg`, `exiv2 -M"set Exif.Image.Copyright Test Copyright" -M"set Exif.Image.Artist Tester" a.jpg`, `heif-enc -q 50 a.jpg -o sample.heic` (libheif übernimmt Exif aus dem JPEG). Tests kopieren die Datei in ein `QTemporaryDir`, nie an Ort und Stelle.

## Offene Punkte

- Keine. ADR 0004 ist angenommen; der Layer-Glob für `ImageFormats` steht seit ADR 0005 in `sdd.config.yaml`.
