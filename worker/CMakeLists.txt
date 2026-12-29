cmake_minimum_required(VERSION 3.20)
project(lf_worker C)
set(CMAKE_C_STANDARD 11)
# Only the Vulkan headers from the host, not all of /usr/include (would clash with mingw's).
set(VKINC ${CMAKE_BINARY_DIR}/vkinc)
file(MAKE_DIRECTORY ${VKINC})
file(CREATE_LINK /usr/include/vulkan ${VKINC}/vulkan SYMBOLIC)
file(CREATE_LINK /usr/include/vk_video ${VKINC}/vk_video SYMBOLIC)
# The DLL only accepts callers whose module name contains "nvngx.dll".
add_executable(nvngx.dll main.c ngx_param.c vk_ctx.c arch_scan.c arch_override.c ngx_net.c ngx_sr.c shm.c platform_win.c)
set_target_properties(nvngx.dll PROPERTIES SUFFIX ".exe")
target_include_directories(nvngx.dll PRIVATE ${VKINC} ${CMAKE_CURRENT_SOURCE_DIR}/../common)
target_compile_options(nvngx.dll PRIVATE -O2 -Wall -Wno-unused-function)
target_link_options(nvngx.dll PRIVATE -static)

# A DLL for the native test of pe_loader.c (tests/worker/test_pe_loader.c).
add_library(pe_fixture SHARED ../tests/worker/pe_fixture.c)
set_target_properties(pe_fixture PROPERTIES PREFIX "")
target_link_options(pe_fixture PRIVATE -static -nostartfiles -Wl,-e,DllMain)
