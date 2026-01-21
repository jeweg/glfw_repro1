/*
 * GLFW Transparency Bug Repro
 * 
 * Demonstrates a bug where GLFW_TRANSPARENT_FRAMEBUFFER does not
 * provide proper client area transparency on Windows.
 * 
 * The DirectComposition overlay (colored rectangles with varying alpha)
 * should blend with the desktop behind the window, but instead blends
 * with an opaque background.
 * 
 * Expected: Semi-transparent rectangles show desktop behind them
 * Actual:   Semi-transparent rectangles show black/opaque background
 */

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <iostream>
#include <cassert>

#if defined(USE_DIRECT_COMPOSITION_OVERLAY)
#include "dcomp_overlay.h"
#endif

int main() {
    bool ok = glfwInit();
    assert(ok);

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(220, 270, "GLFW Test Window", nullptr, nullptr);
    assert(window);

#if defined(USE_DIRECT_COMPOSITION_OVERLAY)
    ok = CreateDCompTestOverlay(glfwGetWin32Window(window));
    assert(ok);
#endif

    std::cout << "Window created. Press ESC to exit.\n";
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(w, GLFW_TRUE);
        }
    });
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
