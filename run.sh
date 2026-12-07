#!/bin/bash

cd "$(dirname "$0")"

cmake -S . -B build-mint -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON || exit 1

cmake --build build-mint -j$(nproc) || exit 1

./build-mint/app