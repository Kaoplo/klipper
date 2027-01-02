# SPDX-FileCopyrightText: 2026-2027 Kaoplo
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.19)
project(klipper VERSION 0.3.0 LANGUAGES CXX)

# Use an empty suffix for a stable release.
set(KLIPPER_PRERELEASE "alpha.1")
set(KLIPPER_VERSION "${PROJECT_VERSION}")
if(NOT KLIPPER_PRERELEASE STREQUAL "")
    if(NOT KLIPPER_PRERELEASE MATCHES "^(alpha|beta|rc)[.][1-9][0-9]*$")
        message(FATAL_ERROR "Expected a prerelease such as alpha.1, beta.2 or rc.1")
    endif()
    string(APPEND KLIPPER_VERSION "-${KLIPPER_PRERELEASE}")
endif()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/klipper-version.txt" "${KLIPPER_VERSION}\n")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
option(KLIPPER_PORTABLE "Use the bundled Linux runtime relative to klipper-gui" OFF)

set(KLIPPER_BUILD_NUMBER "local" CACHE STRING "CI run number and attempt, or local")
option(KLIPPER_REQUIRE_GIT_METADATA "Fail the build if Git metadata cannot be read" OFF)
if(NOT KLIPPER_BUILD_NUMBER MATCHES "^(local|[0-9]+\\.[0-9]+)$")
    message(FATAL_ERROR "KLIPPER_BUILD_NUMBER must be local or a run.attempt number")
endif()

# Check Git on every build, including incremental builds after switching commits.
# configure_file only changes the header when the metadata actually changes.
add_custom_target(klipper_build_info
    COMMAND ${CMAKE_COMMAND}
        "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DOUTPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/generated/build_info.h"
        "-DVERSION=${KLIPPER_VERSION}"
        "-DBUILD_NUMBER=${KLIPPER_BUILD_NUMBER}"
        "-DREQUIRE_GIT_METADATA=${KLIPPER_REQUIRE_GIT_METADATA}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/GenerateBuildInfo.cmake"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/generated/build_info.h"
    VERBATIM
)

if(NOT WIN32)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GLIB REQUIRED glib-2.0)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        pkg_check_modules(WAYLAND_CLIENT IMPORTED_TARGET wayland-client)
    endif()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)


find_path(OBS_INCLUDE_DIR obs/obs.h REQUIRED)
find_library(OBS_LIB obs REQUIRED)

find_program(OBS_FFMPEG_MUX_EXECUTABLE
    NAMES obs-ffmpeg-mux
    HINTS "${CMAKE_INSTALL_PREFIX}/bin"
    PATH_SUFFIXES obs-plugins obs-plugins/64bit
)
if(NOT OBS_FFMPEG_MUX_EXECUTABLE OR NOT EXISTS "${OBS_FFMPEG_MUX_EXECUTABLE}")
    message(FATAL_ERROR
        "obs-ffmpeg-mux was not found. Install the native OBS runtime or set "
        "-DOBS_FFMPEG_MUX_EXECUTABLE=/absolute/path/to/obs-ffmpeg-mux "
        "from the same OBS installation as libobs and its plugins.")
endif()

find_program(OBS_NVENC_TEST
    NAMES obs-nvenc-test
    HINTS "${CMAKE_INSTALL_PREFIX}/bin"
    PATH_SUFFIXES obs-plugins obs-plugins/64bit
)
if(NOT OBS_NVENC_TEST OR NOT EXISTS "${OBS_NVENC_TEST}")
    message(FATAL_ERROR
        "obs-nvenc-test was not found. Install the native OBS runtime or set "
        "-DOBS_NVENC_TEST=/absolute/path/to/obs-nvenc-test "
        "from the same OBS installation as libobs and its plugins.")
endif()

add_library(recording_engine STATIC
        src/recording_engine/core/obs_context.cpp
        src/recording_engine/core/obs_context.h
        src/recording_engine/output/output_events.h
        src/recording_engine/output/video_only.cpp
        src/recording_engine/core/module_loader.h
        src/recording_engine/core/runtime_paths.cpp
        src/recording_engine/core/runtime_paths.h
        src/recording_engine/core/module_loader.cpp
        src/recording_engine/config/recording_config.h
        src/recording_engine/capture/capture_source.cpp
        src/recording_engine/capture/capture_source.h
        src/recording_engine/encoding/encoder_factory.cpp
        src/recording_engine/encoding/encoder_factory.h
        src/recording_engine/output/recording_output.cpp
        src/recording_engine/output/recording_output.h
        src/recording_engine/recording_engine.cpp
        src/recording_engine/recording_engine.h
        src/recording_engine/output/replay_buffer_output.cpp
        src/recording_engine/output/replay_buffer_output.h
        src/recording_engine/capture/audio_capture_source.cpp
        src/recording_engine/capture/audio_capture_source.h
)

