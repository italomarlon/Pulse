#pragma once
// Pulse: left navigation sidebar (logo, one row per page, footer credit).
// It drives the existing page switcher; the tab row above the pages only
// shows the current page title while the sidebar is active.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>

#include "keyboard_ui.h"
#include "Resource.h"
#include "ui_language.h"
#include "ui_theme.h"
#include "win_util.h"

namespace pulse::sidebar
{
inline constexpr wchar_t kClassName[] = L"PulseSidebarNav";
inline constexpr int kWidthPx = 208;      // at 96 DPI
inline constexpr int kRowHeightPx = 40;
inline constexpr int kRowsTopPx = 76;

inline int Px(HWND hwnd, int value) { return WinUtil_ScalePx(hwnd, value); }

struct State
{
    int hot = -1;
    int pressed = -1;
    bool tracking = false;
    bool buttonHot = false;
    int shownStatus = -1;
};

// Engine status for the footer card: 0 starting, 1 active, 2 pausing, 3 paused.
inline int (*StatusSource)() = nullptr;
inline void (*TogglePause)() = nullptr;
inline constexpr int kRowPause = 1000;
inline constexpr UINT_PTR kStatusTimer = 1;

inline RECT CardRect(HWND hwnd)
{
    RECT client{};
    GetClientRect(hwnd, &client);
    return RECT{ Px(hwnd, 12), client.bottom - Px(hwnd, 168), client.right - Px(hwnd, 12), client.bottom - Px(hwnd, 64) };
}

inline RECT PauseButtonRect(HWND hwnd)
{
    const RECT card = CardRect(hwnd);
    return RECT{ card.left + Px(hwnd, 12), card.bottom - Px(hwnd, 44), card.right - Px(hwnd, 12), card.bottom - Px(hwnd, 12) };
}

inline int Width(HWND parent) { return Px(parent, kWidthPx); }

inline RECT RowRect(HWND hwnd, int index)
{
    RECT client{};
    GetClientRect(hwnd, &client);
    const int top = Px(hwnd, kRowsTopPx) + index * Px(hwnd, kRowHeightPx);
    return RECT{ Px(hwnd, 12), top, client.right - Px(hwnd, 12), top + Px(hwnd, kRowHeightPx) - Px(hwnd, 4) };
}

inline int HitRow(HWND hwnd, POINT point)
{
    if (StatusSource && TogglePause)
    {
        const RECT button = PauseButtonRect(hwnd);
        if (PtInRect(&button, point)) return kRowPause;
    }
    const int count = KeyboardPageMain_NavCount();
    for (int i = 0; i < count; ++i)
    {
        const RECT row = RowRect(hwnd, i);
        if (PtInRect(&row, point)) return i;
    }
    return -1;
}

inline Gdiplus::Color Gp(COLORREF color, BYTE alpha = 255)
{
    return Gdiplus::Color(alpha, GetRValue(color), GetGValue(color), GetBValue(color));
}

inline void RoundRect(Gdiplus::Graphics& g, const RECT& rc, float radius, const Gdiplus::Brush& brush)
{
    Gdiplus::GraphicsPath path;
    const float x = (float)rc.left, y = (float)rc.top;
    const float w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
    const float d = std::min(radius * 2.0f, std::min(w, h));
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    g.FillPath(&brush, &path);
}

inline HFONT Font(HWND hwnd, int sizePx, int weight)
{
    LOGFONTW lf{};
    lf.lfHeight = -Px(hwnd, sizePx);
    lf.lfWeight = weight;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpynW(lf.lfFaceName, L"Segoe UI", LF_FACESIZE);
    return CreateFontIndirectW(&lf);
}

inline void Paint(HWND hwnd, HDC target)
{
    auto* st = reinterpret_cast<State*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    RECT client{};
    GetClientRect(hwnd, &client);
    const int width = client.right, height = client.bottom;
    if (width <= 0 || height <= 0) return;

    HDC dc = CreateCompatibleDC(target);
    HBITMAP bitmap = dc ? CreateCompatibleBitmap(target, width, height) : nullptr;
    if (!dc || !bitmap)
    {
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        return;
    }
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::SolidBrush background(Gp(RGB(14, 10, 22)));
        g.FillRectangle(&background, 0, 0, width, height);
        Gdiplus::SolidBrush edge(Gp(RGB(34, 27, 48)));
        g.FillRectangle(&edge, width - Px(hwnd, 1), 0, Px(hwnd, 1), height);

        const int selected = KeyboardPageMain_NavSelected();
        const int count = KeyboardPageMain_NavCount();
        for (int i = 0; i < count; ++i)
        {
            const RECT row = RowRect(hwnd, i);
            if (i == selected)
            {
                Gdiplus::SolidBrush fill(Gp(RGB(26, 20, 40)));
                RoundRect(g, row, (float)Px(hwnd, 9), fill);
                const int barH = Px(hwnd, 18);
                const int barTop = row.top + (row.bottom - row.top - barH) / 2;
                Gdiplus::LinearGradientBrush bar(
                    Gdiplus::Point(0, barTop), Gdiplus::Point(0, barTop + barH),
                    Gp(RGB(240, 71, 154)), Gp(RGB(139, 92, 246)));
                const RECT barRc{ row.left, barTop, row.left + Px(hwnd, 3), barTop + barH };
                RoundRect(g, barRc, (float)Px(hwnd, 2), bar);
            }
            else if (st && i == st->hot)
            {
                Gdiplus::SolidBrush fill(Gp(RGB(21, 16, 31)));
                RoundRect(g, row, (float)Px(hwnd, 9), fill);
            }
        }

        if (StatusSource)
        {
            const RECT card = CardRect(hwnd);
            Gdiplus::SolidBrush cardEdge(Gp(RGB(34, 27, 48)));
            RoundRect(g, card, (float)Px(hwnd, 12), cardEdge);
            const RECT cardInner{ card.left + 1, card.top + 1, card.right - 1, card.bottom - 1 };
            Gdiplus::SolidBrush cardFill(Gp(RGB(21, 16, 31)));
            RoundRect(g, cardInner, (float)Px(hwnd, 11), cardFill);
            const int status = StatusSource();
            const COLORREF dot = status == 1 ? RGB(52, 211, 153) : status == 3 ? RGB(251, 191, 36) : RGB(163, 155, 181);
            Gdiplus::SolidBrush dotBrush(Gp(dot));
            const int d = Px(hwnd, 8);
            g.FillEllipse(&dotBrush, card.left + Px(hwnd, 14), card.top + Px(hwnd, 18), d, d);
            if (TogglePause)
            {
                const RECT button = PauseButtonRect(hwnd);
                Gdiplus::SolidBrush buttonEdge(Gp(st && st->buttonHot ? RGB(139, 92, 246) : RGB(58, 47, 82)));
                RoundRect(g, button, (float)Px(hwnd, 8), buttonEdge);
                const RECT buttonInner{ button.left + 1, button.top + 1, button.right - 1, button.bottom - 1 };
                Gdiplus::SolidBrush buttonFill(Gp(st && st->buttonHot ? RGB(42, 32, 62) : RGB(21, 16, 31)));
                RoundRect(g, buttonInner, (float)Px(hwnd, 7), buttonFill);
            }
        }
    }

