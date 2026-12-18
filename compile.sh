#!/bin/bash
set -e
CDPATH= cd -- "$(dirname -- "$0")"

if [[ ${1:-} == --karolina ]]; then
    ml intel/2022a CMake/3.24.3-GCCcore-11.3.0
    export CC=icc
    export CXX=icpc
fi

cmake -S Code -B Code/build -DCMAKE_BUILD_TYPE=Release
cmake --build Code/build --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
