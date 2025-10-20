#!/bin/bash

ml intel/2022a CMake/3.24.3-GCCcore-11.3.0

export CC=icc
export CXX=icpc

mkdir Code/build
cd Code/build || exit 1
cmake ..
make -j 36 VERBOSE=1
