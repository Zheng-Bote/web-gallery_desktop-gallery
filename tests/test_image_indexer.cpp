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
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSet>
#include <QSignalSpy>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "DatabaseManager.hpp"
#include "ImageFormats.hpp"
#include "ImageIndexer.hpp"
#include "rz_photo.hpp"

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

/// The stored file_mtime of a path, or -1 when it is not indexed.
qint64 indexedMtime(const QString &path) {
  QSqlQuery query(DatabaseManager::instance().getDb());
  query.prepare("SELECT file_mtime FROM images WHERE path = ?;");
  query.bindValue(0, path);
  if (query.exec() && query.next())
    return query.value(0).toLongLong();
  return -1;
}
} // namespace

class TestImageIndexer : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();

  void removesMissing_ac3();
  void prefixWithPercent_ac3();
  void prefixWithUnderscore_ac3();
  void nonRecursiveKeepsSubfolders_ac3();
  void cancelledScanDeletesNothing_ac3();
  void skipsExcluded_ac12();
  void excludedPrefixCollision_ac12();
  void excludedAreaNotDeleted_ac12();

  void dropsWebp_ac2();
  void mixedCase_ac1();
  void sidecarChange_ac6();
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

void TestImageIndexer::prefixWithUnderscore_ac3() {
  // folder-watch-and-metadata-backup AC-3: '_' in a folder name stays literal
  // in the scan area, so a scan of "album_1" does not touch "albumX1".
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("album_1"));
  QVERIFY(root.mkdir("albumX1"));
  QDir underscoreDir(root.filePath("album_1"));
  QDir decoyDir(root.filePath("albumX1"));

  QString underscorePath;
  QString decoyPath;
  QVERIFY(writeJpeg(underscoreDir, "one.jpg", &underscorePath));
  QVERIFY(writeJpeg(decoyDir, "one.jpg", &decoyPath));

  ImageIndexer firstScan(root.path(), true);
  firstScan.run();
  QCOMPARE(indexedPaths().size(), 2);

  QVERIFY(QFile::remove(underscorePath));

  ImageIndexer secondScan(underscoreDir.absolutePath(), true);
  secondScan.run();

  const QSet<QString> paths = indexedPaths();
  QVERIFY(!paths.contains(underscorePath));
  QVERIFY(paths.contains(decoyPath));
}

void TestImageIndexer::nonRecursiveKeepsSubfolders_ac3() {
  // folder-watch-and-metadata-backup AC-3: a non-recursive scan only owns the
  // rows whose folder_path is the scanned folder. A vanished file in a
  // subfolder stays untouched until that subfolder is scanned.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("sub"));
  QDir sub(root.filePath("sub"));

  QString rootPath;
  QString subPath;
  QVERIFY(writeJpeg(root, "top.jpg", &rootPath));
  QVERIFY(writeJpeg(sub, "deep.jpg", &subPath));

  ImageIndexer recursiveScan(root.path(), true);
  recursiveScan.run();
  QCOMPARE(indexedPaths().size(), 2);

  QVERIFY(QFile::remove(subPath));

  ImageIndexer plainScan(root.path(), false);
  QSignalSpy changedSpy(&plainScan, &ImageIndexer::filesChanged);
  plainScan.run();

  QCOMPARE(changedSpy.count(), 1);
  QVERIFY(!changedSet(changedSpy).contains(subPath));
  const QSet<QString> paths = indexedPaths();
  QCOMPARE(paths.size(), 2);
  QVERIFY(paths.contains(rootPath));
  QVERIFY(paths.contains(subPath));
}

void TestImageIndexer::cancelledScanDeletesNothing_ac3() {
  // folder-watch-and-metadata-backup AC-3: a cancelled scan rolls its
  // transaction back, so it deletes neither the vanished file nor anything
  // else and reports no changed paths.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());

  QString keepPath;
  QString gonePath;
  QVERIFY(writeJpeg(root, "keep.jpg", &keepPath));
  QVERIFY(writeJpeg(root, "gone.jpg", &gonePath));

  ImageIndexer firstScan(root.path(), true);
  firstScan.run();
  QCOMPARE(indexedPaths().size(), 2);

  QVERIFY(QFile::remove(gonePath));

  ImageIndexer cancelledScan(root.path(), true);
  QSignalSpy changedSpy(&cancelledScan, &ImageIndexer::filesChanged);
  QSignalSpy finishedSpy(&cancelledScan, &ImageIndexer::finished);
  cancelledScan.cancel();
  cancelledScan.run();

  QCOMPARE(changedSpy.count(), 0);
  QCOMPARE(finishedSpy.count(), 1);
  const QSet<QString> paths = indexedPaths();
  QCOMPARE(paths.size(), 2);
  QVERIFY(paths.contains(keepPath));
  QVERIFY(paths.contains(gonePath));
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

void TestImageIndexer::excludedPrefixCollision_ac12() {
  // folder-watch-and-metadata-backup AC-12: "/skip" does not exclude "/skip2";
  // the folder comparison uses an appended '/'.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("skip"));
  QVERIFY(root.mkdir("skip2"));
  QDir skipDir(root.filePath("skip"));
  QDir skip2Dir(root.filePath("skip2"));

  QString skippedPath;
  QString keptPath;
  QVERIFY(writeJpeg(skipDir, "hidden.jpg", &skippedPath));
  QVERIFY(writeJpeg(skip2Dir, "shown.jpg", &keptPath));

  const QStringList excluded = {QDir::cleanPath(skipDir.absolutePath())};
  ImageIndexer scan(root.path(), true, excluded);
  scan.run();

  const QSet<QString> paths = indexedPaths();
  QVERIFY(!paths.contains(skippedPath));
  QVERIFY(paths.contains(keptPath));
}

void TestImageIndexer::excludedAreaNotDeleted_ac12() {
  // folder-watch-and-metadata-backup AC-12: deletion spares excluded areas.
  // Rows below an exclusion belong to a root the user opened there (here
  // root/skip/sub); a recursive scan of root with root/skip excluded keeps
  // them, because the parent must not delete rows it never scans.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  QVERIFY(root.mkdir("skip"));
  QVERIFY(root.mkdir("skip/sub"));
  QDir subDir(root.filePath("skip/sub"));

  QString rootPath;
  QString nestedPath;
  QVERIFY(writeJpeg(root, "keep.jpg", &rootPath));
  QVERIFY(writeJpeg(subDir, "deep.jpg", &nestedPath));

  // As if the user opened root/skip/sub as its own root.
  ImageIndexer subScan(subDir.absolutePath(), true);
  subScan.run();
  QVERIFY(indexedPaths().contains(nestedPath));

  const QStringList excluded = {QDir::cleanPath(root.filePath("skip"))};
  ImageIndexer scan(root.path(), true, excluded);
  QSignalSpy changedSpy(&scan, &ImageIndexer::filesChanged);
  scan.run();

  const QSet<QString> paths = indexedPaths();
  QCOMPARE(paths.size(), 2);
  QVERIFY(paths.contains(rootPath));
  QVERIFY(paths.contains(nestedPath));
  QCOMPARE(changedSpy.count(), 1);
  QVERIFY(!changedSet(changedSpy).contains(nestedPath));
}

void TestImageIndexer::dropsWebp_ac2() {
  // image-formats-heic AC-2: a WebP row from an older scan is not seen by the
  // new filters and is removed by the delete pass of the complete scan.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  const QString webp = QDir::cleanPath(root.filePath("old.webp"));
  QFile file(webp);
  QVERIFY(file.open(QIODevice::WriteOnly));
  const QByteArray payload("not an image");
  QCOMPARE(file.write(payload), payload.size());
  file.close();

  // Simulate the row that the previous version stored for the WebP file.
  QSqlQuery insert(DatabaseManager::instance().getDb());
  QVERIFY(insert.prepare("INSERT INTO images "
                         "(path, filename, folder_path, file_size, file_mtime) "
                         "VALUES (?, ?, ?, ?, ?);"));
  insert.bindValue(0, webp);
  insert.bindValue(1, QStringLiteral("old.webp"));
  insert.bindValue(2, QDir::cleanPath(root.absolutePath()));
  insert.bindValue(3, payload.size());
  insert.bindValue(4, QFileInfo(webp).lastModified().toSecsSinceEpoch());
  QVERIFY2(insert.exec(), qPrintable(insert.lastError().text()));
  QVERIFY(indexedPaths().contains(webp));

  ImageIndexer scan(root.path(), true);
  QSignalSpy changedSpy(&scan, &ImageIndexer::filesChanged);
  scan.run();

  QCOMPARE(changedSpy.count(), 1);
  QVERIFY(changedSet(changedSpy).contains(webp));
  QVERIFY(!indexedPaths().contains(webp));
}

void TestImageIndexer::mixedCase_ac1() {
  // image-formats-heic AC-1: the eight suffixes are indexed regardless of case
  // (IMG.HEIC, a.Tif); WebP and GIF are not indexed.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  const QString source = QStringLiteral(TEST_DATA_DIR "/sample.heic");
  const QString heic = QDir::cleanPath(root.filePath("IMG.HEIC"));
  QVERIFY(QFile::copy(source, heic));
  QString tif;
  QVERIFY(writeJpeg(root, "a.Tif", &tif));

  for (const QString &name :
       {QStringLiteral("old.webp"), QStringLiteral("anim.gif")}) {
    QFile file(QDir::cleanPath(root.filePath(name)));
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray payload("not an image");
    QCOMPARE(file.write(payload), payload.size());
  }

  ImageIndexer scan(root.path(), true);
  scan.run();

  const QSet<QString> paths = indexedPaths();
  QCOMPARE(paths.size(), 2);
  QVERIFY(paths.contains(heic));
  QVERIFY(paths.contains(tif));
  QVERIFY(!paths.contains(QDir::cleanPath(root.filePath("old.webp"))));
  QVERIFY(!paths.contains(QDir::cleanPath(root.filePath("anim.gif"))));
}

void TestImageIndexer::sidecarChange_ac6() {
  // image-formats-heic AC-6: when only the sidecar changes, the incremental
  // scan sees the image as changed because file_mtime is the maximum of image
  // and sidecar.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  QDir root(temp.path());
  const QString source = QStringLiteral(TEST_DATA_DIR "/sample.heic");
  const QString heic = QDir::cleanPath(root.filePath("sample.heic"));
  QVERIFY(QFile::copy(source, heic));

  ImageIndexer firstScan(root.path(), true);
  firstScan.run();
  QVERIFY(indexedPaths().contains(heic));
  const qint64 imageMtime = QFileInfo(heic).lastModified().toSecsSinceEpoch();
  QCOMPARE(indexedMtime(heic), imageMtime);

  Photo writer(heic);
  QVERIFY(writer.writeXmp(QStringLiteral("Xmp.dc.title"),
                          QStringLiteral("Sidecar Title")));
  const QString sidecar = ImageFormats::sidecarPath(heic);
  QVERIFY(QFile::exists(sidecar));
  const QDateTime sidecarTime = QDateTime::fromSecsSinceEpoch(imageMtime + 120);
  QFile sidecarFile(sidecar);
  QVERIFY(sidecarFile.open(QIODevice::ReadWrite));
  QVERIFY(sidecarFile.setFileTime(sidecarTime,
                                  QFileDevice::FileModificationTime));
  sidecarFile.close();

  ImageIndexer secondScan(root.path(), true);
  QSignalSpy changedSpy(&secondScan, &ImageIndexer::filesChanged);
  secondScan.run();

  QCOMPARE(changedSpy.count(), 1);
  QVERIFY(changedSet(changedSpy).contains(heic));
  QCOMPARE(indexedMtime(heic), sidecarTime.toSecsSinceEpoch());
  // The .xmp file itself is not an image and must not be indexed.
  QVERIFY(!indexedPaths().contains(sidecar));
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
