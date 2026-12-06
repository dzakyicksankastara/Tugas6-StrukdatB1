#include "AppUI.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <filesystem>

#include "TextUtil.hpp"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#endif
#include "../libs/stb_image.h"

namespace {

// Palet Warna Red-Black Tree (Obsidian Glass, Crimson Accent & Crisp White)
const ImVec4 kCrimson(0.92f, 0.22f, 0.28f, 1.00f);
const ImVec4 kCrimsonBright(1.00f, 0.36f, 0.41f, 1.00f);
const ImVec4 kPureWhite(0.96f, 0.96f, 0.97f, 1.00f);
const ImVec4 kSoftWhite(0.84f, 0.82f, 0.85f, 1.00f);
const ImVec4 kMutedGray(0.56f, 0.54f, 0.58f, 1.00f);
const ImVec4 kAmberGold(1.00f, 0.74f, 0.26f, 1.00f);
const ImVec4 kEmeraldOk(0.32f, 0.86f, 0.54f, 1.00f);

void drawBadge(const char* text, const ImVec4& bgColor, const ImVec4& borderColor,
               const ImVec4& textColor, float rounding = 10.0f) {
    const ImVec2 pad(11.0f, 4.0f);
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 boxMax(pos.x + textSize.x + pad.x * 2.0f,
                        pos.y + textSize.y + pad.y * 2.0f);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(pos, boxMax, ImGui::ColorConvertFloat4ToU32(bgColor), rounding);
    drawList->AddRect(pos, boxMax, ImGui::ColorConvertFloat4ToU32(borderColor), rounding, 0, 1.0f);
    drawList->AddText(ImVec2(pos.x + pad.x, pos.y + pad.y),
                      ImGui::ColorConvertFloat4ToU32(textColor), text);

    ImGui::Dummy(ImVec2(boxMax.x - pos.x, boxMax.y - pos.y));
}

bool drawSegmentedButton(const char* label, bool active, float width, float height = 34.0f) {
    ImGui::PushStyleColor(
        ImGuiCol_Button,
        active ? ImVec4(0.76f, 0.14f, 0.21f, 0.96f)
               : ImVec4(0.09f, 0.05f, 0.07f, 0.80f));
    ImGui::PushStyleColor(
        ImGuiCol_ButtonHovered,
        active ? ImVec4(0.88f, 0.19f, 0.26f, 1.00f)
               : ImVec4(0.16f, 0.08f, 0.11f, 0.94f));
    ImGui::PushStyleColor(
        ImGuiCol_ButtonActive,
        active ? ImVec4(0.60f, 0.10f, 0.16f, 1.00f)
               : ImVec4(0.22f, 0.10f, 0.14f, 1.00f));
    ImGui::PushStyleColor(
        ImGuiCol_Border,
        active ? ImVec4(0.95f, 0.28f, 0.35f, 0.60f)
               : ImVec4(0.65f, 0.22f, 0.28f, 0.22f));
    ImGui::PushStyleColor(ImGuiCol_Text, active ? kPureWhite : kSoftWhite);

    const bool clicked = ImGui::Button(label, ImVec2(width, height));
    ImGui::PopStyleColor(5);
    return clicked;
}

bool drawSecondaryButton(const char* label, const ImVec2& size) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.11f, 0.06f, 0.08f, 0.88f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.10f, 0.13f, 0.96f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.28f, 0.12f, 0.16f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.68f, 0.24f, 0.30f, 0.32f));
    ImGui::PushStyleColor(ImGuiCol_Text, kPureWhite);

    const bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(5);
    return clicked;
}

}  // namespace

AppUI::AppUI(DictionaryEngine& dictionary,
             SDL_Window* window,
             SDL_Renderer* renderer,
             const std::string& initialMessage,
             ImFont* titleFont,
             ImFont* headingFont)
    : dictionary_(dictionary),
      window_(window),
      renderer_(renderer),
      direction_(Direction::EnglishToIndonesian),
      hasSearched_(false),
      sidebarTab_(SidebarTab::Suggestions),
      resultTab_(ResultTab::Definition),
      statusMessage_(initialMessage),
      bgTexture_(nullptr),
      bgWidth_(0),
      bgHeight_(0),
      selectedBgIndex_(0),
      bgOverlayAlpha_(0.32f),
      openBgPopup_(false),
      titleFont_(titleFont),
      headingFont_(headingFont),
      showSplash_(true) {
    query_[0] = '\0';

    std::string reason;
    if (dictionary_.validate(reason)) {
        validationMessage_ = dictionary_.isHashBackend()
                                 ? "Hash Map: 5 properti OK"
                                 : "RBT: 5 properties OK";
    } else {
        validationMessage_ = std::string(dictionary_.backendName()) +
                             " ERROR: " + reason;
    }

    refreshBackgroundOptions();
    if (!bgOptions_.empty()) {
        selectBackground(0);
    }
}

AppUI::~AppUI() {
    if (bgTexture_ != nullptr) {
        SDL_DestroyTexture(bgTexture_);
        bgTexture_ = nullptr;
    }
}