    SetBkMode(dc, TRANSPARENT);
    // Logo: the app icon and the product name.
    const int logo = Px(hwnd, 28);
    if (HICON icon = (HICON)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_HALLJOY), IMAGE_ICON, logo, logo, 0))
    {
        DrawIconEx(dc, Px(hwnd, 20), Px(hwnd, 22), icon, logo, logo, 0, nullptr, DI_NORMAL);
        DestroyIcon(icon);
    }
    HFONT title = Font(hwnd, 19, FW_BOLD);
    HFONT item = Font(hwnd, 14, FW_NORMAL);
    HFONT itemBold = Font(hwnd, 14, FW_SEMIBOLD);
    HFONT footerFont = Font(hwnd, 11, FW_NORMAL);
    HGDIOBJ oldFont = SelectObject(dc, title);
    SetTextColor(dc, UiTheme::Color_Text());
    RECT titleRc{ Px(hwnd, 58), Px(hwnd, 20), width - Px(hwnd, 8), Px(hwnd, 52) };
    DrawTextW(dc, L"Pulse", -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    const int selected = KeyboardPageMain_NavSelected();
    const int count = KeyboardPageMain_NavCount();
    for (int i = 0; i < count; ++i)
    {
        wchar_t label[128]{};
        if (!KeyboardPageMain_NavLabel(i, label, (int)_countof(label))) continue;
        RECT row = RowRect(hwnd, i);
        row.left += Px(hwnd, 16);
        row.right -= Px(hwnd, 8);
        SelectObject(dc, i == selected ? itemBold : item);
        SetTextColor(dc, i == selected ? RGB(255, 255, 255) : RGB(184, 176, 201));
        DrawTextW(dc, label, -1, &row, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }

    if (StatusSource)
    {
        const int status = StatusSource();
        const RECT card = CardRect(hwnd);
        SelectObject(dc, itemBold);
        SetTextColor(dc, UiTheme::Color_Text());
        RECT statusRc{ card.left + Px(hwnd, 30), card.top + Px(hwnd, 10), card.right - Px(hwnd, 10), card.top + Px(hwnd, 34) };
        DrawTextW(dc, status == 3 || status == 2 ? UiText(L"Paused") : UiText(L"Active"), -1, &statusRc,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (TogglePause)
        {
            RECT button = PauseButtonRect(hwnd);
            SelectObject(dc, item);
            DrawTextW(dc, status == 3 || status == 2 ? UiText(L"Resume Pulse") : UiText(L"Pause Pulse"), -1, &button,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }

    SelectObject(dc, footerFont);
    SetTextColor(dc, UiTheme::Color_TextMuted());
    RECT footer{ Px(hwnd, 20), height - Px(hwnd, 52), width - Px(hwnd, 12), height - Px(hwnd, 12) };
    DrawTextW(dc, UiText(L"Based on HallJoy by PashOK7 (AGPL-3.0)"), -1, &footer,
        DT_LEFT | DT_BOTTOM | DT_WORDBREAK | DT_NOPREFIX);

    SelectObject(dc, oldFont);
    DeleteObject(title);
    DeleteObject(item);
    DeleteObject(itemBold);
    DeleteObject(footerFont);

    BitBlt(target, 0, 0, width, height, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

inline LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto* st = reinterpret_cast<State*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg)
    {
    case WM_NCCREATE:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(new State{}));
        break;
    case WM_NCDESTROY:
        delete st;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        Paint(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (st)
        {
            if (!st->tracking)
            {
                TRACKMOUSEEVENT track{ sizeof(track), TME_LEAVE, hwnd, 0 };
                st->tracking = TrackMouseEvent(&track) != FALSE;
            }
            int hot = HitRow(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
            const bool buttonHot = hot == kRowPause;
            if (buttonHot) hot = -1;
            if (hot != st->hot || buttonHot != st->buttonHot)
            {
                st->hot = hot;
                st->buttonHot = buttonHot;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (buttonHot) { SetCursor(LoadCursorW(nullptr, IDC_HAND)); return 0; }
            SetCursor(LoadCursorW(nullptr, hot >= 0 ? IDC_HAND : IDC_ARROW));
        }
        return 0;
    case WM_MOUSELEAVE:
        if (st) { st->tracking = false; st->hot = -1; st->buttonHot = false; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) return TRUE; // set in WM_MOUSEMOVE
        break;
    case WM_LBUTTONDOWN:
        if (st)
        {
            st->pressed = HitRow(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
            SetCapture(hwnd);
        }
        return 0;
    case WM_LBUTTONUP:
        if (st)
        {
            ReleaseCapture();
            const int row = HitRow(hwnd, POINT{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
            if (row == kRowPause && st->pressed == kRowPause && TogglePause) TogglePause();
            else if (row >= 0 && row == st->pressed) KeyboardPageMain_NavSelect(row);
            st->pressed = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_CREATE:
        SetTimer(hwnd, kStatusTimer, 400, nullptr);
        return 0;
    case WM_TIMER:
        if (wParam == kStatusTimer && st && StatusSource)
        {
            const int status = StatusSource();
            if (status != st->shownStatus) { st->shownStatus = status; InvalidateRect(hwnd, nullptr, FALSE); }
            return 0;
        }
        break;
    case WM_DESTROY:
        KillTimer(hwnd, kStatusTimer);
        break;
    case WM_DPICHANGED_AFTERPARENT:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

inline HWND Create(HWND parent, HINSTANCE instance)
{
    WNDCLASSW wc{};
    if (!GetClassInfoW(instance, kClassName, &wc))
    {
        wc.lpfnWndProc = Proc;
        wc.hInstance = instance;
        wc.lpszClassName = kClassName;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        if (!RegisterClassW(&wc)) return nullptr;
    }
    return CreateWindowExW(0, kClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, parent, nullptr, instance, nullptr);
}
} // namespace pulse::sidebar
