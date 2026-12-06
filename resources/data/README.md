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
| `default-geocoding.ini` | Built-in Nominatim configuration for the address lookup without an encrypted geocoding configuration | this project |

Keep `countries.json` and `emoji_flags.json` identical to the reverse-geocoder
copies so both tools write the same metadata.
