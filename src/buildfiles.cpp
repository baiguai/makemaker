#include "buildfiles.h"
#include <filesystem>

namespace fs = std::filesystem;

namespace
{
void replaceAll(std::string& text, const std::string& from, const std::string& to)
{
    std::size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos)
    {
        text.replace(pos, from.length(), to);
        pos += to.length();
    }
}
}

void makeExecutable(const std::string& path)
{
    fs::permissions(path,
        fs::perms::owner_all |
        fs::perms::group_read | fs::perms::group_exec |
        fs::perms::others_read | fs::perms::others_exec,
        fs::perm_options::replace);
}

void writeFile(const std::string& path, const std::string& content)
{
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to open file for writing: " + path);
    }
    out << content;
    out.close();
}

void writeScript(const std::string& path, const std::string& content)
{
    writeFile(path, content);
    makeExecutable(path);
}

void writeTemplate(const std::string& full_path, const TemplateSpec& spec)
{
    fs::create_directories(full_path + "/src");
    fs::create_directories(full_path + "/cmake");
    writeFile(full_path + "/src/main.cpp", spec.main_cpp);
    writeFile(full_path + "/src/main.hpp", spec.main_hpp);
    writeScript(full_path + "/cmake/mingw-x86_64.cmake", createMingwToolchain());
    writeFile(full_path + "/cmake/deps.cmake", spec.cmake_deps);
    writeScript(full_path + "/config.sh", createCMakeConfig(spec));
    writeScript(full_path + "/CMakeLists.txt.in", createCMakeTmplt(spec));
    writeScript(full_path + "/build.sh", createCMakeBuild());
    writeScript(full_path + "/build-windows.sh", createCMakeBuildWindows(spec));
    writeScript(full_path + "/leakcheck.sh", createCMakeLeak());
    writeScript(full_path + "/run.sh", createCMakeRun());
    writeScript(full_path + "/app.sh", createCMakeApp());
    writeScript(full_path + "/setup.sh", createSetup(spec));
    writeScript(full_path + "/upgrade.sh", createUpgrade(spec));
}

void copyTemplate(const std::string& full_path, const std::string& template_name)
{
    namespace fs = std::filesystem;

    fs::path src = template_name;
    fs::path dst = full_path;

    for (const auto& entry : fs::directory_iterator(src)) {
        fs::copy(entry.path(), dst / entry.path().filename(),
                 fs::copy_options::recursive |
                 fs::copy_options::overwrite_existing);
    }
}






// CMake Config
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeConfig(const TemplateSpec& spec)
{
    std::string output { R"SH(#!/bin/bash

# Central configuration - edit values here, all scripts pick them up

APP_NAME="App"

SOURCES=(
    "src/main.cpp"
)

LIBS=(
<<SPEC_LIBS>>
)

HEADERS=(
    "src/main.hpp"
)
)SH"};

    replaceAll(output, "<<SPEC_LIBS>>", spec.libs);
    return output;
}




