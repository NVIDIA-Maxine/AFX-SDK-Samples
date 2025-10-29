#!/bin/bash

echo "Building sample"

if ! command -v cmake &> /dev/null; then
    echo "ERROR: CMake not found (needed for compiling sample program)"
    exit 1
fi
mkdir -p build
pushd build
cmake ..
if [ $? -ne 0 ] ; then
    echo "ERROR: CMake build failed, exiting"
    exit 1
fi
make
if [ $? -ne 0 ] ; then
    echo "ERROR: Make build failed, exiting"
    exit 1
fi
popd
