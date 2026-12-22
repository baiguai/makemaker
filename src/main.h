#ifndef MAIN_H
#define MAIN_H

#include <iostream>
#include <stdexcept>
#include <vector>
#include "fileops.h"
#include "buildfiles.h"
#include "ui.h"

struct UserQuit{};
int getProjectType();
std::string getFullPath();
void createProject(const std::string& full_path, int type);
bool handleCommands(const std::string& cmd);
void showHelp();

#endif
