# SPIR-V for the app: every shader is our own GLSL through glslc (multi-stage files once per PASS_*).
find_program(GLSLC glslc REQUIRED)
set(SPV_DIR ${CMAKE_BINARY_DIR}/spv)
file(MAKE_DIRECTORY ${SPV_DIR})
set(SPV_FILES "")
add_custom_command(OUTPUT ${SPV_DIR}/gain.spv
    COMMAND ${GLSLC} --target-env=vulkan1.2 ${CMAKE_SOURCE_DIR}/shaders/gain.comp -o ${SPV_DIR}/gain.spv
    DEPENDS ${CMAKE_SOURCE_DIR}/shaders/gain.comp VERBATIM)
list(APPEND SPV_FILES ${SPV_DIR}/gain.spv)
add_custom_command(OUTPUT ${SPV_DIR}/downscale.spv
    COMMAND ${GLSLC} --target-env=vulkan1.2 ${CMAKE_SOURCE_DIR}/shaders/downscale.comp -o ${SPV_DIR}/downscale.spv
    DEPENDS ${CMAKE_SOURCE_DIR}/shaders/downscale.comp VERBATIM)
list(APPEND SPV_FILES ${SPV_DIR}/downscale.spv)
foreach(pass down0 down search up refine fill out)
    string(TOUPPER ${pass} PASS)
    add_custom_command(OUTPUT ${SPV_DIR}/est_${pass}.spv
        COMMAND ${GLSLC} --target-env=vulkan1.2 -DPASS_${PASS} ${CMAKE_SOURCE_DIR}/shaders/flow_est.comp -o ${SPV_DIR}/est_${pass}.spv
        DEPENDS ${CMAKE_SOURCE_DIR}/shaders/flow_est.comp VERBATIM)
    list(APPEND SPV_FILES ${SPV_DIR}/est_${pass}.spv)
endforeach()
foreach(pass prepare key flow compose)
    string(TOUPPER ${pass} PASS)
    add_custom_command(OUTPUT ${SPV_DIR}/mfg_${pass}.spv
        COMMAND ${GLSLC} --target-env=vulkan1.2 -DPASS_${PASS} ${CMAKE_SOURCE_DIR}/shaders/mfg.comp -o ${SPV_DIR}/mfg_${pass}.spv
        DEPENDS ${CMAKE_SOURCE_DIR}/shaders/mfg.comp VERBATIM)
    list(APPEND SPV_FILES ${SPV_DIR}/mfg_${pass}.spv)
endforeach()


