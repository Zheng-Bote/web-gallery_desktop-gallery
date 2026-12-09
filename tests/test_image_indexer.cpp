/**
 * SPDX-FileComment: Tests for the folder watch indexing package
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_image_indexer.cpp
 * @brief Tests for the incremental scan (AC-3) and the folder exclusions
 * (AC-12). MainWindow and the file system watcher are checked manually.
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSet>
#include <QSignalSpy>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "DatabaseManager.hpp"
#include "ImageIndexer.hpp"

namespace {
/// Write a small valid JPEG into dir/name and return its cleaned path.
bool writeJpeg(const QDir &dir, const QString &name, QString *outPath) {
  QImage image(16, 16, QImage::Format_RGB32);
  image.fill(Qt::blue);
  const QString path = QDir::cleanPath(dir.filePath(name));
  if (!image.save(path, "JPG"))
    return false;
  *outPath = path;
  return true;
}

/// All image paths currently stored in the database.
QSet<QString> indexedPaths() {
  QSet<QString> paths;
  QSqlQuery query(DatabaseManager::instance().getDb());
  if (!query.exec("SELECT path FROM images;"))
    return paths;
  while (query.next())
    paths.insert(query.value(0).toString());
  return paths;
}

/// Convert the QStringList argument of filesChanged into a set.
QSet<QString> changedSet(const QSignalSpy &spy) {
  QSet<QString> paths;
  for (const QString &path : spy.at(0).at(0).toStringList())
    paths.insert(path);
  return paths;
}
} // namespace

class TestImageIndexer : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();

  void removesMissing_ac3();
  void prefixWithPercent_ac3();
  void skipsExcluded_ac12();
};

void TestImageIndexer::initTestCase() {
  // folder-watch-and-metadata-backup AC-3, AC-12: the indexer writes through
  // DatabaseManager; test mode moves the cache location into a test directory.
  QStandardPaths::setTestModeEnabled(true);
  QVERIFY(DatabaseManager::instance().init());
}

void TestImageIndexer::init() {
  QSqlQuery query(DatabaseManager::instance().getDb());
  QVERIFY2(query.exec("DELETE FROM images;"),
           qPrintable(query.lastError().text()));
}

void TestImageIndexer::removesMissing_ac3() {
  // folder-watch-and-metadata-backup AC-3: a deleted or moved file disappears
  // from the database on the next complete scan, and filesChanged reports the
  // deleted old path and the inserted new path.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("sub"));
  QDir sub(root.filePath("sub"));

  QString keepPath;
  QString removePath;
  QString movedPath;
  QString movedToPath;
  QVERIFY(writeJpeg(root, "keep.jpg", &keepPath));
  QVERIFY(writeJpeg(root, "remove.jpg", &removePath));
  QVERIFY(writeJpeg(sub, "move.jpg", &movedPath));
  movedToPath = QDir::cleanPath(sub.filePath("moved.jpg"));

  ImageIndexer firstScan(root.path(), true);
  firstScan.run();
  QCOMPARE(indexedPaths().size(), 3);

  QVERIFY(QFile::remove(removePath));
  QVERIFY(QFile::rename(movedPath, movedToPath));

  ImageIndexer secondScan(root.path(), true);
  QSignalSpy changedSpy(&secondScan, &ImageIndexer::filesChanged);
  secondScan.run();
  QCOMPARE(changedSpy.count(), 1);
  const QSet<QString> changed = changedSet(changedSpy);
  QVERIFY(changed.contains(removePath));
  QVERIFY(changed.contains(movedPath));
  QVERIFY(changed.contains(movedToPath));

  const QSet<QString> paths = indexedPaths();
  QCOMPARE(paths.size(), 2);
  QVERIFY(paths.contains(keepPath));
  QVERIFY(paths.contains(movedToPath));
  QVERIFY(!paths.contains(removePath));
  QVERIFY(!paths.contains(movedPath));
}

void TestImageIndexer::prefixWithPercent_ac3() {
  // folder-watch-and-metadata-backup AC-3: the recursive scan area is matched
  // with substr(), so '%' and '_' in a folder name stay literal. A LIKE based
  // prefix would also match the decoy folder and delete its row.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("album 100%"));
  QVERIFY(root.mkdir("album 100X"));
  QDir percentDir(root.filePath("album 100%"));
  QDir decoyDir(root.filePath("album 100X"));

  QString percentPath;
  QString decoyPath;
  QVERIFY(writeJpeg(percentDir, "one.jpg", &percentPath));
  QVERIFY(writeJpeg(decoyDir, "one.jpg", &decoyPath));

  ImageIndexer firstScan(root.path(), true);
  firstScan.run();
  QCOMPARE(indexedPaths().size(), 2);

  QVERIFY(QFile::remove(percentPath));

  ImageIndexer secondScan(percentDir.absolutePath(), true);
  secondScan.run();

  const QSet<QString> paths = indexedPaths();
  QVERIFY(!paths.contains(percentPath));
  QVERIFY(paths.contains(decoyPath));
}

void TestImageIndexer::skipsExcluded_ac12() {
  // folder-watch-and-metadata-backup AC-12: an excluded subfolder and its
  // files are not indexed, and filesChanged does not report them.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("skip"));
  QVERIFY(root.mkdir("other"));
  QDir skipDir(root.filePath("skip"));
  QDir otherDir(root.filePath("other"));

  QString keepPath;
  QString skippedPath;
  QString otherPath;
  QVERIFY(writeJpeg(root, "keep.jpg", &keepPath));
  QVERIFY(writeJpeg(skipDir, "hidden.jpg", &skippedPath));
  QVERIFY(writeJpeg(otherDir, "shown.jpg", &otherPath));

  const QStringList excluded = {QDir::cleanPath(skipDir.absolutePath())};
  ImageIndexer scan(root.path(), true, excluded);
  QSignalSpy changedSpy(&scan, &ImageIndexer::filesChanged);
  scan.run();

  const QSet<QString> paths = indexedPaths();
  QVERIFY(paths.contains(keepPath));
  QVERIFY(paths.contains(otherPath));
  QVERIFY(!paths.contains(skippedPath));

  QCOMPARE(changedSpy.count(), 1);
  QVERIFY(!changedSet(changedSpy).contains(skippedPath));
}

int main(int argc, char *argv[]) {
  QStandardPaths::setTestModeEnabled(true);
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-image-indexer");
  TestImageIndexer test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_image_indexer.moc"