void AppUI::loadBackgroundTexture(const char* path) {
    if (renderer_ == nullptr || path == nullptr || path[0] == '\0') {
        return;
    }

    int w = 0;
    int h = 0;
    int channels = 0;
    unsigned char* data = stbi_load(path, &w, &h, &channels, 4);
    if (data == nullptr) {
        return;
    }

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormatFrom(
        data, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
    if (surf != nullptr) {
        bgTexture_ = SDL_CreateTextureFromSurface(renderer_, surf);
        if (bgTexture_ != nullptr) {
            bgWidth_ = w;
            bgHeight_ = h;
        }
        SDL_FreeSurface(surf);
    }
    stbi_image_free(data);
}

void AppUI::refreshBackgroundOptions() {
    namespace fs = std::filesystem;
    const std::string previousPath =
        (selectedBgIndex_ >= 0 &&
         selectedBgIndex_ < static_cast<int>(bgOptions_.size()))
            ? bgOptions_[selectedBgIndex_].path
            : "";

    bgOptions_.clear();

    std::error_code ec;
    std::string defaultBgPath = "assets/bg.jpg";
    if (!fs::exists(defaultBgPath, ec) && fs::exists("../assets/bg.jpg", ec)) {
        defaultBgPath = "../assets/bg.jpg";
    }
    bgOptions_.push_back({"Default (bg.jpg)", defaultBgPath});

    std::string customDir = "assets/backgrounds";
    if (!fs::exists(customDir, ec)) {
        if (fs::exists("../assets/backgrounds", ec)) {
            customDir = "../assets/backgrounds";
        } else {
            fs::create_directories(customDir, ec);
        }
    }

    std::vector<BackgroundOption> customEntries;
    if (fs::exists(customDir, ec) && fs::is_directory(customDir, ec)) {
        for (const auto& entry : fs::directory_iterator(customDir, ec)) {
            if (!entry.is_regular_file(ec)) {
                continue;
            }
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) {
                               return static_cast<char>(std::tolower(c));
                           });
            if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bmp") {
                BackgroundOption opt;
                opt.label = entry.path().filename().string();
                opt.path = entry.path().string();
                customEntries.push_back(opt);
            }
        }
    }

    std::sort(customEntries.begin(), customEntries.end(),
              [](const BackgroundOption& a, const BackgroundOption& b) {
                  return a.label < b.label;
              });
    for (std::size_t i = 0; i < customEntries.size(); ++i) {
        bgOptions_.push_back(customEntries[i]);
    }

    bgOptions_.push_back({"Solid Obsidian (Tanpa Gambar)", ""});

    selectedBgIndex_ = 0;
    if (!previousPath.empty()) {
        for (std::size_t i = 0; i < bgOptions_.size(); ++i) {
            if (bgOptions_[i].path == previousPath) {
                selectedBgIndex_ = static_cast<int>(i);
                break;
            }
        }
    }
}

void AppUI::selectBackground(int index) {
    if (index < 0 || index >= static_cast<int>(bgOptions_.size())) {
        return;
    }
    if (bgTexture_ != nullptr) {
        SDL_DestroyTexture(bgTexture_);
        bgTexture_ = nullptr;
    }
    bgWidth_ = 0;
    bgHeight_ = 0;
    selectedBgIndex_ = index;

    if (!bgOptions_[index].path.empty()) {
        loadBackgroundTexture(bgOptions_[index].path.c_str());
    }
}

void AppUI::drawBackground(const ImVec2& displaySize) {
    ImDrawList* bgList = ImGui::GetBackgroundDrawList();

    if (bgTexture_ != nullptr && bgWidth_ > 0 && bgHeight_ > 0 &&
        displaySize.x > 0.0f && displaySize.y > 0.0f) {
        const float texAspect = static_cast<float>(bgWidth_) / static_cast<float>(bgHeight_);
        const float winAspect = displaySize.x / displaySize.y;

        ImVec2 uvMin(0.0f, 0.0f);
        ImVec2 uvMax(1.0f, 1.0f);
        if (winAspect > texAspect) {
            const float visibleH = texAspect / winAspect;
            const float offset = (1.0f - visibleH) * 0.5f;
            uvMin.y = offset;
            uvMax.y = 1.0f - offset;
        } else {
            const float visibleW = winAspect / texAspect;
            const float offset = (1.0f - visibleW) * 0.5f;
            uvMin.x = offset;
            uvMax.x = 1.0f - offset;
        }

        bgList->AddImage(reinterpret_cast<ImTextureID>(bgTexture_),
                         ImVec2(0.0f, 0.0f), displaySize, uvMin, uvMax);
    }

    // Lapisan vignette merah-hitam tipis agar background tetap terlihat jelas namun teks kontras
    const int topAlpha = static_cast<int>(bgOverlayAlpha_ * 200.0f);
    const int botAlpha = static_cast<int>(bgOverlayAlpha_ * 255.0f);
    bgList->AddRectFilledMultiColor(
        ImVec2(0.0f, 0.0f), displaySize,
        IM_COL32(18, 4, 8, topAlpha),
        IM_COL32(8, 3, 6, topAlpha),
        IM_COL32(10, 4, 6, botAlpha),
        IM_COL32(24, 5, 10, botAlpha));
}

void AppUI::setQuery(const std::string& value) {
    std::snprintf(query_, sizeof(query_), "%s", value.c_str());
}

