/**
 * SPDX-FileComment: Shared definition of the image formats the gallery reads
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file ImageFormats.hpp
 * @brief Shared definition of the image formats the gallery reads.
 * @version 1.0.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QString>
#include <QStringList>

/**
 * @brief Readable image formats and where their metadata is written.
 *
 * Single source of truth for the indexer, the Photo wrapper and the picture
 * widget. Business logic only, no widgets.
 */
namespace ImageFormats {

/**
 * @brief Where metadata changes are stored for a format.
 */
enum class MetadataWrite {
  None,   ///< The format carries no metadata the gallery can write.
  InFile, ///< Metadata is written into the image file.
  Sidecar ///< Metadata is written to <image>.<extension>.xmp.
};

/**
 * @brief Lower-case suffixes the gallery reads: jpg jpeg png tif tiff bmp
 * heic heif.
 */
const QStringList &readableSuffixes();

/**
 * @brief Name filters for QDir/QDirIterator ("*.jpg", ...); used with
 * QDir::Files and case-insensitive matching.
 */
QStringList nameFilters();

/**
 * @brief True when the path has a readable suffix, in any case.
 */
bool isReadable(const QString &path);

/**
 * @brief True for all readable formats except bmp.
 */
bool hasMetadataRead(const QString &path);

/**
 * @brief The write mode of the path: heic/heif -> Sidecar; jpg jpeg png tif
 * tiff -> InFile; bmp and unknown suffixes -> None.
 */
MetadataWrite metadataWrite(const QString &path);

/**
 * @brief The sidecar path: the image path with ".xmp" appended.
 */
QString sidecarPath(const QString &path);

/**
 * @brief Effective modification time in seconds since the epoch.
 *
 * For sidecar formats the maximum of image and sidecar mtime, otherwise the
 * image mtime. Used by the indexer and after every metadata write so a sidecar
 * change counts as a change of the image.
 */
qint64 fileMtime(const QString &path);

/**
 * @brief True when QImageReader supports the format of the path.
 *
 * Decided by suffix and aliases (jpg -> jpeg, tif -> tiff, heif -> heic)
 * against QImageReader::supportedImageFormats(); no file I/O. A missing or
 * broken file is not a reason to report the format as unsupported.
 */
bool canDecode(const QString &path);

} // namespace ImageFormats
