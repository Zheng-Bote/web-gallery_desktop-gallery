/**
 * SPDX-FileComment: Tests for MetadataHandle and the XMP sidecar
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_metadata_handle.cpp
 * @brief Tests for sidecar writes (image-formats-heic AC-4), sidecar overlay
 * on read (image-formats-heic AC-5), rename of the sidecar
 * (image-formats-heic AC-7) and unchanged in-file writes
 * (image-formats-heic AC-9).
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QTemporaryDir>

#include <exiv2/exiv2.hpp>

#include "ImageFormats.hpp"
#include "rz_photo.hpp"

namespace {

/// Copy tests/data/sample.heic into the temporary directory and return its
/// cleaned path. The fixture itself is never modified.
QString copySampleHeic(const QTemporaryDir &temp,
                       const QString &name = QStringLiteral("sample.heic")) {
  const QString source = QStringLiteral(TEST_DATA_DIR "/sample.heic");
  const QString target = QDir::cleanPath(QDir(temp.path()).filePath(name));
  if (!QFile::copy(source, target))
    return QString();
  return target;
}

/// SHA-256 of the whole file as hex.
QByteArray fileHash(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return QByteArray();
  QCryptographicHash hash(QCryptographicHash::Sha256);
  hash.addData(&file);
  return hash.result().toHex();
}

/// Read a raw XMP value from an image or sidecar without the overlay.
QString rawXmpValue(const QString &path, const QString &key) {
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    const Exiv2::XmpData &xmpData = image->xmpData();
    if (auto it = xmpData.findKey(Exiv2::XmpKey(key.toStdString()));
        it != xmpData.end())
      return QString::fromStdString(it->toString());
  } catch (const Exiv2::Error &) {
  }
  return QString();
}

/// Read a raw Exif value from the file itself, without the sidecar overlay.
QString rawExifValue(const QString &path, const QString &key) {
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    const Exiv2::ExifData &exifData = image->exifData();
    if (auto it = exifData.findKey(Exiv2::ExifKey(key.toStdString()));
        it != exifData.end())
      return QString::fromStdString(it->toString());
  } catch (const Exiv2::Error &) {
  }
  return QString();
}

/// Write a sidecar directly, as another tool would (no Photo, no overlay).
bool writeRawSidecar(const QString &imagePath, const QString &key,
                     const QString &value) {
  try {
    auto sidecar = Exiv2::ImageFactory::create(
        Exiv2::ImageType::xmp,
        ImageFormats::sidecarPath(imagePath).toStdString());
    Exiv2::XmpData xmpData;
    xmpData[key.toStdString()] = value.toStdString();
    sidecar->setXmpData(xmpData);
    sidecar->writeMetadata();
    return true;
  } catch (const Exiv2::Error &) {
    return false;
  }
}

} // namespace

class TestMetadataHandle : public QObject {
  Q_OBJECT

private slots:
  void heicWritesSidecar_ac4();
  void sidecarOverrides_ac5();
  void renameMovesSidecar_ac7();
  void jpegInFile_ac9();
};

void TestMetadataHandle::heicWritesSidecar_ac4() {
  // image-formats-heic AC-4: a metadata write to a HEIC file lands in
  // <file>.xmp and leaves the HEIC file byte for byte unchanged.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  Photo photo(heic);
  QVERIFY(photo.writeXmp(QStringLiteral("Xmp.xmp.Rating"),
                         QStringLiteral("5")));

  const QString sidecar = ImageFormats::sidecarPath(heic);
  QVERIFY(QFile::exists(sidecar));
  QCOMPARE(fileHash(heic), before);
  QCOMPARE(rawXmpValue(sidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("5"));
  // The embedded metadata is still the fixture's original.
  QCOMPARE(rawExifValue(heic, QStringLiteral("Exif.Image.Artist")),
           QStringLiteral("Tester"));
}

void TestMetadataHandle::sidecarOverrides_ac5() {
  // image-formats-heic AC-5: values from the sidecar win over the embedded
  // values on read, in XMP and (via copyXmpToExif) in Exif.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  QCOMPARE(rawExifValue(heic, QStringLiteral("Exif.Image.Copyright")),
           QStringLiteral("Test Copyright"));

  // A sidecar written by another tool; Photo is not involved.
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.dc.rights"),
                          QStringLiteral("Sidecar Rights")));

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  const QString xmpCopyright = QString::fromStdString(
      handle->xmpData()[QStringLiteral("Xmp.dc.rights").toStdString()]
          .toString());
  QVERIFY2(xmpCopyright.contains(QStringLiteral("Sidecar Rights")),
           qPrintable(xmpCopyright));
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.Image.Copyright")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("Sidecar Rights"));

  Photo reader(heic);
  QVERIFY(reader.readSummary().copyright.contains(
      QStringLiteral("Sidecar Rights")));
  QVERIFY(!reader.readSummary().copyright.contains(
      QStringLiteral("Test Copyright")));
}

void TestMetadataHandle::renameMovesSidecar_ac7() {
  // image-formats-heic AC-7: renaming the image also renames its sidecar.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp, QStringLiteral("IMG_0001.heic"));
  QVERIFY(!heic.isEmpty());
  Photo photo(heic);
  QVERIFY(photo.writeXmp(QStringLiteral("Xmp.xmp.Rating"),
                         QStringLiteral("5")));
  const QString oldSidecar = ImageFormats::sidecarPath(heic);
  QVERIFY(QFile::exists(oldSidecar));

  const auto [ok, newPath] = photo.renameImageToTimestamp();
  QVERIFY(ok);
  QVERIFY(!newPath.isEmpty());
  QVERIFY(newPath != heic);

  const QString newSidecar = ImageFormats::sidecarPath(newPath);
  QVERIFY(QFile::exists(newPath));
  QVERIFY(!QFile::exists(heic));
  QVERIFY(QFile::exists(newSidecar));
  QVERIFY(!QFile::exists(oldSidecar));
  QCOMPARE(rawXmpValue(newSidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("5"));
}

void TestMetadataHandle::jpegInFile_ac9() {
  // image-formats-heic AC-9: JPEG metadata is still written into the file and
  // no sidecar is created.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString path =
      QDir::cleanPath(QDir(temp.path()).filePath(QStringLiteral("photo.jpg")));
  QImage image(16, 16, QImage::Format_RGB32);
  image.fill(Qt::red);
  QVERIFY(image.save(path, "JPG"));

  Photo photo(path);
  QVERIFY(photo.writeExif(QStringLiteral("Exif.Image.Artist"),
                          QStringLiteral("Jpeg Artist")));

  QVERIFY(!QFile::exists(ImageFormats::sidecarPath(path)));
  QCOMPARE(rawExifValue(path, QStringLiteral("Exif.Image.Artist")),
           QStringLiteral("Jpeg Artist"));
}

int main(int argc, char *argv[]) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-metadata-handle");
  TestMetadataHandle test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_metadata_handle.moc"
