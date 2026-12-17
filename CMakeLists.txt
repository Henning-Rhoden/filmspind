cmake_minimum_required(VERSION 3.28)
project(Filmspind VERSION 0.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FILMSPIND_REQUIRE_TESTS "Konfiguration abbrechen, wenn Catch2 v3, Qt6::Test oder Qt6::QuickTest fehlen" OFF)

include(GNUInstallDirs)
include(CTest)

function(filmspind_configure_target target)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            $<$<CONFIG:Release>:-fstack-protector-strong>
            $<$<CONFIG:Release>:-fstack-clash-protection>
            $<$<CONFIG:Release>:-ftrivial-auto-var-init=zero>
        )
        target_compile_definitions(${target} PRIVATE
            $<$<CONFIG:Release>:_FORTIFY_SOURCE=3>
        )
    endif()
endfunction()

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Gui
    Network
    Widgets
    Charts
    Quick
    QuickControls2
    QuickDialogs2
    Sql
)
qt_standard_project_setup(REQUIRES 6.8)

set_source_files_properties(
    qml/Format.qml
    qml/Theme.qml
    qml/Icons.qml
    qml/L10n.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_library(filmspind_core STATIC
    src/media.hpp
    src/media.cpp
    src/export.cpp
    src/database.hpp
    src/database_internal.hpp
    src/database.cpp
    src/database_schema.cpp
    src/importer.hpp
    src/importer.cpp
    src/thumbnails.hpp
    src/thumbnails.cpp
    src/library.hpp
    src/library.cpp
    src/library_desktop.cpp
    src/downloader.hpp
    src/downloader_internal.hpp
    src/downloader.cpp
    src/downloader_update.cpp
    src/yt_dlp_util.hpp
    src/yt_dlp_util.cpp
    src/download_types.hpp
    src/app_i18n.hpp
    src/app_i18n.cpp
)
target_compile_definitions(filmspind_core PUBLIC FILMSPIND_VERSION="${PROJECT_VERSION}")
target_include_directories(filmspind_core PUBLIC src)
target_link_libraries(filmspind_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Sql
)
filmspind_configure_target(filmspind_core)

qt_add_qml_module(filmspind_core
    URI Filmspind
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Filmspind"
    QML_FILES
        qml/Theme.qml
        qml/Icons.qml
        qml/Icon.qml
        qml/Format.qml
        qml/L10n.qml
        qml/AppButton.qml
        qml/AppComboBox.qml
        qml/AppScrollBar.qml
        qml/ActiveFilterBar.qml
        qml/ToastOverlay.qml
        qml/Sidebar.qml
        qml/TopBar.qml
        qml/FilterBar.qml
        qml/BulkActionBar.qml
        qml/VideoCard.qml
        qml/VideoListRow.qml
        qml/VideoContextMenu.qml
        qml/VideoDetailDialog.qml
        qml/VideoDetailBanner.qml
        qml/VideoDetailTags.qml
        qml/VideoTagMenu.qml
        qml/MainFileDialogs.qml
        qml/StatsDialog.qml
        qml/TagManagerDialog.qml
        qml/AppDialogs.qml
        qml/SuggestionsDialog.qml
        qml/DownloadDialog.qml
        qml/DownloadToolSection.qml
        qml/DownloadQueueSection.qml
        qml/DownloadQueueRow.qml
        qml/SettingsDialog.qml
        qml/SettingsDisplaySection.qml
        qml/SettingsDownloadSection.qml
        qml/SettingsStorageSection.qml
        qml/ShortcutsDialog.qml
        qml/AboutDialog.qml
        qml/Main.qml
    IMPORTS
        QtQuick
        QtQuick.Controls
        QtQuick.Controls.Material
        QtQuick.Dialogs
        QtQuick.Layouts
        QtCharts
)

qt_add_executable(filmspind src/main.cpp)
target_link_libraries(filmspind PRIVATE
    filmspind_core
    filmspind_coreplugin
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Charts
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Sql
)
filmspind_configure_target(filmspind)

set_source_files_properties(packaging/io.github.filmspind.Filmspind.png PROPERTIES
    QT_RESOURCE_ALIAS icon.png
)
qt_add_resources(filmspind_core "app_icons"
    PREFIX "/filmspind"
    FILES packaging/io.github.filmspind.Filmspind.png
)

qt_add_resources(filmspind_core "ui_icons"
    PREFIX "/filmspind/ui"
    BASE "qml/icons/ui"
    FILES
        qml/icons/ui/bolt.svg
        qml/icons/ui/calendar.svg
        qml/icons/ui/cancel.svg
        qml/icons/ui/check.svg
        qml/icons/ui/chevron-left.svg
        qml/icons/ui/chevron-right.svg
        qml/icons/ui/clock.svg
        qml/icons/ui/close.svg
        qml/icons/ui/code.svg
        qml/icons/ui/copy.svg
        qml/icons/ui/database.svg
        qml/icons/ui/download.svg
        qml/icons/ui/downloads.svg
        qml/icons/ui/drive.svg
        qml/icons/ui/external.svg
        qml/icons/ui/film.svg
        qml/icons/ui/filter.svg
        qml/icons/ui/folder.svg
        qml/icons/ui/gauge.svg
        qml/icons/ui/grid.svg
        qml/icons/ui/image.svg
        qml/icons/ui/import-folder.svg
        qml/icons/ui/info.svg
        qml/icons/ui/keyboard.svg
        qml/icons/ui/library.svg
        qml/icons/ui/list.svg
        qml/icons/ui/monitor.svg
        qml/icons/ui/more.svg
        qml/icons/ui/panel-left.svg
        qml/icons/ui/play.svg
        qml/icons/ui/playlist.svg
        qml/icons/ui/plus.svg
        qml/icons/ui/refresh.svg
        qml/icons/ui/scissors.svg
        qml/icons/ui/search.svg
        qml/icons/ui/settings.svg
        qml/icons/ui/shield.svg
        qml/icons/ui/sort.svg
        qml/icons/ui/star-filled.svg
        qml/icons/ui/star.svg
        qml/icons/ui/stats.svg
        qml/icons/ui/tag-plus.svg
        qml/icons/ui/tag.svg
        qml/icons/ui/terminal.svg
        qml/icons/ui/top-rated.svg
        qml/icons/ui/trash.svg
        qml/icons/ui/unseen.svg
        qml/icons/ui/user.svg
)


set(APP_ID io.github.filmspind.Filmspind)
install(TARGETS filmspind RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/${APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/${APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES packaging/${APP_ID}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES packaging/${APP_ID}.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)

if(BUILD_TESTING)
    set(SMOKE_DIR "${CMAKE_BINARY_DIR}/smoke")
    add_test(NAME smoke_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${SMOKE_DIR}")
    set_tests_properties(smoke_clean PROPERTIES FIXTURES_SETUP smoke_env TIMEOUT 10)

    add_test(NAME smoke COMMAND filmspind --smoke-test)
    set_tests_properties(smoke PROPERTIES
        FIXTURES_REQUIRED smoke_env
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;XDG_DATA_HOME=${SMOKE_DIR}/data;XDG_CONFIG_HOME=${SMOKE_DIR}/config;XDG_CACHE_HOME=${SMOKE_DIR}/cache"
        FAIL_REGULAR_EXPRESSION "qml:[0-9]+"
        TIMEOUT 30
    )

    find_package(Qt6 6.8 QUIET COMPONENTS QuickTest)
    if(Qt6QuickTest_FOUND)
        qt_add_executable(tst_qml tests/qml/main.cpp)
        target_compile_definitions(tst_qml PRIVATE
            QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/qml"
        )
        target_link_libraries(tst_qml PRIVATE
            filmspind_core
            filmspind_coreplugin
            Qt6::QuickTest
            Qt6::Widgets
            Qt6::Charts
            Qt6::QuickControls2
            Qt6::QuickDialogs2
        )
        filmspind_configure_target(tst_qml)
        set(QML_TEST_DIR "${CMAKE_BINARY_DIR}/qml-test")
        add_test(NAME qml_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${QML_TEST_DIR}")
        set_tests_properties(qml_clean PROPERTIES FIXTURES_SETUP qml_env)
        add_test(NAME qml COMMAND tst_qml)
        set_tests_properties(qml PROPERTIES
            FIXTURES_REQUIRED qml_env
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Material;XDG_DATA_HOME=${QML_TEST_DIR}/data;XDG_CONFIG_HOME=${QML_TEST_DIR}/config;XDG_CACHE_HOME=${QML_TEST_DIR}/cache"
            TIMEOUT 30
        )
    elseif(FILMSPIND_REQUIRE_TESTS)
        message(FATAL_ERROR "Qt6::QuickTest wurde nicht gefunden (FILMSPIND_REQUIRE_TESTS=ON).")
    endif()

    find_package(Catch2 3 QUIET)
    find_package(Qt6 6.8 QUIET COMPONENTS Test)
    if(Catch2_FOUND AND Qt6Test_FOUND)
        qt_add_executable(filmspind_tests
            tests/test_main.cpp
            tests/test_media.cpp
            tests/test_database.cpp
            tests/test_thumbnails.cpp
            tests/test_library.cpp
            tests/test_downloader.cpp
            tests/test_i18n.cpp
        )
        target_compile_definitions(filmspind_tests PRIVATE
            FILMSPIND_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        )
        target_compile_definitions(filmspind_core PUBLIC FILMSPIND_ENABLE_TEST_HOOKS)
        target_link_libraries(filmspind_tests PRIVATE
            filmspind_core
            Qt6::Core
            Qt6::Gui
            Qt6::Sql
            Qt6::Test
            Catch2::Catch2
        )
        filmspind_configure_target(filmspind_tests)
        set(UNIT_DIR "${CMAKE_BINARY_DIR}/unit-env")
        add_test(NAME unit_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${UNIT_DIR}")
        set_tests_properties(unit_clean PROPERTIES FIXTURES_SETUP unit_env)
        add_test(NAME unit COMMAND filmspind_tests)
        set_tests_properties(unit PROPERTIES
            FIXTURES_REQUIRED unit_env
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_DATA_HOME=${UNIT_DIR}/data;XDG_CONFIG_HOME=${UNIT_DIR}/config;XDG_CACHE_HOME=${UNIT_DIR}/cache"
            TIMEOUT 60
        )
    elseif(FILMSPIND_REQUIRE_TESTS)
        set(_missing_test_deps "")
        if(NOT Catch2_FOUND)
            list(APPEND _missing_test_deps "Catch2 v3")
        endif()
        if(NOT Qt6Test_FOUND)
            list(APPEND _missing_test_deps "Qt6::Test")
        endif()
        string(JOIN " und " _missing_test_deps_str ${_missing_test_deps})
        message(FATAL_ERROR "${_missing_test_deps_str} wurde nicht gefunden (FILMSPIND_REQUIRE_TESTS=ON).")
    endif()
endif()
