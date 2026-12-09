/**
 * SPDX-FileComment: Tests for the shared image format definition
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file test_image_formats.cpp
 * @brief Tests for the readable suffixes and the metadata write mode
 * (image-formats-heic AC-1, image-formats-heic AC-9). The indexer and the Qt
 * image plugins are checked elsewhere.
 * @version 0.1.0
 * @date 2026-12-09
 *
 * @author ZHENG Robert
 * @license MIT License
 */
#include <QtTest>

#include <QCoreApplication>
#include <QFileInfo>
#include <QImageReader>
#include <QStringList>

#include "ImageFormats.hpp"

class TestImageFormats : public QObject {
  Q_OBJECT

private slots:
  void readable_ac1();
  void formatsTable_ac1();
  void formatsWrite_ac9();
};

void TestImageFormats::readable_ac1() {
  // image-formats-heic AC-1: exactly the eight suffixes are readable, in any
  // spelling; webp and unknown formats are not.
  const QStringList expected = {"jpg",  "jpeg", "png",  "tif",
                                "tiff", "bmp",  "heic", "heif"};
  QCOMPARE(ImageFormats::readableSuffixes(), expected);

  for (const QString &suffix : expected) {
    QVERIFY2(ImageFormats::isReadable("photo." + suffix),
             qPrintable(suffix));
    QVERIFY2(ImageFormats::isReadable("photo." + suffix.toUpper()),
             qPrintable(suffix.toUpper()));
  }
  QVERIFY(ImageFormats::isReadable("IMG_0001.HEIC"));
  QVERIFY(ImageFormats::isReadable("a.Tif"));
  QVERIFY(!ImageFormats::isReadable("photo.webp"));
  QVERIFY(!ImageFormats::isReadable("photo.WEBP"));
  QVERIFY(!ImageFormats::isReadable("photo.gif"));
  QVERIFY(!ImageFormats::isReadable("photo"));

  // The name filters match the readable suffixes.
  QStringList filters = ImageFormats::nameFilters();
  QCOMPARE(filters.size(), expected.size());
  QVERIFY(filters.contains("*.heic"));
  QVERIFY(filters.contains("*.jpeg"));
  QVERIFY(!filters.contains("*.webp"));
}

void TestImageFormats::formatsTable_ac1() {
  // image-formats-heic AC-1: hasMetadataRead excludes only BMP; the sidecar
  // path appends ".xmp"; canDecode decides by suffix (with aliases) without
  // touching the file, so a missing file is not "unsupported".
  QVERIFY(ImageFormats::hasMetadataRead("photo.jpg"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.JPEG"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.png"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.tif"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.TIFF"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.heic"));
  QVERIFY(ImageFormats::hasMetadataRead("photo.HEIF"));
  QVERIFY(!ImageFormats::hasMetadataRead("photo.bmp"));
  QVERIFY(!ImageFormats::hasMetadataRead("photo.webp"));

  QCOMPARE(ImageFormats::sidecarPath("IMG_0001.HEIC"),
           QStringLiteral("IMG_0001.HEIC.xmp"));

  const QStringList supported = []() {
    QStringList list;
    for (const QByteArray &format : QImageReader::supportedImageFormats())
      list << QString::fromLatin1(format).toLower();
    return list;
  }();
  auto normalized = [](QString suffix) {
    suffix = suffix.toLower();
    if (suffix == QLatin1String("jpg"))
      return QStringLiteral("jpeg");
    if (suffix == QLatin1String("tif"))
      return QStringLiteral("tiff");
    if (suffix == QLatin1String("heif"))
      return QStringLiteral("heic");
    return suffix;
  };
  const auto canDecodeBySuffix = [&](const QString &path) {
    return supported.contains(normalized(QFileInfo(path).suffix()));
  };

  // None of these files exists: the decision is purely the suffix.
  QCOMPARE(ImageFormats::canDecode("/nonexistent/photo.heic"),
           canDecodeBySuffix("photo.heic"));
  QCOMPARE(ImageFormats::canDecode("/nonexistent/photo.HEIF"),
           canDecodeBySuffix("photo.heif"));
  QCOMPARE(ImageFormats::canDecode("/nonexistent/photo.tif"),
           canDecodeBySuffix("photo.tif"));
  QCOMPARE(ImageFormats::canDecode("/nonexistent/photo.jpg"),
           canDecodeBySuffix("photo.jpg"));
  QVERIFY(ImageFormats::canDecode("/nonexistent/photo.png"));
  QVERIFY(!ImageFormats::canDecode("/nonexistent/photo.unknown"));
}

void TestImageFormats::formatsWrite_ac9() {
  // image-formats-heic AC-9: JPEG, PNG and TIFF keep their metadata in the
  // file; BMP and unknown formats are not written; HEIC/HEIF use the sidecar.
  using ImageFormats::MetadataWrite;
  QCOMPARE(ImageFormats::metadataWrite("photo.jpg"), MetadataWrite::InFile);
  QCOMPARE(ImageFormats::metadataWrite("photo.JPEG"), MetadataWrite::InFile);
  QCOMPARE(ImageFormats::metadataWrite("photo.png"), MetadataWrite::InFile);
  QCOMPARE(ImageFormats::metadataWrite("photo.tif"), MetadataWrite::InFile);
  QCOMPARE(ImageFormats::metadataWrite("photo.TIFF"), MetadataWrite::InFile);
  QCOMPARE(ImageFormats::metadataWrite("photo.heic"), MetadataWrite::Sidecar);
  QCOMPARE(ImageFormats::metadataWrite("photo.HEIF"), MetadataWrite::Sidecar);
  QCOMPARE(ImageFormats::metadataWrite("photo.bmp"), MetadataWrite::None);
  QCOMPARE(ImageFormats::metadataWrite("photo.webp"), MetadataWrite::None);
  QCOMPARE(ImageFormats::metadataWrite("photo"), MetadataWrite::None);
}

int main(int argc, char *argv[]) {
  QCoreApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-image-formats");
  TestImageFormats test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_image_formats.moc"
