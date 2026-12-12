cmake_minimum_required(VERSION 3.21)
project(EntroTransfer VERSION 0.1.0 DESCRIPTION "Secure file transfer over SSH, by Entrogic" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.6 REQUIRED COMPONENTS Widgets Svg)
qt_standard_project_setup()

option(ENTROTRANSFER_BUILD_TESTS "Build the unit tests" ON)

# ---------------------------------------------------------------------------
# Core + UI library (shared by the application and the tests)
# ---------------------------------------------------------------------------
qt_add_library(entrotransfer_lib STATIC
    src/core/History.cpp            src/core/History.hpp
    src/core/ServerProfile.cpp      src/core/ServerProfile.hpp
    src/core/Transfer.cpp           src/core/Transfer.hpp
    src/ui/themes/DesignTokens.cpp  src/ui/themes/DesignTokens.hpp
    src/ui/themes/ThemeManager.cpp  src/ui/themes/ThemeManager.hpp
    src/ui/Icons.cpp                src/ui/Icons.hpp
    src/ui/Widgets.cpp              src/ui/Widgets.hpp
    src/ui/ServersPage.cpp          src/ui/ServersPage.hpp
    src/ui/FilesPage.cpp            src/ui/FilesPage.hpp
    src/ui/TransfersPage.cpp        src/ui/TransfersPage.hpp
    src/ui/SettingsPage.cpp         src/ui/SettingsPage.hpp
    src/ui/MainWindow.cpp           src/ui/MainWindow.hpp
)
target_include_directories(entrotransfer_lib PUBLIC src)
target_link_libraries(entrotransfer_lib PUBLIC Qt6::Widgets Qt6::Svg)
target_compile_definitions(entrotransfer_lib PUBLIC
    ENTROTRANSFER_VERSION="${PROJECT_VERSION}"
    QT_NO_CAST_FROM_ASCII QT_NO_CAST_TO_ASCII)
if(MSVC)
    target_compile_options(entrotransfer_lib PRIVATE /W4)
else()
    target_compile_options(entrotransfer_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Assets, embedded with the Qt Resource System under :/branding :/icons :/themes :/fonts
# ---------------------------------------------------------------------------
file(GLOB ENTRO_ICONS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/assets assets/icons/*.svg)
file(GLOB ENTRO_FONTS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/assets
     assets/fonts/*.ttf assets/fonts/*.otf)
qt_add_resources(entrotransfer_lib "assets"
    PREFIX "/"
    BASE "assets"
    FILES
        assets/branding/logo-light.svg
        assets/branding/logo-dark.svg
        assets/branding/symbol-light.svg
        assets/branding/symbol-dark.svg
        assets/branding/app-icon.svg
        assets/branding/app-icon.png
        assets/themes/tokens.json
        assets/themes/base.qss
        assets/themes/dark.qss
        assets/themes/light.qss
)
list(TRANSFORM ENTRO_ICONS PREPEND "assets/")
list(TRANSFORM ENTRO_FONTS PREPEND "assets/")
qt_add_resources(entrotransfer_lib "assets_icons" PREFIX "/" BASE "assets" FILES ${ENTRO_ICONS})
if(ENTRO_FONTS)
    qt_add_resources(entrotransfer_lib "assets_fonts" PREFIX "/" BASE "assets" FILES ${ENTRO_FONTS})
endif()

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
set(ENTRO_APP_SOURCES src/main.cpp)
if(WIN32)
    list(APPEND ENTRO_APP_SOURCES packaging/windows/entrotransfer.rc)
endif()
qt_add_executable(entrotransfer WIN32 ${ENTRO_APP_SOURCES})
target_link_libraries(entrotransfer PRIVATE entrotransfer_lib)

include(GNUInstallDirs)
install(TARGETS entrotransfer RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
    install(FILES packaging/linux/entrotransfer.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/branding/app-icon.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME entrotransfer.svg)
    foreach(size 16 24 32 48 64 128 256 512)
        install(FILES packaging/linux/icons/${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps RENAME entrotransfer.png)
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(ENTROTRANSFER_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    foreach(test tst_theme tst_core)
        qt_add_executable(${test} tests/${test}.cpp)
        target_link_libraries(${test} PRIVATE entrotransfer_lib Qt6::Test)
        target_compile_definitions(${test} PRIVATE ENTRO_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME ${test} COMMAND ${test})
        set_tests_properties(${test} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()
