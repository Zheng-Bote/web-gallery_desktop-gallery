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

#include <memory>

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

/// Write a sidecar directly with a multi-value XMP key, as another tool would.
bool writeRawSidecarValues(const QString &imagePath, const QString &key,
                           const QStringList &values) {
  try {
    auto sidecar = Exiv2::ImageFactory::create(
        Exiv2::ImageType::xmp,
        ImageFormats::sidecarPath(imagePath).toStdString());
    auto bag = std::make_unique<Exiv2::XmpArrayValue>(Exiv2::xmpBag);
    for (const QString &value : values)
      bag->read(value.toStdString());
    Exiv2::XmpData xmpData;
    xmpData.add(Exiv2::XmpKey(key.toStdString()), bag.get());
    sidecar->setXmpData(xmpData);
    sidecar->writeMetadata();
    return true;
  } catch (const Exiv2::Error &) {
    return false;
  }
}

/// All values of one XMP key, without the sidecar overlay.
QStringList rawXmpValueList(const QString &path, const QString &key) {
  QStringList values;
  try {
    auto image = Exiv2::ImageFactory::open(path.toStdString());
    image->readMetadata();
    for (const auto &entry : image->xmpData()) {
      if (entry.key() != key.toStdString())
        continue;
      if (entry.typeId() != Exiv2::langAlt && entry.count() > 1) {
        for (size_t i = 0; i < entry.count(); ++i)
          values << QString::fromStdString(entry.toString(i));
      } else {
        values << QString::fromStdString(entry.toString());
      }
    }
  } catch (const Exiv2::Error &) {
  }
  return values;
}

} // namespace

class TestMetadataHandle : public QObject {
  Q_OBJECT

private slots:
  void heicWritesSidecar_ac4();
  void heicXmpEditSurvives_ac4();
  void heicExifEditAfterSidecar_ac4();
  void heicSidecarOnlyChanges_ac4();
  void gpsAndExifTogether_ac4();
  void multiValueSubjectKept_ac4();
  void gpsRemoval_ac4();
  void repeatedSave_ac4();
  void sidecarOverrides_ac5();
  void heicGpsOverlay_ac5();
  void langAltDisplay_ac5();
  void renameMovesSidecar_ac7();
  void jpegInFile_ac9();
  void bmpNotWritable_ac9();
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

void TestMetadataHandle::heicXmpEditSurvives_ac4() {
  // image-formats-heic AC-4: an XMP edit of a LangAlt key (Xmp.dc.rights)
  // survives save and reopen, and the HEIC file stays byte for byte unchanged.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  Photo photo(heic);
  QVERIFY(photo.writeXmp(QStringLiteral("Xmp.dc.rights"),
                         QStringLiteral("Edited Rights")));
  QCOMPARE(fileHash(heic), before);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  QCOMPARE(xmpDisplayText(handle->xmpData()[QStringLiteral("Xmp.dc.rights")
                                                .toStdString()]),
           QStringLiteral("Edited Rights"));
  QCOMPARE(photo.getCopyright(), QStringLiteral("Edited Rights"));
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::heicExifEditAfterSidecar_ac4() {
  // image-formats-heic AC-4: an Exif edit on a HEIC file that already has a
  // sidecar survives save and reopen; the sidecar's other values and the HEIC
  // file stay unchanged.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.dc.rights"),
                          QStringLiteral("Sidecar Rights")));

