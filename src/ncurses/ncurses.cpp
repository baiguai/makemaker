#include "ncurses.h"
#include "../buildfiles.h"

namespace
{
std::string createMainCpp()
{
    std::string output { R"SH(// ncurses reference guide: https://invisible-island.net/ncurses/man/ncurses.3x.html
#include "main.hpp"

int main()
{
    initscr();
    printw("Hello, World!\nPress any key to exit...");
    refresh();
    getch();
    endwin();
    return 0;
}
)SH"};

    return output;
}

std::string createMainHpp()
{
    std::string output { R"SH(#ifndef MAIN_HPP
#define MAIN_HPP

#ifdef _WIN32
#include <curses.h>
#else
#include <ncurses.h>
#endif

#endif
)SH"};

    return output;
}

std::string createCMakeDeps()
{
    std::string output { R"SH(if(WIN32)
    include(FetchContent)
    FetchContent_Declare(pdcurses
      GIT_REPOSITORY https://github.com/wmcbrine/PDCurses.git
      GIT_TAG 3.9
    )
    FetchContent_MakeAvailable(pdcurses)
    file(GLOB PDCURSES_CORE ${pdcurses_SOURCE_DIR}/pdcurses/*.c)
    file(GLOB PDCURSES_PLATFORM ${pdcurses_SOURCE_DIR}/wincon/*.c)
    add_library(pdcurses_lib STATIC ${PDCURSES_CORE} ${PDCURSES_PLATFORM})
    target_include_directories(pdcurses_lib PUBLIC
      ${pdcurses_SOURCE_DIR}
      ${pdcurses_SOURCE_DIR}/wincon
      ${pdcurses_SOURCE_DIR}/pdcurses
    )
    target_compile_definitions(pdcurses_lib PUBLIC PDC_WIDE)
    target_link_libraries(${PROJECT_NAME} PRIVATE pdcurses_lib)
else()
    find_package(Curses REQUIRED)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CURSES_INCLUDE_DIRS})
endif()
)SH"};

    return output;
}

std::string createSetupChecks()
{
    std::string output { R"SH(# --- ncurses dependency ----------------------------------------------------
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists ncurses; then
    echo "[OK] ncurses $(pkg-config --modversion ncurses)"
elif [ -f /usr/include/ncurses.h ] || [ -f /usr/local/include/ncurses.h ]; then
    echo "[OK] ncurses (headers detected)"
else
    echo "ERROR: ncurses development package not found."
    echo "  Install it with:  sudo apt install -y libncurses-dev"
    exit 1
fi

# --- git (PDCurses is fetched for Windows builds) ---------------------------
command -v git >/dev/null 2>&1 || { echo "ERROR: git is required (PDCurses is fetched for Windows builds)."; exit 1; }
echo "[OK] git $(git --version | cut -d' ' -f3)"
)SH"};

    return output;
}

std::string createUpgradeBody()
{
    std::string output { R"SH(#
#   ./upgrade.sh              report the installed ncurses version
#
# ncurses is provided by your system package manager.

if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists ncurses; then
    echo "ncurses $(pkg-config --modversion ncurses) is installed."
else
    echo "ERROR: ncurses development package not found."
    echo "  Install it with:  sudo apt install -y libncurses-dev"
    exit 1
fi
echo "To upgrade ncurses, use your system package manager, e.g.:"
echo "  sudo apt install --only-upgrade libncurses-dev"
)SH"};

    return output;
}

}

void buildNcursesTemplate(const std::string& full_path)
{
    TemplateSpec spec;
    spec.name = "ncurses";
    spec.libs = "    \"$<$<NOT:$<PLATFORM_ID:Windows>>:curses>\"";
    spec.cmake_deps = createCMakeDeps();
    spec.main_cpp = createMainCpp();
    spec.main_hpp = createMainHpp();
    spec.setup_checks = createSetupChecks();
    spec.setup_prefetch = "";
    spec.upgrade_body = createUpgradeBody();
    spec.windows_check = "";

    writeTemplate(full_path, spec);
}
