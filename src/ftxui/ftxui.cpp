#include "ftxui.h"
#include "../buildfiles.h"

namespace
{
std::string createMainCpp()
{
    std::string output { R"SH(// FTXUI reference guide: https://arthursonzogni.github.io/FTXUI/
#include "main.hpp"

int main()
{
    using namespace ftxui;

    auto screen = ScreenInteractive::TerminalOutput();
    auto quit = Button("Quit", screen.ExitLoopClosure());
    auto layout = Container::Vertical({quit});
    auto renderer = Renderer(layout, [&] {
        return vbox({
            text("Hello, World!") | center,
            separator(),
            quit->Render() | center,
        }) | border;
    });

    screen.Loop(renderer);
    return 0;
}
)SH"};

    return output;
}

std::string createMainHpp()
{
    std::string output { R"SH(#ifndef MAIN_HPP
#define MAIN_HPP

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#endif
)SH"};

    return output;
}

std::string createCMakeDeps()
{
    std::string output { R"SH(include(FetchContent)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v7.0.3
)
FetchContent_MakeAvailable(ftxui)
)SH"};

    return output;
}

std::string createSetupChecks()
{
    std::string output { R"SH(# --- git (FTXUI is fetched from GitHub) -------------------------------------
command -v git >/dev/null 2>&1 || { echo "ERROR: git is required (FTXUI is fetched from GitHub)."; exit 1; }
echo "[OK] git $(git --version | cut -d' ' -f3)"

# --- FTXUI dependency ------------------------------------------------------
FTXUI_SRC="build/_deps/ftxui-src"

# A checkout counts as present only if it is actually populated (a stale empty
# directory must not look like a cached dependency).
ftxui_present() {
    [ -f "$FTXUI_SRC/CMakeLists.txt" ] || [ -d "$FTXUI_SRC/src" ]
}

# Report the checked-out version, but only from the checkout's own git repo -
# `git -C` would otherwise walk up into the project's repo if .git is missing.
ftxui_version() {
    if [ -e "$FTXUI_SRC/.git" ] || [ -f "$FTXUI_SRC/.git" ]; then
        git -C "$FTXUI_SRC" describe --tags --always 2>/dev/null || echo "cached"
    else
        echo "cached"
    fi
}

if ftxui_present; then
    echo "[OK] FTXUI $(ftxui_version) (cached in $FTXUI_SRC)"
else
    echo "FTXUI not fetched yet - it will be downloaded on first ./build.sh (needs network)."
    echo "  To fetch it now:  ./setup.sh --prefetch"
fi
)SH"};

    return output;
}

