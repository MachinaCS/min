#include "min_platform_win32.h"
#include <windows.h>
#include <windowsx.h>
#include <stdbool.h>
#include <string.h>

LRESULT CALLBACK min_window_process(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    min_window_t *window = (min_window_t *)GetWindowLongPtr(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_SIZING: {
            // Wymuś natychmiastowe odświeżenie podczas przeciągania
            if (window) {
                RECT *r = (RECT *)lp;
                window->width        = r->right  - r->left;
                window->height       = r->bottom - r->top;
                window->needs_resize = true;
                // Wymuś natychmiastowe malowanie
                RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
            }
            return TRUE;
        }

        case WM_EXITSIZEMOVE: {
            // Po puszczeniu myszy - finalne wymiary
            if (window) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                window->width        = rc.right;
                window->height       = rc.bottom;
                window->needs_resize = true;
            }
            return 0;
        }

        case WM_GETMINMAXINFO: {
            // Bez tego Windows blokuje resize do góry przy custom NC
            MINMAXINFO *mmi = (MINMAXINFO *)lp;
            mmi->ptMinTrackSize.x = 200;
            mmi->ptMinTrackSize.y = 200;
            return 0;
        }

        case WM_SIZE: {
            if (window && wp != SIZE_MINIMIZED) {
                window->width        = LOWORD(lp);
                window->height       = HIWORD(lp);
                window->needs_resize = true;
            }
            return 0;
        }

        case WM_NCCALCSIZE:
            if (wp == TRUE && window) {
                if (window->is_borderless) {
                    return 0;
                }
                if (window->is_titlebar_hidden) {
                    NCCALCSIZE_PARAMS *params = (NCCALCSIZE_PARAMS *)lp;
                    /* Pozwól systemowi obliczyć domyślne marginesy (resize border) */
                    DefWindowProc(hwnd, msg, wp, lp);
                    /* Cofnij tylko wysokość titlebar - resize border zostaje */
                    params->rgrc[0].top -= GetSystemMetrics(SM_CYCAPTION);
                    return 0;
                }
            }
            break;

        case WM_NCHITTEST: {
            if (!window) break;

            if (window->is_borderless)
                return HTCLIENT;

            if (window->is_titlebar_hidden) {
                POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
                ScreenToClient(hwnd, &pt);

                RECT rc;
                GetClientRect(hwnd, &rc);

                int borderX = GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXBORDER);
                int borderY = GetSystemMetrics(SM_CYSIZEFRAME) + GetSystemMetrics(SM_CYBORDER);

                if (pt.y < borderY) {
                    if (pt.x < borderX)            return HTTOPLEFT;
                    if (pt.x > rc.right - borderX) return HTTOPRIGHT;
                    return HTTOP;
                }
                if (pt.y > rc.bottom - borderY) {
                    if (pt.x < borderX)            return HTBOTTOMLEFT;
                    if (pt.x > rc.right - borderX) return HTBOTTOMRIGHT;
                    return HTBOTTOM;
                }
                if (pt.x < borderX)                return HTLEFT;
                if (pt.x > rc.right - borderX)     return HTRIGHT;

                return HTCLIENT;
            }
            break;
        }

        case WM_CLOSE:
            if (window) window->should_close = true;
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProc(hwnd, msg, wp, lp);
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

min_window_t min_create_window(uint32_t width, uint32_t height, uint32_t x, uint32_t y, const char *title) {
    min_window_t window;
    memset(&window, 0, sizeof(window));

    window.width  = width;
    window.height = height;
    window.x      = x;
    window.y      = y;

    if (title) {
        strncpy(window.title, title, sizeof(window.title) - 1);
        window.title[sizeof(window.title) - 1] = '\0';
    }

    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance     = GetModuleHandle(NULL);
    wc.lpfnWndProc   = min_window_process;
    wc.lpszClassName = "MinWindowClass";
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);

    RegisterClass(&wc);

    window.hwnd = CreateWindowEx(
        0,
        wc.lpszClassName,
        window.title,
        WS_OVERLAPPEDWINDOW,
        window.x, window.y,
        window.width, window.height,
        NULL, NULL, wc.hInstance, NULL
    );

    if (!window.hwnd) {
        return window;
    }

    ShowWindow(window.hwnd, SW_SHOW);
    UpdateWindow(window.hwnd);

    return window;
}

void min_bind_window(min_window_t *window) {
    SetWindowLongPtr(window->hwnd, GWLP_USERDATA, (LONG_PTR)window);
}

