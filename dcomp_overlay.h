#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d2d1.h>
#include <dcomp.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dcomp.lib")

// Creates a DirectComposition overlay on the given window with a grid of
// colored rectangles at varying alpha levels.
// Useful for visualizing window transparency issues.
inline bool CreateDCompTestOverlay(HWND hwnd) {
    // Create D3D11 device (need BGRA support for D2D interop)
    ID3D11Device* d3dDevice = nullptr;
    D3D_FEATURE_LEVEL featureLevel;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        nullptr, 0, D3D11_SDK_VERSION,
        &d3dDevice, &featureLevel, nullptr);
    if (FAILED(hr)) return false;

    // Get DXGI device from D3D device
    IDXGIDevice* dxgiDevice = nullptr;
    hr = d3dDevice->QueryInterface(&dxgiDevice);
    if (FAILED(hr)) { d3dDevice->Release(); return false; }

    // Create DirectComposition device
    IDCompositionDevice* dcompDevice = nullptr;
    hr = DCompositionCreateDevice(dxgiDevice, IID_PPV_ARGS(&dcompDevice));
    dxgiDevice->Release();
    if (FAILED(hr)) { d3dDevice->Release(); return false; }

    // Create composition target for the window
    IDCompositionTarget* dcompTarget = nullptr;
    hr = dcompDevice->CreateTargetForHwnd(hwnd, TRUE, &dcompTarget);
    if (FAILED(hr)) { dcompDevice->Release(); d3dDevice->Release(); return false; }

    // Create D2D factory
    ID2D1Factory* d2dFactory = nullptr;
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory);
    if (FAILED(hr)) { dcompTarget->Release(); dcompDevice->Release(); d3dDevice->Release(); return false; }

    // Create root visual
    IDCompositionVisual* rootVisual = nullptr;
    hr = dcompDevice->CreateVisual(&rootVisual);
    if (FAILED(hr)) { d2dFactory->Release(); dcompTarget->Release(); dcompDevice->Release(); d3dDevice->Release(); return false; }

    dcompTarget->SetRoot(rootVisual);

    // Color palette for the grid
    constexpr float COLORS[] = {
        0, 0, 0,
        1, 1, 1,
        1, 0, 0,
        0, 1, 0,
        0, 0, 1,
        1, 1, 0,
        1, 0, 1,
        0, 1, 1 
    };
    constexpr int RECT_SIZE = 25;
    constexpr int COLS = 8;
    constexpr int ROWS = 10;

    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            const float alpha = (float)y / (float)(ROWS - 1);
            D2D1_COLOR_F color = D2D1::ColorF(COLORS[3*x], COLORS[3*x + 1], COLORS[3*x + 2], alpha);

            // Create surface
            IDCompositionSurface* surface = nullptr;
            hr = dcompDevice->CreateSurface(
                RECT_SIZE, RECT_SIZE, DXGI_FORMAT_B8G8R8A8_UNORM,
                DXGI_ALPHA_MODE_PREMULTIPLIED, &surface);
            if (FAILED(hr)) continue;

            // Draw into surface
            IDXGISurface* dxgiSurface = nullptr;
            POINT offset;
            hr = surface->BeginDraw(nullptr, IID_PPV_ARGS(&dxgiSurface), &offset);
            if (SUCCEEDED(hr)) {
                D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
                    D2D1_RENDER_TARGET_TYPE_DEFAULT,
                    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

                ID2D1RenderTarget* rt = nullptr;
                hr = d2dFactory->CreateDxgiSurfaceRenderTarget(dxgiSurface, &props, &rt);
                if (SUCCEEDED(hr)) {
                    rt->BeginDraw();
                    rt->Clear(color);
                    rt->EndDraw();
                    rt->Release();
                }
                dxgiSurface->Release();
                surface->EndDraw();
            }

            // Create visual and set content
            IDCompositionVisual* visual = nullptr;
            hr = dcompDevice->CreateVisual(&visual);
            if (SUCCEEDED(hr)) {
                visual->SetContent(surface);
                visual->SetOffsetX(10.f + x * RECT_SIZE);
                visual->SetOffsetY(10.f + y * RECT_SIZE);
                rootVisual->AddVisual(visual, TRUE, nullptr);
                visual->Release();
            }
            surface->Release();
        }
    }

    dcompDevice->Commit();
    return true;
}
