# NVIDIA NGX SDK (headers + libnvsdk_ngx.a) for DLSS Frame Generation, fetched at configure time from
# github.com/NVIDIA/DLSS at a fixed commit (NVIDIA RTX SDK license: object code inside the app is allowed).
# Without it (offline, -DLF_DLSS_FG=OFF) the app builds without DLSS FG.
option(LF_DLSS_FG "DLSS Frame Generation (downloads NVIDIA's NGX SDK at configure time)" ON)
set(NGX_COMMIT 9981c6350dc58c0ce21f024fd65e31e851c31689)
set(NGX_DIR ${CMAKE_BINARY_DIR}/_deps/nvidia-ngx-${NGX_COMMIT})
set(NGX_FILES
    include/nvsdk_ngx.h include/nvsdk_ngx_defs.h include/nvsdk_ngx_params.h include/nvsdk_ngx_helpers.h
    include/nvsdk_ngx_vk.h include/nvsdk_ngx_defs_vk.h include/nvsdk_ngx_helpers_vk.h
    include/nvsdk_ngx_defs_dlssg.h include/nvsdk_ngx_params_dlssg.h include/nvsdk_ngx_helpers_dlssg.h include/nvsdk_ngx_helpers_dlssg_vk.h
    lib/Linux_x86_64/libnvsdk_ngx.a LICENSE.txt)
set(HAVE_NGX OFF)
if(LF_DLSS_FG)
    set(HAVE_NGX ON)
    foreach(f ${NGX_FILES})
        if(NOT EXISTS ${NGX_DIR}/${f})
            file(DOWNLOAD https://raw.githubusercontent.com/NVIDIA/DLSS/${NGX_COMMIT}/${f} ${NGX_DIR}/${f}.part STATUS st)
            list(GET st 0 code)
            if(code EQUAL 0)
                file(RENAME ${NGX_DIR}/${f}.part ${NGX_DIR}/${f})
            else()
                file(REMOVE ${NGX_DIR}/${f}.part)
                message(WARNING "NVIDIA NGX SDK: could not download ${f} (${st}); building without DLSS Frame Generation")
                set(HAVE_NGX OFF)
                break()
            endif()
        endif()
    endforeach()
endif()
if(HAVE_NGX)
    target_compile_definitions(liveflow_core PRIVATE LF_HAVE_DLSS_FG)
    target_include_directories(liveflow_core PRIVATE ${NGX_DIR}/include)
    find_package(Vulkan REQUIRED)
    target_link_libraries(liveflow_core PUBLIC ${NGX_DIR}/lib/Linux_x86_64/libnvsdk_ngx.a Vulkan::Vulkan ${CMAKE_DL_LIBS})
endif()
