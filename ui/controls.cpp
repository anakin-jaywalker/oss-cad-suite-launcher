#include "controls.hpp"
#include "window.hpp"

#include <shobjidl.h>

namespace fpga_ui {

void Label::create(Window& parent, Rect r, const std::wstring& text, bool is_title, bool is_muted) {
    hwnd_ = CreateWindowExW(
        0, L"STATIC", text.c_str(),
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
        r.x, r.y, r.w, r.h,
        parent.handle(), nullptr, parent.instance(), nullptr);

    if (is_title) {
        SendMessageW(hwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(parent.fonts().ui_title), TRUE);
    } else {
        SendMessageW(hwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(parent.fonts().ui_regular), TRUE);
    }
    if (is_muted) {
        parent.register_muted_static(hwnd_);
    }
}

void Label::set_text(const std::wstring& text) const {
    if (hwnd_) {
        SetWindowTextW(hwnd_, text.c_str());
    }
}

void Button::create(Window& parent, ControlId id, Rect r, const std::wstring& text, ButtonStyle style) {
    hwnd_ = CreateWindowExW(
        0, L"BUTTON", text.c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        r.x, r.y, r.w, r.h,
        parent.handle(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), parent.instance(), nullptr);

    SendMessageW(hwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(parent.fonts().ui_bold), TRUE);
    parent.register_button({id, hwnd_, text, style});
}

void ComboBox::create(Window& parent, ControlId id, Rect r, const std::vector<std::wstring>& items, int initial_index) {
    hwnd_ = CreateWindowExW(
        0, L"COMBOBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        r.x, r.y, r.w, r.h,
        parent.handle(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), parent.instance(), nullptr);

    SendMessageW(hwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(parent.fonts().ui_regular), TRUE);
    set_items(items, initial_index);
}

void ComboBox::set_items(const std::vector<std::wstring>& items, int initial_index) const {
    if (!hwnd_) {
        return;
    }
    SendMessageW(hwnd_, CB_RESETCONTENT, 0, 0);
    for (const auto& item : items) {
        SendMessageW(hwnd_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
    }
    if (!items.empty()) {
        SendMessageW(hwnd_, CB_SETCURSEL, static_cast<WPARAM>(initial_index), 0);
    }
}

std::wstring pick_folder(HWND owner, const std::wstring& title) {
    const HRESULT hr_init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    std::wstring result;

    IFileOpenDialog* dlg = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&dlg)))) {
        DWORD opts = 0;
        if (SUCCEEDED(dlg->GetOptions(&opts))) {
            dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        }
        dlg->SetTitle(title.c_str());
        if (SUCCEEDED(dlg->Show(owner))) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dlg->GetResult(&item))) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) {
                    result = path;
                    CoTaskMemFree(path);
                }
                item->Release();
            }
        }
        dlg->Release();
    }

    if (SUCCEEDED(hr_init)) {
        CoUninitialize();
    }
    return result;
}

int ComboBox::selected_index() const {
    if (!hwnd_) {
        return -1;
    }
    return static_cast<int>(SendMessageW(hwnd_, CB_GETCURSEL, 0, 0));
}

std::wstring ComboBox::selected_text() const {
    const int idx = selected_index();
    if (idx < 0) {
        return {};
    }
    const LRESULT len = SendMessageW(hwnd_, CB_GETLBTEXTLEN, static_cast<WPARAM>(idx), 0);
    if (len == CB_ERR) {
        return {};
    }
    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    SendMessageW(hwnd_, CB_GETLBTEXT, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(buf.data()));
    buf.resize(static_cast<std::size_t>(len));
    return buf;
}

void LogView::create(Window& parent, ControlId id, Rect r) {
    hwnd_ = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        r.x, r.y, r.w, r.h,
        parent.handle(), reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), parent.instance(), nullptr);

    SendMessageW(hwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(parent.fonts().mono), TRUE);
    parent.register_log_edit(hwnd_);
}

void LogView::append(const std::wstring& text) const {
    if (!hwnd_) {
        return;
    }
    const int len = GetWindowTextLengthW(hwnd_);
    SendMessageW(hwnd_, EM_SETSEL, static_cast<WPARAM>(len), static_cast<LPARAM>(len));
    SendMessageW(hwnd_, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(hwnd_, EM_SCROLLCARET, 0, 0);
}

void LogView::clear() const {
    if (hwnd_) {
        SetWindowTextW(hwnd_, L"");
    }
}

void draw_card(HDC hdc, const CardInfo& card, const Theme& theme, const Fonts& fonts) {
    RECT rc{card.bounds.x, card.bounds.y, card.bounds.x + card.bounds.w, card.bounds.y + card.bounds.h};
    HBRUSH fill = CreateSolidBrush(theme.card_bg);
    HPEN border = CreatePen(PS_SOLID, 1, theme.card_border);

    HGDIOBJ old_brush = SelectObject(hdc, fill);
    HGDIOBJ old_pen = SelectObject(hdc, border);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 10, 10);
    SelectObject(hdc, old_pen);
    SelectObject(hdc, old_brush);
    DeleteObject(border);
    DeleteObject(fill);

    if (!card.title.empty()) {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, theme.muted);
        HGDIOBJ old_font = SelectObject(hdc, fonts.ui_bold);
        RECT tr{rc.left + 14, rc.top + 10, rc.right - 14, rc.top + 30};
        DrawTextW(hdc, card.title.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(hdc, old_font);
    }
}

void draw_owner_button(const DRAWITEMSTRUCT* dis, const ButtonInfo& info, const Theme& theme, const Fonts& fonts) {
    if (!dis) {
        return;
    }
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool focused = (dis->itemState & ODS_FOCUS) != 0;

    COLORREF bg = theme.btn_bg;
    if (info.style == ButtonStyle::Accent) {
        bg = pressed ? RGB(2, 132, 199) : theme.accent;
    } else if (info.style == ButtonStyle::Success) {
        bg = pressed ? RGB(5, 150, 105) : RGB(16, 185, 129);
    } else if (pressed) {
        bg = theme.btn_press;
    }
    COLORREF border_col = focused ? theme.accent_hov : theme.card_border;

    HBRUSH card_fill = CreateSolidBrush(theme.card_bg);
    FillRect(dis->hDC, &dis->rcItem, card_fill);
    DeleteObject(card_fill);

    HBRUSH fill = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, border_col);
    HGDIOBJ old_brush = SelectObject(dis->hDC, fill);
    HGDIOBJ old_pen = SelectObject(dis->hDC, pen);

    RoundRect(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom, 8, 8);

    SelectObject(dis->hDC, old_pen);
    SelectObject(dis->hDC, old_brush);
    DeleteObject(pen);
    DeleteObject(fill);

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, theme.text);
    HGDIOBJ old_font = SelectObject(dis->hDC, fonts.ui_bold);
    RECT text_rc = dis->rcItem;
    DrawTextW(dis->hDC, info.text.c_str(), -1, &text_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dis->hDC, old_font);
}

} // namespace fpga_ui