target_include_directories(recording_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(recording_engine SYSTEM PUBLIC ${OBS_INCLUDE_DIR})
target_link_libraries(recording_engine PUBLIC ${OBS_LIB} PRIVATE ${CMAKE_DL_LIBS})

if(NOT WIN32)
    target_include_directories(recording_engine PUBLIC ${GLIB_INCLUDE_DIRS})
    target_link_libraries(recording_engine PUBLIC ${GLIB_LIBRARIES})
endif()

if(TARGET PkgConfig::WAYLAND_CLIENT)
    target_link_libraries(recording_engine PRIVATE PkgConfig::WAYLAND_CLIENT)
    target_compile_definitions(recording_engine PUBLIC KLIPPER_WAYLAND_CLIENT)
endif()

qt_add_resources(LAUNCHER_RESOURCE assets/launcher.qrc)
set(SETTINGS_SOURCES
    ${LAUNCHER_RESOURCE}
    src/frontend/shortcuts/desktop_launcher.cpp
    src/frontend/shortcuts/global_shortcuts.cpp
    src/frontend/settings/shortcut_settings.cpp
    src/frontend/settings_window.cpp
    src/frontend/settings/video_settings.cpp
    src/frontend/settings/audio_settings.cpp
    src/frontend/settings/output_settings.cpp
    src/frontend/settings/preferences.cpp
)

add_executable(klipper-gui
        src/frontend/main.cpp
        src/frontend/main_window.cpp
        src/frontend/main_window.h
        src/frontend/engine_worker.cpp
        src/frontend/engine_worker.h
        ${SETTINGS_SOURCES}
        src/frontend/settings_window.h
)
target_link_libraries(klipper-gui PRIVATE recording_engine Qt6::Widgets Qt6::DBus)
add_dependencies(klipper-gui klipper_build_info)
if(KLIPPER_PORTABLE)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
        message(FATAL_ERROR "KLIPPER_PORTABLE requires Linux")
    endif()
    target_compile_definitions(klipper-gui PRIVATE KLIPPER_PORTABLE)
    set_target_properties(klipper-gui PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
endif()
target_include_directories(klipper-gui PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")


# OBS launches this helper next to the host executable. Run on incremental
# builds too, so a deleted helper or a system OBS update is picked up.
include(GNUInstallDirs)
function(bundle_obs_helper name executable)
    add_custom_target(klipper_${name}
        COMMAND ${CMAKE_COMMAND}
            "-DSOURCE_FILE=${executable}"
            "-DDESTINATION_DIR=$<TARGET_FILE_DIR:klipper-gui>"
            "-DHELPER_NAME=${name}${CMAKE_EXECUTABLE_SUFFIX}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyHelper.cmake"
        VERBATIM
    )
    add_dependencies(klipper-gui klipper_${name})
    install(PROGRAMS "${executable}" DESTINATION "${CMAKE_INSTALL_BINDIR}"
            RENAME "${name}${CMAKE_EXECUTABLE_SUFFIX}")
endfunction()

bundle_obs_helper(obs-ffmpeg-mux "${OBS_FFMPEG_MUX_EXECUTABLE}")
bundle_obs_helper(obs-nvenc-test "${OBS_NVENC_TEST}")
install(TARGETS klipper-gui RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES assets/hu.pawz.klipper.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES assets/512.png DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps"
        RENAME hu.pawz.klipper.png)

if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(klipper-runtime-tests tests/runtime_paths.cpp)
    target_link_libraries(klipper-runtime-tests PRIVATE recording_engine Qt6::Test)
    add_test(NAME runtime-paths COMMAND klipper-runtime-tests)

    add_executable(klipper-tests
        tests/regression.cpp
        tests/fake_obs.cpp
        ${SETTINGS_SOURCES}
        src/frontend/engine_worker.cpp
    )
    target_link_libraries(klipper-tests PRIVATE recording_engine Qt6::Widgets Qt6::DBus Qt6::Test)
    add_test(NAME regression COMMAND klipper-tests)
    set_tests_properties(regression PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)

    find_program(DBUS_RUN_SESSION dbus-run-session)
    if(DBUS_RUN_SESSION)
        add_executable(klipper-shortcut-tests
            tests/shortcuts.cpp
            ${LAUNCHER_RESOURCE}
            src/frontend/shortcuts/desktop_launcher.cpp
            src/frontend/shortcuts/global_shortcuts.cpp
            src/frontend/settings/shortcut_settings.cpp
        )
        target_compile_definitions(klipper-shortcut-tests PRIVATE KLIPPER_PORTABLE)
        target_include_directories(klipper-shortcut-tests PRIVATE src)
        target_link_libraries(klipper-shortcut-tests PRIVATE Qt6::Widgets Qt6::DBus Qt6::Test)
        add_test(NAME shortcuts COMMAND "${DBUS_RUN_SESSION}" -- $<TARGET_FILE:klipper-shortcut-tests>)
        set_tests_properties(shortcuts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
    endif()
endif()
