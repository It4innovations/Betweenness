#!/bin/bash

ml intel/2017c CMake

export CC=icc
export CXX=icpc

mkdir Code/build
cd Code/build || exit 1
cmake ..
make -j 24 VERBOSE=1
