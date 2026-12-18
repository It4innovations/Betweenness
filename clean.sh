#!/bin/bash
set -e
CDPATH= cd -- "$(dirname -- "$0")"

[[ -f Code/CMakeLists.txt && ! -L Code ]] || exit 1
rm -rf -- Code/build
