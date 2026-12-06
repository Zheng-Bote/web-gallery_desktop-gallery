<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [Bundled data](#bundled-data)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->

# Bundled data

| File | Content | Source |
| --- | --- | --- |
| `countries.json` | Country names, codes, capitals, regions | [mledoze/countries](https://github.com/mledoze/countries) (ODbL 1.0), as bundled in the Crow reverse-geocoder (`crates/regeocode/data`) |
| `emoji_flags.json` | Flag emoji and code points per country code | Crow reverse-geocoder (`crates/regeocode/data`) |
| `countryInfo.txt` | Continent code and spoken languages (ordered by number of speakers) per country; used for `Xmp.photoshop.Continent` and the local-language lookup | [GeoNames](https://download.geonames.org/export/dump/countryInfo.txt) (CC BY 4.0), downloaded 2026-12-06, SHA-256 `79f8f59ea01cbb40438bf1856dd6c2ff201f03f8fc72d0530b2646aaf603ef04` |
| `default-geocoding.ini` | Built-in Nominatim configuration for the address lookup without an encrypted geocoding configuration | this project |

Keep `countries.json` and `emoji_flags.json` identical to the reverse-geocoder
copies so both tools write the same metadata. `countryInfo.txt` is not yet used
by the reverse-geocoder: there `Continent` is still the `countries.json`
region (e.g. `Americas`) and the local language comes from a fixed table.
