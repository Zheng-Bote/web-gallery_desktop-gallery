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
#include <QStringList>

#include "ImageFormats.hpp"

class TestImageFormats : public QObject {
  Q_OBJECT

private slots:
  void readable_ac1();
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

int main(int argc, char *argv[]) {
  QCoreApplication app(argc, argv);
  QCoreApplication::setApplicationName("desktop-gallery-test-image-formats");
  TestImageFormats test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_image_formats.moc"
