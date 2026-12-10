#!/bin/bash
# Compile FidelityFX FI + OF GLSL shaders with AMD's FidelityFX_SC.exe under Wine (4 variants each, as the SDK's CMake does).
set -e
# usage: compile.sh <FidelityFX-SDK v1.1.4 checkout>/sdk <output dir> (needs wine; FidelityFX_SC.exe is in the SDK)
S=$(realpath "$1"); O=$(realpath -m "$2")
export WINEPREFIX=${WINEPREFIX:-$O/.wine} WINEDEBUG=-all
cd $S; G=include/FidelityFX/gpu; mkdir -p $O
run() { # comp name-suffix half extra-args... file
  local f=$1; shift; local suf=$1; shift; local half=$1; shift
  local n=$(basename $f .glsl)
  wine tools/binary_store/FidelityFX_SC.exe "$@" -name=${n}${suf} -DFFX_HALF=$half "-output=Z:$O" $f 2>&1 | grep -i "error\|fail" || true
}
FI="-DFFX_FRAMEINTERPOLATION_OPTION_UPSAMPLE_SAMPLERS_USE_DATA_HALF=0 -DFFX_FRAMEINTERPOLATION_OPTION_ACCUMULATE_SAMPLERS_USE_DATA_HALF=0 -DFFX_FRAMEINTERPOLATION_OPTION_REPROJECT_SAMPLERS_USE_DATA_HALF=1 -DFFX_FRAMEINTERPOLATION_OPTION_POSTPROCESSLOCKSTATUS_SAMPLERS_USE_DATA_HALF=0 -DFFX_FRAMEINTERPOLATION_OPTION_UPSAMPLE_USE_LANCZOS_TYPE=2 -reflection -deps=gcc -DFFX_GPU=1 -compiler=glslang -e CS --target-env vulkan1.2 -S comp -Os -DFFX_GLSL=1 -DFFX_FRAMEINTERPOLATION_OPTION_LOW_RES_MOTION_VECTORS={0,1} -DFFX_FRAMEINTERPOLATION_OPTION_JITTER_MOTION_VECTORS={0,1} -DFFX_FRAMEINTERPOLATION_OPTION_INVERTED_DEPTH={0,1} -I$G -I$G/frameinterpolation"
OF="-reflection -deps=gcc -DFFX_GPU=1 -compiler=glslang -e CS --target-env vulkan1.2 -S comp -Os -DFFX_GLSL=1 -DFFX_OPTICALFLOW_OPTION_HDR_COLOR_INPUT={0,1} -I$G -I$G/opticalflow"
for f in src/backends/vk/shaders/frameinterpolation/*.glsl; do
  for v in ":0" "_wave64:0" "_16bit:1" "_wave64_16bit:1"; do run $f "${v%:*}" "${v#*:}" $FI; done
done
for f in src/backends/vk/shaders/opticalflow/*.glsl; do
  for v in ":0" "_wave64:0" "_16bit:1" "_wave64_16bit:1"; do run $f "${v%:*}" "${v#*:}" $OF; done
done
ls $O/*_permutations.h | wc -l
