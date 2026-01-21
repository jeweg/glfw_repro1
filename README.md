# GLFW Transparent Framebuffer Bug Repro

This repository demonstrates a bug in GLFW where the window hint `GLFW_TRANSPARENT_FRAMEBUFFER` does not provide proper client area transparency on Windows.

When creating a GLFW window with:
```c
glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
```

GLFW will enable alpha-blended compositing by calling `DwmEnableBlurBehindWindow`. 
This, however, is not enough: the redirection surface will have undefined alpha values, and it always gets composited in the client area.

## Repro

The code does not fetch GLFW itself, but must be pointed to an existing GLFW source tree. This should make it easy to experiment with the proposed fix.

```bash
cmake -S . -B build -DGLFW_SOURCE_DIR=path/to/glfw-source
cmake --build build
```

It builds 4 targets:
* glfw_test_simple: an empty GLFW window with GLFW_TRANSPARENT_FRAMEBUFFER.
* glfw_test_dcomp: a GLFW window with GLFW_TRANSPARENT_FRAMEBUFFER and a DirectComposition visual tree on top. This demonstrates a possible use case for a fully transparent client area.
* win32_test_simple: the empty window using straight win32 API and DwmEnableBlurBehindWindow. The redirection surface it cleared by giving it a fully black background brush. 
* win32_test_dcomp: same thing, with the DirectComposition example on top, demonstrating the correct per-pixel alpha blending.

Press **ESC** to close either window.

![Win32](glfw_incorrect.png)
![Win32](win32_correct.png)

## Proposed fix

There are two good ways to fix this in GLFW:

1. Instead of a NULL background brush, give the window class a black brush. 
However, the window class is shared, so it will change the behavior of non-transparent windows as well. We don't want that. One solution would be to use a separate window class just for transparent windows.

2. Keep using a NULL background brush, but change the handling of WM_PAINT. Currently, it falls through to DefWindowProc which will not properly clear alpha.
Instead, we can do this ourselves:
```c
if (window->win32.transparent)
{
      PAINTSTRUCT ps;
      HDC hdc = BeginPaint(hWnd, &ps);
      PatBlt(hdc,
            ps.rcPaint.left,
            ps.rcPaint.top,
            ps.rcPaint.right  - ps.rcPaint.left,
            ps.rcPaint.bottom - ps.rcPaint.top,
            BLACKNESS);
      EndPaint(hWnd, &ps);
      return 0;
}
```
Patching GLFW like this fixes the issue for me.

## License

This is a minimal bug reproduction case. Use it however you need.