  Photo photo(heic);
  QVERIFY(photo.writeExif(QStringLiteral("Exif.Image.Artist"),
                          QStringLiteral("New Artist")));
  QCOMPARE(fileHash(heic), before);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.Image.Artist")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("New Artist"));
  QCOMPARE(xmpDisplayText(handle->xmpData()[QStringLiteral("Xmp.dc.rights")
                                                .toStdString()]),
           QStringLiteral("Sidecar Rights"));
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::heicSidecarOnlyChanges_ac4() {
  // image-formats-heic AC-4: only what changed since open() is written to the
  // sidecar; unchanged embedded Exif values are not dumped there.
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
  QVERIFY(rawXmpValue(sidecar, QStringLiteral("Xmp.dc.creator")).isEmpty());
  QVERIFY(rawXmpValue(sidecar, QStringLiteral("Xmp.dc.rights")).isEmpty());
  QVERIFY(rawXmpValue(sidecar, QStringLiteral("Xmp.exif.GPSLatitude")).isEmpty());

  QFile sidecarFile(sidecar);
  QVERIFY(sidecarFile.open(QIODevice::ReadOnly));
  const QByteArray sidecarContent = sidecarFile.readAll();
  QVERIFY(!sidecarContent.contains("Test Copyright"));
  QVERIFY(!sidecarContent.contains("Tester"));
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::gpsAndExifTogether_ac4() {
  // image-formats-heic AC-4: Artist, Copyright and GPS written in one go all
  // survive save and reopen, because Exif is diffed as a full XMP mapping.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  RzMetadata::DefaultMetaStruct meta;
  meta.exifDefault[QStringLiteral("Exif.Image.Artist")] =
      QStringLiteral("Gps Artist");
  meta.exifDefault[QStringLiteral("Exif.Image.Copyright")] =
      QStringLiteral("Gps Copyright");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitude")] =
      QStringLiteral("52/1 31/1 30/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitudeRef")] =
      QStringLiteral("N");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitude")] =
      QStringLiteral("13/1 24/1 0/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitudeRef")] =
      QStringLiteral("E");

  Photo photo(heic);
  QVERIFY(photo.writeAllMetadata(meta));
  QCOMPARE(fileHash(heic), before);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.Image.Artist")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("Gps Artist"));
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.Image.Copyright")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("Gps Copyright"));
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.GPSInfo.GPSLatitudeRef")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("N"));
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::multiValueSubjectKept_ac4() {
  // image-formats-heic AC-4: a multi-value sidecar key (Xmp.dc.subject) is
  // compared as a whole and survives a save of an unrelated XMP key.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);
  QVERIFY(writeRawSidecarValues(heic, QStringLiteral("Xmp.dc.subject"),
                                {QStringLiteral("alpha"),
                                 QStringLiteral("beta")}));

  Photo photo(heic);
  QVERIFY(photo.writeXmp(QStringLiteral("Xmp.xmp.Rating"),
                         QStringLiteral("4")));
  QCOMPARE(fileHash(heic), before);

  const QString sidecar = ImageFormats::sidecarPath(heic);
  QCOMPARE(rawXmpValueList(sidecar, QStringLiteral("Xmp.dc.subject")),
           QStringList({QStringLiteral("alpha"), QStringLiteral("beta")}));
  QCOMPARE(rawXmpValue(sidecar, QStringLiteral("Xmp.xmp.Rating")),
           QStringLiteral("4"));
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::gpsRemoval_ac4() {
  // image-formats-heic AC-4: removing the four GPS Exif keys removes their XMP
  // representation from the sidecar, so neither comes back on reopen.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  RzMetadata::DefaultMetaStruct meta;
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitude")] =
      QStringLiteral("52/1 31/1 30/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitudeRef")] =
      QStringLiteral("N");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitude")] =
      QStringLiteral("13/1 24/1 0/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitudeRef")] =
      QStringLiteral("E");

  Photo photo(heic);
  QVERIFY(photo.writeAllMetadata(meta));

