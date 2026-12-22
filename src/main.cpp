#include "main.h"
#include "ftxui/ftxui.h"
#include "imgui/imgui.h"
#include "ncurses/ncurses.h"
#include "qt/qt.h"

const std::vector<std::string> proj_templates = {
    "Ftxui Project",
    "Ncurses Project",
    "Qt Project",
    "Dear ImGui Project"};

const std::vector<std::string> proj_descriptions = {
    "Terminal UI (FTXUI)",
    "Terminal UI (ncurses)",
    "Desktop GUI (Qt 6 Widgets)",
    "Desktop GUI (Dear ImGui + GLFW)"};

int main()
{
    try
    {
        while (true)
        {
            ui::banner();
            ui::menu(proj_templates, proj_descriptions);
            int type = getProjectType();
            std::string full_path = getFullPath();
            createProject(full_path, type);
        }
    }
    catch (UserQuit&)
    {
        return 0;
    }
}

std::string getFullPath()
{
    std::string p { "" };
    ui::prompt("Enter the full path to your project:");
    std::getline(std::cin, p);

    if (handleCommands(p))
    {
        return getFullPath();
    }

    p = expandTilde(p);

    if (!folderExists(std::filesystem::path(p)))
    {
        ui::error("The specified directory doesn't exist.");
        return getFullPath();
    }

    return p;
}

int getProjectType()
{
    std::string tmp { "" };
    int t = 1;
    ui::prompt("Enter the template number:");
    std::getline(std::cin, tmp);

    if (handleCommands(tmp))
    {
        return getProjectType();
    }

    try
    {
        t = std::stoi(tmp) - 1;
    }
    catch (...)
    {
        t = -1;
    }

    if (t < 0 || static_cast<std::size_t>(t) >= proj_templates.size())
    {
        ui::error("Be sure to enter a valid project template number.");
        return getProjectType();
    }

    return t;
}

void createProject(const std::string& full_path, int type)
{
    switch (type)
    {
        case 1: // Ncurses
            buildNcursesTemplate(full_path);
            break;

        case 2: // Qt
            buildQtTemplate(full_path);
            break;

        case 3: // Dear ImGui
            buildImGuiTemplate(full_path);
            break;

        default: // Ftxui
            buildFtxuiTemplate(full_path);
            break;
    }

    ui::success("Template created at: " + full_path);
}

bool handleCommands(const std::string& cmd)
{
    if (cmd == "q")
    {
        throw UserQuit{};
    }

    if (cmd == "?")
    {
        showHelp();
        return true;
    }

    return false;
}

void showHelp()
{
    ui::help(proj_templates, proj_descriptions);
}
