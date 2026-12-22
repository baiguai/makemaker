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

#include <ncurses.h>

#endif
)SH"};

    return output;
}

std::string createCMakeDeps()
{
    std::string output { R"SH(find_package(Curses REQUIRED)
target_include_directories(<<TARGET_NAME>> PRIVATE ${CURSES_INCLUDE_DIRS})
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

std::string createWindowsCheck()
{
    std::string output { R"SH(if ! echo '#include <ncurses.h>' | x86_64-w64-mingw32-gcc -x c - -fsyntax-only 2>/dev/null; then
    echo "Warning: MinGW ncurses headers not found - skipping Windows build."
    echo "  Install a MinGW-w64 ncurses package to enable Windows cross-builds."
    exit 0
fi
)SH"};

    return output;
}
}

void buildNcursesTemplate(const std::string& full_path)
{
    TemplateSpec spec;
    spec.name = "ncurses";
    spec.libs = "    \"curses\"";
    spec.cmake_deps = createCMakeDeps();
    spec.main_cpp = createMainCpp();
    spec.main_hpp = createMainHpp();
    spec.setup_checks = createSetupChecks();
    spec.setup_prefetch = "";
    spec.upgrade_body = createUpgradeBody();
    spec.windows_check = createWindowsCheck();

    writeTemplate(full_path, spec);
}
