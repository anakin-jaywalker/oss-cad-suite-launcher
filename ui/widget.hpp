#pragma once

#include <algorithm>
#include <vector>

namespace fpga_ui {

using ControlId = int;

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr Rect inset(int pad) const noexcept {
        return {x + pad, y + pad, (std::max)(0, w - 2 * pad), (std::max)(0, h - 2 * pad)};
    }
};

inline std::vector<Rect> hstack(Rect area, int count, int gap) {
    std::vector<Rect> out;
    if (count <= 0) {
        return out;
    }
    const int total_gap = gap * (count - 1);
    const int item_w = (std::max)(0, (area.w - total_gap) / count);
    int cx = area.x;
    for (int i = 0; i < count; ++i) {
        const int w = (i == count - 1) ? (area.x + area.w - cx) : item_w;
        out.push_back({cx, area.y, w, area.h});
        cx += w + gap;
    }
    return out;
}

inline std::vector<Rect> vstack(Rect area, const std::vector<int>& heights, int gap) {
    std::vector<Rect> out;
    int cy = area.y;
    for (int h : heights) {
        out.push_back({area.x, cy, area.w, h});
        cy += h + gap;
    }
    return out;
}

} // namespace fpga_ui

