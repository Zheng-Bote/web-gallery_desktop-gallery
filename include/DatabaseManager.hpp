/**
 * SPDX-FileComment: Singleton class to manage the SQLite database connection
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file DatabaseManager.hpp
 * @brief Singleton class to manage the SQLite database connection.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString> // Important
#include <QStringList>
#include <functional>

/**
 * @class DatabaseManager
 * @brief Singleton class to manage the SQLite database connection.
 *
 * This class handles the initialization, access, and clean-up of the
 * database connection used throughout the application.
 */
class DatabaseManager {
public:
  /**
   * @brief Get the singleton instance of the DatabaseManager.
   * @return Reference to the singleton instance.
   */
  static DatabaseManager &instance();

  /**
   * @brief Initialize the database connection.
   * @return true if initialization was successful, false otherwise.
   */
  bool init();

  /**
   * @brief Get the current database connection.
   * @return Reference to the QSqlDatabase object.
   */
  QSqlDatabase &getDb();

  /**
   * @brief Get the file path of the database.
   * @return The absolute path to the database file.
   */
  QString getDatabasePath() const;

  /**
   * @brief Clear all data from the database.
   *
   * Deletes every image entry, resets the AUTOINCREMENT sequence and compacts
   * the database file via VACUUM. Uses a dedicated connection, so it may be
   * called from a worker thread.
   *
   * CAUTION: This operation is irreversible.
   * @return true on success, false otherwise.
   */
  bool clearDatabase();

  /**
   * @brief Delete all image entries of the given folders and their subfolders.
   *
   * Only database entries are removed; files on disk are not touched. Uses a
   * dedicated connection, so it may be called from a worker thread.
   *
   * @param folderPaths Absolute, cleaned folder paths.
   * @return true on success, false otherwise.
   */
  bool deleteFolders(const QStringList &folderPaths);

  /**
   * @brief Update the cached copyright and GPS summary of one image.
   *
   * Uses a prepared UPDATE with bound parameters on the GUI thread
   * connection.
   *
   * @param path Absolute path of the image.
   * @param copyright New copyright value.
   * @param gpsDecimal New decimal GPS value.
   * @return true on success, false otherwise.
   */
  bool updateSummary(const QString &path, const QString &copyright,
                     const QString &gpsDecimal);

private:
  DatabaseManager() = default;
  ~DatabaseManager() = default;

  /**
   * @brief Run a maintenance job on a dedicated, thread-local connection.
   * @param job Callback receiving the opened connection.
   * @return The job's result, or false if the connection could not be opened.
   */
  bool runMaintenance(const std::function<bool(QSqlDatabase &)> &job) const;

  QString m_dbPath;  ///< Internal storage for the database path
  QSqlDatabase m_db; ///< The Qt SQL database object
};