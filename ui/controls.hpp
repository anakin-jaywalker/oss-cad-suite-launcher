#pragma once

#include "theme.hpp"
#include "widget.hpp"

#include <string>
#include <vector>

namespace fpga_ui {

class Window;

enum class ButtonStyle {
    Standard,
    Accent,
    Success
};

struct ButtonInfo {
    ControlId id = 0;
    HWND hwnd = nullptr;
    std::wstring text;
    ButtonStyle style = ButtonStyle::Standard;
};

struct CardInfo {
    Rect bounds{};
    std::wstring title;
};

class Label {
public:
    Label() = default;
    void create(Window& parent, Rect r, const std::wstring& text, bool is_title = false, bool is_muted = false);
    void set_text(const std::wstring& text) const;
    HWND handle() const noexcept { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
};

class Button {
public:
    Button() = default;
    void create(Window& parent, ControlId id, Rect r, const std::wstring& text, ButtonStyle style = ButtonStyle::Standard);
    HWND handle() const noexcept { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
};

class ComboBox {
public:
    ComboBox() = default;
    void create(Window& parent, ControlId id, Rect r, const std::vector<std::wstring>& items, int initial_index = 0);
    void set_items(const std::vector<std::wstring>& items, int initial_index = 0) const;
    int selected_index() const;
    std::wstring selected_text() const;
    HWND handle() const noexcept { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
};

std::wstring pick_folder(HWND owner, const std::wstring& title);

class LogView {
public:
    LogView() = default;
    void create(Window& parent, ControlId id, Rect r);
    void append(const std::wstring& text) const;
    void clear() const;
    HWND handle() const noexcept { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
};

void draw_card(HDC hdc, const CardInfo& card, const Theme& theme, const Fonts& fonts);
void draw_owner_button(const DRAWITEMSTRUCT* dis, const ButtonInfo& info, const Theme& theme, const Fonts& fonts);

} // namespace fpga_ui

