/**
 * SPDX-FileComment: Tests for the navigation-persistence-and-safe-filter package
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_gallery_model.cpp
 * @brief Tests for the bound gallery filter (AC-5) and the bound summary
 * update (AC-6). AC-7 is checked by reviewing the sources.
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QListView>
#include <QPair>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

#include "DatabaseManager.hpp"
#include "GalleryModel.hpp"

namespace {
/// Insert one image row; the metadata columns stay empty.
bool insertImage(const QString &path, const QString &folderPath) {
  QSqlQuery query(DatabaseManager::instance().getDb());
  if (!query.prepare("INSERT INTO images (path, filename, folder_path, "
                     "file_size, file_mtime) "
                     "VALUES (:path, :filename, :folder, 0, 0)")) {
    qWarning() << "prepare failed:" << query.lastError().text();
    return false;
  }
  query.bindValue(":path", path);
  query.bindValue(":filename", QFileInfo(path).fileName());
  query.bindValue(":folder", folderPath);
  if (!query.exec()) {
    qWarning() << "insert failed:" << query.lastError().text();
    return false;
  }
  return true;
}
} // namespace

class TestGalleryModel : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void init();

  void setFolder_ac5_specialChars();
  void clearFolder_ac5_noRows();
  void updateSummary_ac6();
};

void TestGalleryModel::initTestCase() {
  // navigation-persistence-and-safe-filter AC-5, AC-6: DatabaseManager creates
  // its database under the cache location; test mode moves that location into
  // a test directory.
  QStandardPaths::setTestModeEnabled(true);
  QVERIFY(DatabaseManager::instance().init());
}

void TestGalleryModel::init() {
  QSqlQuery query(DatabaseManager::instance().getDb());
  QVERIFY2(query.exec("DELETE FROM images;"),
           qPrintable(query.lastError().text()));
}

void TestGalleryModel::setFolder_ac5_specialChars() {
  // navigation-persistence-and-safe-filter AC-5: folder names with ', ", %,
  // _ and ; select exactly the images of that folder. The decoy folders prove
  // that % and _ are not treated as LIKE wildcards.
  const QList<QPair<QString, QString>> folders = {
      {"/pictures/album 'single'", "/pictures/album 'single'/one.jpg"},
      {"/pictures/album \"double\"", "/pictures/album \"double\"/one.jpg"},
      {"/pictures/album 100%", "/pictures/album 100%/one.jpg"},
      {"/pictures/album_under", "/pictures/album_under/one.jpg"},
      {"/pictures/album; semicolon", "/pictures/album; semicolon/one.jpg"},
      {"/pictures/album 100X", "/pictures/album 100X/decoy.jpg"},
      {"/pictures/albumXunder", "/pictures/albumXunder/decoy.jpg"},
  };
  for (const auto &[folder, path] : folders)
    QVERIFY(insertImage(path, folder));

  GalleryModel model;
  for (const auto &[folder, path] : folders) {
    model.setFolder(folder);
    QCOMPARE(model.rowCount(), 1);
    // The column order of "SELECT *" keeps column 1 = path.
    QCOMPARE(model.index(0, 1).data().toString(), path);
  }
}

void TestGalleryModel::clearFolder_ac5_noRows() {
  // navigation-persistence-and-safe-filter AC-5: without a selected folder the
  // model shows no rows.
  QVERIFY(insertImage("/pictures/album/one.jpg", "/pictures/album"));

  GalleryModel model;
  model.setFolder("/pictures/album");
  QCOMPARE(model.rowCount(), 1);

  model.clearFolder();
  QCOMPARE(model.rowCount(), 0);

  // navigation-persistence-and-safe-filter AC-5: the empty query keeps the
  // columns of the images table, so the list view selects the filename column
  // instead of silently falling back to the id column.
  QSqlQuery columns(DatabaseManager::instance().getDb());
  QVERIFY2(columns.exec("PRAGMA table_info(images);"),
           qPrintable(columns.lastError().text()));
  int columnCount = 0;
  while (columns.next())
    ++columnCount;
  QCOMPARE(model.columnCount(), columnCount);

  QListView view;
  view.setModel(&model);
  view.setModelColumn(2);
  QCOMPARE(view.modelColumn(), 2);
}

void TestGalleryModel::updateSummary_ac6() {
  // navigation-persistence-and-safe-filter AC-6: updateSummary writes Copyright
  // and GPS with a bound UPDATE, and the gallery then shows the new values.
  const QString path = "/pictures/album/ac6.jpg";
  const QString folder = "/pictures/album";
  QVERIFY(insertImage(path, folder));

  QVERIFY(DatabaseManager::instance().updateSummary(path, "Jane Doe",
                                                   "51.0,7.0"));

  QSqlQuery query(DatabaseManager::instance().getDb());
  QVERIFY(query.prepare("SELECT copyright, gps_decimal FROM images "
                        "WHERE path = ?"));
  query.addBindValue(path);
  QVERIFY2(query.exec(), qPrintable(query.lastError().text()));
  QVERIFY(query.next());
  QCOMPARE(query.value(0).toString(), QString("Jane Doe"));
  QCOMPARE(query.value(1).toString(), QString("51.0,7.0"));

  GalleryModel model;
  model.setFolder(folder);
  QCOMPARE(model.rowCount(), 1);
  QCOMPARE(model.index(0, 8).data().toString(), QString("Jane Doe"));
  QCOMPARE(model.index(0, 9).data().toString(), QString("51.0,7.0"));
}

// navigation-persistence-and-safe-filter AC-7: no SQL expression is built from
// user data by string concatenation anymore. GalleryModel binds the folder
// path, and the sources contain no QSqlTableModel::setFilter call.
int main(int argc, char *argv[]) {
  QStandardPaths::setTestModeEnabled(true);
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-gallery-model");
  TestGalleryModel test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_gallery_model.moc"
