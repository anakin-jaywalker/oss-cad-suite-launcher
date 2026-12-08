#pragma once

#include "controls.hpp"
#include "theme.hpp"
#include "widget.hpp"

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fpga_ui {

class Window {
public:
    using ClickCallback = std::function<void()>;

    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool create(HINSTANCE inst, const std::wstring& title, int width, int height);
    void show(int nCmdShow);
    int run_message_loop();

    void add_card(const CardInfo& card);
    void on_click(ControlId id, ClickCallback cb);
    void on_select(ControlId id, ClickCallback cb);

    void register_button(const ButtonInfo& btn);
    void register_muted_static(HWND hwnd);
    void register_log_edit(HWND hwnd);

    HWND handle() const noexcept { return hwnd_; }
    HINSTANCE instance() const noexcept { return inst_; }
    const Theme& theme() const noexcept { return theme_; }
    const Fonts& fonts() const noexcept { return fonts_; }

private:
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handle_message(UINT msg, WPARAM wParam, LPARAM lParam);

    HINSTANCE inst_ = nullptr;
    HWND hwnd_ = nullptr;
    Theme theme_{};
    Fonts fonts_{};

    HBRUSH bg_brush_ = nullptr;
    HBRUSH log_brush_ = nullptr;

    std::vector<CardInfo> cards_;
    std::unordered_map<ControlId, ButtonInfo> buttons_;
    std::unordered_map<ControlId, ClickCallback> callbacks_;
    std::unordered_map<ControlId, ClickCallback> select_callbacks_;
    std::unordered_set<HWND> muted_statics_;
    std::unordered_set<HWND> log_edits_;
};

} // namespace fpga_ui

