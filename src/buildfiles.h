#ifndef BUILDFILES_H
#define BUILDFILES_H

#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <stdexcept>

struct TemplateSpec
{
    std::string name;
    std::string libs;
    std::string cmake_deps;
    std::string main_cpp;
    std::string main_hpp;
    std::string setup_checks;
    std::string setup_prefetch;
    std::string upgrade_body;
    std::string windows_check;
    std::string windows_ldflags = "-mwindows";
};

void makeExecutable(const std::string& path);
void writeFile(const std::string& path, const std::string& content);
void writeScript(const std::string& path, const std::string& content);
void copyTemplate(const std::string& full_path, const std::string& template_name);
void writeTemplate(const std::string& full_path, const TemplateSpec& spec);

std::string createCMakeConfig(const TemplateSpec& spec);
std::string createCMakeTmplt(const TemplateSpec& spec);
std::string createCMakeBuild();
std::string createCMakeBuildWindows(const TemplateSpec& spec);
std::string createCMakeLeak();
std::string createCMakeRun();
std::string createCMakeApp();
std::string createSetup(const TemplateSpec& spec);
std::string createUpgrade(const TemplateSpec& spec);
std::string createMingwToolchain();

#endif