std::string createSetupPrefetch()
{
    std::string output { R"SH(# --- optional prefetch ------------------------------------------------------
if [ "$PREFETCH" -eq 1 ] && ! ftxui_present; then
    echo "Prefetching FTXUI dependency (fetch only, no compile)..."
    # Regenerate CMakeLists.txt from the template, exactly like build.sh does
    # (keep this block in sync with build.sh / build-windows.sh).
    source ./config.sh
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
    for lib in "${LIBS[@]}"; do
        if [[ "$lib" == *::* || "$lib" != */* ]]; then
            echo "target_link_libraries($APP_NAME PRIVATE $lib)" >> CMakeLists.txt
        else
            echo "target_link_libraries($APP_NAME PRIVATE \${CMAKE_SOURCE_DIR}/$lib)" >> CMakeLists.txt
        fi
    done
    mkdir -p build
    # Clear any stale/empty checkout so FetchContent's download step can clone
    # fresh (git clone refuses an existing non-empty directory).
    rm -rf "$FTXUI_SRC"
    cmake -S . -B build
    if ftxui_present; then
        echo "[OK] FTXUI $(ftxui_version) fetched into $FTXUI_SRC"
    else
        echo "WARNING: FTXUI fetch did not produce $FTXUI_SRC - check network and rerun."
    fi
fi
)SH"};

    return output;
}

std::string createUpgradeBody()
{
    std::string output { R"SH(#
#   ./upgrade.sh              upgrade to the latest FTXUI release on GitHub
#   ./upgrade.sh <tag>        pin a specific tag, e.g. ./upgrade.sh v5.0.0
#
# What it does:
#   - reads the current pin from CMakeLists.txt.in (the template build.sh uses)
#   - updates it to the chosen/latest tag
#   - clears the cached FetchContent checkouts so the new tag is actually used
#   - runs a configure pass to fetch the new tag; on failure it rolls the
#     template back to the previous pin
#
# FTXUI upgrades can break the app compile if its API changed - configure
# passing here only means the dependency fetched; then run ./build.sh.

REPO="https://github.com/ArthurSonzogni/FTXUI.git"
TEMPLATE="CMakeLists.txt.in"

command -v git >/dev/null 2>&1 || { echo "ERROR: git is required."; exit 1; }
[ -f "$TEMPLATE" ] || { echo "ERROR: $TEMPLATE not found. Run from the repo root."; exit 1; }

CURRENT=$(grep -oP '^  GIT_TAG\s+\K\S+' "$TEMPLATE")
echo "FTXUI currently pinned at: $CURRENT"

if [ $# -ge 1 ]; then
    TARGET="$1"
    echo "Using requested tag: $TARGET"
    git ls-remote --tags --refs "$REPO" | grep -q "refs/tags/$TARGET\$" \
        || { echo "ERROR: tag '$TARGET' not found in $REPO."; exit 1; }
else
    echo "Querying latest FTXUI release from GitHub..."
    VER=$(git ls-remote --tags --refs "$REPO" \
        | grep -oP 'refs/tags/\K[vV][0-9]+(\.[0-9]+)+$' \
        | sort -V | tail -1)
    [ -n "$VER" ] || { echo "ERROR: could not determine the latest FTXUI tag (network?)."; exit 1; }
    TARGET="$VER"
fi

if [ "$TARGET" = "$CURRENT" ]; then
    echo "FTXUI is already at $TARGET - nothing to do."
    exit 0
fi

echo ""
echo "Upgrading FTXUI: $CURRENT -> $TARGET"

sed -i "s|^  GIT_TAG .*|  GIT_TAG $TARGET|" "$TEMPLATE"

# Clear cached FetchContent checkouts so the new tag is fetched on next build
for dep in build/_deps/ftxui-src build/_deps/ftxui-build \
           build-windows/_deps/ftxui-src build-windows/_deps/ftxui-build; do
    if [ -e "$dep" ]; then
        rm -rf "$dep"
        echo "Removed cached: $dep"
    fi
done

# Regenerate CMakeLists.txt from the template (same as build.sh) and run a
# configure pass to fetch the new tag.
echo ""
echo "Verifying FTXUI $TARGET fetches..."
source ./config.sh
cp "$TEMPLATE" CMakeLists.txt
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
for lib in "${LIBS[@]}"; do
    if [[ "$lib" == *::* || "$lib" != */* ]]; then
        echo "target_link_libraries($APP_NAME PRIVATE $lib)" >> CMakeLists.txt
    else
        echo "target_link_libraries($APP_NAME PRIVATE \${CMAKE_SOURCE_DIR}/$lib)" >> CMakeLists.txt
    fi
done

mkdir -p build
if ! cmake -S . -B build; then
    echo ""
    echo "ERROR: configure failed for FTXUI $TARGET."
    echo "  Check the CMake output above for changes required by the new release."
    echo ""
    echo "  Rolling back the pin to $CURRENT..."
    sed -i "s|^  GIT_TAG .*|  GIT_TAG $CURRENT|" "$TEMPLATE"
    rm -rf build/_deps/ftxui-src build/_deps/ftxui-build
    echo "Rolled back. Nothing was changed."
    exit 1
fi

echo ""
echo "Done: FTXUI pinned to $TARGET ($TEMPLATE)."
echo "Run ./build.sh to rebuild with the new FTXUI."
)SH"};

    return output;
}
}

void buildFtxuiTemplate(const std::string& full_path)
{
    TemplateSpec spec;
    spec.name = "FTXUI";
    spec.libs = "    \"ftxui::screen\"\n    \"ftxui::dom\"\n    \"ftxui::component\"";
    spec.cmake_deps = createCMakeDeps();
    spec.main_cpp = createMainCpp();
    spec.main_hpp = createMainHpp();
    spec.setup_checks = createSetupChecks();
    spec.setup_prefetch = createSetupPrefetch();
    spec.upgrade_body = createUpgradeBody();
    spec.windows_check = "";

    writeTemplate(full_path, spec);
}