  const QStringList gpsKeys = {
      QStringLiteral("Exif.GPSInfo.GPSLatitude"),
      QStringLiteral("Exif.GPSInfo.GPSLatitudeRef"),
      QStringLiteral("Exif.GPSInfo.GPSLongitude"),
      QStringLiteral("Exif.GPSInfo.GPSLongitudeRef")};
  QVERIFY(photo.writeAllMetadata(RzMetadata::DefaultMetaStruct(), gpsKeys));
  QCOMPARE(fileHash(heic), before);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  QVERIFY(!QFile::exists(ImageFormats::sidecarPath(heic)));
  QVERIFY(handle->exifData().findKey(
              Exiv2::ExifKey("Exif.GPSInfo.GPSLatitude")) ==
          handle->exifData().end());
  QVERIFY(handle->xmpData().findKey(Exiv2::XmpKey("Xmp.exif.GPSLatitude")) ==
          handle->xmpData().end());
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::repeatedSave_ac4() {
  // image-formats-heic AC-4: after a successful save() the snapshots follow the
  // written state, so a second save() of the same handle carries only its own
  // change and the later Exif edit wins over the earlier XMP edit.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  handle->xmpData()[QStringLiteral("Xmp.dc.rights").toStdString()] =
      "First XMP";
  handle->save();
  handle->exifData()[QStringLiteral("Exif.Image.Copyright").toStdString()] =
      "Second Exif";
  handle->save();
  QCOMPARE(fileHash(heic), before);

  auto reopened = MetadataHandle::open(heic);
  QVERIFY(reopened);
  QCOMPARE(xmpDisplayText(reopened->xmpData()[QStringLiteral("Xmp.dc.rights")
                                                  .toStdString()]),
           QStringLiteral("Second Exif"));
  QCOMPARE(fileHash(heic), before);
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

void TestMetadataHandle::heicGpsOverlay_ac5() {
  // image-formats-heic AC-5: GPS written through Exif appears as GPS on reopen,
  // because save() stores it in the sidecar and open() overlays it again.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  const QByteArray before = fileHash(heic);

  RzMetadata::DefaultMetaStruct meta;
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitude")] =
      QStringLiteral("52/1 31/1 30/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLatitudeRef")] =
      QStringLiteral("N");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitude")] =
      QStringLiteral("13/1 24/1 0/1");
  meta.exifDefault[QStringLiteral("Exif.GPSInfo.GPSLongitudeRef")] =
      QStringLiteral("E");

  Photo photo(heic);
  QVERIFY(photo.writeAllMetadata(meta));
  QCOMPARE(fileHash(heic), before);

  auto handle = MetadataHandle::open(heic);
  QVERIFY(handle);
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.GPSInfo.GPSLatitudeRef")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("N"));
  QCOMPARE(QString::fromStdString(handle->exifData()
                                      [QStringLiteral("Exif.GPSInfo.GPSLongitudeRef")
                                           .toStdString()]
                                          .toString()),
           QStringLiteral("E"));

  Photo reader(heic);
  const QPointF latLon = reader.getGpsLatLon();
  QVERIFY(qAbs(latLon.x() - 52.525) < 0.01);
  QVERIFY(qAbs(latLon.y() - 13.4) < 0.01);
  QCOMPARE(fileHash(heic), before);
}

void TestMetadataHandle::langAltDisplay_ac5() {
  // image-formats-heic AC-5: a LangAlt value such as Xmp.dc.rights is shown as
  // its x-default text, without the lang="x-default" prefix.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString heic = copySampleHeic(temp);
  QVERIFY(!heic.isEmpty());
  QVERIFY(writeRawSidecar(heic, QStringLiteral("Xmp.dc.rights"),
                          QStringLiteral("Sidecar Rights")));
  const QString sidecar = ImageFormats::sidecarPath(heic);
  // The raw value carries the language qualifier ...
  QVERIFY(rawXmpValue(sidecar, QStringLiteral("Xmp.dc.rights"))
              .contains(QStringLiteral("lang=")));

  // ... the display text does not.
  Photo reader(heic);
  QCOMPARE(reader.getCopyright(), QStringLiteral("Sidecar Rights"));
  QCOMPARE(reader.readSummary().copyright, QStringLiteral("Sidecar Rights"));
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

void TestMetadataHandle::bmpNotWritable_ac9() {
  // image-formats-heic AC-9: BMP carries no writable metadata, so save() throws
  // and no sidecar is created.
  QTemporaryDir temp;
  QVERIFY(temp.isValid());
  const QString path =
      QDir::cleanPath(QDir(temp.path()).filePath(QStringLiteral("photo.bmp")));
  QImage image(16, 16, QImage::Format_RGB32);
  image.fill(Qt::green);
  QVERIFY(image.save(path, "BMP"));

  auto handle = MetadataHandle::open(path);
  QVERIFY(handle);
  QVERIFY_THROWS_EXCEPTION(Exiv2::Error, handle->save());
  QVERIFY(!QFile::exists(ImageFormats::sidecarPath(path)));
}

int main(int argc, char *argv[]) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-metadata-handle");
  TestMetadataHandle test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_metadata_handle.moc"
