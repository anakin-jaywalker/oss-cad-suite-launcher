#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace fpga_ui {

struct Theme {
    COLORREF bg          = RGB(18, 21, 28);     // #12151C
    COLORREF card_bg     = RGB(27, 32, 43);     // #1B202B
    COLORREF card_border = RGB(45, 55, 72);     // #2D3748
    COLORREF btn_bg      = RGB(37, 44, 58);     // #252C3A
    COLORREF btn_hover   = RGB(51, 61, 80);     // #333D50
    COLORREF btn_press   = RGB(29, 35, 47);     // #1D232F
    COLORREF accent      = RGB(14, 165, 233);   // #0EA5E9
    COLORREF accent_hov  = RGB(56, 189, 248);   // #38BDF8
    COLORREF text        = RGB(226, 232, 240);  // #E2E8F0
    COLORREF muted       = RGB(148, 163, 184);  // #94A3B8
    COLORREF log_bg      = RGB(13, 16, 23);     // #0D1017
};

struct Fonts {
    HFONT ui_regular = nullptr;
    HFONT ui_bold    = nullptr;
    HFONT ui_title   = nullptr;
    HFONT mono       = nullptr;

    void init() {
        ui_regular = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        ui_bold    = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        ui_title   = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        mono       = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    }

    void destroy() {
        auto del = [](HFONT& f) {
            if (f) {
                DeleteObject(f);
                f = nullptr;
            }
        };
        del(ui_regular);
        del(ui_bold);
        del(ui_title);
        del(mono);
    }
};

} // namespace fpga_ui

