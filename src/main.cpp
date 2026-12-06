#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <SDL.h>
#include "../libs/imgui/imgui.h"
#include "../libs/imgui/imgui_impl_sdl2.h"
#include "../libs/imgui/imgui_impl_sdlrenderer2.h"

#include "AppUI.hpp"
#include "HashDictionary.hpp"
#include "ThemeHelper.hpp"

namespace {

// Cari file data dari beberapa lokasi umum (build dir, project root, parent).
// SDL_GetBasePath mengembalikan folder executable beserta separator akhir.
std::string findDataPath() {
    std::vector<std::string> candidates;

    char* basePath = SDL_GetBasePath();
    if (basePath != nullptr) {
        candidates.push_back(std::string(basePath) + "data/dictionary.csv");
        SDL_free(basePath);
    }
    candidates.push_back("data/dictionary.csv");
    candidates.push_back("../data/dictionary.csv");

    for (std::size_t i = 0; i < candidates.size(); ++i) {
        std::ifstream probe(candidates[i].c_str());
        if (probe.good()) {
            return candidates[i];
        }
    }

    return candidates.empty() ? std::string("data/dictionary.csv")
                              : candidates[0];
}

std::string findFontPath(const std::vector<const char*>& candidates) {
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        std::ifstream probe(candidates[i]);
        if (probe.good()) {
            return candidates[i];
        }
    }
    return "";
}

}  // namespace

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    // 1. Inisialisasi SDL (dipertahankan dari template repository).
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0) {
        std::cerr << "Error SDL_Init: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_WindowFlags windowFlags = static_cast<SDL_WindowFlags>(
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Window* window = SDL_CreateWindow(
        "The Programmer's Nightmare - Kamus Hash (Strukdat B1)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 800, windowFlags);
    if (!window) {
        std::cerr << "Error SDL_CreateWindow: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Error SDL_CreateRenderer: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    // 2. Inisialisasi Dear ImGui dengan tema Red-Black Tree & font yang lebih besar.
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    const std::string regularFontPath = findFontPath({
        "/usr/share/fonts/noto/NotoSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "C:/Windows/Fonts/segoeui.ttf"
    });
    const std::string boldFontPath = findFontPath({
        "/usr/share/fonts/noto/NotoSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "C:/Windows/Fonts/segoeuib.ttf"
    });

    ImFont* bodyFont = nullptr;
    ImFont* titleFont = nullptr;
    ImFont* headingFont = nullptr;

    if (!regularFontPath.empty()) {
        bodyFont = io.Fonts->AddFontFromFileTTF(regularFontPath.c_str(), 18.0f);
    }
    if (bodyFont == nullptr) {
        bodyFont = io.Fonts->AddFontDefault();
        io.FontGlobalScale = 1.35f;
    }

    const std::string& displayFontPath =
        !boldFontPath.empty() ? boldFontPath : regularFontPath;
    if (!displayFontPath.empty()) {
        titleFont = io.Fonts->AddFontFromFileTTF(displayFontPath.c_str(), 26.0f);
        headingFont = io.Fonts->AddFontFromFileTTF(displayFontPath.c_str(), 20.0f);
    }
    if (titleFont == nullptr) {
        titleFont = bodyFont;
    }
    if (headingFont == nullptr) {
        headingFont = bodyFont;
    }

    ThemeHelper::applyRedBlackTheme();

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    // 3. Backend kamus: Hashmap sesuai materi "9 Hashmap.pdf".
    {
        HashDictionary dictionary;
        std::string loadMessage;
        const std::string dataPath = findDataPath();
        if (!dictionary.load(dataPath, loadMessage)) {
            std::cerr << "Dictionary warning: " << loadMessage << std::endl;
            loadMessage = "DATA ERROR - " + loadMessage;
        }

        AppUI ui(dictionary, window, renderer, loadMessage, titleFont, headingFont);

        // 4. Main loop (struktur dipertahankan dari template).
        bool done = false;
        while (!done) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                ImGui_ImplSDL2_ProcessEvent(&event);
                if (event.type == SDL_QUIT) {
                    done = true;
                }
                if (event.type == SDL_WINDOWEVENT &&
                    event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    event.window.windowID == SDL_GetWindowID(window)) {
                    done = true;
                }
                if (event.type == SDL_KEYDOWN &&
                    event.key.keysym.sym == SDLK_ESCAPE &&
                    !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
                    done = true;
                }
            }

            ImGui_ImplSDLRenderer2_NewFrame();
            ImGui_ImplSDL2_NewFrame();
            ImGui::NewFrame();

            // Seluruh UI dan logika ada di AppUI (terhubung ke Dictionary).
            ui.render();

            ImGui::Render();
            SDL_SetRenderDrawColor(renderer, 10, 5, 7, 255);
            SDL_RenderClear(renderer);
            ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
            SDL_RenderPresent(renderer);
        }
    }

    // 5. Cleanup (dipertahankan dari template).
    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
