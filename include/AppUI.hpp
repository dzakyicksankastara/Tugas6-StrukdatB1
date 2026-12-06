#pragma once

#include <string>
#include <vector>

#include <SDL.h>

#include "DebugInvaders.hpp"
#include "DictionaryEngine.hpp"
#include "SearchGimmick.hpp"
#include "imgui.h"

/**
 * Seluruh tampilan aplikasi: search panel, hasil, pop-up gimmick kejutan,
 * riwayat, autocomplete, status, dan visualizer struktur data Hashmap.
 */
class AppUI {
public:
    AppUI(DictionaryEngine& dictionary,
          SDL_Window* window,
          SDL_Renderer* renderer,
          const std::string& initialMessage,
          ImFont* titleFont = nullptr,
          ImFont* headingFont = nullptr);
    ~AppUI();

    void render();

private:
    enum class SidebarTab {
        Suggestions = 0,
        History = 1
    };

    enum class ResultTab {
        Definition = 0,
        Visualizer = 1
    };

    struct HistoryItem {
        std::string query;
        Direction direction = Direction::IndonesianToEnglish;
    };

    struct BackgroundOption {
        std::string label;
        std::string path;
    };

    DictionaryEngine& dictionary_;
    SDL_Window* window_;
    SDL_Renderer* renderer_;

    char query_[128];
    Direction direction_;
    LookupResult result_;
    bool hasSearched_;
    std::vector<HistoryItem> history_;
    std::vector<std::string> suggestions_;
    SidebarTab sidebarTab_;
    ResultTab resultTab_;
    std::string statusMessage_;
    std::string validationMessage_;

    SDL_Texture* bgTexture_;
    int bgWidth_;
    int bgHeight_;
    std::vector<BackgroundOption> bgOptions_;
    int selectedBgIndex_;
    float bgOverlayAlpha_;
    bool openBgPopup_;
    ImFont* titleFont_;
    ImFont* headingFont_;
    bool showSplash_;
    SearchGimmickManager gimmickManager_;
    DebugInvadersGame invadersGame_;

    void loadBackgroundTexture(const char* path);
    void refreshBackgroundOptions();
    void selectBackground(int index);
    void drawBackground(const ImVec2& displaySize);
    void drawBackgroundPopup();
    void performSearch();
    void setQuery(const std::string& value);
    void refreshSuggestions();
    void detectDirection();

    void drawSplash();
    void drawHeader();
    void drawSearchPanel();
    void drawResultPanel();
    void drawStatusPanel();
    void drawVisualizer();
    void drawHashVisualizer();
};