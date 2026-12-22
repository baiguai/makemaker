#include "ui.h"
#include <iostream>
#include <cstdlib>
#include <unistd.h>

namespace
{
const std::string RESET   = "\033[0m";
const std::string BOLD    = "\033[1m";
const std::string DIM     = "\033[2m";
const std::string CYAN    = "\033[36m";
const std::string MAGENTA = "\033[35m";
const std::string GREEN   = "\033[32m";
const std::string RED     = "\033[31m";
const std::string YELLOW  = "\033[33m";

bool colorsEnabled()
{
    if (std::getenv("NO_COLOR") != nullptr)
        return false;
    if (!isatty(STDOUT_FILENO))
        return false;
    const char* term = std::getenv("TERM");
    return term == nullptr || std::string(term) != "dumb";
}

std::string styled(const std::string& codes, const std::string& text)
{
    return colorsEnabled() ? codes + text + RESET : text;
}

void printMenu(const std::string& title,
               const std::vector<std::string>& items,
               const std::vector<std::string>& descriptions)
{
    std::cout << "\n  " << styled(BOLD + CYAN, title) << "\n";
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        std::cout << "  " << styled(BOLD + YELLOW, std::to_string(i + 1) + ".")
                  << "  " << styled(BOLD, items[i]);
        if (i < descriptions.size() && !descriptions[i].empty())
        {
            std::cout << "  " << styled(DIM, "- " + descriptions[i]);
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}
}

void ui::banner()
{
    constexpr std::size_t width = 46;
    auto rule = [&](const std::string& left, const std::string& right) {
        std::string bar;
        for (std::size_t i = 0; i < width; ++i)
            bar += "═";
        return styled(BOLD + CYAN, "  " + left + bar + right);
    };
    auto row = [&](const std::string& plain, const std::string& colored) {
        std::string pad = plain.size() < width ? std::string(width - 1 - plain.size(), ' ') : "";
        return styled(BOLD + CYAN, "  ║") + " " + colored + pad + styled(BOLD + CYAN, "║");
    };

    std::cout << "\n" << rule("╔", "╗") << "\n";
    std::cout << row("M A K E M A K E R", styled(BOLD + MAGENTA, "M A K E M A K E R")) << "\n";
    std::cout << row("C++ Project Scaffolding", styled(DIM, "C++ Project Scaffolding")) << "\n";
    std::cout << rule("╚", "╝") << "\n";
    std::cout << "  " << styled(DIM, "? help  •  q quit") << "\n\n";
}

void ui::menu(const std::vector<std::string>& items,
              const std::vector<std::string>& descriptions)
{
    printMenu("Project Templates", items, descriptions);
}

void ui::help(const std::vector<std::string>& items,
              const std::vector<std::string>& descriptions)
{
    printMenu("Available Project Templates", items, descriptions);
}

void ui::prompt(const std::string& label)
{
    std::cout << "  " << styled(BOLD + CYAN, ">") << "  " << styled(BOLD, label) << "\n";
}

void ui::success(const std::string& message)
{
    std::cout << "  " << styled(BOLD + GREEN, "✓") << "  " << styled(GREEN, message) << "\n\n";
}

void ui::error(const std::string& message)
{
    std::cout << "  " << styled(BOLD + RED, "✗") << "  " << styled(RED, message) << "\n\n";
}

void ui::info(const std::string& message)
{
    std::cout << "  " << styled(YELLOW, message) << "\n";
}
