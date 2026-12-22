#!/bin/bash

# Central configuration - edit values here, all scripts pick them up

APP_NAME="makemaker"

SOURCES=(
    "src/buildfiles.cpp"
    "src/fileops.cpp"
    "src/fileops_linux.cpp"
    "src/fileops_win.cpp"
    "src/ftxui/ftxui.cpp"
    "src/imgui/imgui.cpp"
    "src/ncurses/ncurses.cpp"
    "src/qt/qt.cpp"
    "src/ui.cpp"
    "src/main.cpp"
)

HEADERS=(
    "src/buildfiles.h"
    "src/fileops.h"
    "src/ftxui/ftxui.h"
    "src/imgui/imgui.h"
    "src/ncurses/ncurses.h"
    "src/qt/qt.h"
    "src/ui.h"
    "src/main.h"
)