void AppUI::performSearch() {
    const std::string rawQuery = TextUtil::trim(query_);
    const std::string lowerQuery = TextUtil::normalizeKey(rawQuery);

    if (lowerQuery == "debug invaders" || lowerQuery == "invaders" ||
        lowerQuery == "shooter" || lowerQuery == "game") {
        invadersGame_.start();
        statusMessage_ = "SECRET MINI-GAME: Debug Invaders diluncurkan!";
        suggestions_.clear();
        return;
    }

    result_ = dictionary_.lookup(rawQuery, direction_);
    if (!result_.found) {
        const Direction otherDirection =
            (direction_ == Direction::IndonesianToEnglish)
                ? Direction::EnglishToIndonesian
                : Direction::IndonesianToEnglish;
        const LookupResult fallback = dictionary_.lookup(rawQuery, otherDirection);
        if (fallback.found) {
            direction_ = otherDirection;
            result_ = fallback;
        }
    }

    hasSearched_ = true;
    resultTab_ = ResultTab::Definition;
    statusMessage_ = result_.message;

    gimmickManager_.TriggerByKeyword(rawQuery);
    if (result_.found) {
        gimmickManager_.TriggerByKeyword(result_.translation);
    }

    if (result_.found) {
        for (std::size_t i = 0; i < history_.size();) {
            if (history_[i].query == result_.query &&
                history_[i].direction == direction_) {
                history_.erase(history_.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                ++i;
            }
        }
        HistoryItem item;
        item.query = result_.query;
        item.direction = direction_;
        history_.insert(history_.begin(), item);
        if (history_.size() > 8) {
            history_.pop_back();
        }
    }
    suggestions_.clear();
}

// Deteksi arah terjemahan dari teks yang diketik: cocok persis dulu, lalu awalan kata.
void AppUI::detectDirection() {
    const std::string key = TextUtil::normalizeKey(TextUtil::trim(query_));
    if (key.empty()) {
        return;
    }
    const bool exactId = dictionary_.lookup(key, Direction::IndonesianToEnglish).found;
    const bool exactEn = dictionary_.lookup(key, Direction::EnglishToIndonesian).found;
    if (exactId != exactEn) {
        direction_ = exactId ? Direction::IndonesianToEnglish : Direction::EnglishToIndonesian;
        return;
    }
    if (exactId && exactEn) {
        return;  // ambigu: pertahankan arah sebelumnya
    }
    const bool prefId = !dictionary_.suggestions(key, Direction::IndonesianToEnglish, 1).empty();
    const bool prefEn = !dictionary_.suggestions(key, Direction::EnglishToIndonesian, 1).empty();
    if (prefId != prefEn) {
        direction_ = prefId ? Direction::IndonesianToEnglish : Direction::EnglishToIndonesian;
    }
}

void AppUI::refreshSuggestions() {
    if (query_[0] == '\0') {
        suggestions_.clear();
        return;
    }
    suggestions_ = dictionary_.suggestions(query_, direction_, 6);
    if (suggestions_.empty()) {
        const Direction otherDirection =
            (direction_ == Direction::IndonesianToEnglish)
                ? Direction::EnglishToIndonesian
                : Direction::IndonesianToEnglish;
        suggestions_ = dictionary_.suggestions(query_, otherDirection, 6);
    }
}

void AppUI::render() {
    const ImGuiIO& io = ImGui::GetIO();

    drawBackground(io.DisplaySize);

    // Halaman depan (splash) ditampilkan dulu sebelum menu kamus.
    if (showSplash_) {
        drawSplash();
        return;
    }

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);

    ImGui::Begin("Main", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);

    drawHeader();
    ImGui::Spacing();

    float leftWidth = io.DisplaySize.x * 0.31f;
    if (leftWidth < 310.0f) {
        leftWidth = 310.0f;
    }
    if (leftWidth > 385.0f) {
        leftWidth = 385.0f;
    }

    const float footerReserve = 36.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 18.0f));
    if (ImGui::BeginChild("searchPanel", ImVec2(leftWidth, -footerReserve),
                          ImGuiChildFlags_Borders)) {
        drawSearchPanel();
    }
    ImGui::EndChild();

    ImGui::SameLine(0.0f, 16.0f);

    if (ImGui::BeginChild("resultPanel", ImVec2(0.0f, -footerReserve),
                          ImGuiChildFlags_Borders)) {
        drawResultPanel();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();

    drawStatusPanel();
    drawBackgroundPopup();
    ImGui::End();

    // Render modal pop-up kejutan & animasi interaktif
    gimmickManager_.UpdateAndRender();
    invadersGame_.updateAndRender();
}

