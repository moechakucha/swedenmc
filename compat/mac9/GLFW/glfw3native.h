#ifndef GLFW3NATIVE_H
#define GLFW3NATIVE_H

#include <GLFW/glfw3.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(GLFW_EXPOSE_NATIVE_COCOA) || defined(MC_MACOS9)
void *glfwGetCocoaWindow(GLFWwindow *window);
#endif

#if defined(GLFW_EXPOSE_NATIVE_WIN32)
void *glfwGetWin32Window(GLFWwindow *window);
#endif

#if defined(GLFW_EXPOSE_NATIVE_X11)
unsigned long glfwGetX11Window(GLFWwindow *window);
void *glfwGetX11Display(void);
#endif

#if defined(GLFW_EXPOSE_NATIVE_WAYLAND)
void *glfwGetWaylandWindow(GLFWwindow *window);
void *glfwGetWaylandDisplay(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