// CMake Lists Template
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeTmplt(const TemplateSpec& spec)
{
    std::string output { R"SH(cmake_minimum_required(VERSION 3.16)
project(<<TARGET_NAME>> VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Create executable
add_executable(<<TARGET_NAME>>
<<SOURCES>>
)

<<SPEC_CMAKE_DEPS>>

# Platform-specific libraries
if(UNIX AND NOT APPLE)
    # Linux/X11
    find_package(X11 REQUIRED)
    target_link_libraries(<<TARGET_NAME>> PRIVATE X11::X11 X11::Xfixes)
elseif(APPLE)
    # macOS
    find_library(COCOA Cocoa)
    find_library(COREFOUNDATION CoreFoundation)
    target_link_libraries(<<TARGET_NAME>> PRIVATE ${COCOA} ${COREFOUNDATION})
elseif(WIN32)
    # Windows
    target_link_libraries(<<TARGET_NAME>> PRIVATE user32 kernel32 gdi32)
endif()

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(<<TARGET_NAME>> PRIVATE -Wall -Wextra -O2)
endif()

# Set output directory
set_target_properties(<<TARGET_NAME>> PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
)SH"};

    replaceAll(output, "<<SPEC_CMAKE_DEPS>>", spec.cmake_deps);
    return output;
}





// CMake Build
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeBuild()
{
    std::string output { R"SH(#!/bin/bash

# Build Script

set -e  # Exit on any error
source ./config.sh

# Determine build type
BUILD_TYPE="Debug"
if [ "$1" == "r" ]; then
    BUILD_TYPE="Release"
    echo "Performing RELEASE build."
else
    echo "Performing DEBUG build (default)."
fi

# Check if build directory exists
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

echo "Building Windows EXE..."
./build-windows.sh || echo "Warning: Windows build failed, continuing with Linux build..."

# Navigate to build directory
cd build

# Generate CMakeLists.txt from template using config.sh values
echo "Generating CMakeLists.txt..."
cp ../CMakeLists.txt.in ../CMakeLists.txt

# Inject app name
sed -i "s/<<TARGET_NAME>>/$APP_NAME/g" ../CMakeLists.txt

# Inject source files
SOURCES_TMP=$(mktemp)
for s in "${SOURCES[@]}"; do
    echo "    $s" >> "$SOURCES_TMP"
done
sed -i "/^<<SOURCES>>$/{
    r $SOURCES_TMP
    d
}" ../CMakeLists.txt
rm -f "$SOURCES_TMP"

# Inject cmake dependencies
CMAKE_DEPS_FILE="../cmake/deps.cmake"
if [ -f "$CMAKE_DEPS_FILE" ]; then
    sed -i "/^<<SPEC_CMAKE_DEPS>>$/{
        r $CMAKE_DEPS_FILE
        d
    }" ../CMakeLists.txt
else
    sed -i "/^<<SPEC_CMAKE_DEPS>>$/d" ../CMakeLists.txt
fi

# Inject library files
for lib in "${LIBS[@]}"; do
    if [[ "$lib" == *::* || "$lib" != */* ]]; then
        echo "target_link_libraries($APP_NAME PRIVATE $lib)" >> ../CMakeLists.txt
    else
        echo "target_link_libraries($APP_NAME PRIVATE \${CMAKE_SOURCE_DIR}/$lib)" >> ../CMakeLists.txt
    fi
done

# Configure with CMake
echo "Configuring with CMake..."
cmake -DCMAKE_BUILD_TYPE=$BUILD_TYPE ..

# Build the project
echo "Compiling..."
make

# Check if build was successful
if [ -f "bin/$APP_NAME" ]; then




    # Add any custom cp's or other actions here
    # mkdir -p "./bin/data/themes"
    # cp -r ../themes/* "./bin/data/themes/" 2>/dev/null || true




    echo "-- Build successful --"
    echo "Executable: $(pwd)/bin/$APP_NAME"
    echo ""
    echo "To run $APP_NAME:"
    echo "  ./bin/$APP_NAME"
    echo ""
    echo "Or from the parent directory:"
    echo "  ./build/bin/$APP_NAME"
else
    echo "! failed !"
    exit 1
fi
)SH"};

    return output;
}





// CMake Build Windows
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeBuildWindows(const TemplateSpec& spec)
{
    std::string output { R"SH(#!/bin/bash

# Requirements:
# sudo apt install -y mingw-w64

source ./config.sh

set -e

echo "Building $APP_NAME for Windows..."

BUILD_TYPE="Debug"
if [ "$1" == "r" ]; then
    BUILD_TYPE="Release"
fi
echo "Performing $BUILD_TYPE build."

<<SPEC_WINDOWS_CHECK>>

TOOLCHAIN="$(dirname "$0")/cmake/mingw-x86_64.cmake"

mkdir -p build-windows

# Generate CMakeLists.txt from template
cp CMakeLists.txt.in CMakeLists.txt
sed -i "s/<<TARGET_NAME>>/$APP_NAME/g" CMakeLists.txt
SOURCES_TMP=$(mktemp)
for s in "${SOURCES[@]}"; do
    echo "    $s" >> "$SOURCES_TMP"
done
sed -i "/^<<SOURCES>>$/{
    r $SOURCES_TMP
    d
}" CMakeLists.txt
rm -f "$SOURCES_TMP"

# Inject cmake dependencies
CMAKE_DEPS_FILE="cmake/deps.cmake"
if [ -f "$CMAKE_DEPS_FILE" ]; then
    sed -i "/^<<SPEC_CMAKE_DEPS>>$/{
        r $CMAKE_DEPS_FILE
        d
    }" CMakeLists.txt
else
    sed -i "/^<<SPEC_CMAKE_DEPS>>$/d" CMakeLists.txt
fi

for lib in "${LIBS[@]}"; do
    if [[ "$lib" == *::* || "$lib" != */* ]]; then
        echo "target_link_libraries($APP_NAME PRIVATE $lib)" >> CMakeLists.txt
    else
        echo "target_link_libraries($APP_NAME PRIVATE \${CMAKE_SOURCE_DIR}/$lib)" >> CMakeLists.txt
    fi
done

cmake -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN" \
      -DCMAKE_BUILD_TYPE=$BUILD_TYPE \
      -B build-windows \
      -S .

cmake --build build-windows

echo "Build complete: build-windows/bin/$APP_NAME.exe"

# The cross-compiled exe depends on the MinGW-w64 runtime DLLs, which are not
# present on a stock Windows machine. Resolve each DLL through the compiler
# driver and copy it next to the exe.
MINGW_CC="${MINGW_CC:-x86_64-w64-mingw32-gcc}"
DEST="build-windows/bin"
for dll in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
    src="$("$MINGW_CC" -print-file-name="$dll")"
    if [ -f "$src" ] && [ "$src" != "$dll" ]; then
        cp -f "$src" "$DEST/"
        echo "Copied $dll next to $APP_NAME.exe"
    else
        echo "Warning: could not locate $dll (got: $src) - $APP_NAME.exe may not run on a clean Windows machine" >&2
    fi
done
)SH"};

    replaceAll(output, "<<SPEC_WINDOWS_CHECK>>", spec.windows_check);
    return output;
}