void AppUI::drawSplash() {
    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    const float time = static_cast<float>(ImGui::GetTime());
    // Faktor skala agar teks membesar mengikuti ukuran jendela (basis 1280x800).
    float u = std::min(W / 1280.0f, H / 800.0f);
    u = std::max(0.8f, std::min(u, 2.2f));

    // Redupkan background khusus halaman depan (0 = tanpa redam, 1 = hitam penuh).
    const float kSplashDim = 0.62f;
    ImGui::GetBackgroundDrawList()->AddRectFilled(
        ImVec2(0.0f, 0.0f), io.DisplaySize,
        IM_COL32(0, 0, 0, static_cast<int>(kSplashDim * 255.0f)));

    // Masuk ke menu kamus: tombol, ENTER, atau SPASI.
    bool enter = ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                 ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false) ||
                 ImGui::IsKeyPressed(ImGuiKey_Space, false);

    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("Splash", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    const ImVec4 white(1.0f, 1.0f, 1.0f, 1.0f);
    const ImVec4 red(1.0f, 0.18f, 0.24f, 1.0f);

    auto textAt = [&](const char* text, float x, float y, const ImVec4& color, float scale) {
        ImGui::SetWindowFontScale(scale);
        ImGui::SetCursorScreenPos(ImVec2(x, y));
        ImGui::TextColored(color, "%s", text);
        ImGui::SetWindowFontScale(1.0f);
    };
    auto sizeOf = [&](const char* text, float scale) {
        ImGui::SetWindowFontScale(scale);
        const ImVec2 sz = ImGui::CalcTextSize(text);
        ImGui::SetWindowFontScale(1.0f);
        return sz;
    };

    // ---- Kiri: judul program (merah-putih) ----
    const float leftCenterX = W * 0.27f;
    if (titleFont_ != nullptr) ImGui::PushFont(titleFont_);
    float titleScale = 3.3f * u;
    const float maxTitleW = W * 0.45f;
    const float line1W = sizeOf("The Programmer's", 1.0f).x;
    if (line1W * titleScale > maxTitleW) {
        titleScale = maxTitleW / line1W;
    }
    const ImVec2 t1 = sizeOf("The Programmer's", titleScale);
    const ImVec2 t2 = sizeOf("Nightmare", titleScale);
    const float titleBlockH = t1.y + t2.y;
    const float titleTop = H * 0.40f - titleBlockH * 0.5f;
    textAt("The Programmer's", leftCenterX - t1.x * 0.5f, titleTop, white, titleScale);
    textAt("Nightmare", leftCenterX - t2.x * 0.5f, titleTop + t1.y, red, titleScale);
    if (titleFont_ != nullptr) ImGui::PopFont();

    // Garis aksen merah tipis di bawah judul
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float ruleY = titleTop + titleBlockH + 14.0f;
    dl->AddRectFilled(ImVec2(leftCenterX - 70.0f * u, ruleY), ImVec2(leftCenterX + 70.0f * u, ruleY + 4.0f),
                      IM_COL32(255, 46, 61, 255), 1.5f);

    // ---- Kanan: Developed By ----
    struct Member { const char* name; const char* nim; };
    static const Member members[] = {
        {"Ghithrif Asyraf",              "11251008"},
        {"Abdul Mutalif",                "11251038"},
        {"Kenzo Faeyza Xavier",          "11251058"},
        {"Dzaky Icksan Kastara",         "11251070"},
        {"Edwin Kurniawan Eka Julianda", "11251082"},
    };
    const float rightX = W * 0.53f;
    float devScale = 1.75f * u;
    {
        // Pastikan baris terpanjang tidak keluar dari jendela.
        float widest = 0.0f;
        for (int i = 0; i < 5; ++i) {
            char line[96];
            std::snprintf(line, sizeof(line), "5.  %s  (%s)", members[i].name, members[i].nim);
            widest = std::max(widest, sizeOf(line, 1.0f).x);
        }
        const float avail = W - rightX - 40.0f;
        if (widest * devScale > avail) {
            devScale = avail / widest;
        }
    }
    ImGui::SetWindowFontScale(devScale);
    const float lineH = ImGui::GetTextLineHeight() + 10.0f * u;
    ImGui::SetWindowFontScale(1.0f);
    const float listH = lineH * 6.0f;
    float y = H * 0.40f - listH * 0.5f;

    if (headingFont_ != nullptr) ImGui::PushFont(headingFont_);
    textAt("Developed By", rightX, y, red, devScale);
    if (headingFont_ != nullptr) ImGui::PopFont();
    y += lineH + 4.0f;

    for (int i = 0; i < 5; ++i) {
        char num[8];
        std::snprintf(num, sizeof(num), "%d.", i + 1);
        char nim[16];
        std::snprintf(nim, sizeof(nim), "(%s)", members[i].nim);
        textAt(num, rightX + 6.0f, y, red, devScale);
        const float nameX = rightX + 6.0f + sizeOf("5.", devScale).x + 12.0f;
        textAt(members[i].name, nameX, y, white, devScale);
        const float nimX = nameX + sizeOf(members[i].name, devScale).x + 10.0f;
        textAt(nim, nimX, y, ImVec4(0.80f, 0.80f, 0.82f, 1.0f), devScale);
        y += lineH;
    }

    // ---- Bawah: tombol masuk + keterangan ----
    const float btnW = 300.0f * u;
    const float btnH = 58.0f * u;
    const float btnY = H * 0.76f;
    ImGui::SetCursorScreenPos(ImVec2((W - btnW) * 0.5f, btnY));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.86f, 0.10f, 0.18f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.22f, 0.30f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.65f, 0.06f, 0.12f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Text, white);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 1.0f, 1.0f, 0.85f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.5f);
    if (headingFont_ != nullptr) ImGui::PushFont(headingFont_);
    ImGui::SetWindowFontScale(1.25f * u);
    if (ImGui::Button("Masuk ke Kamus", ImVec2(btnW, btnH))) {
        enter = true;
    }
    ImGui::SetWindowFontScale(1.0f);
    if (headingFont_ != nullptr) ImGui::PopFont();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);

    const char* hint = "Tekan ENTER atau SPASI untuk masuk   |   ESC untuk keluar";
    const float pulse = 0.65f + 0.35f * (0.5f + 0.5f * std::sin(time * 3.0f));
    const float hintScale = 1.2f * u;
    const ImVec2 hs = sizeOf(hint, hintScale);
    textAt(hint, (W - hs.x) * 0.5f, btnY + btnH + 16.0f * u, ImVec4(1.0f, 1.0f, 1.0f, pulse), hintScale);

    // Tombol ganti background (pojok kanan atas halaman depan)
    const float bgBtnW = 150.0f * u;
    const float bgBtnH = 38.0f * u;
    ImGui::SetCursorScreenPos(ImVec2(W - bgBtnW - 24.0f, 24.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, 6.0f));
    ImGui::SetWindowFontScale(1.1f * u);
    if (drawSecondaryButton("Background", ImVec2(bgBtnW, bgBtnH))) {
        refreshBackgroundOptions();
        openBgPopup_ = true;
    }
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleVar();
    drawBackgroundPopup();

    ImGui::End();

    // Jangan masuk ke kamus saat dialog background masih terbuka.
    if (ImGui::IsPopupOpen("Custom Background")) {
        enter = false;
    }
    if (enter) {
        showSplash_ = false;
    }
}

