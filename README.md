<div id="top" align="center">
<h1>Desktop-Gallery</h1>

<p>A high-performance, professional Desktop Picture Gallery and Image management tool.</p>
<p>Developed for Linux, macOS, and Windows.</p>

[Report Issue](https://github.com/Zheng-Bote/qt_desktop-gallery/issues) · [Request Feature](https://github.com/Zheng-Bote/qt_desktop-gallery/pulls)

[![MIT License](https://img.shields.io/badge/License-MIT-green.svg)](https://choosealicense.com/licenses/mit/)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows%20%7C%20macOS-lightgrey.svg)
[![GitHub release (latest by date)](https://img.shields.io/github/v/release/Zheng-Bote/qt_desktop-gallery?logo=GitHub)](https://github.com/Zheng-Bote/qt_desktop-gallery/releases)

</div>

<hr>
<!-- START doctoc generated TOC please keep comment here to allow auto update -->
<!-- DON'T EDIT THIS SECTION, INSTEAD RE-RUN doctoc TO UPDATE -->
**Table of Contents**

- [Description](#description)
  - [Key Features](#key-features)
    - [🚀 Performance & Core](#-performance--core)
    - [🌍 Geo-Intelligence](#-geo-intelligence)
    - [📝 Metadata Management](#-metadata-management)
    - [🖼️ Image Formats](#-image-formats)
    - [☁️ Export & Cloud](#-export--cloud)
    - [🌐 Internationalization](#-internationalization)
  - [see also](#see-also)
- [Status](#status)
- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Project Structure](#project-structure)
  - [Build Instructions](#build-instructions)
- [Documentation & Screenshots](#documentation--screenshots)
- [Architecture Overview](#architecture-overview)
  - [1. Technology Stack](#1-technology-stack)
  - [2. High-Level Architecture Diagram](#2-high-level-architecture-diagram)
  - [3. Detailed Architecture Diagrams](#3-detailed-architecture-diagrams)
    - [Context & Flow](#context--flow)
    - [Structure & Components](#structure--components)
    - [Systems Engineering Views](#systems-engineering-views)
- [Authors and License](#authors-and-license)
    - [Code Contributors](#code-contributors)

<!-- END doctoc generated TOC please keep comment here to allow auto update -->
  <hr>

# Description

[![Qt6](https://img.shields.io/badge/Qt-6.9+-41CD52?logo=qt)](https://www.qt.io/)
[![C++26](https://img.shields.io/badge/C++-26%20%7C%2023-blue?logo=cplusplus)](https://en.cppreference.com/w/cpp/26)
[![Version](https://img.shields.io/badge/version-1.2.0-informational)](CHANGELOG.md)

**Desktop-Gallery** is a powerful Picture Gallery and Image management tool built with **C++26 (Linux) / C++23 (Windows & macOS)** and **Qt6**. It is designed to handle large photo collections efficiently using a multithreaded architecture and a persistent local SQLite database.

Beyond viewing images, it serves as a comprehensive **Metadata Editor** and **Workflow Tool**, allowing photographers to synchronize EXIF/IPTC/XMP data, geocode images via OpenStreetMap/Regeocode adapters, visualize locations on an interactive map, and bulk-export assets to **WebP** and **AVIF** or upload them directly to a CrowQtServer ([Crow Web-Gallery](https://github.com/Zheng-Bote/web-gallery_webserver)) instance.

## Key Features

✅ runs on Linux
✅ runs on MacOS
✅ runs on Windows

### 🚀 Performance & Core

- **Database-Driven:** High-performance SQLite backend with caching for instant search and filtering.
- **Persistent Navigation:** Opened root folders, including whether they were opened recursively, are restored after a restart; the gallery reloads their images from the SQLite cache without a rescan.
- **Live Folder Watching:** Open folders are monitored with `QFileSystemWatcher`; new, changed and deleted images appear within seconds after a debounced incremental scan, with at most one scan running at a time. Removed subfolders of recursive roots stay removed across restarts.
- **Multithreading:** Asynchronous recursive folder scanning and thumbnail generation.
- **Cross-Platform:** Runs natively on Linux, macOS, and Windows.

### 🌍 Geo-Intelligence

- **Reverse Geocoding:** Automatically fetch address data (City, Street, Country) based on GPS coordinates using **OpenStreetMap (Nominatim)**. Batch lookups show their progress and can be cancelled at any time; the geocoding quota state (`quota_status.json`) is stored in the platform application data directory (`QStandardPaths::AppDataLocation`).
- **Interactive Map View:** Visualize selected images on a map using Leaflet.js integration.
- **GPS Data Management:** Read, write, and propagate GPS metadata.

### 📝 Metadata Management

- **Comprehensive Editor:** View and edit **EXIF**, **IPTC**, and **XMP** data.
- **Smart Synchronization:** Automatically syncs metadata between standards (e.g., changing EXIF Copyright updates IPTC and XMP fields instantly).
- **Bulk Operations:** Write default metadata (Copyright, Author) to multiple selected images at once.
- **Smart Rename:** Bulk rename files based on their creation timestamp.
- **Backup & Restore:** Before address lookup, default metadata writes and timestamp renaming, every affected file's Exif, IPTC and XMP data is saved as an Exiv2 `.exv` file under `<AppDataLocation>/backups` (one folder per operation with a `manifest.jsonl`; the 20 newest are kept). For HEIC/HEIF the XMP sidecar is saved instead (or its absence recorded); a restore writes the stored sidecar back or removes a sidecar that the operation created. A failed backup skips that file unchanged. **Metadata > Restore Backup...** lists the stored operations and restores one as a whole, including old file names, without blocking the window.

### 🖼️ Image Formats

- **Read:** `JPEG` (`.jpg`, `.jpeg`), `PNG` (`.png`), `TIFF` (`.tif`, `.tiff`),
  `BMP` (`.bmp`) and `HEIC/HEIF` (`.heic`, `.heif`), in lower, upper or mixed
  case.
- **WebP:** no longer read or indexed; WebP stays an export target. Existing
  WebP rows disappear from the cache on the next scan.
- **HEIC/HEIF metadata** is read with Exiv2. Address lookup, default metadata
  and edits in the detail view are written to the XMP sidecar
  `IMG_1234.heic.xmp` next to the image; the HEIC/HEIF file itself is never
  written. Values from the sidecar override the embedded values in the gallery,
  the detail view and the map. Because the image file stays untouched, an
  embedded value can be overridden through the sidecar but not removed.
  Rotation is disabled for HEIC/HEIF because it would re-encode the file.
- **HEIC/HEIF display** uses the Qt image plugin for pixels. On macOS the Qt
  Image Formats plugin `qmacheif` is used and bundled by `macdeployqt`. On
  Linux and Windows install `qt6-heic-image-plugin` or `kimageformats` with the
  HEIF plugin, or build
  [qt-heic-image-plugin](https://github.com/novomesk/qt-heic-image-plugin) with
  libheif; the plugin and libheif are LGPL, and libde265 (which decodes HEVC) is
  LGPL-3.0. Without the plugin the gallery
  still indexes HEIC/HEIF files and shows their metadata, but thumbnails and
  the detail view show a `HEIF plugin missing` placeholder and exports skip
  those files.

### ☁️ Export & Cloud

- **WebP & AVIF Bulk Export:** Convert images to **WebP** (`WebP/` subfolder) and **AVIF** (`AVIF/` subfolder, quality 75) in multiple sizes (`Original`, `480`, `680`/`640`, `800`, `1024`, `1280`) with resizing, timestamp renaming, and watermarking (`QImageWriter` with automatic `Magick++` fallback for AVIF).
- **Cloud Upload Client:** Integrated client to upload images and metadata to a CrowQtServer (supports JWT Auth & Refresh Tokens). A running login or upload can be cancelled at any time.

### 🌐 Internationalization

- i18n: Support for multiple languages (English, German).

## see also

| Product                                                                            | Description                                                              |
| ---------------------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| [CrowQtServer](https://github.com/Zheng-Bote/web-gallery_webserver)                | Crow ReST API Server with Qt6 & Worker (Inbox-Pattern) for Web-Gallery   |
| [Webserver Admin](https://github.com/Zheng-Bote/web-gallery_webserver-admin)       | extending CrowQtServer API Server to SCS (web-based user management etc) |
| [Web-Gallery frontend](https://github.com/Zheng-Bote/web-gallery_gallery-frontend) | Angular Web-Frontend for Web-Gallery                                     |
| [Desktop-Gallery](https://github.com/Zheng-Bote/web-gallery_desktop-gallery)       | Desktop-Gallery image management and uploader to Web-Gallery             |
| [CrowQtClient](https://github.com/Zheng-Bote/crow_webserver_desktop-client)        | simple Desktop Client to upload Pictures to the Web-Gallery              |
| [CliImgClient](https://github.com/Zheng-Bote/qt_files_photo-gallery)               | Commandline Batch Image processing and uploader to Web-Gallery           |

<p align="right">(<a href="#top">back to top</a>)</p>

# Status

![GitHub Created At](https://img.shields.io/github/created-at/Zheng-Bote/web-gallery_desktop-gallery)
[![GitHub release (latest by date)](https://img.shields.io/github/v/release/Zheng-Bote/web-gallery_desktop-gallery?logo=GitHub)](https://github.com/Zheng-Bote/web-gallery_desktop-gallery/releases)
![GitHub Release Date](https://img.shields.io/github/release-date/Zheng-Bote/web-gallery_desktop-gallery)
![Status](https://img.shields.io/badge/Status-stable-green)

![GitHub Issues](https://img.shields.io/github/issues/Zheng-Bote/web-gallery_desktop-gallery)
![GitHub Pull Requests](https://img.shields.io/github/issues-pr/Zheng-Bote/repo-template)

# Getting Started

## Prerequisites

To build this project, you need the following dependencies installed:

- **CMake** (3.25+)
- **C++ Compiler** supporting C++26 on Linux (GCC 14+/15+, Clang 18+) or C++23 on Windows/macOS (MSVC 2022, AppleClang)
- **Qt6** (Core, Gui, Widgets, Sql, Concurrent, Network, WebEngineWidgets, WebChannel, Positioning, LinguistTools)
- **Exiv2** (Library for EXIF/IPTC/XMP image metadata)
- **Magick++** (ImageMagick 7 / 6 C++ library for AVIF encoding fallback)
- **libcurl** (HTTP client for reverse geocoding adapters)
- **HEIC/HEIF decoding** (optional runtime plugin, see *Image Formats* above): on macOS the Qt Image Formats plugin `qmacheif`; on Linux and Windows `qt6-heic-image-plugin` or `kimageformats` with the HEIF plugin (LGPL)

## Project Structure

```
.
├── CMakeLists.txt # Main build configuration
├── LICENSE # MIT License
├── README.md # Project documentation
├── configure
│   └── rz_config.hpp.in # Version and Project defines
├── i18n # Translation files (.ts and .qm)
│   ├── gallery_de.ts
│   └── gallery_en.ts
├── include # Header files (.hpp)
│   ├── DatabaseManager.hpp # SQLite encapsulation
│   ├── LoginDialog.hpp # Server Auth UI
│   ├── MapWindow.hpp # QWebEngine Map View
│   ├── MainWindow.hpp # Main GUI Logic
│   ├── UploadManager.hpp # Network/Upload Logic
│   ├── rz_metadata.hpp # Metadata Definitions & Mappings
│   └── rz_photo.hpp # Image & Exiv2 Wrapper
├── resources # Icons and Assets
│   └── img
├── src # Source files (.cpp)
│   ├── DatabaseManager.cpp
│   ├── ImageIndexer.cpp # Multithreaded Scanner
│   ├── MainWindow.cpp
│   ├── MapWindow.cpp
│   ├── ThumbnailDelegate.cpp # Custom Grid Rendering
│   ├── UploadManager.cpp
│   ├── main.cpp # Entry Point
│   ├── picture_widget.cpp # Detail View
│   └── rz_photo.cpp # Exiv2 Implementation
```

## Build Instructions

```bash
# 1. Clone the repository
git clone [https://github.com/Zheng-Bote/qt_desktop-gallery.git](https://github.com/Zheng-Bote/qt_desktop-gallery.git)
cd qt_desktop-gallery

# 2. Create build directory
mkdir build && cd build

# 3. Configure with CMake
cmake ..

# 4. Build
cmake --build .

# 5. Create macOS DMG Installer (macOS only)
# Make sure you have the required Qt modules installed (including WebEngineWidgets, Positioning, WebChannel)
./create_dmg.sh
```

<p align="right">(<a href="#top">back to top</a>)</p>

# Documentation & Screenshots

> \[!NOTE]
> please visit [Desktop-Gallery Github Pages](https://zheng-bote.github.io/web-gallery_desktop-gallery/) for more.

![App Screenshot Linux](docs/about.png)
![App Screenshot MacOS](docs/macos.png)

# Architecture Overview

**Desktop-Gallery** is a high-performance, multithreaded desktop application designed for managing, editing, and distributing digital photography. It is built using **modern C++ (C++26 on Linux / C++23 on Windows & macOS)** and the **Qt 6 Framework**, following **Spec-Driven Development (SpecDD constitution, checked with the `sdd` CLI)**.

The application follows a **Model-View-Controller (MVC)** architectural pattern, leveraging Qt's efficient signal/slot mechanism for event-driven communication and SQLite for persistent data storage.

## 1. Technology Stack

- **Language:** C++26 (Linux) / C++23 (Windows, macOS)
- **GUI Framework:** Qt 6.x (Widgets, GUI, Core)
- **Database:** SQLite 3 (via QtSql, WAL mode with incremental `file_mtime` indexing)
- **Concurrency:** QtConcurrent / QThreadPool
- **Networking:** QtNetwork (REST API / Multipart Uploads) & libcurl (`regeocode`)
- **Web Engine:** QtWebEngine (Chromium-based) for Map rendering
- **Metadata & Image Libraries:** Exiv2 (via custom `Photo` wrapper) & Magick++ (ImageMagick)
- **Build System:** CMake (3.25+)

## 2. High-Level Architecture Diagram

```mermaid
graph TD
    User[User Interaction] --> UI[Presentation Layer]

    subgraph "Presentation Layer (UI)"
        UI --> MW[MainWindow]
        UI --> PW[PictureWidget Details]
        UI --> MAP[MapWindow / Leaflet]
        UI --> DLG[Dialogs / Settings]
    end

    subgraph "Business Logic Layer"
        MW --> IDX[ImageIndexer Worker]
        MW --> UP[UploadManager]
        MW --> GEO[Nominatim Geocoding]
        PW --> P_WRAP[Photo Wrapper / Exiv2]
    end

    subgraph "Data Persistence Layer"
        IDX --> DB[(SQLite Database)]
        DB --> MODEL[QSqlTableModel]
        MODEL --> MW
        UP --> API[CrowQt Server API]
        P_WRAP --> FS[File System]
    end
```

## 3. Detailed Architecture Diagrams

For a deeper dive into the system design, please refer to the detailed Mermaid diagrams located in the `docs/architecture` directory:

### Context & Flow
- [Bounded Contexts](docs/architecture/bounded_contexts.md)
- [Use Case Diagram](docs/architecture/use_case_diagram.md)
- [Information Flow](docs/architecture/information_flow.md)
- [Activity Diagram: Indexing](docs/architecture/activity_diagram.md)
- [Flowchart: Metadata Writing](docs/architecture/flowchart.md)

### Structure & Components
- [Class Diagram](docs/architecture/class_diagram.md)
- [Sequence Diagram: Upload](docs/architecture/sequence_diagram.md)
- [State Diagram: UploadManager](docs/architecture/state_diagram.md)
- [Component Diagram](docs/architecture/component_diagram.md)
- [Entity Relationship Diagram (DB)](docs/architecture/entity_relationship_diagram.md)

### Systems Engineering Views
- [Functional Decomposition](docs/architecture/functional_decomposition.md)
- [Logical Decomposition](docs/architecture/logical_decomposition.md)
- [Physical Decomposition](docs/architecture/physical_decomposition.md)
- [Development View](docs/architecture/development_view.md)
- [Deployment View](docs/architecture/deployment_view.md)

<p align="right">(<a href="#top">back to top</a>)</p>

# Authors and License

**License**
Distributed under the MIT License. See LICENSE for more information.

Copyright (c) 2025 ZHENG Robert

**Authors**

- [![Zheng Robert - Core Development](https://img.shields.io/badge/Github-Zheng_Robert-black?logo=github)](https://www.github.com/Zheng-Bote)

### Code Contributors

![Contributors](https://img.shields.io/github/contributors/Zheng-Bote/web-gallery_webserver-admin?color=dark-green)

[![Zheng Robert](https://img.shields.io/badge/Github-Zheng_Robert-black?logo=github)](https://www.github.com/Zheng-Bote)

<hr>

:vulcan_salute:
