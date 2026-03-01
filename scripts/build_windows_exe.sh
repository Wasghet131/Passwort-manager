#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-windows"

if ! command -v x86_64-w64-mingw32-cmake >/dev/null 2>&1; then
  echo "Fehler: x86_64-w64-mingw32-cmake nicht gefunden. Installiere mingw-w64 zuerst."
  exit 1
fi

cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
  -G "Ninja" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc \
  -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++

cmake --build "${BUILD_DIR}" -j

echo "Fertig. EXE liegt hier: ${BUILD_DIR}/PasswortManager.exe"
