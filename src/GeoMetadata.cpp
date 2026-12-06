/**
 * SPDX-FileComment: Implementation of the location metadata mapping
 * SPDX-FileType: SOURCE
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GeoMetadata.cpp
 * @brief Implementation of the location metadata mapping.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#include "GeoMetadata.hpp"

#include <QDebug>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>

namespace GeoMetadata {
namespace {

struct Country {
  QString name;        ///< name.common
  QString cca3;        ///< ISO 3166-1 alpha-3
  QString capital;     ///< First capital
  QString continent;   ///< Continent name from GeoNames, e.g. "Europe"
  QString language;    ///< Main spoken language from GeoNames, e.g. "de"
  QString flagUnicode; ///< Flag code points, e.g. "U+1F1E9 U+1F1EA"
};

QJsonDocument readJson(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    qWarning() << "[GeoMetadata] Cannot read" << path;
    return {};
  }
  return QJsonDocument::fromJson(file.readAll());
}

/// English names of the GeoNames continent codes.
QString continentName(const QString &code) {
  static const QHash<QString, QString> names = {
      {"AF", "Africa"},        {"AN", "Antarctica"}, {"AS", "Asia"},
      {"EU", "Europe"},        {"NA", "North America"},
      {"OC", "Oceania"},       {"SA", "South America"}};
  return names.value(code);
}

/// Language tag for the lookup: the primary subtag ("de-CH" -> "de"),
/// except Chinese, where the region selects the script ("zh-TW").
QString lookupLanguage(const QString &tag) {
  if (tag.startsWith("zh-"))
    return tag;
  return tag.section('-', 0, 0).toLower();
}

/// Adds continent and language from GeoNames countryInfo.txt
/// (tab-separated; column 0 ISO, 8 continent, 15 languages).
void addGeoNames(QHash<QString, Country> &out) {
  QFile file(":/resources/data/countryInfo.txt");
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    qWarning() << "[GeoMetadata] Cannot read" << file.fileName();
    return;
  }
  while (!file.atEnd()) {
    const QString line = QString::fromUtf8(file.readLine()).trimmed();
    if (line.isEmpty() || line.startsWith('#'))
      continue;
    const QStringList cols = line.split('\t');
    if (cols.size() < 16)
      continue;
    Country &country = out[cols[0].toUpper()];
    country.continent = continentName(cols[8]);
    country.language = lookupLanguage(cols[15].section(',', 0, 0).trimmed());
  }
}

/// Country data indexed by upper-case alpha-2 code, loaded once.
const QHash<QString, Country> &countries() {
  static const QHash<QString, Country> data = [] {
    QHash<QString, Country> out;
    for (const QJsonValue &v :
         readJson(":/resources/data/countries.json").array()) {
      const QJsonObject o = v.toObject();
      const QString cca2 = o["cca2"].toString().toUpper();
      if (cca2.isEmpty())
        continue;
      out.insert(cca2, {o["name"].toObject()["common"].toString(),
                        o["cca3"].toString(),
                        o["capital"].toArray().first().toString(),
                        QString(), QString(), QString()});
    }
    addGeoNames(out);
    const QJsonObject flags =
        readJson(":/resources/data/emoji_flags.json").object();
    for (auto it = flags.begin(); it != flags.end(); ++it) {
      const auto country = out.find(it.key().toUpper());
      if (country != out.end())
        country->flagUnicode = it.value().toObject().value("emojiUnicode").toString();
    }
    return out;
  }();
  return data;
}

} // namespace

RzMetadata::DefaultMetaStruct build(const QJsonObject &result,
                                    const QString &timezone) {
  RzMetadata::DefaultMetaStruct meta;
  auto &xmp = meta.xmpDefault;
  auto &iptc = meta.iptcDefault;

  const QString code = result["country_code"].toString().toUpper();
  xmp["Xmp.dc.AddressEnglish"] = result["address_english"].toString();
  xmp["Xmp.dc.AddressLocal"] = result["address_local"].toString();
  xmp["Xmp.dc.CountryCode"] = code;

  if (!code.isEmpty()) {
    xmp["Xmp.photoshop.CountryCode"] = code;
    iptc["Iptc.Application2.CountryCode"] = code;
    if (const auto it = countries().constFind(code);
        it != countries().cend()) {
      xmp["Xmp.photoshop.Country"] = it->name;
      xmp["Xmp.photoshop.Cca2"] = code;
      xmp["Xmp.photoshop.Cca3"] = it->cca3;
      xmp["Xmp.photoshop.Capital"] = it->capital;
      xmp["Xmp.photoshop.Continent"] = it->continent;
      xmp["Xmp.photoshop.FlagUnicode"] = it->flagUnicode;
    }
  }

  // English details use the standard fields.
  const QJsonObject english = result["details"].toObject();
  const QString country = english["country"].toString();
  if (xmp.value("Xmp.photoshop.Country").isEmpty())
    xmp["Xmp.photoshop.Country"] = country;
  iptc["Iptc.Application2.CountryName"] = country;
  xmp["Xmp.photoshop.State"] = english["state"].toString();
  iptc["Iptc.Application2.ProvinceState"] = english["state"].toString();
  xmp["Xmp.photoshop.City"] = english["city"].toString();
  iptc["Iptc.Application2.City"] = english["city"].toString();

  // Local details get separate XMP fields.
  const QJsonObject local = result["details_local"].toObject();
  xmp["Xmp.photoshop.CountryLocal"] = local["country"].toString();
  xmp["Xmp.photoshop.StateLocal"] = local["state"].toString();
  xmp["Xmp.photoshop.CityLocal"] = local["city"].toString();

  xmp["Xmp.photoshop.Timezone"] = timezone;
  return meta;
}

QString localLanguage(const QString &countryCode) {
  return countries().value(countryCode.toUpper()).language;
}

QStringList managedKeys() {
  return {
      "Xmp.dc.AddressEnglish",        "Xmp.dc.AddressLocal",
      "Xmp.dc.CountryCode",           "Xmp.photoshop.Country",
      "Xmp.photoshop.CountryCode",    "Xmp.photoshop.State",
      "Xmp.photoshop.City",           "Xmp.photoshop.Continent",
      "Xmp.photoshop.Cca2",           "Xmp.photoshop.Cca3",
      "Xmp.photoshop.Capital",        "Xmp.photoshop.Timezone",
      "Xmp.photoshop.FlagUnicode",    "Xmp.photoshop.CountryLocal",
      "Xmp.photoshop.StateLocal",     "Xmp.photoshop.CityLocal",
      "Iptc.Application2.CountryCode", "Iptc.Application2.CountryName",
      "Iptc.Application2.ProvinceState", "Iptc.Application2.City",
      // Obsolete fields of earlier versions
      "Xmp.dc.address_english",       "Xmp.dc.address_local",
      "Xmp.dc.country_code",          "Xmp.dc.timezone"};
}

} // namespace GeoMetadata
