#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
if ! command -v "${CXX:-g++}" >/dev/null 2>&1 || ! command -v pkg-config >/dev/null 2>&1 ||
   ! pkg-config --atleast-version=2.0.18 sdl2; then
    echo "Install dependencies on Zorin/Ubuntu: sudo apt install build-essential pkg-config libsdl2-dev libgl1-mesa-dev libx11-dev libxext-dev" >&2
    exit 1
fi
mkdir -p build
case "${1:-app}" in
    app) target=NovaApp; sources="main.cpp platform/app_frame.cpp platform/linux/application.cpp" ;;
    showcase) target=NovaShowcase; sources="demo/main_linux.cpp demo/showcase.cpp" ;;
    *) echo "Usage: sh build.sh [app|showcase]" >&2; exit 1 ;;
esac
# pkg-config flags deliberately undergo shell word splitting.
${CXX:-g++} -std=c++20 -O2 -Wall -Wextra -Wpedantic -Iinclude -Ithird_party -Ithird_party/backends -Idemo \
    $(pkg-config --cflags sdl2) src/*.cpp platform/linux/rounded_window.cpp $sources \
    third_party/imgui.cpp third_party/imgui_draw.cpp third_party/imgui_tables.cpp third_party/imgui_widgets.cpp \
    third_party/backends/imgui_impl_sdl2.cpp third_party/backends/imgui_impl_opengl3.cpp \
    -o "build/$target" $(pkg-config --libs sdl2) -ldl -lX11 -lXext
echo "Built build/$target"
