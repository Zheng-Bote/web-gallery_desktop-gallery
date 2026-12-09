/**
 * SPDX-FileComment: Implementation of the GalleryModel class
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GalleryModel.cpp
 * @brief Implementation of the read-only gallery model.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "GalleryModel.hpp"
#include "DatabaseManager.hpp"

#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <utility>

GalleryModel::GalleryModel(QObject *parent) : QSqlQueryModel(parent) {}

void GalleryModel::setFolder(const QString &folderPath) {
  m_folderPath = folderPath;
  select();
}

void GalleryModel::clearFolder() {
  m_folderPath.clear();
  select();
}

bool GalleryModel::select() {
  // navigation-persistence-and-safe-filter AC-5, AC-7: the folder path is a
  // bound parameter, never part of the SQL text.
  if (m_folderPath.isEmpty()) {
    clear();
    return true;
  }

  QSqlQuery query(DatabaseManager::instance().getDb());
  if (!query.prepare("SELECT * FROM images WHERE folder_path = :folder")) {
    qWarning() << "[GalleryModel] prepare failed:" << query.lastError().text();
    clear();
    return false;
  }
  query.bindValue(":folder", m_folderPath);
  if (!query.exec()) {
    qWarning() << "[GalleryModel] select failed:" << query.lastError().text();
    clear();
    return false;
  }
  setQuery(std::move(query));
  return true;
}
