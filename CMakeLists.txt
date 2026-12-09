cmake_minimum_required(VERSION 3.25)

# cmake -B build -S . cmake --build build -j$(nproc)

# nvm use --lts atom -J-Xmx16g usages -o ./docs/app.atom --slice-outfile
# ./docs/atom_usages_v1.0.0.json -l cpp ./src cdxgen -o ./docs/sbom_v1.0.0.json
# -t cpp --usages-slices-file ./docs/atom_usages_v1.0.0.json --author "ZHENG
# Robert" --deep -r ./src

project(
  desktop-gallery
  VERSION 1.2.0
  DESCRIPTION
    "Desktop-Gallery for Linux, MacOS and Windows. Part of the Crow Web-Gallery project."
  HOMEPAGE_URL "https://github.com/Zheng-Bote/web-gallery_desktop-gallery"
  LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(LINUX)
  set(CMAKE_CXX_STANDARD 26)
elseif(WIN32)
  set(CMAKE_CXX_STANDARD 23)
else()
  set(CMAKE_CXX_STANDARD 23)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# --- Dependencies ---
# WICHTIG: LinguistTools für Übersetzungen, Sql für Datenbank, Concurrent für
# Threads
find_package(
  Qt6 REQUIRED
  COMPONENTS Widgets
             Gui
             Sql
             Concurrent
             LinguistTools
             Network
             WebEngineWidgets)
find_package(exiv2lib REQUIRED CONFIG NAMES exiv2)
find_package(CURL REQUIRED)
# OpenSSL >= 3.2 provides Argon2id (encrypted geocoding configuration)
if(APPLE AND NOT OPENSSL_ROOT_DIR)
  foreach(_ssl_prefix /opt/homebrew/opt/openssl /usr/local/opt/openssl)
    if(EXISTS "${_ssl_prefix}/include/openssl/kdf.h")
      set(OPENSSL_ROOT_DIR "${_ssl_prefix}")
      break()
    endif()
  endforeach()
endif()
find_package(OpenSSL 3.2 REQUIRED)
find_package(PkgConfig REQUIRED)

set(_MAGICK_PC_NAMES
    Magick++-7.Q16HDRI
    Magick++-7.Q16
    Magick++-6.Q16HDRI
    Magick++-6.Q16
    Magick++
    ImageMagick++)
set(MAGICKPP_FOUND FALSE)
foreach(_name IN LISTS _MAGICK_PC_NAMES)
  pkg_check_modules(MAGICKPP QUIET ${_name})
  if(MAGICKPP_FOUND)
    message(STATUS "Found Magick++ via pkg-config name: ${_name}")
    add_library(Magick++::Magick++ INTERFACE IMPORTED)
    target_compile_options(Magick++::Magick++ INTERFACE ${MAGICKPP_CFLAGS})
    target_link_libraries(Magick++::Magick++ INTERFACE ${MAGICKPP_LDFLAGS})
    break()
  endif()
endforeach()
if(NOT MAGICKPP_FOUND)
  find_program(MAGICKPP_CONFIG NAMES Magick++-config MagickCore-config)
  if(MAGICKPP_CONFIG)
    execute_process(
      COMMAND ${MAGICKPP_CONFIG} --cxxflags
      OUTPUT_VARIABLE _MC_CXXFLAGS
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(
      COMMAND ${MAGICKPP_CONFIG} --libs
      OUTPUT_VARIABLE _MC_LIBS
      OUTPUT_STRIP_TRAILING_WHITESPACE)
    separate_arguments(_MC_CXXFLAGS_LIST UNIX_COMMAND "${_MC_CXXFLAGS}")
    separate_arguments(_MC_LIBS_LIST UNIX_COMMAND "${_MC_LIBS}")
    add_library(Magick++::Magick++ INTERFACE IMPORTED)
    target_compile_options(Magick++::Magick++ INTERFACE ${_MC_CXXFLAGS_LIST})
    target_link_libraries(Magick++::Magick++ INTERFACE ${_MC_LIBS_LIST})
    set(MAGICKPP_FOUND TRUE)
  endif()
endif()
if(NOT MAGICKPP_FOUND)
  message(FATAL_ERROR "Magick++ not found. Please install libmagick++-dev.")
endif()

include(FetchContent)

# --- 1. JSON ---
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3)
FetchContent_MakeAvailable(json)

# --- 2. inifile-cpp ---
FetchContent_Declare(
  inifile-cpp
  GIT_REPOSITORY https://github.com/Rookfighter/inifile-cpp.git
  GIT_TAG 7bb1ec3534768e0d1fd9893d01027468b72af5ec)
FetchContent_MakeAvailable(inifile-cpp)

# --- Configure ---
set(EXECUTABLE_NAME "${PROJECT_NAME}")
set(PROG_LONGNAME "Desktop-Gallery")
set(PROG_CREATED "2025")
set(PROG_AUTHOR "ZHENG Bote")
set(PROG_ORGANIZATION_NAME "ZHENG Robert")
set(PROG_ORGANIZATION_DOMAIN "net.hase-zheng")
if(Qt6_FOUND)
  set(CMAKE_QTV "${Qt6_VERSION}")
else()
  set(CMAKE_QTV "Unknown")
endif()
add_subdirectory(configure)

# Include Verzeichnis global setzen
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${inifile-cpp_SOURCE_DIR}/include)

# --- I18N / Übersetzungen ---
# Liste hier deine Sprachdateien auf (müssen im Ordner i18n/ existieren)
set(TS_FILES i18n/gallery_de.ts i18n/gallery_en.ts)

# .ts zu .qm kompilieren (REGEL 1: Hier werden die Regeln erstellt)
set_source_files_properties(${TS_FILES} PROPERTIES OUTPUT_LOCATION
                                                   "${CMAKE_BINARY_DIR}/i18n")
