/**
 * SPDX-FileComment: Tests for the metadata backup store
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_metadata_backup.cpp
 * @brief Tests for backup failure handling (AC-7), round trip (AC-8), restore
 * of renames and missing files (AC-9) and pruning (AC-10). The dialog and the
 * responsiveness during backup/restore are checked manually.
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QMap>
#include <QTemporaryDir>

#include <exiv2/exiv2.hpp>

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

} // namespace

class TestMetadataBackup : public QObject {
  Q_OBJECT

private slots:
  void backupFailureSkipsFile_ac7();
  void roundTrip_ac8();
  void restoreRename_ac9();
  void restoreSkipsMissing_ac9();
  void keepsNewest20_ac10();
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

int main(int argc, char *argv[]) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName(
      "desktop-gallery-test-metadata-backup");
  TestMetadataBackup test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_metadata_backup.moc"
