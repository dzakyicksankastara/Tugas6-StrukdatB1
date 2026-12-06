#pragma once

#include "imgui.h"

/** Panel bersama untuk semua Easter Egg.
 *  renderUI dipanggil di dalam satu frame ImGui, jadi seluruh efek digambar
 *  memakai ImDrawList (immediate mode) dan ikut ter-render ke SDL_Renderer
 *  oleh backend template, tanpa texture atau asset tambahan.
 */
struct EggPanel {
    ImVec2 origin;
    float width;
    float height;
};

inline EggPanel beginEggPanel(float minHeight = 170.0f) {
    EggPanel panel;
    panel.origin = ImGui::GetCursorScreenPos();
    const ImVec2 available = ImGui::GetContentRegionAvail();
    panel.width = available.x;
    panel.height = (available.y > minHeight) ? available.y : minHeight;
    ImGui::Dummy(ImVec2(0.0f, panel.height));
    return panel;
}

inline void drawEggText(ImDrawList* drawList,
                        const ImVec2& position,
                        ImU32 color,
                        const char* text,
                        float fontSize = 13.0f,
                        float wrapWidth = 0.0f) {
    drawList->AddText(ImGui::GetFont(), fontSize, position, color, text,
                      nullptr, wrapWidth);
}
