#include "qt.h"
#include "../buildfiles.h"

namespace
{
std::string createMainCpp()
{
    std::string output { R"SH(// Qt6 reference guide: https://doc.qt.io/qt-6/
#include "main.hpp"

HelloWidget::HelloWidget(QWidget* parent)
    : QLabel("Hello, World!\nPress Esc or Q to quit", parent)
{
    setAlignment(Qt::AlignCenter);
    setFocusPolicy(Qt::StrongFocus);
}

void HelloWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Q ||
        ((event->modifiers() & Qt::ControlModifier) && event->key() == Qt::Key_C))
    {
        QApplication::quit();
        return;
    }
    QLabel::keyPressEvent(event);
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    HelloWidget window;
    window.resize(300, 100);
    window.show();
    return app.exec();
}
)SH"};

    return output;
}

std::string createMainHpp()
{
    std::string output { R"SH(#ifndef MAIN_HPP
#define MAIN_HPP

#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QWidget>

class HelloWidget : public QLabel
{
public:
    explicit HelloWidget(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
};

#endif
)SH"};

    return output;
}

std::string createCMakeDeps()
{
    std::string output { R"SH(find_package(Qt6 REQUIRED COMPONENTS Widgets)
set_target_properties(${PROJECT_NAME} PROPERTIES AUTOMOC ON)
)SH"};

    return output;
}

std::string createSetupChecks()
{
    std::string output { R"SH(# --- Qt6 dependency ---------------------------------------------------------
if command -v qmake6 >/dev/null 2>&1; then
    echo "[OK] Qt6 $(qmake6 -query QT_VERSION)"
elif [ -f /usr/lib/x86_64-linux-gnu/cmake/Qt6Widgets/Qt6WidgetsConfig.cmake ]; then
    echo "[OK] Qt6 Widgets (CMake package detected)"
else
    echo "ERROR: Qt6 development package not found."
    echo "  Install it with:  sudo apt install -y qt6-base-dev"
    exit 1
fi
)SH"};

    return output;
}

std::string createUpgradeBody()
{
    std::string output { R"SH(#
#   ./upgrade.sh              report the installed Qt6 version
#
# Qt6 is provided by your system package manager.

if command -v qmake6 >/dev/null 2>&1; then
    echo "Qt6 $(qmake6 -query QT_VERSION) is installed."
else
    echo "ERROR: Qt6 development package not found."
    echo "  Install it with:  sudo apt install -y qt6-base-dev"
    exit 1
fi
echo "To upgrade Qt6, use your system package manager, e.g.:"
echo "  sudo apt install --only-upgrade qt6-base-dev"
)SH"};

    return output;
}

std::string createWindowsCheck()
{
    std::string output { R"SH(if [ ! -f /usr/x86_64-w64-mingw32/lib/cmake/Qt6/Qt6Config.cmake ]; then
    echo "Warning: MinGW Qt6 not found - skipping Windows build."
    echo "  Install a MinGW-w64 Qt6 package to enable Windows cross-builds."
    exit 0
fi
)SH"};

    return output;
}
}

void buildQtTemplate(const std::string& full_path)
{
    TemplateSpec spec;
    spec.name = "Qt6";
    spec.libs = "    \"Qt6::Widgets\"";
    spec.cmake_deps = createCMakeDeps();
    spec.main_cpp = createMainCpp();
    spec.main_hpp = createMainHpp();
    spec.setup_checks = createSetupChecks();
    spec.setup_prefetch = "";
    spec.upgrade_body = createUpgradeBody();
    spec.windows_check = createWindowsCheck();

    writeTemplate(full_path, spec);
}