void AppUI::drawHeader() {
    const ImVec2 startPos = ImGui::GetCursorScreenPos();
    const float availWidth = ImGui::GetContentRegionAvail().x;
    const float bannerHeight = 62.0f;

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 bannerMax(startPos.x + availWidth, startPos.y + bannerHeight);

    drawList->AddRectFilled(startPos, bannerMax, IM_COL32(14, 7, 10, 215), 12.0f);
    drawList->AddRect(startPos, bannerMax, IM_COL32(165, 52, 68, 72), 12.0f, 0, 1.0f);
    // Aksen garis crimson tipis di sisi kiri header
    drawList->AddRectFilled(
        ImVec2(startPos.x + 8.0f, startPos.y + 14.0f),
        ImVec2(startPos.x + 12.0f, startPos.y + bannerHeight - 14.0f),
        IM_COL32(235, 58, 76, 230), 2.0f);

    const bool hashBackend = dictionary_.isHashBackend();
    const bool structureOk = (validationMessage_.find("ERROR") == std::string::npos);
    const char* badgeText = structureOk
                                ? (hashBackend ? "Hash Valid" : "RBT Valid")
                                : (hashBackend ? "Hash Error" : "RBT Error");
    const float badgeWidth = ImGui::CalcTextSize(badgeText).x + 24.0f;
    const float homeBtnWidth = 120.0f;
    const float rightControlsWidth = badgeWidth + homeBtnWidth + 40.0f;
    const float leftMaxX = bannerMax.x - rightControlsWidth;

    const float titleY = startPos.y + (titleFont_ != nullptr ? 17.0f : 20.0f);
    ImGui::SetCursorScreenPos(ImVec2(startPos.x + 24.0f, titleY));
    if (titleFont_ != nullptr) {
        ImGui::PushFont(titleFont_);
    }
    ImGui::TextColored(kPureWhite, "The Programmer's Nightmare");
    const float titleEndX = ImGui::GetItemRectMax().x;
    if (titleFont_ != nullptr) {
        ImGui::PopFont();
    }

    // Tampilkan tag & subjudul hanya jika ruang cukup agar tidak pernah bertumpuk
    if (titleEndX + 120.0f < leftMaxX) {
        ImGui::SetCursorScreenPos(ImVec2(titleEndX + 14.0f, startPos.y + 18.0f));
        drawBadge(hashBackend ? "Kamus Hash" : "Kamus RBT",
                  ImVec4(0.76f, 0.14f, 0.21f, 0.24f),
                  ImVec4(0.88f, 0.22f, 0.29f, 0.45f),
                  kCrimsonBright, 8.0f);
        const float badgeEndX = ImGui::GetItemRectMax().x;
        if (badgeEndX + 115.0f < leftMaxX) {
            ImGui::SetCursorScreenPos(ImVec2(badgeEndX + 12.0f, startPos.y + 22.0f));
            ImGui::TextColored(kMutedGray, "Strukdat B1");
        }
    }

    ImGui::SetCursorScreenPos(
        ImVec2(bannerMax.x - homeBtnWidth - badgeWidth - 28.0f, startPos.y + 18.0f));
    drawBadge(badgeText,
              structureOk ? ImVec4(0.08f, 0.24f, 0.15f, 0.85f) : ImVec4(0.32f, 0.08f, 0.10f, 0.90f),
              structureOk ? ImVec4(0.28f, 0.80f, 0.48f, 0.50f) : kCrimson,
              structureOk ? kEmeraldOk : kCrimsonBright, 10.0f);

    // Tombol kembali ke halaman depan
    ImGui::SetCursorScreenPos(
        ImVec2(bannerMax.x - homeBtnWidth - 16.0f, startPos.y + 15.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, 6.0f));
    if (drawSecondaryButton("<  Kembali", ImVec2(homeBtnWidth, 32.0f))) {
        showSplash_ = true;
    }
    ImGui::PopStyleVar();

    ImGui::SetCursorScreenPos(startPos);
    ImGui::Dummy(ImVec2(availWidth, bannerHeight));
}

