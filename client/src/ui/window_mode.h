#pragma once
#include <windows.h>

// Preserve normal placement, including the maximized state, across F11 toggles.
class WindowMode {
    WINDOWPLACEMENT saved;
    LONG_PTR frame;
    bool active;

  public:
    WindowMode() : frame(0), active(false) {
        ZeroMemory(&saved, sizeof(saved));
        saved.length = sizeof(saved);
    }

    bool fullScreen() const { return active; }

    bool fitMonitor(HWND window) const {
        MONITORINFO info = {sizeof(info)};
        if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &info))
            return false;
        const RECT &r = info.rcMonitor;
        return SetWindowPos(window, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top,
                            SWP_FRAMECHANGED | SWP_NOACTIVATE) != FALSE;
    }

    bool apply(HWND window, bool enable) {
        if (enable == active)
            return true;
        if (enable) {
            if (!GetWindowPlacement(window, &saved))
                return false;
            if (saved.showCmd == SW_HIDE)
                saved.showCmd = SW_SHOWNORMAL;
            frame = GetWindowLongPtrW(window, GWL_STYLE) & WS_OVERLAPPEDWINDOW;
            if (IsZoomed(window))
                ShowWindow(window, SW_RESTORE);
            LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
            if (!SetWindowLongPtrW(window, GWL_STYLE, (style & ~LONG_PTR(WS_OVERLAPPEDWINDOW)) | WS_POPUP))
                return false;
            active = true;
            if (fitMonitor(window))
                return true;
            apply(window, false);
            return false;
        }
        LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
        if (!SetWindowLongPtrW(window, GWL_STYLE, (style & ~LONG_PTR(WS_POPUP)) | frame))
            return false;
        active = false;
        SetWindowPlacement(window, &saved);
        SetWindowPos(window, NULL, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return true;
    }
};
