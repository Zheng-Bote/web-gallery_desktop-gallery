/**
 * SPDX-FileComment: Implementation of the ThumbnailDelegate class
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file ThumbnailDelegate.cpp
 * @brief Implementation of the ThumbnailDelegate class.
 * @version 1.0.0
 * @date 2026-03-07
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "ThumbnailDelegate.hpp"
#include "ImageFormats.hpp"

#include <QAbstractItemModel>
#include <QApplication>
#include <QDebug>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QPixmap>
#include <QPixmapCache>
#include <QPointer>
#include <QThreadPool> // Fix: Warning in previous versions

ThumbnailDelegate::ThumbnailDelegate(QObject *parent)
    : QStyledItemDelegate(parent) {
  // Increase cache to approx. 300 MB
  QPixmapCache::setCacheLimit(300 * 1024);
}

QSize ThumbnailDelegate::sizeHint(const QStyleOptionViewItem &,
                                  const QModelIndex &) const {
  return QSize(250, 250);
}

void ThumbnailDelegate::paint(QPainter *painter,
                              const QStyleOptionViewItem &option,
                              const QModelIndex &index) const {
  QModelIndex pathIndex = index.model()->index(index.row(), 1);
  QString filePath = pathIndex.data().toString();
  QString cacheKey = "thumb_" + filePath;

  painter->save();
  painter->setClipRect(option.rect);

  if (option.state & QStyle::State_Selected) {
    painter->fillRect(option.rect, option.palette.highlight());
  } else {
    painter->fillRect(option.rect, option.palette.base());
  }

  QPixmap pixmap;
  if (QPixmapCache::find(cacheKey, &pixmap)) {
    QRect rect = option.rect;
    rect.setBottom(rect.bottom() - 30);

    QSize pSize = pixmap.size();
    pSize.scale(rect.size(), Qt::KeepAspectRatio);

    int x = rect.x() + (rect.width() - pSize.width()) / 2;
    int y = rect.y() + (rect.height() - pSize.height()) / 2;

    painter->drawPixmap(x, y, pSize.width(), pSize.height(), pixmap);
  } else {
    QRect placeholderRect = option.rect.adjusted(10, 10, -10, -40);
    painter->setPen(Qt::lightGray);
    painter->drawRect(placeholderRect);

    QFont f = painter->font();
    f.setPointSize(8);
    painter->setFont(f);
    painter->drawText(option.rect.adjusted(0, -20, 0, 0), Qt::AlignCenter,
                      "Loading...");

    if (!m_loadingCacheKeys.contains(cacheKey)) {
      m_loadingCacheKeys.insert(cacheKey);
      QPointer<QWidget> safeViewport(const_cast<QWidget *>(option.widget));
      QPointer<const ThumbnailDelegate> safeSelf(this);

      QThreadPool::globalInstance()->start(
          [filePath, cacheKey, safeViewport, safeSelf]() {
            QImage img;
            bool decodeMissing = false;
            QFileInfo fi(filePath);
            if (fi.exists()) {
              QImageReader reader(filePath);
              reader.setAutoTransform(true);
              if (reader.canRead()) {
                QSize originalSize = reader.size();
                QSize targetSize(300, 300);

                if (originalSize.isValid() &&
                    (originalSize.width() > targetSize.width() ||
                     originalSize.height() > targetSize.height())) {
                  reader.setScaledSize(
                      originalSize.scaled(targetSize, Qt::KeepAspectRatio));
                }

                img = reader.read();
              }
              if (img.isNull() && !ImageFormats::canDecode(filePath))
                decodeMissing = true;
            }

            QMetaObject::invokeMethod(
                qApp,
                [safeViewport, safeSelf, cacheKey, decodeMissing,
                 img = std::move(img)]() {
                  if (safeSelf) {
                    safeSelf->m_loadingCacheKeys.remove(cacheKey);
                  }
                  if (decodeMissing) {
                    // image-formats-heic AC-3: no decoder for this file (for
                    // example HEIC without the HEIF plugin). Cache a
                    // placeholder with the hint instead of "Loading..." forever.
                    QPixmap placeholder(300, 300);
                    placeholder.fill(Qt::transparent);
                    QPainter placeholderPainter(&placeholder);
                    placeholderPainter.setPen(Qt::lightGray);
                    placeholderPainter.drawRect(
                        placeholder.rect().adjusted(4, 4, -4, -4));
                    const QIcon icon(QStringLiteral(
                        ":/resources/img/icons8-image-file-50.png"));
                    icon.paint(&placeholderPainter, QRect(126, 60, 48, 48),
                               Qt::AlignCenter, QIcon::Disabled);
                    QFont font = placeholderPainter.font();
                    font.setPointSize(12);
                    placeholderPainter.setFont(font);
                    placeholderPainter.setPen(Qt::gray);
                    placeholderPainter.drawText(
                        placeholder.rect().adjusted(10, 120, -10, 0),
                        Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap,
                        QCoreApplication::translate("ThumbnailDelegate",
                                                    "HEIF plugin missing"));
                    placeholderPainter.end();
                    QPixmapCache::insert(cacheKey, placeholder);
                    if (safeViewport) {
                      safeViewport->update();
                    }
                    return;
                  }
                  if (!img.isNull()) {
                    QPixmap pm = QPixmap::fromImage(img);
                    QPixmapCache::insert(cacheKey, pm);
                    if (safeViewport) {
                      safeViewport->update();
                    }
                  }
                },
                Qt::QueuedConnection);
          });
    }
  }

  const int COL_COPYRIGHT = 8;
  const int COL_GPS = 9;

  int textY = option.rect.bottom() - 35;

  QFont overlayFont = painter->font();
  overlayFont.setPixelSize(10);
  overlayFont.setBold(true);
  painter->setFont(overlayFont);

  // Copyright (Red) - With smart display
  if (m_showCopyright) {
    QModelIndex idx = index.model()->index(index.row(), COL_COPYRIGHT);
    QString cp = idx.data().toString();
    if (!cp.isEmpty()) {
      painter->setPen(Qt::red);
      QRect rect = option.rect;
      rect.setBottom(textY);
      rect.setTop(textY - 15);

      // LOGIC FIX: Only add "© " if it's not already there.
      // Allows user to use "© Name", "Copyright Name" or just "Name".
      QString displayText = cp;
      if (!displayText.startsWith(QChar(0x00A9)) && // © Symbol
          !displayText.startsWith("(c)", Qt::CaseInsensitive) &&
          !displayText.startsWith("Copyright", Qt::CaseInsensitive)) {
        displayText = QString("© ") + displayText;
      }

      painter->drawText(rect, Qt::AlignCenter, displayText);
      textY -= 15;
    }
  }

  // GPS (DarkGreen)
  if (m_showGps) {
    QModelIndex idx = index.model()->index(index.row(), COL_GPS);
    QString gps = idx.data().toString();
    if (!gps.isEmpty()) {
      painter->setPen(Qt::darkGreen);
      QRect rect = option.rect;
      rect.setBottom(textY);
      rect.setTop(textY - 15);
      painter->drawText(rect, Qt::AlignCenter, gps);
    }
  }

  QRect textRect = option.rect;
  textRect.setTop(textRect.bottom() - 30);

  painter->setFont(option.font);
  painter->setPen((option.state & QStyle::State_Selected)
                      ? option.palette.highlightedText().color()
                      : option.palette.text().color());

  QString text = option.fontMetrics.elidedText(
      index.data().toString(), Qt::ElideMiddle, textRect.width() - 5);
  painter->drawText(textRect, Qt::AlignCenter, text);

  painter->restore();
}