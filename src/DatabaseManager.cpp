/**
 * SPDX-FileComment: Implementation of the DatabaseManager class
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file DatabaseManager.cpp
 * @brief Implementation of the DatabaseManager class.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "DatabaseManager.hpp"
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QThread>

DatabaseManager &DatabaseManager::instance() {
  static DatabaseManager _instance;
  return _instance;
}

bool DatabaseManager::init() {
  // If init() is called multiple times
  if (m_db.isOpen()) {
    return true;
  }

  m_db = QSqlDatabase::addDatabase("QSQLITE");

  // IMPORTANT: We use CacheLocation. This is the correct place for such data.
  // Path looks like e.g.:
  // Windows: C:/Users/<User>/AppData/Local/ZHENG
  // Robert/Desktop-Gallery/cache/gallery_cache.db Linux:
  // /home/<User>/.cache/Desktop-Gallery/gallery_cache.db
  QString cacheLocation =
      QStandardPaths::writableLocation(QStandardPaths::CacheLocation);

  // Create folder if it doesn't exist! (SQLite doesn't do this itself)
  QDir dir(cacheLocation);
  if (!dir.exists()) {
    if (!dir.mkpath(".")) {
      qCritical() << "FATAL: Could not create cache directory:"
                  << cacheLocation;
      return false;
    }
  }

  m_dbPath = dir.filePath("gallery_cache.db");
  qDebug() << "Database Path:" << m_dbPath;

  m_db.setDatabaseName(m_dbPath);

  if (!m_db.open()) {
    qCritical() << "DB init failed:" << m_db.lastError().text();
    qCritical() << "Path was:" << m_dbPath;
    return false;
  }

  // Performance Optimization
  QSqlQuery query;
  query.exec("PRAGMA journal_mode = WAL;");
  query.exec("PRAGMA synchronous = NORMAL;");

  // Create Table
  bool success = query.exec(R"(
        CREATE TABLE IF NOT EXISTS images (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            path TEXT UNIQUE,
            filename TEXT,
            folder_path TEXT,
            file_size INTEGER,
            
            -- Metadata Cache
            exif_datetime TEXT,
            exif_make TEXT,
            exif_model TEXT,
            
            -- For Overlay Display
            copyright TEXT,
            gps_decimal TEXT,

            -- Modification timestamp for incremental indexing
            file_mtime INTEGER DEFAULT 0
        );
    )");

  if (!success) {
    qCritical() << "Could not create table 'images':"
                << query.lastError().text();
    return false;
  }

  // Schema migration for databases created without file_mtime
  bool hasFileMtime = false;
  if (query.exec("PRAGMA table_info(images);")) {
    while (query.next()) {
      if (query.value(1).toString() == "file_mtime") {
        hasFileMtime = true;
        break;
      }
    }
  }
  if (!hasFileMtime) {
    query.exec("ALTER TABLE images ADD COLUMN file_mtime INTEGER DEFAULT 0;");
  }

  query.exec("CREATE INDEX IF NOT EXISTS idx_folder ON images(folder_path);");

  return true;
}

QSqlDatabase &DatabaseManager::getDb() { return m_db; }

QString DatabaseManager::getDatabasePath() const { return m_dbPath; }

bool DatabaseManager::runMaintenance(
    const std::function<bool(QSqlDatabase &)> &job) const {
  if (m_dbPath.isEmpty()) {
    return false;
  }

  const QString connectionName =
      QString("maintenance_%1")
          .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16);

  bool ok = false;
  {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(m_dbPath);
    if (db.open()) {
      QSqlQuery pragma(db);
      pragma.exec("PRAGMA busy_timeout = 5000;");
      ok = job(db);
      db.close();
    } else {
      qCritical() << "[DB] Maintenance connection failed:"
                  << db.lastError().text();
    }
  }
  QSqlDatabase::removeDatabase(connectionName);
  return ok;
}

bool DatabaseManager::clearDatabase() {
  return runMaintenance([](QSqlDatabase &db) {
    QSqlQuery query(db);
    if (!query.exec("DELETE FROM images;")) {
      qCritical() << "[DB] Clear failed:" << query.lastError().text();
      return false;
    }
    query.exec("DELETE FROM sqlite_sequence WHERE name = 'images';");
    // VACUUM may fail while another connection holds a read transaction;
    // the data is already deleted, so this is not treated as an error.
    if (!query.exec("VACUUM;")) {
      qWarning() << "[DB] VACUUM failed:" << query.lastError().text();
    }
    return true;
  });
}

bool DatabaseManager::updateSummary(const QString &path,
                                    const QString &copyright,
                                    const QString &gpsDecimal) {
  QSqlQuery query(m_db);
  if (!query.prepare("UPDATE images SET copyright = :cp, gps_decimal = :gps "
                     "WHERE path = :path")) {
    qWarning() << "[DB] updateSummary prepare failed:"
               << query.lastError().text();
    return false;
  }
  query.bindValue(":cp", copyright);
  query.bindValue(":gps", gpsDecimal);
  query.bindValue(":path", path);
  if (!query.exec()) {
    qWarning() << "[DB] updateSummary failed:" << query.lastError().text();
    return false;
  }
  return true;
}

bool DatabaseManager::deleteFolders(const QStringList &folderPaths) {
  return runMaintenance([&folderPaths](QSqlDatabase &db) {
    if (!db.transaction()) {
      return false;
    }
    // Subfolders are matched by the byte range ["<path>/", "<path>0"), since
    // '0' directly follows '/' in ASCII. This keeps idx_folder usable.
    QSqlQuery query(db);
    query.prepare("DELETE FROM images WHERE folder_path = ? "
                  "OR (folder_path >= ? AND folder_path < ?);");
    for (const QString &path : folderPaths) {
      const QString prefix = path.endsWith('/') ? path : path + '/';
      query.addBindValue(path);
      query.addBindValue(prefix);
      query.addBindValue(prefix.chopped(1) + '0');
      if (!query.exec()) {
        qCritical() << "[DB] Delete folder failed:" << path
                    << query.lastError().text();
        db.rollback();
        return false;
      }
    }
    return db.commit();
  });
}