void AppUI::drawBackgroundPopup() {
    if (openBgPopup_) {
        ImGui::OpenPopup("Custom Background");
        openBgPopup_ = false;
    }

    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(480.0f, 0.0f), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("Custom Background", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        if (headingFont_ != nullptr) {
            ImGui::PushFont(headingFont_);
        }
        ImGui::TextColored(kPureWhite, "Custom Background");
        if (headingFont_ != nullptr) {
            ImGui::PopFont();
        }
        ImGui::TextColored(kMutedGray, "Folder: assets/backgrounds/  (.png, .jpg, .jpeg, .bmp)");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::BeginChild("bgList", ImVec2(440.0f, 210.0f),
                              ImGuiChildFlags_Borders)) {
            for (std::size_t i = 0; i < bgOptions_.size(); ++i) {
                const bool isSelected = (static_cast<int>(i) == selectedBgIndex_);
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Selectable(bgOptions_[i].label.c_str(), isSelected, 0,
                                      ImVec2(0.0f, 30.0f))) {
                    selectBackground(static_cast<int>(i));
                    statusMessage_ = "Background diubah: " + bgOptions_[i].label;
                }
                ImGui::PopID();
            }
        }
        ImGui::EndChild();

        ImGui::Spacing();
        ImGui::TextColored(kSoftWhite, "Kegelapan Overlay");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::SliderFloat("##bgOverlay", &bgOverlayAlpha_, 0.0f, 0.85f, "%.2f");

        ImGui::Spacing();
        if (drawSecondaryButton("Refresh Folder", ImVec2(150.0f, 36.0f))) {
            refreshBackgroundOptions();
            statusMessage_ = "Folder assets/backgrounds/ di-scan ulang.";
        }
        ImGui::SameLine();
        if (ImGui::Button("Tutup", ImVec2(110.0f, 36.0f))) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void AppUI::drawSearchPanel() {
    if (headingFont_ != nullptr) {
        ImGui::PushFont(headingFont_);
    }
    ImGui::TextColored(kPureWhite, "Pencarian Istilah");
    if (headingFont_ != nullptr) {
        ImGui::PopFont();
    }
    ImGui::Spacing();

    // Arah terjemahan dideteksi otomatis dari kata yang diketik (indikator saja, bukan tombol).
    if (query_[0] != '\0') {
        detectDirection();
    }
    const bool isIdToEn = (direction_ == Direction::IndonesianToEnglish);
    const bool hasQuery = (query_[0] != '\0');
    ImGui::TextColored(kMutedGray, "Bahasa terdeteksi:");
    ImGui::SameLine(0.0f, 10.0f);
    drawBadge("ID -> EN",
              (hasQuery && isIdToEn) ? ImVec4(0.76f, 0.14f, 0.21f, 0.90f) : ImVec4(0.09f, 0.05f, 0.07f, 0.60f),
              (hasQuery && isIdToEn) ? ImVec4(0.95f, 0.28f, 0.35f, 0.80f) : ImVec4(0.65f, 0.22f, 0.28f, 0.20f),
              (hasQuery && isIdToEn) ? kPureWhite : kMutedGray, 8.0f);
    ImGui::SameLine(0.0f, 8.0f);
    drawBadge("EN -> ID",
              (hasQuery && !isIdToEn) ? ImVec4(0.76f, 0.14f, 0.21f, 0.90f) : ImVec4(0.09f, 0.05f, 0.07f, 0.60f),
              (hasQuery && !isIdToEn) ? ImVec4(0.95f, 0.28f, 0.35f, 0.80f) : ImVec4(0.65f, 0.22f, 0.28f, 0.20f),
              (hasQuery && !isIdToEn) ? kPureWhite : kMutedGray, 8.0f);

    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputTextWithHint("##query", "Ketik istilah... (cth: rekursi)",
                                 query_, sizeof(query_),
                                 ImGuiInputTextFlags_EnterReturnsTrue)) {
        performSearch();
    }
    if (ImGui::IsItemEdited() && query_[0] != '\0') {
        sidebarTab_ = SidebarTab::Suggestions;
    }

    const float actionWidth = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
    if (ImGui::Button("Cari", ImVec2(actionWidth, 36.0f))) {
        performSearch();
    }
    ImGui::SameLine(0.0f, 8.0f);
    if (drawSecondaryButton("Reset", ImVec2(actionWidth, 36.0f))) {
        query_[0] = '\0';
        suggestions_.clear();
        result_ = LookupResult();
        hasSearched_ = false;
        resultTab_ = ResultTab::Definition;
        statusMessage_ = "Pencarian direset.";
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    refreshSuggestions();

    // Segmented tab agar Saran dan Riwayat tidak bertumpuk vertikal
    char suggestTabLabel[48];
    char historyTabLabel[48];
    std::snprintf(suggestTabLabel, sizeof(suggestTabLabel), "Saran (%d)",
                  static_cast<int>(suggestions_.size()));
    std::snprintf(historyTabLabel, sizeof(historyTabLabel), "Riwayat (%d)",
                  static_cast<int>(history_.size()));

    const float tabWidth = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
    if (drawSegmentedButton(suggestTabLabel,
                            sidebarTab_ == SidebarTab::Suggestions,
                            tabWidth, 32.0f)) {
        sidebarTab_ = SidebarTab::Suggestions;
    }
    ImGui::SameLine(0.0f, 8.0f);
    if (drawSegmentedButton(historyTabLabel,
                            sidebarTab_ == SidebarTab::History,
                            tabWidth, 32.0f)) {
        sidebarTab_ = SidebarTab::History;
    }

    ImGui::Spacing();

    const float bottomCounterReserve = 38.0f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.04f, 0.02f, 0.03f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));
    if (ImGui::BeginChild("sidebarList", ImVec2(0.0f, -bottomCounterReserve),
                          ImGuiChildFlags_Borders)) {
        if (sidebarTab_ == SidebarTab::Suggestions) {
            if (suggestions_.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(kMutedGray,
                                   query_[0] == '\0'
                                       ? "Ketik huruf untuk melihat saran..."
                                       : "Tidak ada saran yang cocok.");
            } else {
                for (std::size_t i = 0; i < suggestions_.size(); ++i) {
                    ImGui::PushID(static_cast<int>(i));
                    if (ImGui::Selectable(suggestions_[i].c_str(), false, 0,
                                          ImVec2(0.0f, 32.0f))) {
                        setQuery(suggestions_[i]);
                        performSearch();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::PopID();
                }
            }
        } else {
            if (history_.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(kMutedGray, "Belum ada riwayat pencarian.");
            } else {
                for (std::size_t i = 0; i < history_.size(); ++i) {
                    const char* dirTag =
                        (history_[i].direction == Direction::IndonesianToEnglish)
                            ? "ID->EN"
                            : "EN->ID";
                    ImGui::PushID(static_cast<int>(i));
                    const ImVec2 rowStart = ImGui::GetCursorScreenPos();
                    const float rowWidth = ImGui::GetContentRegionAvail().x;
                    if (ImGui::Selectable(history_[i].query.c_str(), false, 0,
                                          ImVec2(0.0f, 32.0f))) {
                        direction_ = history_[i].direction;
                        setQuery(history_[i].query);
                        performSearch();
                        ImGui::PopID();
                        break;
                    }
                    const ImVec2 tagSize = ImGui::CalcTextSize(dirTag);
                    ImGui::GetWindowDrawList()->AddText(
                        ImVec2(rowStart.x + rowWidth - tagSize.x - 6.0f,
                               rowStart.y + (32.0f - tagSize.y) * 0.5f),
                        ImGui::ColorConvertFloat4ToU32(kMutedGray),
                        dirTag);
                    ImGui::PopID();
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::TextColored(kMutedGray, "%d istilah di %s",
                       static_cast<int>(dictionary_.size()),
                       dictionary_.backendName());
}

void AppUI::drawResultPanel() {
    const bool hashBackend = dictionary_.isHashBackend();

    // Segmented tab bar di atas panel kanan: Definisi | Visualisasi struktur
    const float tabWidth = 172.0f;
    if (drawSegmentedButton("Definisi", resultTab_ == ResultTab::Definition, tabWidth, 34.0f)) {
        resultTab_ = ResultTab::Definition;
    }
    ImGui::SameLine(0.0f, 8.0f);
    if (drawSegmentedButton(hashBackend ? "Visualisasi Hash" : "Visualisasi RBT",
                            resultTab_ == ResultTab::Visualizer, tabWidth, 34.0f)) {
        resultTab_ = ResultTab::Visualizer;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (resultTab_ == ResultTab::Visualizer) {
        drawVisualizer();
        return;
    }

    if (!hasSearched_) {
        ImGui::Spacing();
        drawBadge(hashBackend ? "HASH MAP  |  O(log n)"
                              : "RED-BLACK TREE  |  O(log n)",
                  ImVec4(0.76f, 0.14f, 0.21f, 0.18f),
                  ImVec4(0.88f, 0.22f, 0.29f, 0.42f),
                  kCrimsonBright, 10.0f);
        ImGui::Spacing();

        if (titleFont_ != nullptr) {
            ImGui::PushFont(titleFont_);
        }
        ImGui::TextColored(kPureWhite, hashBackend
                                           ? "Kamus Informatika Hash Map"
                                           : "Kamus Informatika Red-Black Tree");
        if (titleFont_ != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Spacing();
        ImGui::TextColored(kSoftWhite,
                           "Cari istilah pemrograman Indonesia <-> Inggris secara instan.");
        ImGui::Spacing();
        ImGui::Spacing();

        ImGui::TextColored(kMutedGray, "Coba cepat");
        ImGui::Spacing();

        struct ExampleChip {
            const char* term;
            Direction dir;
        };
        const ExampleChip examples[] = {
            {"rekursi", Direction::IndonesianToEnglish},
            {"segmentation fault", Direction::EnglishToIndonesian},
            {"memory leak", Direction::EnglishToIndonesian},
            {"infinite loop", Direction::EnglishToIndonesian},
            {"stack overflow", Direction::EnglishToIndonesian}
        };

        const float availW = ImGui::GetContentRegionAvail().x;
        const float padX = ImGui::GetStyle().FramePadding.x * 2.0f;
        const float spacingX = ImGui::GetStyle().ItemSpacing.x;
        float rowUsed = 0.0f;

        for (std::size_t i = 0; i < sizeof(examples) / sizeof(examples[0]); ++i) {
            const float btnW = ImGui::CalcTextSize(examples[i].term).x + padX + 10.0f;
            if (i > 0 && rowUsed + spacingX + btnW <= availW) {
                ImGui::SameLine();
                rowUsed += spacingX + btnW;
            } else {
                rowUsed = btnW;
            }
            if (drawSecondaryButton(examples[i].term, ImVec2(btnW, 34.0f))) {
                direction_ = examples[i].dir;
                setQuery(examples[i].term);
                performSearch();
            }
        }

        return;
    }

    if (!result_.found) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.04f, 0.06f, 0.65f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 18.0f));
        if (ImGui::BeginChild("notFoundCard", ImVec2(0.0f, 130.0f), ImGuiChildFlags_Borders)) {
            if (headingFont_ != nullptr) {
                ImGui::PushFont(headingFont_);
            }
            ImGui::TextColored(kCrimsonBright, "Istilah Tidak Ditemukan");
            if (headingFont_ != nullptr) {
                ImGui::PopFont();
            }
            ImGui::Spacing();
            ImGui::TextWrapped("%s", result_.message.c_str());
            ImGui::Spacing();
            ImGui::TextColored(
                kMutedGray,
                "Periksa ejaan atau coba kata lain.");
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        return;
    }

    // Metadata baris atas
    drawBadge(result_.category.c_str(),
              ImVec4(0.24f, 0.07f, 0.10f, 0.85f),
              ImVec4(0.78f, 0.20f, 0.26f, 0.50f),
              kPureWhite, 10.0f);
    ImGui::SameLine(0.0f, 12.0f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 4.0f);
    ImGui::TextColored(kMutedGray, "%s",
                       direction_ == Direction::IndonesianToEnglish
                           ? "Indonesia -> English"
                           : "English -> Indonesia");

    ImGui::Spacing();

    // Kartu utama hasil terjemahan
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.09f, 0.04f, 0.06f, 0.68f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 16.0f));
    if (ImGui::BeginChild("translationCard", ImVec2(0.0f, 112.0f), ImGuiChildFlags_Borders)) {
        if (headingFont_ != nullptr) {
            ImGui::PushFont(headingFont_);
        }
        ImGui::TextColored(kSoftWhite, "%s", result_.query.c_str());
        if (headingFont_ != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Spacing();
        if (titleFont_ != nullptr) {
            ImGui::PushFont(titleFont_);
        }
        ImGui::TextColored(kCrimsonBright, "%s", result_.translation.c_str());
        if (titleFont_ != nullptr) {
            ImGui::PopFont();
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::Spacing();

    // Kartu penjelasan
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.06f, 0.03f, 0.04f, 0.55f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 16.0f));
    if (ImGui::BeginChild("explanationCard", ImVec2(0.0f, 150.0f), ImGuiChildFlags_Borders)) {
        ImGui::TextColored(kMutedGray, "Penjelasan");
        ImGui::Spacing();
        ImGui::TextWrapped("%s", result_.description.c_str());
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void AppUI::drawStatusPanel() {
    ImGui::Spacing();
    ImGui::TextColored(kSoftWhite, "%s", statusMessage_.c_str());

    const char* rightHint = "Strukdat B1  |  Esc untuk keluar";
    const float rightWidth = ImGui::CalcTextSize(rightHint).x;
    const float availRight = ImGui::GetWindowWidth() - rightWidth - 20.0f;
    if (availRight > ImGui::GetCursorPosX() + 16.0f) {
        ImGui::SameLine(availRight);
        ImGui::TextColored(kMutedGray, "%s", rightHint);
    }
}

void AppUI::drawVisualizer() {
    drawHashVisualizer();
}

void AppUI::drawHashVisualizer() {
    const std::vector<HashBucketView> buckets =
        dictionary_.bucketNodes(direction_);
    if (buckets.empty()) {
        ImGui::TextColored(kMutedGray, "Hash Map is empty.");
        return;
    }

    std::size_t totalEntries = 0;
    std::size_t nonEmptyBuckets = 0;
    std::size_t longestChain = 0;
    for (std::size_t i = 0; i < buckets.size(); ++i) {
        const std::size_t chainLength = buckets[i].keys.size();
        totalEntries += chainLength;
        if (chainLength > 0) {
            ++nonEmptyBuckets;
        }
        if (chainLength > longestChain) {
            longestChain = chainLength;
        }
    }

    const double loadFactor =
        buckets.empty() ? 0.0
                        : static_cast<double>(totalEntries) /
                              static_cast<double>(buckets.size());

    if (headingFont_ != nullptr) {
        ImGui::PushFont(headingFont_);
    }
    ImGui::TextColored(kPureWhite, "Hash Map (Separate Chaining)");
    if (headingFont_ != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SameLine(0.0f, 12.0f);
    char countText[64];
    std::snprintf(countText, sizeof(countText), "%d entry / %d bucket",
                  static_cast<int>(totalEntries),
                  static_cast<int>(buckets.size()));
    drawBadge(countText,
              ImVec4(0.76f, 0.14f, 0.21f, 0.22f),
              ImVec4(0.88f, 0.22f, 0.29f, 0.45f),
              kCrimsonBright, 8.0f);

    ImGui::Spacing();
    char statsText[160];
    std::snprintf(statsText, sizeof(statsText),
                  "djb2  |  load factor %.2f  |  bucket terisi %d/%d  |  rantai terpanjang %d",
                  loadFactor,
                  static_cast<int>(nonEmptyBuckets),
                  static_cast<int>(buckets.size()),
                  static_cast<int>(longestChain));
    ImGui::TextColored(kMutedGray, "%s", statsText);
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.04f, 0.02f, 0.03f, 0.88f));
    float childHeight = ImGui::GetContentRegionAvail().y - 6.0f;
    if (childHeight < 240.0f) {
        childHeight = 240.0f;
    }

    if (ImGui::BeginChild("hashCanvas", ImVec2(0.0f, childHeight),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar)) {
        ImGui::TextColored(kMutedGray,
                           "Bucket kosong tidak ditampilkan. Emas = hasil pencarian.");
        ImGui::Spacing();

        for (std::size_t i = 0; i < buckets.size(); ++i) {
            if (buckets[i].keys.empty()) {
                continue;
            }

            ImGui::PushStyleColor(ImGuiCol_Text, kMutedGray);
            ImGui::Text("[%03d]", static_cast<int>(buckets[i].index));
            ImGui::PopStyleColor();
            ImGui::SameLine(0.0f, 8.0f);

            for (std::size_t k = 0; k < buckets[i].keys.size(); ++k) {
                const std::string& key = buckets[i].keys[k];
                const bool isMatched = hasSearched_ && result_.found &&
                                       (key == result_.query);
                if (isMatched) {
                    ImGui::PushStyleColor(ImGuiCol_Text, kAmberGold);
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, kSoftWhite);
                }
                ImGui::TextUnformatted(key.c_str());
                ImGui::PopStyleColor();

                if (k + 1 < buckets[i].keys.size()) {
                    ImGui::SameLine(0.0f, 6.0f);
                    ImGui::TextColored(kCrimson, "->");
                    ImGui::SameLine(0.0f, 6.0f);
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}
