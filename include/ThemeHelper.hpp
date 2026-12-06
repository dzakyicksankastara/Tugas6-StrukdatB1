#pragma once

#include "../libs/imgui/imgui.h"

/**
 * ============================================================================
 * THEME HELPER: CONTOH PRESET WARNA & STYLING SESUAI TEMA KELOMPOK
 * ============================================================================
 * Mahasiswa WAJIB memodifikasi tampilan UI agar sesuai dengan identitas tema.
 * Jangan biarkan aplikasi menggunakan tema abu-abu default!
 */
class ThemeHelper {
public:
    // Tema 1: The Programmer's Nightmare (Hacker Green / Matrix Terminal)
    static void applyProgrammerTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 0.0f; // Sudut lancip kaku ala terminal
        style.FrameRounding = 0.0f;
        style.FrameBorderSize = 1.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.02f, 0.05f, 0.03f, 1.00f); // Hitam pekat kehijauan
        colors[ImGuiCol_Text]           = ImVec4(0.62f, 1.00f, 0.72f, 1.00f); // Hijau fosfor, nyaman dibaca
        colors[ImGuiCol_TextDisabled]   = ImVec4(0.28f, 0.55f, 0.36f, 1.00f);
        colors[ImGuiCol_Border]         = ImVec4(0.00f, 0.80f, 0.20f, 0.80f);
        colors[ImGuiCol_FrameBg]        = ImVec4(0.05f, 0.11f, 0.06f, 1.00f);
        colors[ImGuiCol_FrameBgHovered] = ImVec4(0.08f, 0.18f, 0.10f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.00f, 0.40f, 0.10f, 1.00f);
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.00f, 0.70f, 0.20f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.00f, 1.00f, 0.30f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(0.00f, 1.00f, 0.20f, 1.00f);
        colors[ImGuiCol_Header]         = ImVec4(0.00f, 0.35f, 0.12f, 1.00f);
        colors[ImGuiCol_HeaderHovered]  = ImVec4(0.00f, 0.55f, 0.18f, 1.00f);
        colors[ImGuiCol_HeaderActive]   = ImVec4(0.00f, 0.75f, 0.25f, 1.00f);
        colors[ImGuiCol_ScrollbarGrab]  = ImVec4(0.00f, 0.45f, 0.15f, 1.00f);
    }

    // Tema 2: Gamers Assemble (Cyberpunk Neon / Retro Arcade)
    static void applyGamerTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 4.0f;
        style.FrameRounding = 3.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.04f, 0.15f, 1.00f); // Ungu gelap
        colors[ImGuiCol_Text]           = ImVec4(0.00f, 0.95f, 1.00f, 1.00f); // Cyan neon
        colors[ImGuiCol_Border]         = ImVec4(1.00f, 0.00f, 0.50f, 0.80f); // Hot pink border
        colors[ImGuiCol_FrameBg]        = ImVec4(0.15f, 0.08f, 0.25f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.80f, 0.00f, 0.45f, 1.00f);
        colors[ImGuiCol_ButtonHovered]  = ImVec4(1.00f, 0.10f, 0.60f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.00f, 0.95f, 1.00f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(1.00f, 0.90f, 0.00f, 1.00f); // Kuning neon
    }

    // Tema 3: Jaksel Overthinking (Soft Pastel Aesthetic)
    static void applyJakselTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 12.0f; // Sangat melengkung / Modern Pill
        style.FrameRounding = 8.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.96f, 0.94f, 0.92f, 1.00f); // Cream hangat
        colors[ImGuiCol_Text]           = ImVec4(0.20f, 0.18f, 0.18f, 1.00f); // Dark Charcoal
        colors[ImGuiCol_Border]         = ImVec4(0.85f, 0.75f, 0.70f, 0.80f);
        colors[ImGuiCol_FrameBg]        = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.82f, 0.65f, 0.60f, 1.00f); // Muted Rose
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.90f, 0.72f, 0.68f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.75f, 0.58f, 0.52f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(0.60f, 0.40f, 0.35f, 1.00f);
    }

    // Tema 8: To The Moon (Crypto / Finance Candlestick)
    static void applyCryptoTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.07f, 0.09f, 0.12f, 1.00f); // Binance Dark
        colors[ImGuiCol_Text]           = ImVec4(0.93f, 0.94f, 0.96f, 1.00f);
        colors[ImGuiCol_Border]         = ImVec4(0.18f, 0.22f, 0.28f, 1.00f);
        colors[ImGuiCol_FrameBg]        = ImVec4(0.12f, 0.15f, 0.20f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.05f, 0.65f, 0.40f, 1.00f); // Bull Green
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.08f, 0.80f, 0.50f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.85f, 0.20f, 0.25f, 1.00f); // Bear Red
        colors[ImGuiCol_CheckMark]      = ImVec4(0.05f, 0.75f, 0.45f, 1.00f);
    }

    // Tema Red-Black Tree (Modern Obsidian Glass, Crimson Accent & Crisp White)
    static void applyRedBlackTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding    = 12.0f;
        style.ChildRounding     = 12.0f;
        style.FrameRounding     = 8.0f;
        style.PopupRounding     = 12.0f;
        style.ScrollbarRounding = 8.0f;
        style.GrabRounding      = 8.0f;
        style.TabRounding       = 8.0f;

        style.WindowBorderSize  = 0.0f;
        style.ChildBorderSize   = 1.0f;
        style.FrameBorderSize   = 1.0f;
        style.PopupBorderSize   = 1.0f;

        style.WindowPadding     = ImVec2(20.0f, 18.0f);
        style.FramePadding      = ImVec2(14.0f, 9.0f);
        style.ItemSpacing       = ImVec2(10.0f, 10.0f);
        style.ItemInnerSpacing  = ImVec2(8.0f, 6.0f);
        style.ScrollbarSize     = 10.0f;
        style.GrabMinSize       = 12.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_Text]                 = ImVec4(0.96f, 0.96f, 0.97f, 1.00f);
        colors[ImGuiCol_TextDisabled]         = ImVec4(0.56f, 0.54f, 0.58f, 1.00f);
        colors[ImGuiCol_WindowBg]             = ImVec4(0.04f, 0.02f, 0.03f, 0.25f);
        colors[ImGuiCol_ChildBg]              = ImVec4(0.06f, 0.04f, 0.05f, 0.76f);
        colors[ImGuiCol_PopupBg]              = ImVec4(0.08f, 0.04f, 0.06f, 0.97f);
        colors[ImGuiCol_Border]               = ImVec4(0.65f, 0.22f, 0.28f, 0.24f);
        colors[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        colors[ImGuiCol_FrameBg]              = ImVec4(0.11f, 0.07f, 0.09f, 0.88f);
        colors[ImGuiCol_FrameBgHovered]       = ImVec4(0.17f, 0.10f, 0.13f, 0.95f);
        colors[ImGuiCol_FrameBgActive]        = ImVec4(0.24f, 0.12f, 0.16f, 1.00f);

        colors[ImGuiCol_TitleBg]              = ImVec4(0.08f, 0.04f, 0.05f, 0.96f);
        colors[ImGuiCol_TitleBgActive]        = ImVec4(0.62f, 0.12f, 0.18f, 0.98f);
        colors[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.06f, 0.03f, 0.04f, 0.85f);

        colors[ImGuiCol_Button]               = ImVec4(0.76f, 0.14f, 0.21f, 0.94f);
        colors[ImGuiCol_ButtonHovered]        = ImVec4(0.89f, 0.20f, 0.27f, 1.00f);
        colors[ImGuiCol_ButtonActive]         = ImVec4(0.56f, 0.09f, 0.14f, 1.00f);

        colors[ImGuiCol_Header]               = ImVec4(0.68f, 0.14f, 0.20f, 0.48f);
        colors[ImGuiCol_HeaderHovered]        = ImVec4(0.82f, 0.18f, 0.25f, 0.72f);
        colors[ImGuiCol_HeaderActive]         = ImVec4(0.92f, 0.22f, 0.29f, 0.90f);

        colors[ImGuiCol_CheckMark]            = ImVec4(1.00f, 0.30f, 0.36f, 1.00f);
        colors[ImGuiCol_SliderGrab]           = ImVec4(0.86f, 0.20f, 0.27f, 0.92f);
        colors[ImGuiCol_SliderGrabActive]     = ImVec4(1.00f, 0.32f, 0.38f, 1.00f);
        colors[ImGuiCol_Separator]            = ImVec4(0.75f, 0.22f, 0.28f, 0.24f);
        colors[ImGuiCol_ScrollbarBg]          = ImVec4(0.05f, 0.03f, 0.04f, 0.40f);
        colors[ImGuiCol_ScrollbarGrab]        = ImVec4(0.55f, 0.16f, 0.22f, 0.72f);
        colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.78f, 0.22f, 0.29f, 0.90f);
        colors[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.92f, 0.26f, 0.33f, 1.00f);
    }
};
