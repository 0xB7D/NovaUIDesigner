#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
${CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Wpedantic -I include -I third_party -I demo \
    src/*.cpp demo/showcase.cpp tests/test_nova.cpp \
    third_party/imgui.cpp third_party/imgui_draw.cpp third_party/imgui_widgets.cpp third_party/imgui_tables.cpp \
    -o build/nova_tests
./build/nova_tests
${CXX:-g++} -std=c++20 -Wall -Wextra -Wpedantic -Iinclude tests/test_rounding.cpp -o build/nova_rounding_tests
./build/nova_rounding_tests

${CXX:-g++} -std=c++20 -O1 -g -Wall -Wextra -Wpedantic -Iinclude -Ithird_party \
    src/*.cpp platform/app_frame.cpp tests/test_app.cpp \
    third_party/imgui.cpp third_party/imgui_draw.cpp third_party/imgui_tables.cpp third_party/imgui_widgets.cpp \
    -o build/nova_app_tests
./build/nova_app_tests
