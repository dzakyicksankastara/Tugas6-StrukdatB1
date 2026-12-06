#pragma once
#include "imgui.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

class SearchGimmickManager {
public:
    enum class Type {
        None,
        Bug,
        Cookie,
        Phishing,
        Firewall,
        Spam
    };

private:
    Type activeType = Type::None;
    float timer = 0.0f;

    // 1. State Swarm Bugs (Banyak serangga merayap memenuhi layar)
    struct BugInstance {
        ImVec2 pos;
        ImVec2 vel;
        float walkTimer;
        float scale;
        bool squashed;
    };
    std::vector<BugInstance> bugs;

    // 2. State Cookie Rain / Fullscreen Cookies
    struct CookieInstance {
        ImVec2 pos;
        float velY;
        float wobblePhase;
        float radius;
        ImU32 baseColor;
        ImU32 borderColor;
        ImU32 chipColor;
        int bites;
    };
    std::vector<CookieInstance> cookies;

    // 3. State Phishing Hooks (Banyak kail turun dari atas layar mengail huruf)
    struct FishingHook {
        float x;
        float startY;
        float targetY;
        float speed;
        float phase;
        char stolenChar;
        bool hooked;
    };
    std::vector<FishingHook> hooks;

    // 4. State Fullscreen Firewall (Api berkobar memenuhi seluruh layar)
    struct FireParticle {
        ImVec2 pos;
        ImVec2 vel;
        float life;
        float maxLife;
        float radius;
        int layer; // 0: merah dasar, 1: oranye tengah, 2: kuning terang
    };
    std::vector<FireParticle> fireParticles;

    // 5. State Fullscreen Spam Flood (Puluhan banner spam memenuhi layar)
    struct SpamBanner {
        ImVec2 pos;
        ImVec2 size;
        std::string header;
        std::string message;
        ImU32 headerColor;
        float appearDelay;
    };
    std::vector<SpamBanner> spamBanners;

