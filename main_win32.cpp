/*
 * Win32 Transparency Reference Implementation
 * 
 * This demonstrates that DirectComposition with transparent window background
 * DOES work correctly using raw Win32 APIs + DwmEnableBlurBehind.
 * 
 * Compare this to the GLFW version (main_glfw.cpp) which fails to achieve
 * the same transparency when using GLFW_NO_API + GLFW_TRANSPARENT_FRAMEBUFFER.
 * 
 * Expected & Actual: Semi-transparent rectangles correctly show desktop behind them
 */

#include <windows.h>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

#include <iostream>
#include <cassert>

#if defined(USE_DIRECT_COMPOSITION_OVERLAY)
#include "dcomp_overlay.h"
#endif

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE) {
                PostQuitMessage(0);
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"Win32TransparencyTest";

    // Black background brush results in zero alpha components.
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

    ATOM atom = RegisterClassEx(&wc);
    assert(atom);

    constexpr DWORD dwStyle = WS_OVERLAPPEDWINDOW;
    constexpr DWORD dwExStyle = 0;
    RECT rect = {0, 0, 220, 270};
    AdjustWindowRect(&rect, dwStyle, FALSE);
    HWND hwnd = CreateWindowEx(
        dwExStyle, wc.lpszClassName, L"Win32 Test Window", dwStyle,
        100, 100, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, hInstance, nullptr
    );
    assert(hwnd);

    // Enable alpha-blended composition for client area.
    // This corresponds exactly to GLFW_TRANSPARENT_FRAMEBUFFER.
    DWM_BLURBEHIND bb = {};
    bb.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION;
    bb.fEnable = TRUE;
    bb.hRgnBlur = CreateRectRgn(0, 0, -1, -1);  // Entire window
    DwmEnableBlurBehindWindow(hwnd, &bb);
    DeleteObject(bb.hRgnBlur);

#if defined(USE_DIRECT_COMPOSITION_OVERLAY)
    bool ok = CreateDCompTestOverlay(hwnd);
    assert(ok);
#endif

    std::cout << "Window created. Press ESC to exit.\n";
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
