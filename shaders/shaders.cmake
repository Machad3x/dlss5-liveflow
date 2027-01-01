# SPIR-V for the app: every shader is our own GLSL through glslc (multi-stage files once per PASS_*).
find_program(GLSLC glslc REQUIRED)
set(SPV_DIR ${CMAKE_BINARY_DIR}/spv)
file(MAKE_DIRECTORY ${SPV_DIR})
set(SPV_FILES "")
foreach(shader gain compose downscale hud)
    add_custom_command(OUTPUT ${SPV_DIR}/${shader}.spv
        COMMAND ${GLSLC} --target-env=vulkan1.2 ${CMAKE_SOURCE_DIR}/shaders/${shader}.comp -o ${SPV_DIR}/${shader}.spv
        DEPENDS ${CMAKE_SOURCE_DIR}/shaders/${shader}.comp VERBATIM)
    list(APPEND SPV_FILES ${SPV_DIR}/${shader}.spv)
endforeach()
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


