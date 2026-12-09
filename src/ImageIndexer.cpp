/**
 * SPDX-FileComment: Implementation of the ImageIndexer class
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file ImageIndexer.cpp
 * @brief Implementation of the ImageIndexer class.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "ImageIndexer.hpp"
#include "DatabaseManager.hpp"
#include "ImageFormats.hpp"
#include "rz_photo.hpp" // IMPORTANT: Was missing!

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QPair>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <utility>

ImageIndexer::ImageIndexer(const QString &folderPath, bool recursive,
                           const QStringList &excluded)
    : m_folderPath(QDir::cleanPath(folderPath)), m_recursive(recursive),
      m_excluded(excluded) {}

bool ImageIndexer::isExcluded(const QString &path) const {
  const QString clean = QDir::cleanPath(path);
  for (const QString &folder : m_excluded) {
    const QString cleanFolder = QDir::cleanPath(folder);
    if (clean == cleanFolder)
      return true;
    const QString prefix =
        cleanFolder.endsWith('/') ? cleanFolder : cleanFolder + '/';
    if (clean.startsWith(prefix))
      return true;
  }
  return false;
}

void ImageIndexer::run() {
  qDebug() << "[Indexer] Starting thread for:" << m_folderPath;

  QString connectionName =
      QString("indexer_%1").arg(reinterpret_cast<quintptr>(this), 0, 16);

  {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(DatabaseManager::instance().getDatabasePath());

    if (!db.open()) {
      qCritical() << "[Indexer] CRITICAL: Cannot open DB!"
                  << db.lastError().text();
      // folder-watch-and-metadata-backup: the scan queue starts the next scan
      // only after finished(), so this early exit must emit it as well.
      db = QSqlDatabase();
      QSqlDatabase::removeDatabase(connectionName);
      emit finished();
      return;
    }

    QSqlQuery pragma(db);
    pragma.exec("PRAGMA busy_timeout = 5000;");
    pragma.exec("PRAGMA synchronous = NORMAL;");

    // Load existing cached file timestamps/sizes to skip unchanged files
    QHash<QString, QPair<qint64, qint64>> cachedFiles;
    {
      QSqlQuery cacheQuery(db);
      if (cacheQuery.exec(
              "SELECT path, file_size, file_mtime FROM images")) {
        while (cacheQuery.next()) {
          cachedFiles.insert(cacheQuery.value(0).toString(),
                             qMakePair(cacheQuery.value(1).toLongLong(),
                                       cacheQuery.value(2).toLongLong()));
        }
      }
    }

    db.transaction();

    // Query extended with metadata and file_mtime columns (10 parameters)
    QSqlQuery query(db);
    query.prepare("INSERT OR REPLACE INTO images "
                  "(path, filename, folder_path, file_size, exif_datetime, "
                  "exif_make, exif_model, copyright, gps_decimal, file_mtime) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");

    // image-formats-heic AC-1, AC-2: the shared format definition replaces the
    // duplicated upper-case list; without QDir::CaseSensitive the name filters
    // match any spelling, and WebP is no longer seen by the indexer.
    const QStringList filters = ImageFormats::nameFilters();

    // folder-watch-and-metadata-backup AC-12: the iterator still enters
    // excluded folders, but their files are skipped below, so they are neither
    // indexed nor reported.
    const QDirIterator::IteratorFlags iteratorFlags =
        m_recursive ? QDirIterator::Subdirectories
                    : QDirIterator::NoIteratorFlags;
    QDirIterator it(m_folderPath, filters, QDir::Files, iteratorFlags);

    int count = 0;
    int errorCount = 0;
    bool aborted = false;
    QSet<QString> seenPaths;
    QStringList changedPaths;

    while (it.hasNext()) {
      if (m_abort.load(std::memory_order_relaxed) ||
          QThread::currentThread()->isInterruptionRequested()) {
        qDebug() << "[Indexer] Abort requested.";
        aborted = true;
        break;
      }

      it.next();
      QFileInfo fi = it.fileInfo();

      // Normalize path
      QString absPath = QDir::cleanPath(fi.absoluteFilePath());
      QString folderPath = QDir::cleanPath(fi.absolutePath());
      const qint64 fileSize = fi.size();
      qint64 fileMtime = fi.lastModified().toSecsSinceEpoch();

      // image-formats-heic AC-6: for sidecar formats a change of the sidecar
      // counts as a change of the image.
      if (ImageFormats::metadataWrite(absPath) ==
          ImageFormats::MetadataWrite::Sidecar) {
        const QFileInfo sidecar(ImageFormats::sidecarPath(absPath));
        if (sidecar.exists())
          fileMtime =
              qMax(fileMtime, sidecar.lastModified().toSecsSinceEpoch());
      }

      // folder-watch-and-metadata-backup AC-12: files below an excluded
      // folder are skipped.
      if (isExcluded(absPath)) {
        continue;
      }
      seenPaths.insert(absPath);

      if (auto cachedIt = cachedFiles.constFind(absPath);
          cachedIt != cachedFiles.cend() && cachedIt->second > 0 &&
          cachedIt->first == fileSize && cachedIt->second == fileMtime) {
        if (++count % 500 == 0) {
          emit progress(count);
        }
        continue;
      }

      // --- Read Metadata (Single-Pass) ---
      Photo p(absPath);
      const auto summary = p.readSummary();
      const QString &copyright = summary.copyright;
      const QString &gps = summary.gpsDecimal;
      QString date = ""; // Leave date empty for speed for now, or:
                         // p.getDateTime()...

      // Bindings (Observe order!). bindValue() overwrites the value of the
      // same index, so the prepared statement can be reused for every file.
      query.bindValue(0, absPath);       // 1. path
      query.bindValue(1, fi.fileName()); // 2. filename
      query.bindValue(2, folderPath);    // 3. folder_path
      query.bindValue(3, fileSize);      // 4. file_size
      query.bindValue(4, date);          // 5. exif_datetime
      query.bindValue(5, "");            // 6. exif_make
      query.bindValue(6, "");            // 7. exif_model
      query.bindValue(7, copyright);     // 8. copyright
      query.bindValue(8, gps);           // 9. gps_decimal
      query.bindValue(9, fileMtime);     // 10. file_mtime

      if (!query.exec()) {
        errorCount++;
        if (errorCount == 1) {
          qCritical() << "[Indexer] SQL INSERT ERROR:"
                      << query.lastError().text();
          // CORRECTION: Use absPath instead of absFilePath
          qCritical() << "[Indexer] At file:" << absPath;
        }
      } else {
        changedPaths.append(absPath);
      }

      // Batch Update for GUI (not too often)
      if (++count % 500 == 0) {
        emit progress(count);
      }
    }

    // folder-watch-and-metadata-backup AC-3: cancellation can arrive after the
    // last file was seen. Re-check the flag before the delete block, so an
    // aborted scan (for example from runDbMaintenance()) never confirms the
    // rows it just deleted from the database.
    if (m_abort.load(std::memory_order_relaxed) ||
        QThread::currentThread()->isInterruptionRequested()) {
      qDebug() << "[Indexer] Abort requested before the delete block.";
      aborted = true;
    }

    // folder-watch-and-metadata-backup AC-3: after a complete scan remove the
    // rows in the scan area whose file was not seen. The non-recursive area is
    // the exact folder; the recursive area is the folder plus its
    // subdirectories. substr() keeps '%' and '_' in paths literal, unlike LIKE.
    if (!aborted) {
      const QString dir = m_folderPath;
      const QString prefix = dir.endsWith('/') ? dir : dir + '/';
      QStringList missing;
      for (auto cachedIt = cachedFiles.constBegin();
           cachedIt != cachedFiles.constEnd(); ++cachedIt) {
        const QString &path = cachedIt.key();
        if (seenPaths.contains(path)) {
          continue;
        }
        // folder-watch-and-metadata-backup AC-12: a row at or below an
        // excluded folder is not part of the scan, even though it lies in the
        // scan area. "Album entfernen" already deleted the rows it owns, so the
        // remaining ones belong to a root the user opened below the exclusion.
        if (isExcluded(path)) {
          continue;
        }
        const QString folder = QDir::cleanPath(QFileInfo(path).absolutePath());
        const bool inScanArea =
            folder == dir || (m_recursive && folder.startsWith(prefix));
        if (inScanArea) {
          missing.append(path);
        }
      }
      if (!missing.isEmpty()) {
        QSqlQuery deleteQuery(db);
        deleteQuery.prepare("DELETE FROM images WHERE path = ?");
        for (const QString &path : std::as_const(missing)) {
          deleteQuery.bindValue(0, path);
          if (deleteQuery.exec()) {
            changedPaths.append(path);
          }
        }
      }
    }

    if (aborted) {
      // folder-watch-and-metadata-backup AC-3: an aborted scan discards its
      // transaction and reports no changed paths.
      db.rollback();
      qDebug() << "[Indexer] Rolled back the aborted scan.";
    } else if (!db.commit()) {
      qCritical() << "[Indexer] COMMIT FAILED:" << db.lastError().text();
    } else {
      qDebug() << "[Indexer] Commit successful. Number of files:" << count;
      emit filesChanged(changedPaths);
    }

    db.close();
  }

  QSqlDatabase::removeDatabase(connectionName);
  emit finished();
}