// CMake Leak Check
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeLeak()
{
    std::string output { R"SH(#!/bin/bash

source ./config.sh

valgrind --leak-check=full "./build/bin/$APP_NAME"
)SH"};

    return output;
}




// CMake Run
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeRun()
{
    std::string output { R"SH(#!/bin/bash

# Run Script
# This script builds and runs your application

set -e  # Exit on any error
source ./config.sh

echo "Building $APP_NAME..."
./build.sh

# Check if build was successful
if [ ! -f "build/bin/$APP_NAME" ]; then
    echo "! Build failed ! -- Cannot start $APP_NAME."
    exit 1
fi

echo "-- Build successful --"
echo ""
echo ""
echo "Starting $APP_NAME..."
echo ""
echo "----------------------------------------"
echo ""
echo ""

# Run the application
"./build/bin/$APP_NAME"
)SH"};

    return output;
}




// CMake App
////////////////////////////////////////////////////////////////////////////////
std::string createCMakeApp()
{
    std::string output { R"SH(#!/bin/bash

# Run Script
# This script JUST runs your application

set -e  # Exit on any error
source ./config.sh

echo "...Starting $APP_NAME..."

# Check if build was successful
if [ ! -f "build/bin/$APP_NAME" ]; then
    echo "! Run failed ! -- Cannot start $APP_NAME."
    exit 1
fi

# Run the application
"./build/bin/$APP_NAME"
)SH"};

    return output;
}




