#pragma once

struct GLFWwindow;

extern "C" void assist_sofaglfw_set_assist_window(GLFWwindow* window);
extern "C" void assist_sofaglfw_show_assist_window();
extern "C" int assist_sofaglfw_register_additional_gui();