void min_update_window(min_window_t *window) {
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

int min_is_should_close(min_window_t *window) {
    return window->should_close;
}

void min_destroy_window(min_window_t *window) {
    if (window->hwnd) {
        DestroyWindow(window->hwnd);
    }
    window->hwnd = NULL;
}

void min_set_window_size(min_window_t *window, uint32_t width, uint32_t height) {
    if (window->hwnd) {
        SetWindowPos(window->hwnd, NULL, 0, 0, width, height,
                     SWP_NOMOVE | SWP_NOZORDER);
    }
}

void min_set_window_position(min_window_t *window, uint32_t x, uint32_t y) {
    if (window->hwnd) {
        SetWindowPos(window->hwnd, NULL, x, y, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER);
    }
}

void min_set_window_title(min_window_t *window, const char *title) {
    if (window->hwnd) {
        SetWindowText(window->hwnd, title);
    }
}

void min_set_window_icon(min_window_t *window, const char *icon_path) {
    if (!window->hwnd || !icon_path) return;
    strncpy(window->icon_path, icon_path, sizeof(window->icon_path) - 1);
    HICON icon = (HICON)LoadImage(NULL, icon_path, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
    if (icon) {
        SendMessage(window->hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        SendMessage(window->hwnd, WM_SETICON, ICON_BIG,   (LPARAM)icon);
    }
}

void min_set_window_to_center(min_window_t *window) {
    RECT rect;
    GetWindowRect(GetDesktopWindow(), &rect);
    int screenWidth  = rect.right  - rect.left;
    int screenHeight = rect.bottom - rect.top;
    int x = (screenWidth  - (int)window->width)  / 2;
    int y = (screenHeight - (int)window->height) / 2;
    min_set_window_position(window, x, y);
}

void min_set_hint(min_window_t *window, uint32_t hint, int value) {
    if (!window->hwnd) return;

    switch (hint) {
        case MIN_WINDOW_HINT_BORDERLESS: {
            LONG_PTR style   = GetWindowLongPtr(window->hwnd, GWL_STYLE);
            LONG_PTR exstyle = GetWindowLongPtr(window->hwnd, GWL_EXSTYLE);

            window->is_borderless = (value != 0);

            if (value == 0) {
                style &= ~WS_POPUP;
                style |= WS_OVERLAPPEDWINDOW;
                exstyle |=  WS_EX_APPWINDOW;
                exstyle &= ~WS_EX_TOOLWINDOW;
            } else {
                style &= ~WS_OVERLAPPEDWINDOW;
                style |= WS_POPUP;
                exstyle |=  WS_EX_APPWINDOW;
                exstyle &= ~WS_EX_TOOLWINDOW;
            }

            SetWindowLongPtr(window->hwnd, GWL_STYLE,   style);
            SetWindowLongPtr(window->hwnd, GWL_EXSTYLE, exstyle);
            SetWindowPos(window->hwnd, NULL, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
            break;
        }

        case MIN_WINDOW_HINT_RESIZABLE: {
            LONG_PTR style = GetWindowLongPtr(window->hwnd, GWL_STYLE);

            if (value == 0) {
                style &= ~WS_THICKFRAME;
            } else {
                style |= WS_THICKFRAME;
            }

            SetWindowLongPtr(window->hwnd, GWL_STYLE, style);
            SetWindowPos(window->hwnd, NULL, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
            break;
        }

        case MIN_WINDOW_HINT_TITLEBAR_HIDDEN: {
            LONG_PTR style   = GetWindowLongPtr(window->hwnd, GWL_STYLE);
            LONG_PTR exstyle = GetWindowLongPtr(window->hwnd, GWL_EXSTYLE);

            if (value == 0) {
                window->is_titlebar_hidden = false;
                style |= WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
                exstyle |=  WS_EX_APPWINDOW;
                exstyle &= ~WS_EX_TOOLWINDOW;
            } else {
                window->is_titlebar_hidden = true;
                style &= ~WS_CAPTION;
                style |= WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
                exstyle |=  WS_EX_APPWINDOW;
                exstyle &= ~WS_EX_TOOLWINDOW;
            }

            SetWindowLongPtr(window->hwnd, GWL_STYLE,   style);
            SetWindowLongPtr(window->hwnd, GWL_EXSTYLE, exstyle);
            SetWindowPos(window->hwnd, NULL, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
            break;
        }
    }
}