// Setup Script
////////////////////////////////////////////////////////////////////////////////
std::string createSetup(const TemplateSpec& spec)
{
    std::string output { R"SH(#!/bin/bash
#
# app setup - checks prerequisites and prepares the <<SPEC_NAME>> dependency.
#
# Safe to run at any time; it does NOT assume a blank/fresh project and never
# creates scaffolding. Optional flag:
#   ./setup.sh --prefetch   download the dependency now so the first ./build.sh
#                           works even without network access.
#
# Requirements covered here:
#   - cmake 3.16+            (FetchContent needs it; build.sh uses cmake+make)
#   - a C++20 compiler        (g++ or clang++)
#   - make                    (build.sh compiles with 'make')
#   - mingw-w64               (optional, only for ./build-windows.sh)

set -e

PREFETCH=0
case "${1:-}" in
    "" ) ;;
    --prefetch|-p) PREFETCH=1 ;;
    * ) echo "usage: ./setup.sh [--prefetch]"; exit 2 ;;
esac

echo "=== app setup ==="

# --- cmake -----------------------------------------------------------------
command -v cmake >/dev/null 2>&1 || { echo "ERROR: cmake is required (3.16+). Install it and try again."; exit 1; }
CMAKE_VER=$(cmake --version | head -1 | grep -oP '\d+\.\d+')
if [ "$(printf '%s\n3.16\n' "$CMAKE_VER" | sort -V | head -1)" != "3.16" ]; then
    echo "ERROR: cmake 3.16+ required (found $CMAKE_VER)"
    exit 1
fi
echo "[OK] cmake $CMAKE_VER"

# --- compiler --------------------------------------------------------------
if command -v g++ >/dev/null 2>&1; then
    echo "[OK] g++ $(g++ -dumpversion)"
elif command -v clang++ >/dev/null 2>&1; then
    echo "[OK] clang++ ($(clang++ --version | head -1))"
else
    echo "ERROR: no C++20 compiler found (g++ or clang++)"
    exit 1
fi

# --- make (build.sh compiles with 'make') ----------------------------------
command -v make >/dev/null 2>&1 || { echo "ERROR: make is required (build.sh runs 'make')."; exit 1; }
echo "[OK] make $(make --version | head -1 | sed 's/^GNU Make //')"

<<SPEC_SETUP_CHECKS>>

<<SPEC_SETUP_PREFETCH>>

# --- Windows cross-build (optional) ----------------------------------------
if command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then
    echo "[OK] MinGW-w64 cross-compiler (Windows builds supported)"
else
    echo "MinGW-w64 not found - Windows builds (./build-windows.sh) will fail."
    echo "  Install it with:  sudo apt install -y mingw-w64"
fi

echo ""
echo "=== Setup complete ==="
echo "Run ./build.sh to build."
    )SH"};

    replaceAll(output, "<<SPEC_NAME>>", spec.name);
    replaceAll(output, "<<SPEC_SETUP_CHECKS>>", spec.setup_checks);
    replaceAll(output, "<<SPEC_SETUP_PREFETCH>>", spec.setup_prefetch);
    return output;
}




// Upgrade Script
////////////////////////////////////////////////////////////////////////////////
std::string createUpgrade(const TemplateSpec& spec)
{
    std::string output { R"SH(#!/bin/bash
#
# upgrade.sh - check or bump the <<SPEC_NAME>> dependency.
#

set -euo pipefail

<<SPEC_UPGRADE_BODY>>
)SH"};

    replaceAll(output, "<<SPEC_NAME>>", spec.name);
    replaceAll(output, "<<SPEC_UPGRADE_BODY>>", spec.upgrade_body);
    return output;
}




// MinGW Toolchain
////////////////////////////////////////////////////////////////////////////////
std::string createMingwToolchain()
{
    std::string output { R"SH(set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
)SH"};

    return output;
}
