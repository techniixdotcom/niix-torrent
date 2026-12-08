cmake_minimum_required(VERSION 3.28 FATAL_ERROR)

cmake_policy(SET CMP0091 NEW)
cmake_policy(SET CMP0092 NEW)

# Dependencies

if(WIN32)
    set(_niix_vcpkg_default ON)
else()
    set(_niix_vcpkg_default OFF)
endif()
option(NIIX_USE_VCPKG "Resolve third-party libraries through vendor/vcpkg" ${_niix_vcpkg_default})

if(NIIX_USE_VCPKG AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(_niix_vcpkg_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/vendor/vcpkg/scripts/buildsystems/vcpkg.cmake")
    if(NOT EXISTS "${_niix_vcpkg_toolchain}")
        message(FATAL_ERROR "vendor/vcpkg was not found. Run scripts/bootstrap.ps1 first.")
    endif()
    set(VCPKG_OVERLAY_TRIPLETS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/vcpkg-overlays/triplets")
    set(CMAKE_TOOLCHAIN_FILE "${_niix_vcpkg_toolchain}" CACHE STRING "vcpkg toolchain file")
endif()

# Project

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" NIIX_VERSION LIMIT_COUNT 1)
string(STRIP "${NIIX_VERSION}" NIIX_VERSION)

project(NiiXTorrent VERSION ${NIIX_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE MinSizeRel CACHE STRING "Build type" FORCE)
endif()

include(CheckIPOSupported)
include(GNUInstallDirs)
include(cmake/EmbedResources.cmake)

# Build metadata

set(NIIX_GIT_SHA "" CACHE STRING "Short commit hash baked into the build")

find_package(Git QUIET)
if(NOT NIIX_GIT_SHA AND GIT_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE NIIX_GIT_SHA OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
endif()
if(NOT NIIX_GIT_SHA)
    set(NIIX_GIT_SHA "0000000")
endif()

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/niixtorrent/buildinfo.cpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/buildinfo.cpp"
    @ONLY)

# Size

check_ipo_supported(RESULT NIIX_IPO OUTPUT _niix_ipo_error LANGUAGES CXX)

if(MSVC)
    add_compile_options(/utf-8 /MP /Gy /Gw)
    add_link_options("$<$<NOT:$<CONFIG:Debug>>:/OPT:REF;/OPT:ICF;/INCREMENTAL:NO>")
else()
    add_compile_options(-ffunction-sections -fdata-sections)
    add_link_options("$<$<NOT:$<CONFIG:Debug>>:-Wl,--gc-sections;-Wl,--as-needed;-s>")
endif()

# wxWidgets

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/wx/CMakeLists.txt")
    set(wxBUILD_SHARED          OFF   CACHE BOOL   "" FORCE)
    set(wxBUILD_COMPATIBILITY   "3.2" CACHE STRING "" FORCE)
    set(wxUSE_EXCEPTIONS        OFF   CACHE BOOL   "" FORCE)
    set(wxUSE_NATIVE_STATUSBAR  OFF   CACHE BOOL   "" FORCE)
    foreach(_feature AUI DEBUGREPORT GLCANVAS GRID HTML LIBJPEG LIBTIFF LIBWEBP MEDIACTRL OPENGL
            RIBBON RICHTEXT STC WEBVIEW WXHTML_HELP XRC)
        set(wxUSE_${_feature} OFF CACHE BOOL "" FORCE)
    endforeach()
    add_subdirectory(vendor/wx EXCLUDE_FROM_ALL)
else()
    if(NOT WIN32)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(APPINDICATOR QUIET IMPORTED_TARGET ayatana-appindicator3-0.1)
    endif()
    find_package(wxWidgets 3.3 CONFIG REQUIRED COMPONENTS core base propgrid net)
endif()

# Libraries

find_package(fmt                 CONFIG REQUIRED)
find_package(LibtorrentRasterbar CONFIG REQUIRED)
find_package(nlohmann_json       CONFIG REQUIRED)

find_package(unofficial-sqlite3 CONFIG QUIET)
if(TARGET unofficial::sqlite3::sqlite3)
    set(NIIX_SQLITE_LIB unofficial::sqlite3::sqlite3)
else()
    find_package(SQLite3 REQUIRED)
    if(TARGET SQLite3::SQLite3)
        set(NIIX_SQLITE_LIB SQLite3::SQLite3)
    else()
        set(NIIX_SQLITE_LIB SQLite::SQLite3)
    endif()
endif()

# Application

set(NIIX_SOURCES
    src/niixtorrent/application.cpp
    src/niixtorrent/main.cpp
    src/niixtorrent/persistencemanager.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/generated/buildinfo.cpp"

    src/niixtorrent/bittorrent/session.cpp
    src/niixtorrent/bittorrent/torrenthandle.cpp

    src/niixtorrent/core/autostart.cpp
    src/niixtorrent/core/configuration.cpp
    src/niixtorrent/core/database.cpp
    src/niixtorrent/core/environment.cpp
    src/niixtorrent/core/log.cpp
    src/niixtorrent/core/utils.cpp

    src/niixtorrent/ipc/applicationoptionsconnection.cpp
    src/niixtorrent/ipc/server.cpp

    src/niixtorrent/ui/dialogs/aboutdialog.cpp
    src/niixtorrent/ui/dialogs/addmagnetlinkdialog.cpp
    src/niixtorrent/ui/dialogs/addtrackerdialog.cpp
    src/niixtorrent/ui/dialogs/addtorrentdialog.cpp
    src/niixtorrent/ui/dialogs/createtorrentdialog.cpp
    src/niixtorrent/ui/dialogs/listeninterfacedialog.cpp
    src/niixtorrent/ui/dialogs/preferencesadvancedpage.cpp
    src/niixtorrent/ui/dialogs/preferencesconnectionpage.cpp
    src/niixtorrent/ui/dialogs/preferencesdialog.cpp
    src/niixtorrent/ui/dialogs/preferencesdownloadspage.cpp
    src/niixtorrent/ui/dialogs/preferencesgeneralpage.cpp
    src/niixtorrent/ui/dialogs/preferenceslabelspage.cpp
    src/niixtorrent/ui/dialogs/preferencesproxypage.cpp
    src/niixtorrent/ui/dialogs/textoutputdialog.cpp

    src/niixtorrent/ui/filters/torrentfilter.cpp

    src/niixtorrent/ui/models/filestoragemodel.cpp
    src/niixtorrent/ui/models/peerlistmodel.cpp
    src/niixtorrent/ui/models/torrentlistmodel.cpp
    src/niixtorrent/ui/models/trackerlistmodel.cpp

    src/niixtorrent/ui/persistence/persistenttorrentlistview.cpp

    src/niixtorrent/ui/console.cpp
    src/niixtorrent/ui/icons.cpp
    src/niixtorrent/ui/mainframe.cpp
    src/niixtorrent/ui/statusbar.cpp
    src/niixtorrent/ui/taskbaricon.cpp
    src/niixtorrent/ui/theme.cpp
    src/niixtorrent/ui/torrentcontextmenu.cpp
    src/niixtorrent/ui/torrentdetailsfilespanel.cpp
    src/niixtorrent/ui/torrentdetailsoverviewpanel.cpp
    src/niixtorrent/ui/torrentdetailspeerspanel.cpp
    src/niixtorrent/ui/torrentdetailstrackerspanel.cpp
    src/niixtorrent/ui/torrentdetailsview.cpp
    src/niixtorrent/ui/torrentfilelistview.cpp
    src/niixtorrent/ui/torrentlistview.cpp
    src/niixtorrent/ui/translator.cpp
    src/niixtorrent/ui/updatechecker.cpp

    src/niixtorrent/ui/widgets/pieceprogressbar.cpp
    src/niixtorrent/ui/widgets/progressrenderer.cpp
    src/niixtorrent/ui/widgets/tabbook.cpp
)

if(WIN32)
    add_executable(NiiXTorrent WIN32 ${NIIX_SOURCES} src/niixtorrent/resources.rc)
else()
    add_executable(NiiXTorrent ${NIIX_SOURCES})
    set_target_properties(NiiXTorrent PROPERTIES OUTPUT_NAME niixtorrent)
endif()

if(NIIX_IPO)
    set_target_properties(NiiXTorrent PROPERTIES INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
                                                 INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL ON)
endif()

niix_embed_directory(NiiXTorrent "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_icons.cpp"
    Icons "${CMAKE_CURRENT_SOURCE_DIR}/res/icons" "*.*")
niix_embed_directory(NiiXTorrent "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_languages.cpp"
    Languages "${CMAKE_CURRENT_SOURCE_DIR}/lang" "*.json")
niix_embed_directory(NiiXTorrent "${CMAKE_CURRENT_BINARY_DIR}/generated/embedded_migrations.cpp"
    Migrations "${CMAKE_CURRENT_SOURCE_DIR}/res/dbmigrations" "*.sql")

target_include_directories(NiiXTorrent PRIVATE src/niixtorrent)

target_link_libraries(NiiXTorrent PRIVATE
    wx::core wx::base wx::propgrid wx::net
    fmt::fmt
    nlohmann_json::nlohmann_json
    LibtorrentRasterbar::torrent-rasterbar
    ${NIIX_SQLITE_LIB})

if(WIN32)
    target_compile_definitions(NiiXTorrent PRIVATE
        _UNICODE UNICODE WIN32 _WIN32_WINNT=0x0A00 NOMINMAX WIN32_LEAN_AND_MEAN
        NIIX_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
        NIIX_VERSION_MINOR=${PROJECT_VERSION_MINOR}
        NIIX_VERSION_PATCH=${PROJECT_VERSION_PATCH})
    target_link_libraries(NiiXTorrent PRIVATE Comctl32 crypt32 iphlpapi propsys shlwapi)
    if(MSVC)
        target_sources(NiiXTorrent PRIVATE src/niixtorrent/application.manifest)
        target_compile_options(NiiXTorrent PRIVATE /guard:cf /W4)
        target_link_options(NiiXTorrent PRIVATE /guard:cf)
        target_link_libraries(NiiXTorrent PRIVATE legacy_stdio_definitions)
    endif()
else()
    target_compile_options(NiiXTorrent PRIVATE -Wall -Wextra -Wno-unused-parameter)

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)
    pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
    target_link_libraries(NiiXTorrent PRIVATE PkgConfig::GIO PkgConfig::GTK3)
endif()

# Install

if(WIN32)
    install(TARGETS NiiXTorrent RUNTIME DESTINATION .)
    install(FILES LICENSE DESTINATION .)

    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    set(CMAKE_INSTALL_UCRT_LIBRARIES FALSE)
    include(InstallRequiredSystemLibraries)
else()
    set(NIIX_APP_ID "io.github.niixtorrent.NiiXTorrent")

    install(TARGETS NiiXTorrent RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/linux/${NIIX_APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/linux/${NIIX_APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    foreach(_size 16 24 32 48 64 128 256)
        install(FILES packaging/linux/icons/${_size}x${_size}/${NIIX_APP_ID}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${_size}x${_size}/apps)
    endforeach()
    install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/niixtorrent)
endif()
