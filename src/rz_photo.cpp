/**
 * SPDX-FileComment: Implementation of Photo operations
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file rz_photo.cpp
 * @brief Implementation of Photo operations.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "rz_photo.hpp"
#include <QBuffer>
#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDirIterator>
#include <QFile>
#include <QFont>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QPointF>
#include <QRegularExpression>
#include <QSaveFile>

#include <Magick++.h>
#include <algorithm>
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

namespace {
void ensureMagickInitialized() {
  static std::once_flag magickInitFlag;
  std::call_once(magickInitFlag, []() { Magick::InitializeMagick(nullptr); });
}

/// Full value list of one XMP key, including every element of multi-value keys
/// (bags, sequences) and the language qualifiers of LangAlt values.
std::vector<std::string> xmpValueList(const Exiv2::XmpData &data,
                                      const std::string &key) {
  std::vector<std::string> values;
  for (const auto &entry : data) {
    if (entry.key() != key)
      continue;
    if (entry.typeId() == Exiv2::langAlt || entry.count() <= 1) {
      values.push_back(entry.toString());
      continue;
    }
    for (size_t i = 0; i < entry.count(); ++i)
      values.push_back(entry.toString(i));
  }
  return values;
}

/// Apply the difference between two full XMP blocks to target, key by key:
/// a key whose value list differs is replaced by all its values from after,
/// a key only present in before is removed.
void applyXmpDiff(Exiv2::XmpData &target, const Exiv2::XmpData &before,
                  const Exiv2::XmpData &after) {
  std::vector<std::string> keys;
  for (const auto &entry : before)
    if (std::find(keys.begin(), keys.end(), entry.key()) == keys.end())
      keys.push_back(entry.key());
  for (const auto &entry : after)
    if (std::find(keys.begin(), keys.end(), entry.key()) == keys.end())
      keys.push_back(entry.key());

  for (const auto &key : keys) {
    if (xmpValueList(before, key) == xmpValueList(after, key))
      continue;
    for (auto it = target.begin(); it != target.end();) {
      if (it->key() == key)
        it = target.erase(it);
      else
        ++it;
    }
    for (const auto &entry : after)
      if (entry.key() == key)
        target.add(entry);
  }
}
} // namespace

#define CATCH_EXIV2                                                            \
  catch (Exiv2::Error & e) {                                                   \
    qWarning() << "Exiv2 Error:" << e.what();                                  \
    return false;                                                              \
  }

Photo::Photo() {}

Photo::Photo(const QString &imageInput) { setImageStruct(imageInput); }

Photo::~Photo() {}

void Photo::setImageStruct(const QString &imageInput) {
  QFileInfo fi(imageInput);
  imgStruct.fileAbsolutePath = fi.absoluteFilePath();
  imgStruct.fileName = fi.fileName();
  imgStruct.fileBasename = fi.baseName();
  imgStruct.fileSuffix = fi.suffix();
}

// --- METADATA HANDLE ---

QString xmpDisplayText(const Exiv2::Xmpdatum &value) {
  if (value.typeId() == Exiv2::langAlt) {
    const auto *langAlt =
        dynamic_cast<const Exiv2::LangAltValue *>(&value.value());
    if (langAlt) {
      const std::string xDefault = langAlt->toString(0);
      if (!xDefault.empty())
        return QString::fromStdString(xDefault);
      if (!langAlt->value_.empty())
        return QString::fromStdString(langAlt->value_.begin()->second);
    }
  }
  return QString::fromStdString(value.toString());
}

MetadataHandle::MetadataHandle(const QString &path,
                               ImageFormats::MetadataWrite mode,
                               std::unique_ptr<Exiv2::Image> image)
    : m_path(path), m_mode(mode), m_image(std::move(image)) {}

MetadataHandle::~MetadataHandle() = default;

std::unique_ptr<MetadataHandle> MetadataHandle::open(const QString &path) {
  // image-formats-heic AC-4: the image is opened read-only; only save() decides
  // whether the image file or the sidecar is written.
  const ImageFormats::MetadataWrite mode = ImageFormats::metadataWrite(path);
  auto image = Exiv2::ImageFactory::open(path.toStdString());
  image->readMetadata();

  // image-formats-heic AC-5: an existing sidecar wins over the embedded values.
  Exiv2::XmpData sidecarXmp;
  if (mode == ImageFormats::MetadataWrite::Sidecar) {
    const QString sidecar = ImageFormats::sidecarPath(path);
    if (QFile::exists(sidecar)) {
      auto sidecarImage = Exiv2::ImageFactory::open(sidecar.toStdString());
      sidecarImage->readMetadata();
      sidecarXmp = sidecarImage->xmpData();
      // Only the sidecar's own XMP is converted to Exif and IPTC, so embedded
      // XMP never displaces embedded Exif.
      Exiv2::copyXmpToExif(sidecarXmp, image->exifData());
      Exiv2::copyXmpToIptc(sidecarXmp, image->iptcData());
      Exiv2::XmpData &xmpData = image->xmpData();
      for (const auto &entry : sidecarXmp) {
        if (auto it = xmpData.findKey(Exiv2::XmpKey(entry.key()));
            it != xmpData.end())
          xmpData.erase(it);
        xmpData.add(entry);
      }
    }
  }

  auto handle = std::unique_ptr<MetadataHandle>(
      new MetadataHandle(path, mode, std::move(image)));
  handle->m_exifSnapshot = handle->m_image->exifData();
  handle->m_iptcSnapshot = handle->m_image->iptcData();
  handle->m_xmpSnapshot = handle->m_image->xmpData();
  handle->m_sidecarXmp = std::move(sidecarXmp);
  return handle;
}

Exiv2::ExifData &MetadataHandle::exifData() { return m_image->exifData(); }

Exiv2::IptcData &MetadataHandle::iptcData() { return m_image->iptcData(); }

Exiv2::XmpData &MetadataHandle::xmpData() { return m_image->xmpData(); }

void MetadataHandle::save() {
  if (m_mode == ImageFormats::MetadataWrite::InFile) {
    m_image->writeMetadata();
    return;
  }
  if (m_mode != ImageFormats::MetadataWrite::Sidecar)
    throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                       "metadata is not writable for this format");

  // Step 1: start from the sidecar's XMP.
  Exiv2::XmpData xmpData = m_sidecarXmp;

  const Exiv2::ExifData &currentExif = m_image->exifData();
  const Exiv2::IptcData &currentIptc = m_image->iptcData();
  const Exiv2::XmpData &currentXmp = m_image->xmpData();

  // Step 2: map the full snapshot and the full current Exif and IPTC blocks
  // into XMP and diff there, key by key with the full value list. This
  // produces GPS values with their Ref entries and keeps multi-value keys
  // intact, so no per-entry or GPS-group special case is needed.
  Exiv2::XmpData snapshotExifXmp;
  Exiv2::XmpData currentExifXmp;
  Exiv2::copyExifToXmp(m_exifSnapshot, snapshotExifXmp);
  Exiv2::copyExifToXmp(currentExif, currentExifXmp);
  applyXmpDiff(xmpData, snapshotExifXmp, currentExifXmp);

  Exiv2::XmpData snapshotIptcXmp;
  Exiv2::XmpData currentIptcXmp;
  Exiv2::copyIptcToXmp(m_iptcSnapshot, snapshotIptcXmp);
  Exiv2::copyIptcToXmp(currentIptc, currentIptcXmp);
  applyXmpDiff(xmpData, snapshotIptcXmp, currentIptcXmp);

  // Step 3: the XMP diff is applied last, so explicit XMP edits take priority.
  applyXmpDiff(xmpData, m_xmpSnapshot, currentXmp);

  // Step 5: encode the XMP packet and write it with QSaveFile, which renames a
  // temporary file into place instead of deleting the old sidecar first.
  std::string packet;
  if (Exiv2::XmpParser::encode(packet, xmpData) != 0)
    throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                       "cannot encode the XMP packet");

  const QString target = ImageFormats::sidecarPath(m_path);
  if (packet.empty()) {
    // Exiv2::XmpParser::encode produces no packet for an empty XMP block, and a
    // zero-byte sidecar cannot be reopened. Without any remaining entries the
    // embedded values are in charge again, so no sidecar is the correct state.
    if (QFile::exists(target) && !QFile::remove(target))
      throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                         "cannot remove the sidecar " + target.toStdString());
  } else {
    QSaveFile file(target);
    if (!file.open(QIODevice::WriteOnly))
      throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                         "cannot write the sidecar " + target.toStdString());
    if (file.write(packet.data(), static_cast<qint64>(packet.size())) !=
        static_cast<qint64>(packet.size())) {
      file.cancelWriting();
      throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                         "cannot write the sidecar " + target.toStdString());
    }
    if (!file.commit())
      throw Exiv2::Error(Exiv2::ErrorCode::kerErrorMessage,
                         "cannot replace the sidecar " + target.toStdString());
  }

  // Step 6: only after a successful commit, take the written XMP and the
  // current blocks as the new snapshots, so the next save() carries only new
  // changes.
  m_sidecarXmp = xmpData;
  m_exifSnapshot = currentExif;
  m_iptcSnapshot = currentIptc;
  m_xmpSnapshot = currentXmp;
}

// --- CHECKS ---

bool Photo::isValidImageType() {
  return ImageFormats::isReadable(imgStruct.fileAbsolutePath);
}

bool Photo::hasMetadataSupport() {
  return ImageFormats::hasMetadataRead(imgStruct.fileAbsolutePath);
}

// --- HELPER: DETERMINE TIMESTAMP ---

QString Photo::determineTimestamp() {
  QDateTime finalDate;

  // 1. Metadata (if supported)
  if (hasMetadataSupport()) {
    try {
      auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
      Exiv2::ExifData &exifData = handle->exifData();

      if (!exifData.empty()) {
        std::string dateStr;
        if (exifData.findKey(Exiv2::ExifKey("Exif.Photo.DateTimeOriginal")) !=
            exifData.end()) {
          dateStr = exifData["Exif.Photo.DateTimeOriginal"].toString();
        } else if (exifData.findKey(Exiv2::ExifKey("Exif.Image.DateTime")) !=
                   exifData.end()) {
          dateStr = exifData["Exif.Image.DateTime"].toString();
        }

        if (!dateStr.empty() && dateStr.substr(0, 4) != "0000") {
          QString qDateStr = QString::fromStdString(dateStr).trimmed();
          finalDate = QDateTime::fromString(qDateStr, "yyyy:MM:dd HH:mm:ss");
          if (!finalDate.isValid()) {
            finalDate = QDateTime::fromString(qDateStr, "yyyy-MM-dd HH:mm:ss");
          }
        }
      }
    } catch (...) {
    }
  }

  // 2. Fallback Filesystem
  if (!finalDate.isValid()) {
    QFileInfo fi(imgStruct.fileAbsolutePath);
    finalDate = fi.birthTime();
    if (!finalDate.isValid())
      finalDate = fi.lastModified();
  }

  if (finalDate.isValid()) {
    return finalDate.toString("yyyy-MM-dd_HHmmss");
  }
  return "";
}

// --- WEBP & AVIF CONVERSION ---

bool Photo::writeScaledExport(const QImage &sourceImg,
                              const QString &targetBasename, int targetSize,
                              int quality, const QString &folderName,
                              const QString &formatSuffix) {
  QString sizeSuffix =
      (targetSize > 0) ? "_" + QString::number(targetSize) : "";
  QString targetPath = imgStruct.fileAbsolutePath.left(
                           imgStruct.fileAbsolutePath.lastIndexOf('/')) +
                       "/" + folderName + "/" + targetBasename + sizeSuffix +
                       "." + formatSuffix;

  QFile targetFile(targetPath);
  if (targetFile.exists() && !overwriteExitingWebp_bool)
    return true;

  QImage img = sourceImg;
  if (targetSize > 0) {
    if (img.width() > targetSize || img.height() > targetSize ||
        (oversizeSmallerPicture_bool && img.width() < targetSize &&
         img.height() < targetSize)) {
      img = img.scaled(targetSize, targetSize, Qt::KeepAspectRatio,
                       Qt::SmoothTransformation);
    }
  }

  if (watermarkWebp_bool) {
    QPainter p(&img);
    QFont f = p.font();
    f.setPixelSize(qMax(20, img.height() / 30));
    f.setBold(true);
    p.setFont(f);

    QString text = "reduced copy";
    int padding = 20;
    QRect textRect = img.rect().adjusted(padding, padding, -padding, -padding);

    p.setPen(QColor(0, 0, 0, 160));
    p.drawText(textRect.translated(2, 2), Qt::AlignTop | Qt::AlignLeft, text);

    p.setPen(QColor(255, 255, 255, 220));
    p.drawText(textRect, Qt::AlignTop | Qt::AlignLeft, text);
  }

  const QByteArray fmtBytes = formatSuffix.toLower().toLatin1();
  if (QImageWriter::supportedImageFormats().contains(fmtBytes)) {
    QImageWriter writer(targetPath, fmtBytes);
    writer.setQuality(quality);
    if (writer.write(img)) {
      return true;
    }
  }

  if (formatSuffix.compare("avif", Qt::CaseInsensitive) == 0) {
    try {
      ensureMagickInitialized();
      QImage rgbaImg = img.convertToFormat(QImage::Format_RGBA8888);
      Magick::Image magickImg(static_cast<std::size_t>(rgbaImg.width()),
                              static_cast<std::size_t>(rgbaImg.height()),
                              "RGBA", Magick::CharPixel, rgbaImg.constBits());
      magickImg.magick("AVIF");
      magickImg.quality(static_cast<std::size_t>(quality));
      magickImg.write(targetPath.toStdString());
      return QFile::exists(targetPath);
    } catch (const std::exception &e) {
      qWarning() << "Magick++ AVIF export error for" << targetPath << ":"
                 << e.what();
      return false;
    }
  }

  return false;
}

bool Photo::writeScaledWebp(const QImage &sourceImg,
                            const QString &targetBasename, int targetSize,
                            int quality) {
  return writeScaledExport(sourceImg, targetBasename, targetSize, quality,
                           imgStruct.newFolder, imgStruct.newSuffix);
}

const bool Photo::convertImages(const int &quality) {
  if (!isValidImageType())
    return false;
  if (!createWebpPath())
    return false;

  QString targetBasename = imgStruct.fileBasename;
  if (renameToTimestamp_bool) {
    QString ts = determineTimestamp();
    if (!ts.isEmpty()) {
      targetBasename = ts;
    }
  }

  QImageReader reader(imgStruct.fileAbsolutePath);
  reader.setAutoTransform(true);
  if (!reader.canRead())
    return false;

  QImage baseImg = reader.read();
  if (baseImg.isNull())
    return false;

  bool allSuccess = true;
  if (!writeScaledWebp(baseImg, targetBasename, 0, quality)) {
    allSuccess = false;
    qWarning() << "WebP Export failed for Original Size";
  }
  for (int size : imgStruct.webpSizes) {
    if (!writeScaledWebp(baseImg, targetBasename, size, quality)) {
      allSuccess = false;
      qWarning() << "WebP Export failed for size:" << size;
    }
  }
  return allSuccess;
}

const bool Photo::convertImage(const int &targetSize, const int &quality) {
  if (!isValidImageType())
    return false;
  if (!createWebpPath())
    return false;

  // Name Logic (Timestamp Rename)
  QString targetBasename = imgStruct.fileBasename;
  if (renameToTimestamp_bool) {
    QString ts = determineTimestamp();
    if (!ts.isEmpty()) {
      targetBasename = ts;
    }
  }

  QImageReader reader(imgStruct.fileAbsolutePath);
  reader.setAutoTransform(true);
  if (!reader.canRead())
    return false;

  if (targetSize > 0) {
    QSize originalSize = reader.size();
    if (originalSize.width() > targetSize ||
        originalSize.height() > targetSize) {
      reader.setScaledSize(
          originalSize.scaled(targetSize, targetSize, Qt::KeepAspectRatio));
    }
  }

  QImage img = reader.read();
  if (img.isNull())
    return false;

  return writeScaledWebp(img, targetBasename, targetSize, quality);
}

const bool Photo::convertImagesAvif(const int &quality) {
  if (!isValidImageType())
    return false;
  if (!createExportPath("AVIF"))
    return false;

  QString targetBasename = imgStruct.fileBasename;
  if (renameToTimestamp_bool) {
    QString ts = determineTimestamp();
    if (!ts.isEmpty()) {
      targetBasename = ts;
    }
  }

  QImageReader reader(imgStruct.fileAbsolutePath);
  reader.setAutoTransform(true);
  if (!reader.canRead())
    return false;

  QImage baseImg = reader.read();
  if (baseImg.isNull())
    return false;

  bool allSuccess = true;
  if (!writeScaledExport(baseImg, targetBasename, 0, quality, "AVIF", "avif")) {
    allSuccess = false;
    qWarning() << "AVIF Export failed for Original Size";
  }
  for (int size : imgStruct.webpSizes) {
    if (!writeScaledExport(baseImg, targetBasename, size, quality, "AVIF",
                           "avif")) {
      allSuccess = false;
      qWarning() << "AVIF Export failed for size:" << size;
    }
  }
  return allSuccess;
}

const bool Photo::convertImageAvif(const int &targetSize, const int &quality) {
  if (!isValidImageType())
    return false;
  if (!createExportPath("AVIF"))
    return false;

  QString targetBasename = imgStruct.fileBasename;
  if (renameToTimestamp_bool) {
    QString ts = determineTimestamp();
    if (!ts.isEmpty()) {
      targetBasename = ts;
    }
  }

  QImageReader reader(imgStruct.fileAbsolutePath);
  reader.setAutoTransform(true);
  if (!reader.canRead())
    return false;

  if (targetSize > 0) {
    QSize originalSize = reader.size();
    if (originalSize.width() > targetSize ||
        originalSize.height() > targetSize) {
      reader.setScaledSize(
          originalSize.scaled(targetSize, targetSize, Qt::KeepAspectRatio));
    }
  }

  QImage img = reader.read();
  if (img.isNull())
    return false;

  return writeScaledExport(img, targetBasename, targetSize, quality, "AVIF",
                           "avif");
}

bool Photo::createExportPath(const QString &folderName) {
  QDir dir(QFileInfo(imgStruct.fileAbsolutePath).absolutePath());
  if (!dir.exists(folderName)) {
    return dir.mkdir(folderName);
  }
  return true;
}

bool Photo::createWebpPath() { return createExportPath(imgStruct.newFolder); }

// --- RENAME SOURCE FILE ---

const std::tuple<bool, QString> Photo::renameImageToTimestamp() {
  if (!isValidImageType()) {
    qWarning() << "[Rename] Typ nicht unterstützt:" << imgStruct.fileSuffix;
    return {false, ""};
  }

  QString newName = determineTimestamp();

  if (newName.isEmpty()) {
    qWarning() << "[Rename] Kein Datum gefunden:" << imgStruct.fileName;
    return {false, ""};
  }

  QString dirPath = QFileInfo(imgStruct.fileAbsolutePath).absolutePath();
  QString newPath = dirPath + "/" + newName + "." + imgStruct.fileSuffix;

  int counter = 1;
  while (QFile::exists(newPath) ||
         QFile::exists(ImageFormats::sidecarPath(newPath))) {
    if (newPath == imgStruct.fileAbsolutePath)
      return {true, newPath};
    newPath = dirPath + "/" + newName + "_" + QString::number(counter++) + "." +
              imgStruct.fileSuffix;
  }

  const QString oldPath = imgStruct.fileAbsolutePath;
  QFile f(oldPath);
  if (f.rename(newPath)) {
    // image-formats-heic AC-7: an existing sidecar moves with the image; if it
    // cannot be renamed the image is renamed back.
    const QString oldSidecar = ImageFormats::sidecarPath(oldPath);
    if (QFile::exists(oldSidecar)) {
      const QString newSidecar = ImageFormats::sidecarPath(newPath);
      if (!QFile::rename(oldSidecar, newSidecar)) {
        qWarning() << "[Rename] Cannot move the sidecar for:" << oldPath;
        QFile::rename(newPath, oldPath);
        return {false, ""};
      }
    }
    setImageStruct(newPath);
    return {true, newPath};
  }
  return {false, ""};
}

QString Photo::getImgNewTimestampName() const { return ""; }

// --- METADATA OPERATIONS ---

bool Photo::writeXmp(const QString &key, const QString &value) {
  if (!hasMetadataSupport())
    return false;
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    handle->xmpData()[key.toStdString()] = value.toStdString();
    handle->save();
    return true;
  }
  CATCH_EXIV2
}

bool Photo::writeExif(const QString &key, const QString &value) {
  if (!hasMetadataSupport())
    return false;
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    handle->exifData()[key.toStdString()] = value.toStdString();
    handle->save();
    return true;
  }
  CATCH_EXIV2
}

bool Photo::writeIptc(const QString &key, const QString &value) {
  if (!hasMetadataSupport())
    return false;
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    handle->iptcData()[key.toStdString()] = value.toStdString();
    handle->save();
    return true;
  }
  CATCH_EXIV2
}

bool Photo::writeAllMetadata(const RzMetadata::DefaultMetaStruct &metaData,
                             const QStringList &removeKeys) {
  if (!hasMetadataSupport())
    return false;

  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);

    Exiv2::ExifData &exifData = handle->exifData();
    Exiv2::IptcData &iptcData = handle->iptcData();
    Exiv2::XmpData &xmpData = handle->xmpData();

    for (const QString &key : removeKeys) {
      const std::string k = key.toStdString();
      if (key.startsWith("Exif.")) {
        if (auto it = exifData.findKey(Exiv2::ExifKey(k)); it != exifData.end())
          exifData.erase(it);
      } else if (key.startsWith("Iptc.")) {
        // IPTC datasets may repeat; remove every occurrence.
        const Exiv2::IptcKey iptcKey(k);
        for (auto it = iptcData.findKey(iptcKey); it != iptcData.end();
             it = iptcData.findKey(iptcKey))
          iptcData.erase(it);
      } else if (key.startsWith("Xmp.")) {
        if (auto it = xmpData.findKey(Exiv2::XmpKey(k)); it != xmpData.end())
          xmpData.erase(it);
      }
    }

    QHashIterator<QString, QString> itExif(metaData.exifDefault);
    while (itExif.hasNext()) {
      itExif.next();
      if (!itExif.value().isEmpty())
        exifData[itExif.key().toStdString()] = itExif.value().toStdString();
    }

    QHashIterator<QString, QString> itIptc(metaData.iptcDefault);
    while (itIptc.hasNext()) {
      itIptc.next();
      if (!itIptc.value().isEmpty())
        iptcData[itIptc.key().toStdString()] = itIptc.value().toStdString();
    }

    QHashIterator<QString, QString> itXmp(metaData.xmpDefault);
    while (itXmp.hasNext()) {
      itXmp.next();
      if (!itXmp.value().isEmpty())
        xmpData[itXmp.key().toStdString()] = itXmp.value().toStdString();
    }

    handle->save();
    return true;
  }
  CATCH_EXIV2
}

QString Photo::getRawTagValue(const QString &key) {
  if (!hasMetadataSupport())
    return "";
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);

    if (key.startsWith("Exif.")) {
      Exiv2::ExifData &exifData = handle->exifData();
      if (exifData.findKey(Exiv2::ExifKey(key.toStdString())) != exifData.end())
        return QString::fromStdString(exifData[key.toStdString()].toString());
    } else if (key.startsWith("Iptc.")) {
      Exiv2::IptcData &iptcData = handle->iptcData();
      if (iptcData.findKey(Exiv2::IptcKey(key.toStdString())) != iptcData.end())
        return QString::fromStdString(iptcData[key.toStdString()].toString());
    } else if (key.startsWith("Xmp.")) {
      Exiv2::XmpData &xmpData = handle->xmpData();
      if (xmpData.findKey(Exiv2::XmpKey(key.toStdString())) != xmpData.end())
        return xmpDisplayText(xmpData[key.toStdString()]);
    }
  } catch (...) {
  }
  return "";
}

// FIX: Returns exactly what is in the file. No cleanup.
QString Photo::getCopyright() {
  if (!hasMetadataSupport())
    return "";
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);

    // 1. Priority: XMP
    Exiv2::XmpData &xmpData = handle->xmpData();
    if (xmpData.findKey(Exiv2::XmpKey("Xmp.plus.CopyrightOwner")) !=
        xmpData.end())
      return xmpDisplayText(xmpData["Xmp.plus.CopyrightOwner"]);
    if (xmpData.findKey(Exiv2::XmpKey("Xmp.dc.rights")) != xmpData.end())
      return xmpDisplayText(xmpData["Xmp.dc.rights"]);
    if (xmpData.findKey(Exiv2::XmpKey("Xmp.dc.creator")) != xmpData.end())
      return xmpDisplayText(xmpData["Xmp.dc.creator"]);

    // 2. Priority: IPTC
    Exiv2::IptcData &iptcData = handle->iptcData();
    if (iptcData.findKey(Exiv2::IptcKey("Iptc.Application2.Copyright")) !=
        iptcData.end())
      return QString::fromStdString(
          iptcData["Iptc.Application2.Copyright"].toString());
    if (iptcData.findKey(Exiv2::IptcKey("Iptc.Application2.Byline")) !=
        iptcData.end())
      return QString::fromStdString(
          iptcData["Iptc.Application2.Byline"].toString());

    // 3. Priority: EXIF
    Exiv2::ExifData &exifData = handle->exifData();
    if (exifData.findKey(Exiv2::ExifKey("Exif.Image.Copyright")) !=
        exifData.end())
      return QString::fromStdString(
          exifData["Exif.Image.Copyright"].toString());
    if (exifData.findKey(Exiv2::ExifKey("Exif.Image.Artist")) != exifData.end())
      return QString::fromStdString(exifData["Exif.Image.Artist"].toString());

  } catch (...) {
  }
  return "";
}

bool Photo::writeToAllCopyrightOwner(const QString &owner) {
  if (!hasMetadataSupport())
    return false;
  RzMetadata::DefaultMetaStruct meta;
  meta.xmpDefault["Xmp.plus.CopyrightOwner"] = owner;
  meta.xmpDefault["Xmp.dc.creator"] = owner;
  meta.xmpDefault["Xmp.dc.rights"] = owner;

  meta.exifDefault["Exif.Image.Artist"] = owner;
  meta.exifDefault["Exif.Image.Copyright"] = owner;

  meta.iptcDefault["Iptc.Application2.Byline"] = owner;
  meta.iptcDefault["Iptc.Application2.Copyright"] = owner;

  return writeAllMetadata(meta);
}

// --- GPS UTILS ---

static double convertToDecimal(const Exiv2::ExifData &exifData,
                               const std::string &keyVal,
                               const std::string &keyRef) {
  try {
    auto pos = exifData.findKey(Exiv2::ExifKey(keyVal));
    if (pos == exifData.end())
      return 0.0;

    auto v = pos->getValue();
    if (v->count() != 3)
      return 0.0;

    double deg = v->toFloat(0);
    double min = v->toFloat(1);
    double sec = v->toFloat(2);
    double decimal = deg + (min / 60.0) + (sec / 3600.0);

    auto posRef = exifData.findKey(Exiv2::ExifKey(keyRef));
    if (posRef != exifData.end()) {
      std::string ref = posRef->toString();
      if (ref == "S" || ref == "W")
        decimal *= -1.0;
    }
    return decimal;
  } catch (...) {
    return 0.0;
  }
}

QPointF Photo::getGpsLatLon() {
  if (!hasMetadataSupport())
    return QPointF(0.0, 0.0);
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    Exiv2::ExifData &exifData = handle->exifData();

    if (exifData.empty())
      return QPointF(0.0, 0.0);

    double lat = convertToDecimal(exifData, "Exif.GPSInfo.GPSLatitude",
                                  "Exif.GPSInfo.GPSLatitudeRef");
    double lon = convertToDecimal(exifData, "Exif.GPSInfo.GPSLongitude",
                                  "Exif.GPSInfo.GPSLongitudeRef");

    return QPointF(lat, lon);
  } catch (...) {
    return QPointF(0.0, 0.0);
  }
}

Photo::ExifGpsStruct Photo::getGpsData() const {
  ExifGpsStruct gps;
  if (!const_cast<Photo *>(this)->hasMetadataSupport())
    return gps;
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    Exiv2::ExifData &exifData = handle->exifData();

    if (exifData.empty())
      return gps;

    auto getVal = [&](const char *key) {
      if (exifData.findKey(Exiv2::ExifKey(key)) != exifData.end())
        return QString::fromStdString(exifData[key].toString());
      return QString();
    };

    gps.GPSLatitude = getVal("Exif.GPSInfo.GPSLatitude");
    gps.GPSLatitudeRef = getVal("Exif.GPSInfo.GPSLatitudeRef");
    gps.GPSLongitude = getVal("Exif.GPSInfo.GPSLongitude");
    gps.GPSLongitudeRef = getVal("Exif.GPSInfo.GPSLongitudeRef");
    gps.GPSAltitude = getVal("Exif.GPSInfo.GPSAltitude");
  } catch (...) {
  }
  return gps;
}

QString Photo::getGpsString() {
  if (!hasMetadataSupport())
    return "";
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    Exiv2::ExifData &exifData = handle->exifData();

    Exiv2::ExifKey keyLat("Exif.GPSInfo.GPSLatitude");
    if (exifData.findKey(keyLat) == exifData.end())
      return "";

    return QString::fromStdString(
        exifData["Exif.GPSInfo.GPSLatitude"].toString() + " " +
        exifData["Exif.GPSInfo.GPSLatitudeRef"].toString() + ", " +
        exifData["Exif.GPSInfo.GPSLongitude"].toString() + " " +
        exifData["Exif.GPSInfo.GPSLongitudeRef"].toString());
  } catch (...) {
  }
  return "";
}

QString Photo::getGpsDecimalString() {
  if (!hasMetadataSupport())
    return "";
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);
    Exiv2::ExifData &exifData = handle->exifData();
    if (exifData.empty())
      return "";

    double lat = convertToDecimal(exifData, "Exif.GPSInfo.GPSLatitude",
                                  "Exif.GPSInfo.GPSLatitudeRef");
    double lon = convertToDecimal(exifData, "Exif.GPSInfo.GPSLongitude",
                                  "Exif.GPSInfo.GPSLongitudeRef");

    if (lat == 0.0 && lon == 0.0)
      return "";
    return QString::number(lat, 'f', 5) + ", " + QString::number(lon, 'f', 5);
  } catch (...) {
    return "";
  }
}

Photo::BasicSummary Photo::readSummary() {
  BasicSummary summary;
  if (!hasMetadataSupport())
    return summary;
  try {
    auto handle = MetadataHandle::open(imgStruct.fileAbsolutePath);

    // 1. Copyright (XMP -> IPTC -> EXIF priority)
    const Exiv2::XmpData &xmpData = handle->xmpData();
    if (auto it = xmpData.findKey(Exiv2::XmpKey("Xmp.plus.CopyrightOwner"));
        it != xmpData.end()) {
      summary.copyright = xmpDisplayText(*it);
    } else if (auto it = xmpData.findKey(Exiv2::XmpKey("Xmp.dc.rights"));
               it != xmpData.end()) {
      summary.copyright = xmpDisplayText(*it);
    } else if (auto it = xmpData.findKey(Exiv2::XmpKey("Xmp.dc.creator"));
               it != xmpData.end()) {
      summary.copyright = xmpDisplayText(*it);
    }

    if (summary.copyright.isEmpty()) {
      const Exiv2::IptcData &iptcData = handle->iptcData();
      if (auto it =
              iptcData.findKey(Exiv2::IptcKey("Iptc.Application2.Copyright"));
          it != iptcData.end()) {
        summary.copyright = QString::fromStdString(it->toString());
      } else if (auto it = iptcData.findKey(
                     Exiv2::IptcKey("Iptc.Application2.Byline"));
                 it != iptcData.end()) {
        summary.copyright = QString::fromStdString(it->toString());
      }
    }

    const Exiv2::ExifData &exifData = handle->exifData();
    if (summary.copyright.isEmpty() && !exifData.empty()) {
      if (auto it = exifData.findKey(Exiv2::ExifKey("Exif.Image.Copyright"));
          it != exifData.end()) {
        summary.copyright = QString::fromStdString(it->toString());
      } else if (auto it =
                     exifData.findKey(Exiv2::ExifKey("Exif.Image.Artist"));
                 it != exifData.end()) {
        summary.copyright = QString::fromStdString(it->toString());
      }
    }

    // 2. GPS Decimal
    if (!exifData.empty()) {
      double lat = convertToDecimal(exifData, "Exif.GPSInfo.GPSLatitude",
                                    "Exif.GPSInfo.GPSLatitudeRef");
      double lon = convertToDecimal(exifData, "Exif.GPSInfo.GPSLongitude",
                                    "Exif.GPSInfo.GPSLongitudeRef");
      if (lat != 0.0 || lon != 0.0) {
        summary.gpsDecimal =
            QString::number(lat, 'f', 5) + ", " + QString::number(lon, 'f', 5);
      }
    }
  } catch (...) {
  }
  return summary;
}

bool Photo::rotateImage(const int &turn) {
  QImage img(imgStruct.fileAbsolutePath);
  if (img.isNull())
    return false;

  QTransform trans;
  trans.rotate(turn);
  img = img.transformed(trans, Qt::SmoothTransformation);

  return img.save(imgStruct.fileAbsolutePath);
}

// --- STATIC HELPERS ---

static bool isImageExtensionValid(const QFileInfo &fi) {
  return ImageFormats::isReadable(fi.filePath());
}

QList<QString> Photo::srcPics(const QString &srcPath) {
  QDir dir(srcPath);
  dir.setFilter(QDir::Files);
  QList<QString> list;
  for (const auto &fi : dir.entryInfoList()) {
    if (isImageExtensionValid(fi))
      list << fi.absoluteFilePath();
  }
  return list;
}

QList<QString> Photo::srcPicsRecursive(const QString &srcPath) {
  QList<QString> list;
  QDirIterator it(srcPath, QDir::Files, QDirIterator::Subdirectories);
  while (it.hasNext()) {
    it.next();
    if (isImageExtensionValid(it.fileInfo()))
      list << it.filePath();
  }
  return list;
}

void Photo::readExif() {}