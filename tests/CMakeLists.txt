# lookup-robustness: Qt Test target for the automatically checkable
# acceptance criteria (AC-1, AC-2, AC-3, AC-7). The tests bind the sources
# they need directly; MainWindow is not built in tests. Built only when
# BUILD_TESTING is ON (see the root CMakeLists.txt).

find_package(Qt6 REQUIRED COMPONENTS Test)

# --- AC-1, AC-2, AC-3: quota file location and cancellable lookup ---
add_executable(
  test_regeocode_cancel
  test_regeocode_cancel.cpp
  ${CMAKE_SOURCE_DIR}/src/regeocode/re_geocode_core.cpp
  ${CMAKE_SOURCE_DIR}/src/regeocode/http_client.cpp
  ${CMAKE_SOURCE_DIR}/src/regeocode/quota_manager.cpp)
target_link_libraries(
  test_regeocode_cancel
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Network
          nlohmann_json::nlohmann_json
          inicpp
          CURL::libcurl)
add_test(NAME test_regeocode_cancel COMMAND test_regeocode_cancel)

# --- AC-7: cancellable upload ---
add_executable(
  test_upload_cancel
  test_upload_cancel.cpp
  ${CMAKE_SOURCE_DIR}/include/UploadManager.hpp
  ${CMAKE_SOURCE_DIR}/src/UploadManager.cpp
  ${CMAKE_SOURCE_DIR}/src/ImageFormats.cpp
  ${CMAKE_SOURCE_DIR}/src/rz_photo.cpp)
target_link_libraries(
  test_upload_cancel
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Network
          Qt6::Gui
          Exiv2::exiv2lib
          Magick++::Magick++)
add_test(NAME test_upload_cancel COMMAND test_upload_cancel)

# --- navigation-persistence-and-safe-filter AC-5, AC-6, AC-7: bound gallery
# filter and bound summary update. The test runs DatabaseManager against a test
# database (QStandardPaths test mode); MainWindow is not built in tests. ---
add_executable(
  test_gallery_model
  test_gallery_model.cpp
  ${CMAKE_SOURCE_DIR}/include/GalleryModel.hpp
  ${CMAKE_SOURCE_DIR}/src/GalleryModel.cpp
  ${CMAKE_SOURCE_DIR}/src/DatabaseManager.cpp)
target_link_libraries(
  test_gallery_model
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Sql
          Qt6::Widgets)
add_test(NAME test_gallery_model COMMAND test_gallery_model)

# --- folder-watch-and-metadata-backup AC-3, AC-12: incremental scan and
# folder exclusions. The test runs ImageIndexer against a test database
# (QStandardPaths test mode) and generated images; MainWindow is not built. ---
add_executable(
  test_image_indexer
  test_image_indexer.cpp
  ${CMAKE_SOURCE_DIR}/include/ImageFormats.hpp
  ${CMAKE_SOURCE_DIR}/include/ImageIndexer.hpp
  ${CMAKE_SOURCE_DIR}/src/ImageFormats.cpp
  ${CMAKE_SOURCE_DIR}/src/ImageIndexer.cpp
  ${CMAKE_SOURCE_DIR}/src/rz_photo.cpp
  ${CMAKE_SOURCE_DIR}/src/DatabaseManager.cpp)
target_link_libraries(
  test_image_indexer
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Gui
          Qt6::Sql
          Qt6::Widgets
          Exiv2::exiv2lib
          Magick++::Magick++)
target_compile_definitions(
  test_image_indexer PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME test_image_indexer COMMAND test_image_indexer)

# --- image-formats-heic AC-1: shared format definition ---
add_executable(
  test_image_formats
  test_image_formats.cpp
  ${CMAKE_SOURCE_DIR}/include/ImageFormats.hpp
  ${CMAKE_SOURCE_DIR}/src/ImageFormats.cpp)
target_link_libraries(
  test_image_formats
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Gui)
add_test(NAME test_image_formats COMMAND test_image_formats)

# --- image-formats-heic AC-4, AC-5, AC-7, AC-9: metadata handle with sidecar.
# The tests copy tests/data/sample.heic into a QTemporaryDir. ---
add_executable(
  test_metadata_handle
  test_metadata_handle.cpp
  ${CMAKE_SOURCE_DIR}/include/ImageFormats.hpp
  ${CMAKE_SOURCE_DIR}/include/rz_photo.hpp
  ${CMAKE_SOURCE_DIR}/src/ImageFormats.cpp
  ${CMAKE_SOURCE_DIR}/src/rz_photo.cpp)
target_link_libraries(
  test_metadata_handle
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Gui
          Exiv2::exiv2lib
          Magick++::Magick++)
target_compile_definitions(
  test_metadata_handle PRIVATE
  TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME test_metadata_handle COMMAND test_metadata_handle)

# --- folder-watch-and-metadata-backup AC-7, AC-8, AC-9, AC-10: backup
# failure handling, round trip, restore of renames and missing files, pruning.
# image-formats-heic AC-8 adds the sidecar backup (HEIC fixture under data/).
# The dialog and the responsiveness (AC-11) are checked manually. ---
add_executable(
  test_metadata_backup
  test_metadata_backup.cpp
  ${CMAKE_SOURCE_DIR}/include/ImageFormats.hpp
  ${CMAKE_SOURCE_DIR}/include/MetadataBackup.hpp
  ${CMAKE_SOURCE_DIR}/src/ImageFormats.cpp
  ${CMAKE_SOURCE_DIR}/src/MetadataBackup.cpp)
target_link_libraries(
  test_metadata_backup
  PRIVATE Qt6::Test
          Qt6::Core
          Qt6::Gui
          Exiv2::exiv2lib)
target_compile_definitions(
  test_metadata_backup PRIVATE
  TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_test(NAME test_metadata_backup COMMAND test_metadata_backup)