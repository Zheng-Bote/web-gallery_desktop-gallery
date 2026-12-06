/**
 * SPDX-FileComment: Location metadata built from reverse-geocoding results
 * SPDX-FileType: HEADER
 * SPDX-FileContributor: ZHENG Robert
 * SPDX-FileCopyrightText: 2026 ZHENG Robert
 * SPDX-License-Identifier: MIT
 *
 * @file GeoMetadata.hpp
 * @brief Location metadata built from reverse-geocoding results.
 * @version 1.0.0
 * @date 2026-12-06
 *
 * @author ZHENG Robert (robert@hase-zheng.net)
 * @copyright Copyright (c) 2026 ZHENG Robert
 *
 * @license MIT License
 */
#pragma once

#include "rz_metadata.hpp"

#include <QJsonObject>
#include <QString>
#include <QStringList>

/**
 * @namespace GeoMetadata
 * @brief Maps a reverse-geocoding result to XMP/IPTC location fields.
 *
 * The mapping follows the Crow reverse-geocoder photo CLI. Country details
 * (name, cca3, capital, flag) come from the bundled `countries.json` /
 * `emoji_flags.json` resources, continent and spoken language from the
 * bundled GeoNames `countryInfo.txt`; no network request is made. All
 * functions are thread-safe.
 */
namespace GeoMetadata {

/**
 * @brief Build the location metadata.
 * @param result The `result` object of a geocoding lookup with
 *               `address_english`, `address_local`, `country_code`,
 *               `details` and `details_local`.
 * @param timezone Timezone ID, e.g. "Europe/Berlin" (may be empty).
 * @return The metadata to write; empty values are not written.
 */
RzMetadata::DefaultMetaStruct build(const QJsonObject &result,
                                    const QString &timezone);

/**
 * @brief Language for the local-language lookup of a country.
 *
 * The most spoken language from GeoNames as a primary language subtag
 * (e.g. "de" for CH); Chinese keeps its region ("zh-TW").
 * @param countryCode ISO 3166-1 alpha-2 code, any case.
 * @return The language, or an empty string if unknown.
 */
QString localLanguage(const QString &countryCode);

/**
 * @brief All keys written by build() plus obsolete legacy location keys.
 *
 * Removing them before writing ensures no stale value survives a lookup.
 * @return The keys.
 */
QStringList managedKeys();

} // namespace GeoMetadata
