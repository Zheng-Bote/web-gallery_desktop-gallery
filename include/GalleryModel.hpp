/**
 * SPDX-FileComment: Read-only gallery model with bound folder parameters
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GalleryModel.hpp
 * @brief Read-only image gallery model backed by a bound folder query.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QSqlQueryModel>
#include <QString>

/**
 * @class GalleryModel
 * @brief Read-only list of the images of one folder.
 *
 * The folder path is passed to SQLite as a bound parameter, so folder names
 * with quotes, wildcards or semicolons need no string escaping.
 */
class GalleryModel : public QSqlQueryModel {
  Q_OBJECT

public:
  /**
   * @brief Constructor.
   * @param parent The parent object.
   */
  explicit GalleryModel(QObject *parent = nullptr);

  /**
   * @brief Show the images of one folder.
   * @param folderPath Absolute, cleaned folder path.
   */
  void setFolder(const QString &folderPath);

  /**
   * @brief Show no images (no folder selected).
   */
  void clearFolder();

  /**
   * @brief Re-run the query for the current folder.
   * @return true on success, false if the query failed.
   */
  bool select();

private:
  QString m_folderPath; ///< Currently selected folder, empty for none.
};
