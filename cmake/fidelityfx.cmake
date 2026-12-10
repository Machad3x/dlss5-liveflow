# AMD FidelityFX SDK v1.1.4 subset (third_party/fidelityfx, MIT): FSR 3.1 frame interpolation + optical flow, Vulkan.
set(FFX ${CMAKE_SOURCE_DIR}/third_party/fidelityfx)
add_library(fidelityfx STATIC
    ${FFX}/src/backends/vk/ffx_vk.cpp
    ${FFX}/src/backends/shared/ffx_shader_blobs.cpp
    ${FFX}/src/backends/shared/blob_accessors/ffx_frameinterpolation_shaderblobs.cpp
    ${FFX}/src/backends/shared/blob_accessors/ffx_opticalflow_shaderblobs.cpp
    ${FFX}/src/components/frameinterpolation/ffx_frameinterpolation.cpp
    ${FFX}/src/components/opticalflow/ffx_opticalflow.cpp
    ${FFX}/src/shared/ffx_assert.cpp ${FFX}/src/shared/ffx_breadcrumbs_list.cpp
    ${FFX}/src/shared/ffx_message.cpp ${FFX}/src/shared/ffx_object_management.cpp)
target_compile_features(fidelityfx PRIVATE cxx_std_17)
target_compile_definitions(fidelityfx PRIVATE FFX_GCC FFX_FI FFX_OF)
target_compile_options(fidelityfx PRIVATE -include ${FFX}/linux_compat.h -w -fPIC)
target_include_directories(fidelityfx PUBLIC ${FFX}/include
    PRIVATE ${FFX}/src ${FFX}/src/shared ${FFX}/src/components ${FFX}/include/FidelityFX/host ${FFX}/src/backends/shared ${FFX}/shaders)
find_package(Vulkan REQUIRED)
target_link_libraries(fidelityfx PUBLIC Vulkan::Vulkan)
target_link_libraries(liveflow_core PUBLIC fidelityfx)
