/**
 * SPDX-FileComment: Wrapper class for Exiv2 and Image Operations
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file rz_photo.hpp
 * @brief Wrapper class for Exiv2 and Image Operations.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QList>
#include <QString>
#include <QStringList>
#include <exiv2/exiv2.hpp>
#include <tuple>

#include "rz_metadata.hpp"

struct ImageConvertStruct {
  QString fileName{""};
  QString fileBasename{""};
  QString fileSuffix{""};
  QString fileAbsolutePath{""};
  QString newFolder{"WebP"};
  QString newSuffix{"webp"};
  QList<int> webpSizes = {480, 680, 800, 1024, 1280};
};

/**
 * @class Photo
 * @brief Main class for image manipulation and metadata handling.
 *
 * Provides an interface to read/write EXIF/IPTC/XMP metadata using libexiv2,
 * as well as utilities for image conversion (WebP), rotation, and renaming.
 */
class Photo {
public:
  // --- CENTRAL DEFINITIONS ---
  inline static const QStringList allSupportedTypes = {
      "jpg", "jpeg", "png", "webp", "tiff", "tif", "bmp"};

  inline static const QStringList metaSupportedTypes = {"jpg",  "jpeg", "png",
                                                        "webp", "tiff", "tif"};

  Photo();
  explicit Photo(const QString &imageInput);
  ~Photo();

  // --- Core Functions ---
  void readExif();

  const bool convertImage(const int &targetSize, const int &quality = 75);
  const bool convertImages(const int &quality = 75);
  const bool convertImageAvif(const int &targetSize, const int &quality = 75);
  const bool convertImagesAvif(const int &quality = 75);
  bool rotateImage(const int &turn);
  const std::tuple<bool, QString> renameImageToTimestamp();

  // --- Metadata Operations ---
  bool writeXmp(const QString &key, const QString &value);
  bool writeExif(const QString &key, const QString &value);
  bool writeIptc(const QString &key, const QString &value);

  // NEW: Bulk Write Support
  /**
   * @brief Write EXIF, IPTC and XMP values in one pass.
   * @param metaData Values to write; empty values are skipped.
   * @param removeKeys Keys (Exif./Iptc./Xmp.) removed before writing.
   * @return true on success.
   */
  bool writeAllMetadata(const RzMetadata::DefaultMetaStruct &metaData,
                        const QStringList &removeKeys = {});
  QString getRawTagValue(const QString &key);

  QString getCopyright();
  bool writeToAllCopyrightOwner(const QString &owner);

  struct BasicSummary {
    QString copyright;
    QString gpsDecimal;
  };
  BasicSummary readSummary();

  // --- GPS Utils ---
  struct ExifGpsStruct {
    QString GPSTag{""};
    QString GPSLatitudeRef{""};
    QString GPSLatitude{""};
    QString GPSLongitudeRef{""};
    QString GPSLongitude{""};
    QString GPSAltitudeRef{""};
    QString GPSAltitude{""};
    QString GPSTimeStamp{""};
    QString GPSMapDatum{""};
    QString GPSDateStamp{""};
    QString DateTimeOriginal{""};
  };
  ExifGpsStruct getGpsData() const;
  QString getGpsString();
  QString getGpsDecimalString();
  QPointF getGpsLatLon();

  // --- Settings & Getter ---
  void setOversizeSmallerPicture(bool enable) {
    oversizeSmallerPicture_bool = enable;
  }
  void setOverwriteExistingWebp(bool enable) {
    overwriteExitingWebp_bool = enable;
  }
  void setWatermarkWebp(bool enable) { watermarkWebp_bool = enable; }
  void setRenameToTimestamp(bool enable) { renameToTimestamp_bool = enable; }

  QString getSuffix() const { return imgStruct.fileSuffix; }
  QString getImgNewTimestampName() const;

  // --- SUPPORT CHECKS (NOW PUBLIC) ---
  bool isValidImageType();
  bool hasMetadataSupport();

  // Static Helpers
  static QList<QString> srcPics(const QString &srcPath);
  static QList<QString> srcPicsRecursive(const QString &srcPath);

private:
  ImageConvertStruct imgStruct;
  void setImageStruct(const QString &imageInput);

  bool oversizeSmallerPicture_bool{false};
  bool overwriteExitingWebp_bool{false};
  bool watermarkWebp_bool{true};
  bool renameToTimestamp_bool{false};

  bool createWebpPath();
  bool createExportPath(const QString &folderName);
  // Determines timestamp (from Exif or file) without renaming
  QString determineTimestamp();
  bool writeScaledWebp(const QImage &sourceImg, const QString &targetBasename,
                       int targetSize, int quality);
  bool writeScaledExport(const QImage &sourceImg, const QString &targetBasename,
                         int targetSize, int quality, const QString &folderName,
                         const QString &formatSuffix);
};