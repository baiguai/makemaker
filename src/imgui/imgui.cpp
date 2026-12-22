#include "imgui.h"
#include "../buildfiles.h"

namespace
{
std::string createMainCpp()
{
    std::string output { R"SH(// Dear ImGui reference guide: https://dearimgui.com/docs
#include "main.hpp"

int main()
{
    if (!glfwInit())
        return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    GLFWwindow* window = glfwCreateWindow(640, 480, "Hello, World!", nullptr, nullptr);
    if (window == nullptr)
        return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Hello, World!");
        ImGui::Text("Hello, World!");
        if (ImGui::Button("Quit"))
            glfwSetWindowShouldClose(window, 1);
        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
)SH"};

    return output;
}

std::string createMainHpp()
{
    std::string output { R"SH(#ifndef MAIN_HPP
#define MAIN_HPP

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#endif
)SH"};

    return output;
}

std::string createCMakeDeps()
{
    std::string output { R"SH(include(FetchContent)
FetchContent_Declare(imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG docking
)
FetchContent_MakeAvailable(imgui)

if(WIN32)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
  )
  FetchContent_MakeAvailable(glfw)
else()
  find_package(glfw3 REQUIRED)
endif()
find_package(OpenGL REQUIRED)

add_library(imgui_lib STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw)
if(WIN32)
  target_link_libraries(imgui_lib PUBLIC OpenGL::GL)
endif()
)SH"};

    return output;
}

std::string createSetupChecks()
{
    std::string output { R"SH(# --- git (Dear ImGui is fetched from GitHub) --------------------------------
command -v git >/dev/null 2>&1 || { echo "ERROR: git is required (Dear ImGui is fetched from GitHub)."; exit 1; }
echo "[OK] git $(git --version | cut -d' ' -f3)"

# --- GLFW and OpenGL --------------------------------------------------------
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists glfw3; then
    echo "[OK] glfw3 $(pkg-config --modversion glfw3)"
else
    echo "ERROR: glfw3 development package not found."
    echo "  Install it with:  sudo apt install -y libglfw3-dev"
    exit 1
fi

# --- Dear ImGui dependency --------------------------------------------------
IMGUI_SRC="build/_deps/imgui-src"

imgui_present() {
    [ -f "$IMGUI_SRC/imgui.h" ]
}

imgui_version() {
    if [ -e "$IMGUI_SRC/.git" ] || [ -f "$IMGUI_SRC/.git" ]; then
        git -C "$IMGUI_SRC" describe --tags --always 2>/dev/null || echo "cached"
    else
        echo "cached"
    fi
}

if imgui_present; then
    echo "[OK] Dear ImGui $(imgui_version) (cached in $IMGUI_SRC)"
else
    echo "Dear ImGui not fetched yet - it will be downloaded on first ./build.sh (needs network)."
    echo "  To fetch it now:  ./setup.sh --prefetch"
fi
)SH"};

    return output;
}

std::string createSetupPrefetch()
{
    std::string output { R"SH(# --- optional prefetch ------------------------------------------------------
if [ "$PREFETCH" -eq 1 ] && ! imgui_present; then
    echo "Prefetching Dear ImGui dependency (fetch only, no compile)..."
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
    rm -rf "$IMGUI_SRC"
    cmake -S . -B build
    if imgui_present; then
        echo "[OK] Dear ImGui $(imgui_version) fetched into $IMGUI_SRC"
    else
        echo "WARNING: Dear ImGui fetch did not produce $IMGUI_SRC - check network and rerun."
    fi
fi
)SH"};

    return output;
}

std::string createUpgradeBody()
{
    std::string output { R"SH(#
#   ./upgrade.sh              switch to the latest Dear ImGui docking branch
#   ./upgrade.sh <tag|branch> pin a specific tag or branch
#
# What it does:
#   - reads the current pin from CMakeLists.txt.in (the template build.sh uses)
#   - updates it to the chosen tag/branch
#   - clears the cached FetchContent checkouts so the new ref is actually used
#   - runs a configure pass to fetch the new ref; on failure it rolls the
#     template back to the previous pin

REPO="https://github.com/ocornut/imgui.git"
TEMPLATE="CMakeLists.txt.in"

command -v git >/dev/null 2>&1 || { echo "ERROR: git is required."; exit 1; }
[ -f "$TEMPLATE" ] || { echo "ERROR: $TEMPLATE not found. Run from the repo root."; exit 1; }

CURRENT=$(grep -oP '^  GIT_TAG\s+\K\S+' "$TEMPLATE")
echo "Dear ImGui currently pinned at: $CURRENT"

if [ $# -ge 1 ]; then
    TARGET="$1"
    echo "Using requested ref: $TARGET"
    git ls-remote "$REPO" | grep -qE "refs/(heads|tags)/$TARGET\$" \
        || { echo "ERROR: ref '$TARGET' not found in $REPO."; exit 1; }
else
    TARGET="docking"
fi

if [ "$TARGET" = "$CURRENT" ]; then
    echo "Dear ImGui is already at $TARGET - nothing to do."
    exit 0
fi

echo ""
echo "Upgrading Dear ImGui: $CURRENT -> $TARGET"

sed -i "s|^  GIT_TAG .*|  GIT_TAG $TARGET|" "$TEMPLATE"

for dep in build/_deps/imgui-src build/_deps/imgui-build \
           build-windows/_deps/imgui-src build-windows/_deps/imgui-build; do
    if [ -e "$dep" ]; then
        rm -rf "$dep"
        echo "Removed cached: $dep"
    fi
done

echo ""
echo "Verifying Dear ImGui $TARGET fetches..."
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
    echo "ERROR: configure failed for Dear ImGui $TARGET."
    echo "  Check the CMake output above for changes required by the new release."
    echo ""
    echo "  Rolling back the pin to $CURRENT..."
    sed -i "s|^  GIT_TAG .*|  GIT_TAG $CURRENT|" "$TEMPLATE"
    rm -rf build/_deps/imgui-src build/_deps/imgui-build
    echo "Rolled back. Nothing was changed."
    exit 1
fi

echo ""
echo "Done: Dear ImGui pinned to $TARGET ($TEMPLATE)."
echo "Run ./build.sh to rebuild with the new Dear ImGui."
)SH"};

    return output;
}

}

void buildImGuiTemplate(const std::string& full_path)
{
    TemplateSpec spec;
    spec.name = "Dear ImGui";
    spec.libs = "    \"imgui_lib\"\n    \"glfw\"\n    \"OpenGL::GL\"";
    spec.cmake_deps = createCMakeDeps();
    spec.main_cpp = createMainCpp();
    spec.main_hpp = createMainHpp();
    spec.setup_checks = createSetupChecks();
    spec.setup_prefetch = createSetupPrefetch();
    spec.upgrade_body = createUpgradeBody();
    spec.windows_check = "";

    writeTemplate(full_path, spec);
}
