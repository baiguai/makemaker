#ifndef UI_H
#define UI_H

#include <string>
#include <vector>

namespace ui
{
void banner();
void menu(const std::vector<std::string>& items, const std::vector<std::string>& descriptions);
void help(const std::vector<std::string>& items, const std::vector<std::string>& descriptions);
void prompt(const std::string& label);
void success(const std::string& message);
void error(const std::string& message);
void info(const std::string& message);
}

#endif
