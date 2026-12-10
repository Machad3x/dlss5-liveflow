# dlssg-open (third_party/dlssg-open, MIT): DLSS Frame Generation on RTX 20/30. Built into <build>/dlssg-open and
# installed to lib/dlss5-liveflow/dlssg-open, where src/DlssgOpen.cpp finds it.
find_file(REAL_NVML libnvidia-ml.so.1 PATHS /usr/lib/x86_64-linux-gnu /usr/lib64 /usr/lib NO_DEFAULT_PATH)
if(HAVE_NGX AND REAL_NVML)
    set(DGO ${CMAKE_SOURCE_DIR}/third_party/dlssg-open)
    set(DGO_OUT ${CMAKE_BINARY_DIR}/dlssg-open)
    # link-time stand-in whose soname is the real NVML's absolute path, so the shim's DT_NEEDED names that path
    file(WRITE ${CMAKE_BINARY_DIR}/dlssg-open-stub.c "void dlssg_open_nvml_stub(void) {}\n")
    add_library(dlssg_open_realnvml SHARED ${CMAKE_BINARY_DIR}/dlssg-open-stub.c)
    set_target_properties(dlssg_open_realnvml PROPERTIES NO_SONAME ON LINK_FLAGS "-Wl,-soname,${REAL_NVML}"
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/dlssg-open-stub)
    add_library(dlssg_open_nvml SHARED ${DGO}/nvml_shim.c)
    target_compile_definitions(dlssg_open_nvml PRIVATE REAL_NVML="${REAL_NVML}")
    target_compile_options(dlssg_open_nvml PRIVATE -fvisibility=hidden)
    target_link_options(dlssg_open_nvml PRIVATE -Wl,-z,nodelete -Wl,--no-as-needed)
    target_link_libraries(dlssg_open_nvml PRIVATE dlssg_open_realnvml ${CMAKE_DL_LIBS})
    # NGX dlopens "libnvidia-ml.so.1": the shim answers to that name
    set_target_properties(dlssg_open_nvml PROPERTIES OUTPUT_NAME nvidia-ml NO_SONAME ON LINK_FLAGS "-Wl,-soname,libnvidia-ml.so.1"
        SUFFIX ".so.1" LIBRARY_OUTPUT_DIRECTORY ${DGO_OUT} SKIP_BUILD_RPATH ON)
    add_library(dlssg_open_layer SHARED ${DGO}/cubin_layer.cpp)
    target_compile_features(dlssg_open_layer PRIVATE cxx_std_17)
    target_compile_options(dlssg_open_layer PRIVATE -fvisibility=hidden)
    target_link_options(dlssg_open_layer PRIVATE -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL)
    set_target_properties(dlssg_open_layer PROPERTIES OUTPUT_NAME VkLayer_dlssg_open LIBRARY_OUTPUT_DIRECTORY ${DGO_OUT})
    configure_file(${DGO}/VkLayer_dlssg_open.json ${DGO_OUT}/VkLayer_dlssg_open.json COPYONLY)
    add_dependencies(liveflow_core dlssg_open_nvml dlssg_open_layer)
    install(FILES ${DGO_OUT}/libnvidia-ml.so.1 ${DGO_OUT}/libVkLayer_dlssg_open.so ${DGO_OUT}/VkLayer_dlssg_open.json
        DESTINATION lib/dlss5-liveflow/dlssg-open)
    install(FILES ${DGO}/LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/dlss5-liveflow RENAME dlssg-open.LICENSE)
elseif(HAVE_NGX)
    message(WARNING "libnvidia-ml.so.1 not found: no dlssg-open (DLSS FG only on GPUs NVIDIA supports)")
endif()
