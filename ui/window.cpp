#include "window.hpp"

#include <dwmapi.h>

namespace fpga_ui {

namespace {
constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
constexpr const wchar_t* kWindowClassName = L"FpgaUiWindowClass";
} // namespace

Window::~Window() {
    if (bg_brush_) {
        DeleteObject(bg_brush_);
    }
    if (log_brush_) {
        DeleteObject(log_brush_);
    }
    fonts_.destroy();
}

bool Window::create(HINSTANCE inst, const std::wstring& title, int width, int height) {
    inst_ = inst;
    fonts_.init();
    bg_brush_ = CreateSolidBrush(theme_.bg);
    log_brush_ = CreateSolidBrush(theme_.log_bg);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &Window::wnd_proc;
    wc.hInstance = inst_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = bg_brush_;
    wc.lpszClassName = kWindowClassName;
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);

    RegisterClassExW(&wc);

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{0, 0, width, height};
    AdjustWindowRect(&rc, style, FALSE);

    const int win_w = rc.right - rc.left;
    const int win_h = rc.bottom - rc.top;
    const int screen_w = GetSystemMetrics(SM_CXSCREEN);
    const int screen_h = GetSystemMetrics(SM_CYSCREEN);
    const int x = (screen_w - win_w) / 2;
    const int y = (screen_h - win_h) / 2;

    hwnd_ = CreateWindowExW(
        0, kWindowClassName, title.c_str(), style,
        x, y, win_w, win_h,
        nullptr, nullptr, inst_, this);

    if (!hwnd_) {
        return false;
    }

    BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd_, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark));
    return true;
}

void Window::show(int nCmdShow) {
    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
}

int Window::run_message_loop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd_, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}

void Window::add_card(const CardInfo& card) {
    cards_.push_back(card);
}

void Window::on_click(ControlId id, ClickCallback cb) {
    callbacks_[id] = std::move(cb);
}

void Window::on_select(ControlId id, ClickCallback cb) {
    select_callbacks_[id] = std::move(cb);
}

void Window::register_button(const ButtonInfo& btn) {
    buttons_[btn.id] = btn;
}

void Window::register_muted_static(HWND hwnd) {
    muted_statics_.insert(hwnd);
}

void Window::register_log_edit(HWND hwnd) {
    log_edits_.insert(hwnd);
}

LRESULT CALLBACK Window::wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Window* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = reinterpret_cast<Window*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self) {
        return self->handle_message(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT Window::handle_message(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd_, &ps);
            for (const auto& card : cards_) {
                draw_card(hdc, card, theme_, fonts_);
            }
            EndPaint(hwnd_, &ps);
            return 0;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            auto it = buttons_.find(static_cast<ControlId>(dis->CtlID));
            if (it != buttons_.end()) {
                draw_owner_button(dis, it->second, theme_, fonts_);
                return TRUE;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND ctrl = reinterpret_cast<HWND>(lParam);
            if (log_edits_.count(ctrl) > 0) {
                SetTextColor(hdc, theme_.text);
                SetBkColor(hdc, theme_.log_bg);
                return reinterpret_cast<LRESULT>(log_brush_);
            }
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, muted_statics_.count(ctrl) > 0 ? theme_.muted : theme_.text);
            return reinterpret_cast<LRESULT>(bg_brush_);
        }
        case WM_COMMAND: {
            const ControlId id = static_cast<ControlId>(LOWORD(wParam));
            const UINT code = HIWORD(wParam);
            if (code == BN_CLICKED) {
                auto it = callbacks_.find(id);
                if (it != callbacks_.end()) {
                    it->second();
                    return 0;
                }
            } else if (code == CBN_SELCHANGE) {
                auto it = select_callbacks_.find(id);
                if (it != select_callbacks_.end()) {
                    it->second();
                    return 0;
                }
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd_, msg, wParam, lParam);
}

} // namespace fpga_ui

