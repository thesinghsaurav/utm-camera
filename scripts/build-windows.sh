#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
compiler="${LLVM_MINGW:?Set LLVM_MINGW to the extracted llvm-mingw directory}/bin/aarch64-w64-mingw32-clang++"
flags=(-std=c++17 -O2 -static -D_WIN32_WINNT=0x0A00 -fms-extensions)
libs=(-lmfplat -lmf -lmfuuid -lole32 -luuid -lksuser -ladvapi32 -lws2_32)
"$compiler" "${flags[@]}" -shared windows/source.cpp -o build/MacCamera.dll "${libs[@]}"
"$compiler" "${flags[@]}" windows/receiver.cpp -o build/Receiver.exe "${libs[@]}"
