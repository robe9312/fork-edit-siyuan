#!/usr/bin/env bash
# Setup RØHDINN build environment on Fedora 44.
# Run: bash scripts/setup-build.sh

set -e

# 1. Install dev packages. Requires sudo.
echo "==> Installing qt6-qtbase-devel and gcc-c++ ..."
sudo dnf install -y qt6-qtbase-devel gcc-c++

# 2. Verify install.
echo "==> Verifying ..."
which g++
g++ --version | head -1
g++ -dumpmachine | head -1
qmake6 -query QT_VERSION 2>/dev/null || pkg-config --modversion Qt6Core

# 3. Configure project.
cd "$(dirname "$0")/.."
echo "==> CMake configure ..."
mkdir -p build
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug 2>&1 | tail -20

# 4. Build.
echo "==> Build ..."
cmake --build build -j"$(nproc)" 2>&1 | tail -30

# 5. Run.
echo "==> Launching RØHDINN ..."
cd build
exec ./røhdinn