    static std::string ToLower(const std::string& str) {
        std::string res = str;
        std::transform(res.begin(), res.end(), res.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return res;
    }

    void ClearAll() {
        activeType = Type::None;
        bugs.clear();
        cookies.clear();
        hooks.clear();
        fireParticles.clear();
        spamBanners.clear();
    }

public:
    void TriggerByKeyword(const std::string& rawQuery) {
        std::string key = ToLower(rawQuery);
        while (!key.empty() && std::isspace(static_cast<unsigned char>(key.front()))) key.erase(key.begin());
        while (!key.empty() && std::isspace(static_cast<unsigned char>(key.back()))) key.pop_back();

        if (key == "bug" || key == "kutu program") {
            ClearAll();
            activeType = Type::Bug;
            timer = 0.0f;
            InitBugSwarm();
        } else if (key == "cookie" || key == "kuki") {
            ClearAll();
            activeType = Type::Cookie;
            timer = 0.0f;
            InitCookieScreen();
        } else if (key == "phishing" || key == "pengelabuan") {
            ClearAll();
            activeType = Type::Phishing;
            timer = 0.0f;
            InitPhishingHooks();
        } else if (key == "firewall" || key == "tembok api") {
            ClearAll();
            activeType = Type::Firewall;
            timer = 0.0f;
        } else if (key == "spam") {
            ClearAll();
            activeType = Type::Spam;
            timer = 0.0f;
            InitSpamFlood();
        }
    }

    void UpdateAndRender() {
        if (activeType == Type::None) return;

        ImGuiIO& io = ImGui::GetIO();
        float dt = io.DeltaTime;
        timer += dt;

        switch (activeType) {
            case Type::Firewall:
                RenderFullscreenFirewall(dt);
                RenderFloatingDismissBar("FIREWALL AKTIF: Layar dilindungi tembok api!", "Padamkan Firewall");
                break;
            case Type::Bug:
                RenderBugSwarm(dt);
                RenderFloatingDismissBar("BUG SWARM: Klik serangga di layar untuk memencetnya!", "Basmi Semua Bug");
                break;
            case Type::Cookie:
                RenderCookieScreen(dt);
                RenderFloatingDismissBar("COOKIE OVERLOAD: Klik kukis mana saja untuk memakannya!", "Terima & Bersihkan Semua Cookie");
                break;
            case Type::Phishing:
                RenderPhishingHooks(dt);
                RenderFloatingDismissBar("PHISHING ALERT: Kail digital sedang memancing data Anda!", "Putuskan Semua Kail");
                break;
            case Type::Spam:
                RenderSpamFlood(dt);
                RenderFloatingDismissBar("ADWARE FLOOD: Layar dibanjiri pesan spam!", "Bersihkan Semua Spam");
                break;
            default:
                break;
        }
    }

private:
    // Bar melayang di lapisan PALING DEPAN (Foreground) agar tidak pernah tertutup api/spam/cookie
    void RenderFloatingDismissBar(const char* statusText, const char* buttonLabel) {
        ImGuiIO& io = ImGui::GetIO();
        ImVec2 disp = io.DisplaySize;
        ImDrawList* fg = ImGui::GetForegroundDrawList();
        ImFont* font = ImGui::GetFont();

        float barW = 620.0f;
        float barH = 48.0f;
        ImVec2 barMin((disp.x - barW) * 0.5f, disp.y - barH - 22.0f);
        ImVec2 barMax(barMin.x + barW, barMin.y + barH);

        // Latar bar hitam pekat dengan border merah menyala
        fg->AddRectFilled(barMin, barMax, IM_COL32(12, 6, 8, 248), 8.0f);
        fg->AddRect(barMin, barMax, IM_COL32(255, 55, 70, 255), 8.0f, 0, 2.0f);

        // Teks status putih bersih di sisi kiri bar
        fg->AddText(font, 14.0f, ImVec2(barMin.x + 16.0f, barMin.y + 16.0f),
                    IM_COL32(248, 245, 245, 255), statusText);

        // Area tombol di sisi kanan bar
        ImVec2 btnMin(barMax.x - 230.0f, barMin.y + 8.0f);
        ImVec2 btnMax(barMax.x - 12.0f, barMax.y - 8.0f);

        ImVec2 m = io.MousePos;
        bool hovered = (m.x >= btnMin.x && m.x <= btnMax.x && m.y >= btnMin.y && m.y <= btnMax.y);
        ImU32 btnCol = hovered ? IM_COL32(230, 42, 56, 255) : IM_COL32(180, 25, 38, 255);

        fg->AddRectFilled(btnMin, btnMax, btnCol, 6.0f);
        fg->AddRect(btnMin, btnMax, IM_COL32(255, 130, 140, 255), 6.0f, 0, 1.2f);

        ImVec2 txtSize = ImGui::CalcTextSize(buttonLabel);
        ImVec2 txtPos(btnMin.x + (btnMax.x - btnMin.x - txtSize.x) * 0.5f,
                      btnMin.y + (btnMax.y - btnMin.y - txtSize.y) * 0.5f);
        fg->AddText(font, 14.0f, txtPos, IM_COL32(255, 255, 255, 255), buttonLabel);

        // Klik tombol atau tekan ESC untuk langsung mematikan gimmick
        if ((hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ClearAll();
        }
    }

    // =========================================================================
    // 1. FULLSCREEN FIREWALL (Api berkobar memenuhi seluruh layar)
    // =========================================================================
    void RenderFullscreenFirewall(float dt) {
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 disp = ImGui::GetIO().DisplaySize;

        float pulse = 0.5f + 0.5f * std::sin(timer * 6.0f);
        dl->AddRectFilledMultiColor(
            ImVec2(0.0f, 0.0f),
            disp,
            IM_COL32(140, 15, 10, static_cast<int>(45 + 25 * pulse)),
            IM_COL32(140, 15, 10, static_cast<int>(45 + 25 * pulse)),
            IM_COL32(255, 65, 10, static_cast<int>(135 + 40 * pulse)),
            IM_COL32(255, 65, 10, static_cast<int>(135 + 40 * pulse))
        );

        int spawnPerFrame = 28;
        for (int i = 0; i < spawnPerFrame; ++i) {
            FireParticle fp;
            fp.pos = ImVec2(static_cast<float>(std::rand() % static_cast<int>(std::max(1.0f, disp.x))),
                            disp.y + 15.0f);
            float speedScale = 0.7f + static_cast<float>(std::rand() % 80) / 100.0f;
            fp.vel = ImVec2((static_cast<float>(std::rand() % 80) - 40.0f),
                            -(disp.y * 0.65f) * speedScale);
            fp.maxLife = 1.35f + static_cast<float>(std::rand() % 65) / 100.0f;
            fp.life = fp.maxLife;
            fp.radius = 24.0f + static_cast<float>(std::rand() % 34);
            fp.layer = std::rand() % 3;
            fireParticles.push_back(fp);
        }

        for (size_t i = 0; i < fireParticles.size();) {
            auto& p = fireParticles[i];
            p.life -= dt;
            if (p.life <= 0.0f || p.pos.y < -60.0f) {
                fireParticles.erase(fireParticles.begin() + i);
            } else {
                p.pos.x += (p.vel.x + std::sin(timer * 8.0f + p.pos.y * 0.02f) * 35.0f) * dt;
                p.pos.y += p.vel.y * dt;

                float ratio = p.life / p.maxLife;
                int alpha = static_cast<int>(195 * ratio);
                ImU32 col;
                if (p.layer == 0) {
                    col = IM_COL32(235, 35, 15, alpha);
                } else if (p.layer == 1) {
                    col = IM_COL32(255, 115, 15, alpha);
                } else {
                    col = IM_COL32(255, 210, 55, static_cast<int>(alpha * 0.85f));
                }

                float r = p.radius * (0.4f + 0.6f * ratio);
                dl->AddCircleFilled(p.pos, r, col, 16);
                dl->AddTriangleFilled(
                    ImVec2(p.pos.x - r * 0.85f, p.pos.y),
                    ImVec2(p.pos.x + r * 0.85f, p.pos.y),
                    ImVec2(p.pos.x + std::sin(timer * 12.0f + i) * 12.0f, p.pos.y - r * 2.1f),
                    col
                );
                ++i;
            }
        }
    }

    // =========================================================================
    // 2. FULLSCREEN BUG SWARM (14 serangga merayap di seluruh layar & bisa dipencet)
    // =========================================================================
    void InitBugSwarm() {
        ImVec2 disp = ImGui::GetIO().DisplaySize;
        if (disp.x < 400.0f) disp = ImVec2(1024.0f, 768.0f);

        for (int i = 0; i < 14; ++i) {
            BugInstance b;
            b.pos = ImVec2(40.0f + static_cast<float>(std::rand() % static_cast<int>(disp.x - 80.0f)),
                           40.0f + static_cast<float>(std::rand() % static_cast<int>(disp.y - 80.0f)));
            float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.0f;
            float speed = 110.0f + static_cast<float>(std::rand() % 110);
            b.vel = ImVec2(std::cos(angle) * speed, std::sin(angle) * speed);
            b.walkTimer = static_cast<float>(std::rand() % 10);
            b.scale = 1.15f + static_cast<float>(std::rand() % 45) / 100.0f;
            b.squashed = false;
            bugs.push_back(b);
        }
    }

    void RenderBugSwarm(float dt) {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 m = io.MousePos;
        bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

        for (auto& b : bugs) {
            if (!b.squashed) {
                b.walkTimer += dt * 18.0f;
                float angle = std::atan2(b.vel.y, b.vel.x);
                float wiggle = std::sin(b.walkTimer * 0.4f) * 0.28f;
                float speed = std::sqrt(b.vel.x * b.vel.x + b.vel.y * b.vel.y);

                b.pos.x += std::cos(angle + wiggle) * speed * dt;
                b.pos.y += std::sin(angle + wiggle) * speed * dt;

                if (b.pos.x < 25.0f || b.pos.x > io.DisplaySize.x - 25.0f) b.vel.x = -b.vel.x;
                if (b.pos.y < 25.0f || b.pos.y > io.DisplaySize.y - 25.0f) b.vel.y = -b.vel.y;

                float distSq = (m.x - b.pos.x) * (m.x - b.pos.x) + (m.y - b.pos.y) * (m.y - b.pos.y);
                if (clicked && distSq <= (26.0f * b.scale) * (26.0f * b.scale)) {
                    b.squashed = true;
                }
            }

            float heading = std::atan2(b.vel.y, b.vel.x);
            float cosA = std::cos(heading);
            float sinA = std::sin(heading);

            auto Tr = [&](float lx, float ly) -> ImVec2 {
                return ImVec2(b.pos.x + (lx * cosA - ly * sinA) * b.scale,
                              b.pos.y + (lx * sinA + ly * cosA) * b.scale);
            };

            if (b.squashed) {
                ImU32 splatCol = IM_COL32(85, 175, 50, 230);
                ImU32 deadCol = IM_COL32(30, 20, 18, 255);
                dl->AddCircleFilled(Tr(0.0f, 0.0f), 12.0f * b.scale, splatCol);
                dl->AddCircleFilled(Tr(8.0f, -5.0f), 6.0f * b.scale, splatCol);
                dl->AddCircleFilled(Tr(-7.0f, 6.0f), 7.0f * b.scale, splatCol);
                dl->AddLine(Tr(0, 0), Tr(11, 12), deadCol, 1.5f);
                dl->AddLine(Tr(0, 0), Tr(-10, -11), deadCol, 1.5f);
                dl->AddLine(Tr(2, 2), Tr(-11, 9), deadCol, 1.5f);
                dl->AddCircleFilled(Tr(0.0f, 0.0f), 6.0f * b.scale, deadCol);
            } else {
                ImU32 legCol = IM_COL32(20, 15, 15, 255);
                ImU32 shellCol = IM_COL32(195, 35, 45, 255);
                ImU32 headCol = IM_COL32(30, 20, 22, 255);

                float legX[3] = {4.0f, -1.0f, -6.0f};
                for (int i = 0; i < 3; ++i) {
                    float phase = (i % 2 == 0) ? 0.0f : 3.14159f;
                    float swing = std::sin(b.walkTimer + phase) * 3.5f;
                    dl->AddLine(Tr(legX[i], -3.0f), Tr(legX[i] + swing, -14.0f), legCol, 1.6f);
                    dl->AddLine(Tr(legX[i], 3.0f), Tr(legX[i] - swing, 14.0f), legCol, 1.6f);
                }
                dl->AddLine(Tr(9.0f, -2.0f), Tr(16.0f, -6.0f), legCol, 1.3f);
                dl->AddLine(Tr(9.0f, 2.0f), Tr(16.0f, 6.0f), legCol, 1.3f);
                dl->AddCircleFilled(Tr(-3.0f, 0.0f), 7.5f * b.scale, shellCol);
                dl->AddLine(Tr(-10.0f, 0.0f), Tr(3.0f, 0.0f), legCol, 1.2f);
                dl->AddCircleFilled(Tr(5.0f, 0.0f), 4.5f * b.scale, headCol);
                dl->AddCircleFilled(Tr(9.5f, 0.0f), 3.0f * b.scale, headCol);
            }
        }
    }

    // =========================================================================
    // 3. FULLSCREEN COOKIE RAIN & INTERACTIVE BITES (Puluhan kukis aneka rasa)
    // =========================================================================
    void InitCookieScreen() {
        ImVec2 disp = ImGui::GetIO().DisplaySize;
        if (disp.x < 400.0f) disp = ImVec2(1024.0f, 768.0f);

        struct Flavor {
            ImU32 base;
            ImU32 border;
            ImU32 chip;
        };
        Flavor flavors[] = {
            {IM_COL32(198, 134, 66, 255), IM_COL32(130, 82, 35, 255), IM_COL32(60, 32, 16, 255)},
            {IM_COL32(175, 30, 45, 255), IM_COL32(110, 15, 25, 255), IM_COL32(245, 235, 235, 255)},
            {IM_COL32(115, 158, 72, 255), IM_COL32(68, 98, 40, 255), IM_COL32(235, 240, 220, 255)},
            {IM_COL32(72, 44, 32, 255), IM_COL32(42, 24, 16, 255), IM_COL32(25, 14, 10, 255)},
            {IM_COL32(215, 105, 128, 255), IM_COL32(150, 58, 78, 255), IM_COL32(255, 225, 232, 255)},
            {IM_COL32(224, 178, 78, 255), IM_COL32(158, 118, 38, 255), IM_COL32(120, 75, 25, 255)}
        };

        for (int i = 0; i < 24; ++i) {
            CookieInstance c;
            c.pos = ImVec2(50.0f + static_cast<float>(std::rand() % static_cast<int>(disp.x - 100.0f)),
                           -static_cast<float>(std::rand() % static_cast<int>(disp.y)));
            c.velY = 45.0f + static_cast<float>(std::rand() % 65);
            c.wobblePhase = static_cast<float>(std::rand() % 10);
            c.radius = 34.0f + static_cast<float>(std::rand() % 18);
            const auto& fl = flavors[i % 6];
            c.baseColor = fl.base;
            c.borderColor = fl.border;
            c.chipColor = fl.chip;
            c.bites = 0;
            cookies.push_back(c);
        }
    }

    void RenderCookieScreen(float dt) {
        ImGuiIO& io = ImGui::GetIO();
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImVec2 m = io.MousePos;
        bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

        for (auto& c : cookies) {
            if (c.bites >= 5) continue;

            c.pos.y += c.velY * dt;
            c.pos.x += std::sin(timer * 2.2f + c.wobblePhase) * 22.0f * dt;
            if (c.pos.y - c.radius > io.DisplaySize.y) {
                c.pos.y = -c.radius;
            }

            float distSq = (m.x - c.pos.x) * (m.x - c.pos.x) + (m.y - c.pos.y) * (m.y - c.pos.y);
            if (clicked && distSq <= c.radius * c.radius) {
                c.bites++;
                if (c.bites >= 5) continue;
            }

            dl->AddCircleFilled(c.pos, c.radius, c.baseColor, 32);
            dl->AddCircle(c.pos, c.radius, c.borderColor, 32, 2.5f);

            float s = c.radius / 48.0f;
            ImVec2 chips[] = {{-18 * s, -15 * s}, {15 * s, -20 * s}, {-5 * s, 5 * s},
                              {22 * s, 12 * s}, {-20 * s, 20 * s}, {5 * s, -30 * s}};
            for (const auto& ch : chips) {
                dl->AddCircleFilled(ImVec2(c.pos.x + ch.x, c.pos.y + ch.y), 4.8f * s, c.chipColor);
            }

            ImU32 biteCol = IM_COL32(12, 8, 10, 245);
            ImVec2 biteOffsets[] = {{36 * s, -20 * s}, {40 * s, 16 * s}, {8 * s, 38 * s},
                                    {-30 * s, 28 * s}, {-36 * s, -14 * s}};
            for (int b = 0; b < c.bites; ++b) {
                dl->AddCircleFilled(ImVec2(c.pos.x + biteOffsets[b].x, c.pos.y + biteOffsets[b].y),
                                    24.0f * s, biteCol, 24);
            }
        }
    }

    // =========================================================================
    // 4. FULLSCREEN PHISHING HOOKS (Kail pancing turun dari atas mengail teks)
    // =========================================================================
    void InitPhishingHooks() {
        ImVec2 disp = ImGui::GetIO().DisplaySize;
        if (disp.x < 400.0f) disp = ImVec2(1024.0f, 768.0f);

        const char* chars = "PHISHING_DATA_01";
        int count = 14;
        float spacing = (disp.x - 140.0f) / static_cast<float>(count);

        for (int i = 0; i < count; ++i) {
            FishingHook h;
            h.x = 70.0f + i * spacing + static_cast<float>(std::rand() % 25);
            h.startY = -20.0f;
            h.targetY = 180.0f + static_cast<float>(std::rand() % static_cast<int>(std::max(100.0f, disp.y - 320.0f)));
            h.speed = 1.1f + static_cast<float>(std::rand() % 60) / 100.0f;
            h.phase = static_cast<float>(i) * 0.35f;
            h.stolenChar = chars[i % 16];
            h.hooked = false;
            hooks.push_back(h);
        }
    }

    void RenderPhishingHooks(float dt) {
        (void)dt;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImFont* font = ImGui::GetFont();

        for (auto& h : hooks) {
            float localTime = std::max(0.0f, timer - h.phase * 0.35f);
            float cycle = std::fmod(localTime * h.speed, 3.2f);
            float tipY = 0.0f;

            if (cycle < 1.2f) {
                float t = cycle / 1.2f;
                tipY = h.targetY * t;
                h.hooked = false;
            } else if (cycle < 2.6f) {
                float t = (cycle - 1.2f) / 1.4f;
                tipY = h.targetY * (1.0f - t);
                h.hooked = true;
            } else {
                tipY = -10.0f;
                h.hooked = false;
            }

            if (tipY <= 0.0f) continue;

            dl->AddLine(ImVec2(h.x, 0.0f), ImVec2(h.x, tipY), IM_COL32(215, 225, 235, 220), 2.0f);

            dl->AddCircle(ImVec2(h.x, tipY + 4.0f), 4.0f, IM_COL32(200, 210, 220, 255), 12, 1.8f);
            dl->AddBezierCubic(
                ImVec2(h.x, tipY + 8.0f),
                ImVec2(h.x + 16.0f, tipY + 32.0f),
                ImVec2(h.x - 18.0f, tipY + 34.0f),
                ImVec2(h.x - 12.0f, tipY + 14.0f),
                IM_COL32(210, 220, 230, 255), 2.6f
            );

            if (h.hooked) {
                char txt[2] = {h.stolenChar, '\0'};
                dl->AddText(font, 26.0f, ImVec2(h.x - 8.0f, tipY + 14.0f), IM_COL32(255, 65, 75, 255), txt);
            }
        }
    }

    // =========================================================================
    // 5. FULLSCREEN SPAM FLOOD (Puluhan banner spam memenuhi seluruh layar)
    // =========================================================================
    void InitSpamFlood() {
        ImVec2 disp = ImGui::GetIO().DisplaySize;
        if (disp.x < 400.0f) disp = ImVec2(1024.0f, 768.0f);

        const char* headers[] = {
            "[!] PERINGATAN VIRUS TERDETEKSI",
            "[$$$] SELAMAT! ANDA MENANG 1 MILIAR",
            "[URGENT] RAM ANDA PENUH 99.9%",
            "[PROMO] KUOTA GRATIS 500GB HARI INI",
            "[SYSTEM] KLIK UNTUK PERBAIKI ERROR 404",
            "[ALERT] IP ANDA SEDANG DILACAK!"
        };
        const char* msgs[] = {
            "Segera klik sebelum sistem terkunci otomatis dalam 5 detik!",
            "Anda terpilih sebagai pengunjung ke-1.000.000 kamus ini!",
            "Unduh aplikasi pembersih super cepat sekarang juga!",
            "Penawaran eksklusif khusus mahasiswa Informatika!",
            "Jangan abaikan pesan penting ini! Klaim hadiah Anda!"
        };

        for (int i = 0; i < 26; ++i) {
            SpamBanner sb;
            sb.size = ImVec2(310.0f, 92.0f);
            float maxX = std::max(20.0f, disp.x - sb.size.x - 20.0f);
            float maxY = std::max(20.0f, disp.y - sb.size.y - 75.0f);
            sb.pos = ImVec2(15.0f + static_cast<float>(std::rand() % static_cast<int>(maxX)),
                            15.0f + static_cast<float>(std::rand() % static_cast<int>(maxY)));
            sb.header = headers[i % 6];
            sb.message = msgs[i % 5];
            sb.headerColor = (i % 2 == 0) ? IM_COL32(210, 25, 38, 255) : IM_COL32(165, 18, 28, 255);
            sb.appearDelay = static_cast<float>(i) * 0.045f;
            spamBanners.push_back(sb);
        }
    }

    void RenderSpamFlood(float dt) {
        (void)dt;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        ImFont* font = ImGui::GetFont();

        for (const auto& sb : spamBanners) {
            if (timer < sb.appearDelay) continue;

            ImVec2 pMin = sb.pos;
            ImVec2 pMax(sb.pos.x + sb.size.x, sb.pos.y + sb.size.y);

            dl->AddRectFilled(ImVec2(pMin.x + 4.0f, pMin.y + 4.0f), ImVec2(pMax.x + 4.0f, pMax.y + 4.0f),
                              IM_COL32(0, 0, 0, 160), 6.0f);
            dl->AddRectFilled(pMin, pMax, IM_COL32(22, 14, 16, 248), 6.0f);
            dl->AddRectFilled(pMin, ImVec2(pMax.x, pMin.y + 26.0f), sb.headerColor, 6.0f, ImDrawFlags_RoundCornersTop);
            dl->AddRect(pMin, pMax, IM_COL32(255, 70, 85, 255), 6.0f, 0, 1.5f);

            dl->AddText(font, 14.0f, ImVec2(pMin.x + 10.0f, pMin.y + 6.0f),
                        IM_COL32(255, 255, 255, 255), sb.header.c_str());
            dl->AddText(font, 13.0f, ImVec2(pMin.x + 10.0f, pMin.y + 36.0f),
                        IM_COL32(235, 225, 225, 255), sb.message.c_str(), nullptr, sb.size.x - 20.0f);
        }
    }
};