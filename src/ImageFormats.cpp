/**
 * SPDX-FileComment: Implementation of the shared image format definition
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file ImageFormats.cpp
 * @brief Implementation of the shared image format definition.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "ImageFormats.hpp"

#include <QFileInfo>
#include <QImageReader>

namespace ImageFormats {

const QStringList &readableSuffixes() {
  static const QStringList suffixes = {"jpg",  "jpeg", "png",  "tif",
                                       "tiff", "bmp",  "heic", "heif"};
  return suffixes;
}

QStringList nameFilters() {
  QStringList filters;
  for (const QString &suffix : readableSuffixes())
    filters << QStringLiteral("*.") + suffix;
  return filters;
}

bool isReadable(const QString &path) {
  const QString suffix = QFileInfo(path).suffix().toLower();
  return readableSuffixes().contains(suffix);
}

bool hasMetadataRead(const QString &path) {
  const QString suffix = QFileInfo(path).suffix().toLower();
  return readableSuffixes().contains(suffix) && suffix != QLatin1String("bmp");
}

MetadataWrite metadataWrite(const QString &path) {
  const QString suffix = QFileInfo(path).suffix().toLower();
  if (suffix == QLatin1String("heic") || suffix == QLatin1String("heif"))
    return MetadataWrite::Sidecar;
  if (suffix == QLatin1String("jpg") || suffix == QLatin1String("jpeg") ||
      suffix == QLatin1String("png") || suffix == QLatin1String("tif") ||
      suffix == QLatin1String("tiff"))
    return MetadataWrite::InFile;
  return MetadataWrite::None;
}

QString sidecarPath(const QString &path) { return path + QStringLiteral(".xmp"); }

qint64 fileMtime(const QString &path) {
  qint64 mtime = QFileInfo(path).lastModified().toSecsSinceEpoch();
  if (metadataWrite(path) == MetadataWrite::Sidecar) {
    const QFileInfo sidecar(sidecarPath(path));
    if (sidecar.exists())
      mtime = qMax(mtime, sidecar.lastModified().toSecsSinceEpoch());
  }
  return mtime;
}

bool canDecode(const QString &path) {
  // image-formats-heic AC-3: decide by suffix without opening the file, so a
  // missing or broken file never triggers the "HEIF plugin missing" hint.
  QString suffix = QFileInfo(path).suffix().toLower();
  if (suffix == QLatin1String("jpg"))
    suffix = QStringLiteral("jpeg");
  else if (suffix == QLatin1String("tif"))
    suffix = QStringLiteral("tiff");
  if (suffix.isEmpty())
    return false;

  const QList<QByteArray> formats = QImageReader::supportedImageFormats();
  // The HEIF plugin may advertise only one of the two aliases, so either one
  // is enough for both extensions.
  if (suffix == QLatin1String("heic") || suffix == QLatin1String("heif")) {
    for (const QByteArray &format : formats) {
      const QByteArray name = format.toLower();
      if (name == "heic" || name == "heif")
        return true;
    }
    return false;
  }
  for (const QByteArray &format : formats) {
    if (format.toLower() == suffix)
      return true;
  }
  return false;
}

} // namespace ImageFormats