qt6_add_translation(QM_FILES ${TS_FILES})

# --- Sources & Headers ---
set(PROJECT_SOURCES
    # Source Files
    src/main.cpp
    src/MainWindow.cpp
    src/DatabaseManager.cpp
    src/GalleryModel.cpp
    src/ImageFormats.cpp
    src/ImageIndexer.cpp
    src/ThumbnailDelegate.cpp
    src/rz_photo.cpp
    src/rz_hwinfo.cpp
    src/DefaultMetaWidget.cpp
    src/picture_widget.cpp
    src/UploadManager.cpp
    src/MapWindow.cpp
    src/EncryptedConfig.cpp
    src/GeocodingConfigDialog.cpp
    src/GeoMetadata.cpp
    src/MetadataBackup.cpp
    src/RestoreBackupDialog.cpp
    # Regeocode Library Sources
    src/regeocode/re_geocode_core.cpp
    src/regeocode/http_client.cpp
    src/regeocode/adapter_nominatim.cpp
    src/regeocode/adapter_google.cpp
    src/regeocode/adapter_opencage.cpp
    src/regeocode/adapter_geonames_timezone.cpp
    src/regeocode/adapter_bing.cpp
    src/regeocode/quota_manager.cpp
    src/regeocode/adapter_registry.cpp
    # Header Files (Zwingend notwendig für MOC!)
    include/MainWindow.hpp
    include/DatabaseManager.hpp
    include/GalleryModel.hpp
    include/ImageFormats.hpp
    include/ImageIndexer.hpp
    include/ThumbnailDelegate.hpp
    include/rz_photo.hpp
    include/rz_hwinfo.h
    include/DefaultMetaWidget.hpp
    include/picture_widget.h
    include/rz_metadata.hpp
    include/rz_config.hpp
    include/LoginDialog.hpp
    include/UploadManager.hpp
    include/MapWindow.hpp
    include/EncryptedConfig.hpp
    include/GeocodingConfigDialog.hpp
    include/GeoMetadata.hpp
    include/MetadataBackup.hpp
    include/RestoreBackupDialog.hpp
    # ui
    src/picture_widget.ui
    src/DefaultMetaWidget.ui
    src/MainWindow.ui
    # Ressources
    resources.qrc
    # Übersetzungsdateien (Binary)
    ${QM_FILES})

# Mac Icon configuring
if(APPLE)
  set(APP_ICON_MACOS "${CMAKE_SOURCE_DIR}/resources/desktop-gallery.icns")
  set_source_files_properties(${APP_ICON_MACOS}
                              PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
  list(APPEND PROJECT_SOURCES ${APP_ICON_MACOS})
endif()

# Executable erstellen
add_executable(${PROJECT_NAME} MACOSX_BUNDLE ${PROJECT_SOURCES})

if(APPLE)
  set_target_properties(
    ${PROJECT_NAME}
    PROPERTIES MACOSX_BUNDLE_INFO_STRING "${PROG_LONGNAME}"
               MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
               MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
               MACOSX_BUNDLE_BUNDLE_NAME "${PROG_LONGNAME}"
               MACOSX_BUNDLE_GUI_IDENTIFIER
               "${PROG_ORGANIZATION_DOMAIN}.${PROJECT_NAME}"
               MACOSX_BUNDLE_ICON_FILE "desktop-gallery.icns")
endif()

# Bibliotheken linken
target_link_libraries(
  ${PROJECT_NAME}
  PRIVATE Qt6::Widgets
          Qt6::Gui
          Qt6::Sql
          Qt6::Concurrent
          Qt6::Network
          Qt6::WebEngineWidgets
          Exiv2::exiv2lib
          nlohmann_json::nlohmann_json
          inicpp
          CURL::libcurl
          OpenSSL::Crypto
          Magick++::Magick++)

# --- Tests ---
# The Qt Test target (tests/) is built only when BUILD_TESTING is ON, e.g.
# cmake -S . -B build -DBUILD_TESTING=ON; run it with ctest --test-dir build.
if(BUILD_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()

# --- INSTALLATION RULES ---

# Das Executable nach /usr/bin (im AppDir Kontext auf Linux) oder in den
# Root-Ordner des DMG (auf macOS)
if(APPLE)
  install(TARGETS ${PROJECT_NAME} BUNDLE DESTINATION .)
else()
  install(TARGETS ${PROJECT_NAME} DESTINATION bin)
endif()

# Der Ordner i18n nach /usr/bin/i18n
install(FILES ${QM_FILES} DESTINATION bin/i18n)

# Auch die Ressourcen (falls du sie nicht in qrc hast) install(FILES
# resources/img/qt_desktop-gallery.png DESTINATION
# share/icons/hicolor/256x256/apps)

# --- 5. Custom Generators (Original Code) ---

# CPack configuration
if(APPLE)
  set(CPACK_GENERATOR "DragNDrop")
  set(CPACK_DMG_FORMAT "UDBZ")
  set(CPACK_DMG_VOLUME_NAME "${PROG_LONGNAME}")
  include(CPack)
endif()

# CMake File API Query (Datei erzeugen)
set(QUERY_DIR "${CMAKE_BINARY_DIR}/.cmake/api/v1/query/client-project")
file(MAKE_DIRECTORY "${QUERY_DIR}")
file(WRITE "${QUERY_DIR}/codemodel-v2" "")

# libs.txt Generierung (Timing-sicher via GENERATE)
file(
  GENERATE
  OUTPUT "${CMAKE_BINARY_DIR}/libs.txt"
  CONTENT "$<TARGET_PROPERTY:${PROJECT_NAME},LINK_LIBRARIES>")

# ##############################################################################
message(STATUS "Build setup complete for ${PROJECT_NAME}")
