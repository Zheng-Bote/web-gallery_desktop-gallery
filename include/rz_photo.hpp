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
#include <memory>
#include <tuple>

#include "ImageFormats.hpp"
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
 * @class MetadataHandle
 * @brief Metadata access for one image, with XMP sidecar overlay and write.
 *
 * Opens the image read-only. For sidecar formats an existing
 * <image>.<extension>.xmp is merged over the embedded metadata on open; save()
 * writes the metadata to that sidecar and never touches the image file.
 */
class MetadataHandle {
public:
  /**
   * @brief Open the image (read) and, for sidecar formats, the sidecar if it
   * exists; overlays its XMP onto the image's XMP and, via
   * Exiv2::copyXmpToExif / copyXmpToIptc, onto Exif and IPTC.
   */
  static std::unique_ptr<MetadataHandle> open(const QString &path);

  ~MetadataHandle();
  MetadataHandle(const MetadataHandle &) = delete;
  MetadataHandle &operator=(const MetadataHandle &) = delete;

  Exiv2::ExifData &exifData();
  Exiv2::IptcData &iptcData();
  Exiv2::XmpData &xmpData();

  /**
   * @brief InFile: image->writeMetadata(). Sidecar: write only the entries
   * changed since open() as XMP (changed/new Exif and IPTC first, XMP changes
   * last) atomically to the sidecar; the image file is never opened for
   * writing. None: throws.
   */
  void save();

private:
  MetadataHandle(const QString &path, ImageFormats::MetadataWrite mode,
                 std::unique_ptr<Exiv2::Image> image);

  QString m_path;
  ImageFormats::MetadataWrite m_mode;
  std::unique_ptr<Exiv2::Image> m_image;

  // Snapshots taken by open(): the metadata state the user started from and,
  // for sidecar formats, the XMP the sidecar contained then.
  Exiv2::ExifData m_exifSnapshot;
  Exiv2::IptcData m_iptcSnapshot;
  Exiv2::XmpData m_xmpSnapshot;
  Exiv2::XmpData m_sidecarXmp;
};

/**
 * @brief Plain display text of an XMP value.
 *
 * For a LangAlt value (for example Xmp.dc.rights) returns the x-default entry,
 * otherwise the first entry, otherwise the value's toString(). The result never
 * contains the "lang=..." qualifier.
 */
QString xmpDisplayText(const Exiv2::Xmpdatum &value);

/**
 * @class Photo
 * @brief Main class for image manipulation and metadata handling.
 *
 * Provides an interface to read/write EXIF/IPTC/XMP metadata using libexiv2,
 * as well as utilities for image conversion (WebP), rotation, and renaming.
 */
class Photo {
public:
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