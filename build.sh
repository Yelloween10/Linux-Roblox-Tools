#!/bin/bash

g++ -std=c++17 src/main.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui_backends/imgui_impl_glfw.cpp imgui_backends/imgui_impl_opengl3.cpp -o "Linux Roblox Tools" -I. -Iimgui -Iimgui_backends -Iinclude -lGL -lglfw -ldl -lX11 -lXi -lXtst -pthread