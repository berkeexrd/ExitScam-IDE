#pragma once
#include "../ide.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

bool DrawTitleBar(GLFWwindow* win, AppState& state, float winW);

void HandleBorderlessResize(GLFWwindow* win);