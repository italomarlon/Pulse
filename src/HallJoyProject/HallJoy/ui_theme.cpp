#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "ui_theme.h"

#include <uxtheme.h>
#pragma comment(lib, "uxtheme.lib")

namespace UiTheme
{
    // ---- Palette (tweak here) ----
    static constexpr COLORREF C_WINDOW_BG = RGB(11, 8, 18);
    static constexpr COLORREF C_PANEL_BG = RGB(17, 13, 25);
    static constexpr COLORREF C_CONTROL_BG = RGB(26, 20, 40);
    static constexpr COLORREF C_TEXT = RGB(237, 233, 246);
    static constexpr COLORREF C_TEXT_MUTED = RGB(163, 155, 181);
    static constexpr COLORREF C_BORDER = RGB(46, 37, 64);
    static constexpr COLORREF C_ACCENT = RGB(139, 92, 246);

    COLORREF Color_WindowBg() { return C_WINDOW_BG; }
    COLORREF Color_PanelBg() { return C_PANEL_BG; }
    COLORREF Color_ControlBg() { return C_CONTROL_BG; }
    COLORREF Color_Text() { return C_TEXT; }
    COLORREF Color_TextMuted() { return C_TEXT_MUTED; }
    COLORREF Color_Border() { return C_BORDER; }
    COLORREF Color_Accent() { return C_ACCENT; }
    COLORREF Color_Selection() { return RGB(192, 132, 252); }

    COLORREF Color_DepthAt(float depth01)
    {
        struct Stop { float at; int r, g, b; };
        static constexpr Stop stops[] = { {0.0f, 139, 92, 246}, {0.6f, 240, 71, 154}, {1.0f, 255, 138, 61} };
        if (!(depth01 > 0.0f)) depth01 = 0.0f;
        if (depth01 > 1.0f) depth01 = 1.0f;
        for (int i = 1; i < 3; ++i)
        {
            if (depth01 <= stops[i].at)
            {
                const Stop& a = stops[i - 1];
                const Stop& b = stops[i];
                const float t = (depth01 - a.at) / (b.at - a.at);
                return RGB((int)(a.r + (b.r - a.r) * t + 0.5f), (int)(a.g + (b.g - a.g) * t + 0.5f),
                    (int)(a.b + (b.b - a.b) * t + 0.5f));
            }
        }
        return RGB(255, 138, 61);
    }

    HBRUSH Brush_WindowBg()
    {
        static HBRUSH b = CreateSolidBrush(C_WINDOW_BG);
        return b;
    }
    HBRUSH Brush_PanelBg()
    {
        static HBRUSH b = CreateSolidBrush(C_PANEL_BG);
        return b;
    }
    HBRUSH Brush_ControlBg()
    {
        static HBRUSH b = CreateSolidBrush(C_CONTROL_BG);
        return b;
    }

    // Best-effort dark title bar + border/caption/text colors (Win10/11).
    void ApplyToTopLevelWindow(HWND hwnd)
    {
        if (!hwnd) return;

        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (!dwm) return;

        using DwmSetWindowAttributeFn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
        auto p = (DwmSetWindowAttributeFn)GetProcAddress(dwm, "DwmSetWindowAttribute");
        if (!p)
        {
            FreeLibrary(dwm);
            return;
        }

        // --- Dark title bar ---
        // DWMWA_USE_IMMERSIVE_DARK_MODE:
        // - some builds use 19, newer use 20
        const BOOL on = TRUE;
        p(hwnd, 20, &on, sizeof(on));
        p(hwnd, 19, &on, sizeof(on));

        // --- Non-client colors (Win11, partly Win10 1809+) ---
        // These constants are not always present in older SDK headers.
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

        const COLORREF border = Color_Border();
        const COLORREF caption = Color_WindowBg();
        const COLORREF text = Color_Text();

        // If unsupported by OS, DwmSetWindowAttribute returns an error; we ignore it.
        p(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
        p(hwnd, DWMWA_CAPTION_COLOR, &caption, sizeof(caption));
        p(hwnd, DWMWA_TEXT_COLOR, &text, sizeof(text));

        FreeLibrary(dwm);
    }

    // Best-effort for common controls (Win10/11).
    void ApplyToControl(HWND hwnd)
    {
        if (!hwnd) return;
        SetWindowTheme(hwnd, L"DarkMode_Explorer", nullptr);
    }
}