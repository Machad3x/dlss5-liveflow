cmake_minimum_required(VERSION 3.20...4.0)
project(dlss5-liveflow VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Widgets Svg DBus Concurrent Network Test LinguistTools)
find_package(PkgConfig REQUIRED)
find_package(LayerShellQt REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
enable_testing()

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(FILTER CORE_SOURCES EXCLUDE REGEX "src/main\\.cpp$")
add_library(liveflow_core STATIC ${CORE_SOURCES} worker/arch_scan.c)
include(shaders/shaders.cmake)
# KWin's screencast protocol (third_party/, LGPL-2.1-or-later): one chosen monitor without the portal dialog
set(ZKDE ${CMAKE_SOURCE_DIR}/third_party/zkde-screencast-unstable-v1.xml)
set(WL_GEN ${CMAKE_BINARY_DIR}/wayland)
file(MAKE_DIRECTORY ${WL_GEN})
add_custom_command(OUTPUT ${WL_GEN}/zkde-screencast-unstable-v1-client-protocol.h ${WL_GEN}/zkde-screencast-unstable-v1-protocol.c
    COMMAND ${WAYLAND_SCANNER} client-header ${ZKDE} ${WL_GEN}/zkde-screencast-unstable-v1-client-protocol.h
    COMMAND ${WAYLAND_SCANNER} private-code ${ZKDE} ${WL_GEN}/zkde-screencast-unstable-v1-protocol.c
    DEPENDS ${ZKDE} VERBATIM)
target_sources(liveflow_core PRIVATE ${WL_GEN}/zkde-screencast-unstable-v1-client-protocol.h ${WL_GEN}/zkde-screencast-unstable-v1-protocol.c)
target_include_directories(liveflow_core PRIVATE ${WL_GEN})
set_source_files_properties(${SPV_FILES} PROPERTIES GENERATED TRUE)
qt_add_resources(liveflow_core spv PREFIX /spv BASE ${SPV_DIR} FILES ${SPV_FILES})
qt_add_resources(liveflow_core icons PREFIX /icons BASE packaging/icons FILES packaging/icons/dlss5-liveflow.svg packaging/icons/check.svg packaging/icons/chevron-right.svg)
qt_add_resources(liveflow_core wallpaper PREFIX /wallpaper BASE assets/wallpaper FILES assets/wallpaper/dark.svg assets/wallpaper/light.svg)
qt_add_resources(liveflow_core setup PREFIX /setup BASE assets/setup FILES assets/setup/charge.jpg)
qt_add_translations(liveflow_core TS_FILES i18n/liveflow_pt_BR.ts i18n/liveflow_zh_CN.ts RESOURCE_PREFIX /i18n LUPDATE_OPTIONS -no-obsolete)
target_compile_definitions(liveflow_core PUBLIC LF_VERSION="${PROJECT_VERSION}")
target_include_directories(liveflow_core PUBLIC src common PRIVATE worker)
target_link_libraries(liveflow_core PUBLIC Qt6::Gui Qt6::Widgets Qt6::Svg Qt6::DBus Qt6::Concurrent Qt6::Network PkgConfig::PIPEWIRE PkgConfig::WAYLAND LayerShellQt::Interface)

include(cmake/nvidia_ngx.cmake)
include(cmake/fidelityfx.cmake)

qt_add_executable(dlss5-liveflow src/main.cpp)
target_link_libraries(dlss5-liveflow PRIVATE liveflow_core)

function(lf_test name)
    qt_add_executable(test_${name} tests/test_${name}.cpp ${ARGN})
    target_link_libraries(test_${name} PRIVATE liveflow_core Qt6::Test)
    add_test(NAME ${name} COMMAND test_${name})
    # a whole test left out (no Vulkan, no DLL) says "Skipped", not "Passed"
    set_tests_properties(${name} PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP   : [A-Za-z]+::initTestCase")
endfunction()
lf_test(looks)
lf_test(settings)

# Native test of the worker's pure-C byte scanner.
add_executable(test_arch_scan tests/worker/test_arch_scan.c worker/arch_scan.c)
target_include_directories(test_arch_scan PRIVATE worker)
add_test(NAME arch_scan COMMAND test_arch_scan)

# The Wine worker, cross-compiled with mingw.
if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()
include(ExternalProject)
ExternalProject_Add(worker
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/worker
    BINARY_DIR ${CMAKE_BINARY_DIR}/worker
    # host CFLAGS/LDFLAGS (makepkg: LTO, -march=native, fortify) must not reach the mingw cross build
    CMAKE_COMMAND ${CMAKE_COMMAND} -E env --unset=CFLAGS --unset=CXXFLAGS --unset=LDFLAGS --unset=CPPFLAGS ${CMAKE_COMMAND}
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/worker/toolchain-mingw.cmake -DCMAKE_BUILD_TYPE=Release
    INSTALL_COMMAND ""
    BUILD_ALWAYS ON)
lf_test(ngxdll)
target_compile_definitions(test_ngxdll PRIVATE LF_BUILD_DIR="${CMAKE_BINARY_DIR}")
lf_test(wineenv)
add_executable(manual_prepare_prefix tests/manual_prepare_prefix.cpp)
target_link_libraries(manual_prepare_prefix PRIVATE liveflow_core)
lf_test(protocol)
lf_test(screencast)
add_executable(manual_capture tests/manual_capture.cpp)
target_link_libraries(manual_capture PRIVATE liveflow_core)
add_executable(fake_worker tests/fake_worker.cpp)
target_include_directories(fake_worker PRIVATE common)
lf_test(workerclient)
add_dependencies(test_workerclient fake_worker)
target_compile_definitions(test_workerclient PRIVATE LF_FAKE_WORKER="$<TARGET_FILE:fake_worker>")
lf_test(kwinscripts)
add_executable(manual_overlay tests/manual_overlay.cpp)
target_link_libraries(manual_overlay PRIVATE liveflow_core)
lf_test(liveflow)
add_executable(manual_overlay_resize tests/manual_overlay_resize.cpp)
target_link_libraries(manual_overlay_resize PRIVATE liveflow_core)
add_executable(manual_fg tests/manual_fg.cpp)
target_link_libraries(manual_fg PRIVATE liveflow_core Qt6::Widgets)
add_executable(manual_wizard tests/manual_wizard.cpp)
target_link_libraries(manual_wizard PRIVATE liveflow_core Qt6::Widgets)
add_executable(manual_shot tests/manual_shot.cpp)
target_link_libraries(manual_shot PRIVATE liveflow_core Qt6::Widgets)
add_executable(manual_fg_bench tests/manual_fg_bench.cpp)
target_link_libraries(manual_fg_bench PRIVATE liveflow_core)
add_executable(manual_fg_eval tests/manual_fg_eval.cpp)
target_link_libraries(manual_fg_eval PRIVATE liveflow_core)
add_executable(manual_assist_bench tests/manual_assist_bench.cpp)
target_link_libraries(manual_assist_bench PRIVATE liveflow_core)
lf_test(gain)
lf_test(motion)
lf_test(flowmfg)
lf_test(framepacer)
lf_test(mainwindow)

include(GNUInstallDirs)
include(cmake/dlssg_open.cmake)

# Install: the app in bin/, the Wine worker where workerExePath() looks (../lib/dlss5-liveflow), the menu entry.
include(GNUInstallDirs)
install(TARGETS dlss5-liveflow RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS ${CMAKE_BINARY_DIR}/worker/nvngx.dll.exe DESTINATION lib/dlss5-liveflow)
install(FILES packaging/dlss5-liveflow.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/icons/dlss5-liveflow.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
lf_test(lifecycle)
