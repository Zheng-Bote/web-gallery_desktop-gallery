/**
 * SPDX-FileComment: Tests for the metadata backup store
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_metadata_backup.cpp
 * @brief Tests for backup failure handling (AC-7), round trip (AC-8), restore
 * of renames and missing files (AC-9), pruning (AC-10) and the HEIC sidecar
 * backup (image-formats-heic AC-8). The dialog and the responsiveness during
 * backup/restore are checked manually.
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QMap>
#include <QTemporaryDir>

#include <exiv2/exiv2.hpp>

#include "ImageFormats.hpp"
#include "MetadataBackup.hpp"

namespace {

struct Blocks {
  QMap<QString, QString> exif;
  QMap<QString, QString> iptc;
  QMap<QString, QString> xmp;
};

/// Write a small valid JPEG and return whether it succeeded.
bool writeJpeg(const QString &path) {
  QImage image(16, 16, QImage::Format_RGB32);
  image.fill(Qt::red);
  return image.save(path, "JPG");
}

/// Copy tests/data/sample.heic into the temporary directory. The fixture
/// itself is never modified.
QString copySampleHeic(const QTemporaryDir &temp) {
  const QString source = QStringLiteral(TEST_DATA_DIR "/sample.heic");
  const QString target = QDir::cleanPath(QDir(temp.path()).filePath(
      QStringLiteral("sample.heic")));
  if (!QFile::copy(source, target))
    return QString();
  return target;
}

/// SHA-256 of the whole file as hex.
QByteArray fileHash(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return QByteArray();
  QCryptographicHash hash(QCryptographicHash::Sha256);
  hash.addData(&file);
  return hash.result().toHex();
}

/// Write a single XMP value into the sidecar of @p imagePath, as another tool
/// would (no Photo, no overlay).
bool writeRawSidecar(const QString &imagePath, const QString &key,
                     const QString &value) {
  try {
    auto sidecar = Exiv2::ImageFactory::create(
        Exiv2::ImageType::xmp,
        ImageFormats::sidecarPath(imagePath).toStdString());
    Exiv2::XmpData xmpData;
    xmpData[key.toStdString()] = value.toStdString();
    sidecar->setXmpData(xmpData);
    sidecar->writeMetadata();
    return true;
  } catch (const Exiv2::Error &) {
    return false;
  }
}

/// Read a raw XMP value from a file (image or sidecar).
QString rawXmpValue(const QString &path, const QString &key) {
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    const Exiv2::XmpData &xmpData = image->xmpData();
    if (auto it = xmpData.findKey(Exiv2::XmpKey(key.toStdString()));
        it != xmpData.end())
      return QString::fromStdString(it->toString());
  } catch (const Exiv2::Error &) {
  }
  return QString();
}

/// Replace the three test tags with the given values.
bool writeTags(const QString &path, const QString &artist,
               const QString &caption, const QString &title) {
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    image->exifData()["Exif.Image.Artist"] = artist.toStdString();
    image->iptcData()["Iptc.Application2.Caption"] = caption.toStdString();
    image->xmpData()["Xmp.dc.title"] = title.toStdString();
    image->writeMetadata();
    return true;
  } catch (const Exiv2::Error &) {
    return false;
  }
}

/// Read the Exif, IPTC and XMP blocks into comparable maps.
Blocks readBlocks(const QString &path) {
  Blocks blocks;
  auto image = Exiv2::ImageFactory::open(path.toStdString());
  image->readMetadata();
  for (const auto &entry : image->exifData()) {
    blocks.exif.insert(QString::fromStdString(entry.key()),
                       QString::fromStdString(entry.toString()));
  }
  for (const auto &entry : image->iptcData()) {
    blocks.iptc.insert(QString::fromStdString(entry.key()),
                       QString::fromStdString(entry.toString()));
  }
  for (const auto &entry : image->xmpData()) {
    blocks.xmp.insert(QString::fromStdString(entry.key()),
                      QString::fromStdString(entry.toString()));
  }
  return blocks;
}

/// Add one Exif tag that was not part of the backup.
bool addTag(const QString &path, const QString &key, const QString &value) {
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    image->exifData()[key.toStdString()] = value.toStdString();
    image->writeMetadata();
    return true;
  } catch (const Exiv2::Error &) {
    return false;
  }
}

} // namespace

class TestMetadataBackup : public QObject {
  Q_OBJECT

private slots:
  void backupFailureSkipsFile_ac7();
  void roundTrip_ac8();
  void roundTripRemovesAddedTag_ac8();
  void heicSidecarRoundTrip_ac8();
  void heicNoSidecarRestore_ac8();
  void heicRenameRestore_ac8();
  void heicMissingFile_ac8();
  void restoreRename_ac9();
  void restoreRenameCollision_ac9();
  void restoreSkipsMissing_ac9();
  void truncatedManifestLine_ac9();
  void restoreMissingManifest_ac9();
  void keepsNewest20_ac10();
  void mixedOpsSameSecond_ac10();
};

void TestMetadataBackup::backupFailureSkipsFile_ac7() {
  // folder-watch-and-metadata-backup AC-7: a file whose backup fails is not
  // added to the manifest, so the caller can skip it unchanged.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  const QString missing =
      QDir::cleanPath(QDir(temp.path()).filePath("missing.jpg"));
  QVERIFY(!result->backupMetadata(missing));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  QCOMPARE(backups.first().files, 0);
}

void TestMetadataBackup::roundTrip_ac8() {
  // folder-watch-and-metadata-backup AC-8: after restoring, every Exif, IPTC
  // and XMP entry has the same key and value as before the change.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString imagePath =
      QDir::cleanPath(QDir(temp.path()).filePath("photo.jpg"));
  QVERIFY(writeJpeg(imagePath));
  QVERIFY(writeTags(imagePath, QStringLiteral("Original Artist"),
                    QStringLiteral("Original Caption"),
                    QStringLiteral("Original Title")));
  const Blocks before = readBlocks(imagePath);

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(imagePath));

  QVERIFY(writeTags(imagePath, QStringLiteral("Changed Artist"),
                    QStringLiteral("Changed Caption"),
                    QStringLiteral("Changed Title")));
  QVERIFY(readBlocks(imagePath).exif.value(QStringLiteral("Exif.Image.Artist")) ==
          QStringLiteral("Changed Artist"));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.changedPaths.contains(imagePath));

  const Blocks after = readBlocks(imagePath);
  QCOMPARE(after.exif, before.exif);
  QCOMPARE(after.iptc, before.iptc);
  QCOMPARE(after.xmp, before.xmp);
}

void TestMetadataBackup::roundTripRemovesAddedTag_ac8() {
  // folder-watch-and-metadata-backup AC-8: a tag added after the backup is not
  // part of the restore and disappears, so the file matches the state before
  // the operation.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString imagePath =
      QDir::cleanPath(QDir(temp.path()).filePath("photo.jpg"));
  QVERIFY(writeJpeg(imagePath));
  QVERIFY(writeTags(imagePath, QStringLiteral("Original Artist"),
                    QStringLiteral("Original Caption"),
                    QStringLiteral("Original Title")));
  const Blocks before = readBlocks(imagePath);

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(imagePath));

  const QString addedKey = QStringLiteral("Exif.Image.Copyright");
  QVERIFY(addTag(imagePath, addedKey, QStringLiteral("Added later")));
  QVERIFY(readBlocks(imagePath).exif.contains(addedKey));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.error.isEmpty());

  const Blocks after = readBlocks(imagePath);
  QCOMPARE(after.exif, before.exif);
  QVERIFY(!after.exif.contains(addedKey));
}

void TestMetadataBackup::heicSidecarRoundTrip_ac8() {
  // image-formats-heic AC-8: a HEIC sidecar is backed up as NNNNNN.xmp and
  // restored byte for byte; the HEIC file itself never changes.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QString sidecar = ImageFormats::sidecarPath(heic);
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.xmp.Rating"),
                          QStringLiteral("3")));
  QVERIFY(QFile::exists(sidecar));
  const QByteArray heicBefore = fileHash(heic);
  const QByteArray sidecarBefore = fileHash(sidecar);

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(heic));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  // countManifestEntries() counts sidecar entries as well.
  QCOMPARE(backups.first().files, 1);

  const QString dir = backups.first().dir;
  const QString stored = QDir(dir).filePath(QStringLiteral("000001.xmp"));
  QVERIFY(QFile::exists(stored));
  QCOMPARE(rawXmpValue(stored, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("3"));

  // The operation replaces the sidecar.
  QVERIFY(QFile::remove(sidecar));
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.xmp.Rating"),
                          QStringLiteral("5")));
  QCOMPARE(rawXmpValue(sidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("5"));

  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.error.isEmpty());
  QCOMPARE(rawXmpValue(sidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("3"));
  QCOMPARE(fileHash(sidecar), sidecarBefore);
  QCOMPARE(fileHash(heic), heicBefore);
}

void TestMetadataBackup::heicNoSidecarRestore_ac8() {
  // image-formats-heic AC-8: when no sidecar existed, the manifest records
  // null and the restore deletes the sidecar that the operation created. The
  // HEIC file itself never changes.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QString sidecar = ImageFormats::sidecarPath(heic);
  QVERIFY(!QFile::exists(sidecar));
  const QByteArray heicBefore = fileHash(heic);

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(heic));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  QCOMPARE(backups.first().files, 1);

  const QString dir = backups.first().dir;
  QVERIFY(QDir(dir).entryList(QStringList() << QStringLiteral("*.xmp"),
                             QDir::Files)
              .isEmpty());

  QFile manifest(QDir(dir).filePath(QStringLiteral("manifest.jsonl")));
  QVERIFY(manifest.open(QIODevice::ReadOnly | QIODevice::Text));
  const QByteArray manifestData = manifest.readAll();
  QVERIFY(manifestData.contains("\"sidecar\":null"));

  // The operation creates a sidecar.
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.xmp.Rating"),
                          QStringLiteral("5")));
  QVERIFY(QFile::exists(sidecar));

  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.error.isEmpty());
  QVERIFY(!QFile::exists(sidecar));
  QCOMPARE(fileHash(heic), heicBefore);
}

void TestMetadataBackup::heicRenameRestore_ac8() {
  // image-formats-heic AC-8: restoring a rename moves the HEIC sidecar back
  // together with the image.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString copied = copySampleHeic(temp);
  QVERIFY(!copied.isEmpty());
  const QString oldPath =
      QDir::cleanPath(QDir(temp.path()).filePath(QStringLiteral("old.heic")));
  QVERIFY(QFile::rename(copied, oldPath));
  const QString oldSidecar = ImageFormats::sidecarPath(oldPath);
  QVERIFY(writeRawSidecar(oldPath, QStringLiteral("Xmp.xmp.Rating"),
                          QStringLiteral("3")));
  QVERIFY(QFile::exists(oldSidecar));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::Rename, root);
  QVERIFY(result.has_value());

  const QString newPath =
      QDir::cleanPath(QDir(temp.path()).filePath(QStringLiteral("new.heic")));
  const QString newSidecar = ImageFormats::sidecarPath(newPath);
  QVERIFY(QFile::rename(oldPath, newPath));
  QVERIFY(QFile::rename(oldSidecar, newSidecar));
  QVERIFY(result->recordRename(oldPath, newPath));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.error.isEmpty());

  QVERIFY(QFile::exists(oldPath));
  QVERIFY(QFile::exists(oldSidecar));
  QVERIFY(!QFile::exists(newPath));
  QVERIFY(!QFile::exists(newSidecar));
  QCOMPARE(rawXmpValue(oldSidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("3"));
}

void TestMetadataBackup::heicMissingFile_ac8() {
  // image-formats-heic AC-8: backupMetadata fails for a missing HEIC/HEIF file,
  // even when an orphan sidecar exists, and writes no manifest entry.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString missing =
      QDir::cleanPath(QDir(temp.path()).filePath(QStringLiteral("missing.heic")));
  QVERIFY(writeRawSidecar(missing, QStringLiteral("Xmp.xmp.Rating"),
                          QStringLiteral("5")));
  QVERIFY(QFile::exists(ImageFormats::sidecarPath(missing)));
  QVERIFY(!QFile::exists(missing));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(!result->backupMetadata(missing));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  QCOMPARE(backups.first().files, 0);
}

void TestMetadataBackup::restoreRename_ac9() {
  // folder-watch-and-metadata-backup AC-9: a recorded rename is reverted when
  // the new file exists and the old name is free.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString oldPath =
      QDir::cleanPath(QDir(temp.path()).filePath("old.jpg"));
  const QString newPath =
      QDir::cleanPath(QDir(temp.path()).filePath("new.jpg"));
  QVERIFY(writeJpeg(oldPath));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::Rename, root);
  QVERIFY(result.has_value());
  QVERIFY(QFile::rename(oldPath, newPath));
  QVERIFY(result->recordRename(oldPath, newPath));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  QCOMPARE(backups.first().files, 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);

  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.changedPaths.contains(oldPath));
  QVERIFY(restored.changedPaths.contains(newPath));
  QVERIFY(QFile::exists(oldPath));
  QVERIFY(!QFile::exists(newPath));
}

void TestMetadataBackup::restoreRenameCollision_ac9() {
  // folder-watch-and-metadata-backup AC-9: a rename is not reverted when the
  // old name is taken; the file is reported as skipped and nothing is
  // overwritten.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString oldPath =
      QDir::cleanPath(QDir(temp.path()).filePath("old.jpg"));
  const QString newPath =
      QDir::cleanPath(QDir(temp.path()).filePath("new.jpg"));
  QVERIFY(writeJpeg(oldPath));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::Rename, root);
  QVERIFY(result.has_value());
  QVERIFY(QFile::rename(oldPath, newPath));
  QVERIFY(result->recordRename(oldPath, newPath));

  // Another file occupies the old name before the restore.
  QVERIFY(writeJpeg(oldPath));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);

  QCOMPARE(restored.restored, 0);
  QVERIFY(restored.skipped.contains(newPath));
  QVERIFY(restored.changedPaths.isEmpty());
  QVERIFY(QFile::exists(oldPath));
  QVERIFY(QFile::exists(newPath));
}

void TestMetadataBackup::restoreSkipsMissing_ac9() {
  // folder-watch-and-metadata-backup AC-9: a file that vanished between backup
  // and restore is reported as skipped instead of aborting the restore.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString imagePath =
      QDir::cleanPath(QDir(temp.path()).filePath("gone.jpg"));
  QVERIFY(writeJpeg(imagePath));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultGps,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(imagePath));
  QVERIFY(QFile::remove(imagePath));

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(backups.first().dir);

  QCOMPARE(restored.restored, 0);
  QVERIFY(restored.skipped.contains(imagePath));
}

void TestMetadataBackup::truncatedManifestLine_ac9() {
  // folder-watch-and-metadata-backup AC-9: a truncated line (for example from
  // a crash) is not a manifest entry and does not break the restore.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");
  const QString imagePath =
      QDir::cleanPath(QDir(temp.path()).filePath("photo.jpg"));
  QVERIFY(writeJpeg(imagePath));

  auto result = MetadataBackup::begin(MetadataBackup::Operation::DefaultGps,
                                      root);
  QVERIFY(result.has_value());
  QVERIFY(result->backupMetadata(imagePath));

  const QString dir = MetadataBackup::list(root).constFirst().dir;
  QFile manifest(QDir(dir).filePath("manifest.jsonl"));
  QVERIFY(manifest.open(QIODevice::Append | QIODevice::WriteOnly));
  const QByteArray truncated("{\"file\": \"broken.jpg\", \"exv\":");
  QCOMPARE(manifest.write(truncated), truncated.size());
  manifest.close();

  QCOMPARE(MetadataBackup::list(root).constFirst().files, 1);
  const MetadataBackup::RestoreResult restored =
      MetadataBackup::restore(dir);
  QCOMPARE(restored.restored, 1);
  QVERIFY(restored.skipped.isEmpty());
  QVERIFY(restored.error.isEmpty());
}

void TestMetadataBackup::restoreMissingManifest_ac9() {
  // folder-watch-and-metadata-backup AC-9: a directory without manifest.jsonl
  // is reported as an error instead of silently restoring nothing.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString dir = QDir(temp.path()).filePath("empty-backup");
  QVERIFY(QDir().mkpath(dir));

  const MetadataBackup::RestoreResult restored = MetadataBackup::restore(dir);
  QCOMPARE(restored.restored, 0);
  QVERIFY(!restored.error.isEmpty());
}

void TestMetadataBackup::keepsNewest20_ac10() {
  // folder-watch-and-metadata-backup AC-10: starting a new operation deletes
  // all but the 20 newest operations.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");

  QString firstDir;
  for (int i = 0; i < 25; ++i) {
    auto result = MetadataBackup::begin(MetadataBackup::Operation::Rename,
                                        root);
    QVERIFY(result.has_value());
    if (i == 0)
      firstDir = MetadataBackup::list(root).constFirst().dir;
    // The operation that was just created must never be the pruned one, even
    // when many operations share the same second.
    QVERIFY(QDir(MetadataBackup::list(root).constFirst().dir).exists());
  }

  QCOMPARE(MetadataBackup::list(root).size(), 20);
  QVERIFY(!QDir(firstDir).exists());
}

void TestMetadataBackup::mixedOpsSameSecond_ac10() {
  // folder-watch-and-metadata-backup AC-10: the suffix is assigned across all
  // operations of the same second, so pruning keeps the directory that was
  // just created even when the operations differ.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString root = QDir(temp.path()).filePath("backups");

  auto first = MetadataBackup::begin(MetadataBackup::Operation::DefaultAll,
                                     root, 2);
  QVERIFY(first.has_value());
  auto second =
      MetadataBackup::begin(MetadataBackup::Operation::Rename, root, 2);
  QVERIFY(second.has_value());
  auto third =
      MetadataBackup::begin(MetadataBackup::Operation::DefaultGps, root, 2);
  QVERIFY(third.has_value());

  const QList<MetadataBackup::Info> backups = MetadataBackup::list(root);
  QCOMPARE(backups.size(), 2);
  QCOMPARE(backups.at(0).op, MetadataBackup::Operation::DefaultGps);
  QVERIFY(QDir(backups.at(0).dir).exists());
  QCOMPARE(backups.at(1).op, MetadataBackup::Operation::Rename);
}

int main(int argc, char *argv[]) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName(
      "desktop-gallery-test-metadata-backup");
  TestMetadataBackup test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_metadata_backup.moc"
