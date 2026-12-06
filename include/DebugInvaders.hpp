#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "imgui.h"

/**
 * Mini-game rahasia "Debug Invaders" (Fighter Jet & Buff Edition).
 * Dipicu saat pengguna mengetik kata kunci seperti "invaders", "debug invaders",
 * "shooter", atau "game" pada pencarian.
 */
class DebugInvadersGame {
public:
    DebugInvadersGame()
        : active_(false),
          openRequested_(false),
          gameOver_(false),
          score_(0),
          highScore_(0),
          wave_(1),
          lives_(3),
          playerX_(0.5f),
          shootCooldown_(0.0f),
          invulnTimer_(0.0f),
          hitFlashTimer_(0.0f),
          activeBuff_(BuffType::None),
          buffTimer_(0.0f),
          enemyDir_(1.0f),
          enemyFireTimer_(1.0f),
          animTimer_(0.0f) {}

    bool isActive() const { return active_; }

    void start() {
        active_ = true;
        openRequested_ = true;
        resetGame();
    }

    void close() {
        active_ = false;
        openRequested_ = false;
    }

    void updateAndRender() {
        if (!active_) {
            return;
        }

        if (openRequested_) {
            ImGui::OpenPopup("DEBUG INVADERS");
            openRequested_ = false;
        }

        const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
        ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(800.0f, 600.0f), ImGuiCond_Appearing);

        bool modalOpen = true;
        if (ImGui::BeginPopupModal("DEBUG INVADERS",
                                   &modalOpen,
                                   ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoNavInputs |
                                       ImGuiWindowFlags_NoScrollbar)) {
            const float dt = std::min(ImGui::GetIO().DeltaTime, 0.05f);
            animTimer_ += dt;

            drawHud();
            ImGui::Spacing();

            const float availW = ImGui::GetContentRegionAvail().x;
            const ImVec2 arenaSize(availW, 448.0f);
            const ImVec2 arenaOrigin = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##invaders_arena", arenaSize);
            const bool arenaHovered = ImGui::IsItemHovered();

            if (!gameOver_) {
                updateSimulation(dt, arenaSize, arenaHovered);
            } else {
                updateEffectsOnly(dt);
                if (ImGui::IsKeyPressed(ImGuiKey_R)) {
                    resetGame();
                }
            }

            renderArena(arenaOrigin, arenaSize);

            ImGui::Spacing();
            drawFooterControls();

            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                ImGui::CloseCurrentPopup();
                close();
            }

            ImGui::EndPopup();
        }

        if (!modalOpen) {
            close();
        }
    }

private:
    static constexpr int kMaxLives = 5;

    enum class EnemyKind {
        ErrorBug,   // Row 3: Mini drone/jet ERR
        LeakBug,    // Rows 1-2: Mini interceptor LEAK
        SegfaultBug // Row 0: Mini commander jet SEG
    };

    enum class BuffType {
        None,
        RapidFire, // Cyan orbs + bolt icon: tembakan lebih cepat
        Explosive, // Orange-red orbs + burst icon: peluru meledak & melukai musuh sekitar
        SpreadShot // Magenta orbs + fan icon: tembakan menyebar
    };

    enum class OrbKind {
        RapidFire,
        Explosive,
        SpreadShot,
        HealLife // Green orb + white '+' icon: menambah 1 nyawa
    };

    struct Bullet {
        float x;
        float y;
        float vx;
        float vy;
        float radius;
        float life;
        BuffType style;
        bool fromPlayer;
        ImU32 color;
    };

    struct BuffOrb {
        float x;
        float y;
        float vy;
        float radius;
        OrbKind kind;
    };

    struct BlastWave {
        float x;
        float y;
        float radius;
        float maxRadius;
        float life;
        float maxLife;
        ImU32 color;
    };

    struct Enemy {
        float x;
        float y;
        int row;
        int hp;
        float hitFlash;
        EnemyKind kind;
        bool alive;
    };

    struct Particle {
        float x;
        float y;
        float vx;
        float vy;
        float life;
        float maxLife;
        float size;
        ImU32 color;
    };

    bool active_;
    bool openRequested_;
    bool gameOver_;
    int score_;
    int highScore_;
    int wave_;
    int lives_;
    float playerX_;       // Normalized [0.06 .. 0.94] of arena width
    float shootCooldown_;
    float invulnTimer_;
    float hitFlashTimer_;
    BuffType activeBuff_;
    float buffTimer_;
    float enemyDir_;
    float enemyFireTimer_;
    float animTimer_;

    std::vector<Enemy> enemies_;
    std::vector<Bullet> bullets_;
    std::vector<BuffOrb> orbs_;
    std::vector<BlastWave> blasts_;
    std::vector<Particle> particles_;

    static const char* buffLabel(BuffType b) {
        switch (b) {
            case BuffType::RapidFire:  return "RAPID FIRE";
            case BuffType::Explosive:  return "EXPLOSIVE";
            case BuffType::SpreadShot: return "SPREAD SHOT";
            default:                   return "STANDARD";
        }
    }

    static ImVec4 buffHudColor(BuffType b) {
        switch (b) {
            case BuffType::RapidFire:  return ImVec4(0.24f, 0.92f, 1.00f, 1.00f);
            case BuffType::Explosive:  return ImVec4(1.00f, 0.48f, 0.22f, 1.00f);
            case BuffType::SpreadShot: return ImVec4(0.95f, 0.36f, 0.95f, 1.00f);
            default:                   return ImVec4(0.84f, 0.81f, 0.82f, 1.00f);
        }
    }

    static ImU32 orbColor(OrbKind k) {
        switch (k) {
            case OrbKind::RapidFire:  return IM_COL32(35, 195, 235, 255);
            case OrbKind::Explosive:  return IM_COL32(235, 95, 35, 255);
            case OrbKind::SpreadShot: return IM_COL32(215, 65, 225, 255);
            case OrbKind::HealLife:   return IM_COL32(45, 205, 95, 255);
        }
        return IM_COL32(255, 255, 255, 255);
    }

    void resetGame() {
        gameOver_ = false;
        score_ = 0;
        wave_ = 1;
        lives_ = 3;
        playerX_ = 0.5f;
        shootCooldown_ = 0.0f;
        invulnTimer_ = 0.0f;
        hitFlashTimer_ = 0.0f;
        activeBuff_ = BuffType::None;
        buffTimer_ = 0.0f;
        bullets_.clear();
        orbs_.clear();
        blasts_.clear();
        particles_.clear();
        spawnWave(wave_);
    }

    void spawnWave(int wave) {
        enemies_.clear();
        bullets_.clear();
        enemyDir_ = 1.0f;
        enemyFireTimer_ = std::max(0.42f, 1.25f - static_cast<float>(wave - 1) * 0.11f);

        const int rows = 4;
        const int cols = 8;
        const float startX = 110.0f;
        const float spacingX = 74.0f;
        const float startY = 48.0f;
        const float spacingY = 42.0f;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                Enemy e;
                e.x = startX + static_cast<float>(c) * spacingX;
                e.y = startY + static_cast<float>(r) * spacingY;
                e.row = r;
                e.alive = true;
                e.hitFlash = 0.0f;
                if (r == 0) {
                    e.kind = EnemyKind::SegfaultBug;
                    e.hp = (wave >= 2) ? 2 : 1;
                } else if (r <= 2) {
                    e.kind = EnemyKind::LeakBug;
                    e.hp = 1;
                } else {
                    e.kind = EnemyKind::ErrorBug;
                    e.hp = 1;
                }
                enemies_.push_back(e);
            }
        }
    }

    void spawnExplosion(float x, float y, ImU32 color, int count = 14) {
        for (int i = 0; i < count; ++i) {
            const float angle = static_cast<float>(std::rand() % 360) * 3.14159f / 180.0f;
            const float speed = 55.0f + static_cast<float>(std::rand() % 145);
            Particle p;
            p.x = x;
            p.y = y;
            p.vx = std::cos(angle) * speed;
            p.vy = std::sin(angle) * speed;
            p.maxLife = 0.25f + static_cast<float>(std::rand() % 28) / 100.0f;
            p.life = p.maxLife;
            p.size = 2.5f + static_cast<float>(std::rand() % 3);
            p.color = color;
            particles_.push_back(p);
        }
    }

    void maybeDropOrb(float x, float y, EnemyKind kind) {
        const int roll = std::rand() % 100;
        const int dropChance = (kind == EnemyKind::SegfaultBug) ? 48 : 26;
        if (roll >= dropChance) {
            return;
        }

        // Bobot orb: RapidFire, Explosive, SpreadShot, dan HealLife
        const int pick = std::rand() % 100;
        OrbKind rolledKind = OrbKind::RapidFire;
        if (pick < 28) {
            rolledKind = OrbKind::RapidFire;
        } else if (pick < 56) {
            rolledKind = OrbKind::Explosive;
        } else if (pick < 82) {
            rolledKind = OrbKind::SpreadShot;
        } else {
            rolledKind = OrbKind::HealLife;
        }

        BuffOrb orb;
        orb.x = x;
        orb.y = y;
        orb.vy = 92.0f;
        orb.radius = 11.5f;
        orb.kind = rolledKind;
        orbs_.push_back(orb);
    }

    void damageEnemy(std::size_t idx, int dmg) {
        if (idx >= enemies_.size() || !enemies_[idx].alive) {
            return;
        }
        enemies_[idx].hp -= dmg;
        enemies_[idx].hitFlash = 0.12f;

        if (enemies_[idx].hp <= 0) {
            enemies_[idx].alive = false;
            const int pts = (enemies_[idx].kind == EnemyKind::SegfaultBug) ? 30
                          : (enemies_[idx].kind == EnemyKind::LeakBug ? 20 : 10);
            score_ += pts;
            if (score_ > highScore_) {
                highScore_ = score_;
            }
            const ImU32 spark = (enemies_[idx].kind == EnemyKind::SegfaultBug)
                                    ? IM_COL32(255, 70, 92, 255)
                                    : (enemies_[idx].kind == EnemyKind::LeakBug
                                           ? IM_COL32(255, 110, 155, 255)
                                           : IM_COL32(255, 185, 65, 255));
            spawnExplosion(enemies_[idx].x, enemies_[idx].y, spark, 15);
            maybeDropOrb(enemies_[idx].x, enemies_[idx].y, enemies_[idx].kind);
        }
    }

    void triggerBulletExplosion(float bx, float by, std::size_t primaryIdx) {
        const float blastRadius = 66.0f;
        BlastWave wave;
        wave.x = bx;
        wave.y = by;
        wave.radius = 8.0f;
        wave.maxRadius = blastRadius;
        wave.maxLife = 0.24f;
        wave.life = wave.maxLife;
        wave.color = IM_COL32(255, 130, 55, 230);
        blasts_.push_back(wave);
        spawnExplosion(bx, by, IM_COL32(255, 145, 55, 255), 14);

        for (std::size_t e = 0; e < enemies_.size(); ++e) {
            if (!enemies_[e].alive) {
                continue;
            }
            const float dx = enemies_[e].x - bx;
            const float dy = enemies_[e].y - by;
            if ((dx * dx + dy * dy) <= (blastRadius * blastRadius)) {
                damageEnemy(e, (e == primaryIdx) ? 1 : 1);
            }
        }
    }

    void spawnPlayerShot(float px, float py) {
        if (activeBuff_ == BuffType::RapidFire) {
            Bullet b;
            b.x = px;
            b.y = py - 18.0f;
            b.vx = 0.0f;
            b.vy = -560.0f;
            b.radius = 5.0f;
            b.life = 1.4f;
            b.style = BuffType::RapidFire;
            b.fromPlayer = true;
            b.color = IM_COL32(65, 240, 255, 255);
            bullets_.push_back(b);
            shootCooldown_ = 0.085f;
        } else if (activeBuff_ == BuffType::Explosive) {
            Bullet b;
            b.x = px;
            b.y = py - 18.0f;
            b.vx = 0.0f;
            b.vy = -510.0f;
            b.radius = 6.0f;
            b.life = 1.5f;
            b.style = BuffType::Explosive;
            b.fromPlayer = true;
            b.color = IM_COL32(255, 125, 45, 255);
            bullets_.push_back(b);
            shootCooldown_ = 0.22f;
        } else if (activeBuff_ == BuffType::SpreadShot) {
            const float angles[3] = {-1.5708f - 0.22f, -1.5708f, -1.5708f + 0.22f};
            for (int k = 0; k < 3; ++k) {
                Bullet b;
                b.x = px + static_cast<float>(k - 1) * 7.0f;
                b.y = py - 16.0f;
                b.vx = std::cos(angles[k]) * 520.0f;
                b.vy = std::sin(angles[k]) * 520.0f;
                b.radius = 5.0f;
                b.life = 1.35f;
                b.style = BuffType::SpreadShot;
                b.fromPlayer = true;
                b.color = IM_COL32(245, 90, 245, 255);
                bullets_.push_back(b);
            }
            shootCooldown_ = 0.19f;
        } else {
            Bullet b;
            b.x = px;
            b.y = py - 18.0f;
            b.vx = 0.0f;
            b.vy = -520.0f;
            b.radius = 4.0f;
            b.life = 1.35f;
            b.style = BuffType::None;
            b.fromPlayer = true;
            b.color = IM_COL32(255, 210, 90, 255);
            bullets_.push_back(b);
            shootCooldown_ = 0.16f;
        }
    }

    void spawnEnemyBullet(float x, float y, float angleRad, float speed, ImU32 color) {
        Bullet eb;
        eb.x = x;
        eb.y = y;
        eb.vx = std::cos(angleRad) * speed;
        eb.vy = std::sin(angleRad) * speed;
        eb.radius = 5.5f;
        eb.life = 4.0f;
        eb.style = BuffType::None;
        eb.fromPlayer = false;
        eb.color = color;
        bullets_.push_back(eb);
    }

    void updateEffectsOnly(float dt) {
        for (std::size_t i = 0; i < particles_.size();) {
            particles_[i].life -= dt;
            if (particles_[i].life <= 0.0f) {
                particles_.erase(particles_.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                particles_[i].x += particles_[i].vx * dt;
                particles_[i].y += particles_[i].vy * dt;
                particles_[i].vx *= 0.96f;
                particles_[i].vy *= 0.96f;
                ++i;
            }
        }

        for (std::size_t i = 0; i < blasts_.size();) {
            blasts_[i].life -= dt;
            if (blasts_[i].life <= 0.0f) {
                blasts_.erase(blasts_.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                const float prog = 1.0f - (blasts_[i].life / blasts_[i].maxLife);
                blasts_[i].radius = 8.0f + (blasts_[i].maxRadius - 8.0f) * prog;
                ++i;
            }
        }
    }

    void updateSimulation(float dt, const ImVec2& arenaSize, bool arenaHovered) {
        if (shootCooldown_ > 0.0f) {
            shootCooldown_ -= dt;
        }
        if (invulnTimer_ > 0.0f) {
            invulnTimer_ -= dt;
        }
        if (hitFlashTimer_ > 0.0f) {
            hitFlashTimer_ -= dt;
        }
        if (buffTimer_ > 0.0f) {
            buffTimer_ -= dt;
            if (buffTimer_ <= 0.0f) {
                buffTimer_ = 0.0f;
                activeBuff_ = BuffType::None;
            }
        }
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (enemies_[i].hitFlash > 0.0f) {
                enemies_[i].hitFlash = std::max(0.0f, enemies_[i].hitFlash - dt);
            }
        }

        const bool focusMode =
            ImGui::IsKeyDown(ImGuiKey_LeftShift) ||
            ImGui::IsKeyDown(ImGuiKey_RightShift) ||
            ImGui::IsKeyDown(ImGuiKey_LeftCtrl);
        const float moveSpeed = focusMode ? 0.34f : 0.64f;

        float moveDir = 0.0f;
        if (ImGui::IsKeyDown(ImGuiKey_LeftArrow) || ImGui::IsKeyDown(ImGuiKey_A)) {
            moveDir -= 1.0f;
        }
        if (ImGui::IsKeyDown(ImGuiKey_RightArrow) || ImGui::IsKeyDown(ImGuiKey_D)) {
            moveDir += 1.0f;
        }
        playerX_ += moveDir * moveSpeed * dt;
        playerX_ = std::clamp(playerX_, 0.06f, 0.94f);

        const float playerPixelX = playerX_ * arenaSize.x;
        const float playerPixelY = arenaSize.y - 30.0f;

        const bool firePressed =
            ImGui::IsKeyDown(ImGuiKey_Space) ||
            ImGui::IsKeyDown(ImGuiKey_UpArrow) ||
            ImGui::IsKeyDown(ImGuiKey_W) ||
            ImGui::IsKeyDown(ImGuiKey_Z) ||
            (arenaHovered && ImGui::IsMouseDown(ImGuiMouseButton_Left));

        if (firePressed && shootCooldown_ <= 0.0f) {
            spawnPlayerShot(playerPixelX, playerPixelY);
        }

        // Update orbs jatuh & pengambilan oleh player
        for (std::size_t i = 0; i < orbs_.size();) {
            orbs_[i].y += orbs_[i].vy * dt;
            const float dx = orbs_[i].x - playerPixelX;
            const float dy = orbs_[i].y - playerPixelY;
            const float pickupDist = orbs_[i].radius + 18.0f;

            if ((dx * dx + dy * dy) <= (pickupDist * pickupDist)) {
                if (orbs_[i].kind == OrbKind::HealLife) {
                    if (lives_ < kMaxLives) {
                        ++lives_;
                    } else {
                        score_ += 25;
                        if (score_ > highScore_) {
                            highScore_ = score_;
                        }
                    }
                } else if (orbs_[i].kind == OrbKind::RapidFire) {
                    activeBuff_ = BuffType::RapidFire;
                    buffTimer_ = 8.0f;
                } else if (orbs_[i].kind == OrbKind::Explosive) {
                    activeBuff_ = BuffType::Explosive;
                    buffTimer_ = 8.0f;
                } else if (orbs_[i].kind == OrbKind::SpreadShot) {
                    activeBuff_ = BuffType::SpreadShot;
                    buffTimer_ = 8.0f;
                }

                score_ += 15;
                if (score_ > highScore_) {
                    highScore_ = score_;
                }
                spawnExplosion(orbs_[i].x, orbs_[i].y, orbColor(orbs_[i].kind), 12);
                orbs_.erase(orbs_.begin() + static_cast<std::ptrdiff_t>(i));
            } else if (orbs_[i].y > arenaSize.y + 18.0f) {
                orbs_.erase(orbs_.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                ++i;
            }
        }

        // Hitung jumlah musuh hidup untuk percepatan dinamis
        int aliveCount = 0;
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (enemies_[i].alive) {
                ++aliveCount;
            }
        }

        if (aliveCount == 0) {
            ++wave_;
            spawnWave(wave_);
            return;
        }

        const float speedBoost = 1.0f + (32.0f - static_cast<float>(aliveCount)) * 0.035f;
        const float enemySpeed = (48.0f + static_cast<float>(wave_ - 1) * 12.0f) * speedBoost;

        bool hitEdge = false;
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (!enemies_[i].alive) {
                continue;
            }
            enemies_[i].x += enemyDir_ * enemySpeed * dt;
            if ((enemyDir_ > 0.0f && enemies_[i].x > arenaSize.x - 38.0f) ||
                (enemyDir_ < 0.0f && enemies_[i].x < 38.0f)) {
                hitEdge = true;
            }
        }

        if (hitEdge) {
            enemyDir_ = -enemyDir_;
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (!enemies_[i].alive) {
                    continue;
                }
                enemies_[i].y += 18.0f;
                if (enemies_[i].y >= playerPixelY - 22.0f) {
                    gameOver_ = true;
                }
            }
        }

        // Pola peluru musuh
        enemyFireTimer_ -= dt;
        if (enemyFireTimer_ <= 0.0f) {
            std::vector<std::size_t> aliveIndices;
            for (std::size_t i = 0; i < enemies_.size(); ++i) {
                if (enemies_[i].alive) {
                    aliveIndices.push_back(i);
                }
            }
            if (!aliveIndices.empty()) {
                const std::size_t pick =
                    aliveIndices[static_cast<std::size_t>(std::rand()) % aliveIndices.size()];
                const Enemy& shooter = enemies_[pick];
                const float baseSpeed = 195.0f + static_cast<float>(wave_ - 1) * 20.0f;
                const float toPlayerAngle = std::atan2(playerPixelY - (shooter.y + 14.0f),
                                                       playerPixelX - shooter.x);

                if (shooter.kind == EnemyKind::SegfaultBug) {
                    const float spread = 0.24f;
                    for (int k = -1; k <= 1; ++k) {
                        spawnEnemyBullet(shooter.x, shooter.y + 14.0f,
                                         toPlayerAngle + static_cast<float>(k) * spread,
                                         baseSpeed * 1.05f,
                                         IM_COL32(255, 58, 92, 255));
                    }
                } else if (shooter.kind == EnemyKind::LeakBug && wave_ >= 2) {
                    spawnEnemyBullet(shooter.x, shooter.y + 14.0f,
                                     1.5708f - 0.18f, baseSpeed * 0.95f,
                                     IM_COL32(255, 95, 145, 255));
                    spawnEnemyBullet(shooter.x, shooter.y + 14.0f,
                                     1.5708f + 0.18f, baseSpeed * 0.95f,
                                     IM_COL32(255, 95, 145, 255));
                } else {
                    spawnEnemyBullet(shooter.x, shooter.y + 14.0f,
                                     toPlayerAngle, baseSpeed,
                                     IM_COL32(255, 55, 75, 255));
                }
            }
            enemyFireTimer_ = std::max(0.30f, 1.08f - static_cast<float>(wave_ - 1) * 0.09f);
        }

        // Update peluru & cek tabrakan
        for (std::size_t i = 0; i < bullets_.size();) {
            bullets_[i].life -= dt;
            bullets_[i].x += bullets_[i].vx * dt;
            bullets_[i].y += bullets_[i].vy * dt;

            bool removeBullet = (bullets_[i].life <= 0.0f ||
                                 bullets_[i].x < -16.0f ||
                                 bullets_[i].x > arenaSize.x + 16.0f ||
                                 bullets_[i].y < -16.0f ||
                                 bullets_[i].y > arenaSize.y + 16.0f);

            if (!removeBullet && bullets_[i].fromPlayer) {
                for (std::size_t e = 0; e < enemies_.size(); ++e) {
                    if (!enemies_[e].alive) {
                        continue;
                    }
                    const float dx = std::fabs(bullets_[i].x - enemies_[e].x);
                    const float dy = std::fabs(bullets_[i].y - enemies_[e].y);
                    if (dx <= 21.0f && dy <= 14.0f) {
                        removeBullet = true;
                        if (bullets_[i].style == BuffType::Explosive) {
                            triggerBulletExplosion(bullets_[i].x, bullets_[i].y, e);
                        } else {
                            damageEnemy(e, 1);
                        }
                        break;
                    }
                }
            } else if (!removeBullet && !bullets_[i].fromPlayer && invulnTimer_ <= 0.0f) {
                const float dx = bullets_[i].x - playerPixelX;
                const float dy = bullets_[i].y - (playerPixelY + 1.0f);
                const float hitDist = bullets_[i].radius + 5.5f;
                if ((dx * dx + dy * dy) <= (hitDist * hitDist)) {
                    removeBullet = true;
                    --lives_;
                    invulnTimer_ = 1.25f;
                    hitFlashTimer_ = 0.22f;
                    spawnExplosion(playerPixelX, playerPixelY, IM_COL32(255, 60, 75, 255), 20);
                    if (lives_ <= 0) {
                        lives_ = 0;
                        gameOver_ = true;
                    }
                }
            }

            if (removeBullet) {
                bullets_.erase(bullets_.begin() + static_cast<std::ptrdiff_t>(i));
            } else {
                ++i;
            }
        }

        updateEffectsOnly(dt);
    }

    void drawHud() {
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(ImVec4(0.98f, 0.34f, 0.40f, 1.0f), "SCORE: %d", score_);
        ImGui::SameLine(0.0f, 18.0f);
        ImGui::TextColored(ImVec4(1.00f, 0.74f, 0.28f, 1.0f), "HIGH: %d", highScore_);
        ImGui::SameLine(0.0f, 18.0f);
        ImGui::TextColored(ImVec4(0.92f, 0.90f, 0.92f, 1.0f), "WAVE: %d", wave_);
        ImGui::SameLine(0.0f, 18.0f);
        ImGui::TextColored(
            lives_ > 1 ? ImVec4(0.36f, 0.88f, 0.54f, 1.0f) : ImVec4(1.00f, 0.28f, 0.34f, 1.0f),
            "LIVES: %d", lives_);

        if (activeBuff_ != BuffType::None) {
            ImGui::SameLine(0.0f, 18.0f);
            ImGui::TextColored(buffHudColor(activeBuff_), "%s (%.1fs)",
                               buffLabel(activeBuff_), buffTimer_);
        }

        const float rightX = ImGui::GetWindowWidth() - 246.0f;
        if (rightX > ImGui::GetCursorPosX()) {
            ImGui::SameLine(rightX);
        } else {
            ImGui::SameLine();
        }
        if (ImGui::Button("RESTART", ImVec2(106.0f, 30.0f))) {
            resetGame();
        }
        ImGui::SameLine();
        if (ImGui::Button("EXIT", ImVec2(106.0f, 30.0f))) {
            ImGui::CloseCurrentPopup();
            close();
        }
    }

    void drawMiniEnemyJet(ImDrawList* dl, ImFont* font, float ex, float ey, const Enemy& e) const {
        const bool flashing = (e.hitFlash > 0.0f);

        const ImU32 fuselage = flashing
                                     ? IM_COL32(255, 225, 130, 255)
                                     : (e.kind == EnemyKind::SegfaultBug
                                            ? IM_COL32(205, 28, 46, 255)
                                            : (e.kind == EnemyKind::LeakBug
                                                   ? IM_COL32(145, 24, 48, 255)
                                                   : IM_COL32(42, 22, 30, 255)));
        const ImU32 wingColor = flashing
                                    ? IM_COL32(255, 240, 180, 255)
                                    : (e.kind == EnemyKind::SegfaultBug
                                           ? IM_COL32(255, 115, 70, 255)
                                           : IM_COL32(225, 62, 82, 255));

        const ImVec2 wings[4] = {
            ImVec2(ex - 16.0f, ey - 5.0f),
            ImVec2(ex + 16.0f, ey - 5.0f),
            ImVec2(ex + 11.0f, ey + 2.0f),
            ImVec2(ex - 11.0f, ey + 2.0f)
        };
        dl->AddConvexPolyFilled(wings, 4, wingColor);

        const ImVec2 body[4] = {
            ImVec2(ex - 5.0f, ey - 10.0f),
            ImVec2(ex + 5.0f, ey - 10.0f),
            ImVec2(ex + 3.0f, ey + 11.0f),
            ImVec2(ex - 3.0f, ey + 11.0f)
        };
        dl->AddConvexPolyFilled(body, 4, fuselage);
        dl->AddPolyline(body, 4, IM_COL32(250, 235, 238, 210), ImDrawFlags_Closed, 1.2f);

        const char* tag = (e.kind == EnemyKind::SegfaultBug)
                              ? "SEG"
                              : (e.kind == EnemyKind::LeakBug ? "LEAK" : "ERR");
        const ImVec2 tSize = font->CalcTextSizeA(9.5f, 80.0f, 0.0f, tag);
        dl->AddText(font, 9.5f,
                    ImVec2(ex - tSize.x * 0.5f, ey - 20.0f),
                    IM_COL32(248, 238, 240, 230), tag);
    }

    void drawPlayerFighterJet(ImDrawList* dl, float px, float py, bool focusMode) const {
        const float flameFlicker = 4.0f + 2.5f * std::sin(animTimer_ * 28.0f);

        dl->AddTriangleFilled(ImVec2(px - 8.0f, py + 11.0f),
                              ImVec2(px - 4.0f, py + 11.0f),
                              ImVec2(px - 6.0f, py + 11.0f + flameFlicker),
                              IM_COL32(255, 195, 55, 255));
        dl->AddTriangleFilled(ImVec2(px + 4.0f, py + 11.0f),
                              ImVec2(px + 8.0f, py + 11.0f),
                              ImVec2(px + 6.0f, py + 11.0f + flameFlicker),
                              IM_COL32(255, 195, 55, 255));

        const ImVec2 mainJet[5] = {
            ImVec2(px, py - 18.0f),
            ImVec2(px + 19.0f, py + 8.0f),
            ImVec2(px + 9.0f, py + 12.0f),
            ImVec2(px - 9.0f, py + 12.0f),
            ImVec2(px - 19.0f, py + 8.0f)
        };
        dl->AddConvexPolyFilled(mainJet, 5, IM_COL32(224, 42, 46, 255));
        dl->AddPolyline(mainJet, 5, IM_COL32(255, 165, 65, 240), ImDrawFlags_Closed, 1.5f);

        dl->AddRectFilled(ImVec2(px - 2.0f, py - 12.0f),
                          ImVec2(px + 2.0f, py - 6.0f),
                          IM_COL32(255, 248, 240, 255), 1.0f);
        dl->AddTriangleFilled(ImVec2(px, py - 5.0f),
                              ImVec2(px - 5.0f, py + 5.0f),
                              ImVec2(px + 5.0f, py + 5.0f),
                              IM_COL32(255, 175, 55, 255));

        dl->AddCircleFilled(ImVec2(px, py + 1.0f), 3.2f, IM_COL32(255, 245, 160, 255));
        if (focusMode) {
            dl->AddCircle(ImVec2(px, py + 1.0f), 6.5f, IM_COL32(255, 255, 255, 225), 16, 1.5f);
        }
    }

    void drawBulletShape(ImDrawList* dl, float bx, float by, const Bullet& b) const {
        if (!b.fromPlayer) {
            dl->AddCircleFilled(ImVec2(bx, by), b.radius, b.color);
            dl->AddCircle(ImVec2(bx, by), b.radius,
                          IM_COL32(255, 225, 230, 190), 12, 1.2f);
            return;
        }

        if (b.style == BuffType::RapidFire) {
            // Bentuk orb bercahaya untuk Rapid Fire
            dl->AddCircleFilled(ImVec2(bx, by), b.radius + 1.5f, IM_COL32(65, 240, 255, 70));
            dl->AddCircleFilled(ImVec2(bx, by), b.radius, b.color);
            dl->AddCircleFilled(ImVec2(bx, by), 2.2f, IM_COL32(240, 255, 255, 255));
        } else if (b.style == BuffType::Explosive) {
            // Bentuk warhead/diamond meledak untuk Explosive
            const ImVec2 warhead[4] = {
                ImVec2(bx, by - 10.0f),
                ImVec2(bx + 6.5f, by),
                ImVec2(bx, by + 9.0f),
                ImVec2(bx - 6.5f, by)
            };
            dl->AddConvexPolyFilled(warhead, 4, b.color);
            dl->AddPolyline(warhead, 4, IM_COL32(255, 235, 150, 240), ImDrawFlags_Closed, 1.4f);
            dl->AddCircleFilled(ImVec2(bx, by), 2.5f, IM_COL32(255, 250, 210, 255));
        } else if (b.style == BuffType::SpreadShot) {
            // Bentuk sabit/chevron miring mengikuti arah gerak untuk Spread Shot
            const float angle = std::atan2(b.vy, b.vx) + 1.5708f;
            const float c = std::cos(angle);
            const float s = std::sin(angle);
            auto rot = [&](float lx, float ly) {
                return ImVec2(bx + lx * c - ly * s, by + lx * s + ly * c);
            };
            const ImVec2 arc[4] = {
                rot(0.0f, -8.0f),
                rot(7.5f, 2.0f),
                rot(0.0f, 6.0f),
                rot(-7.5f, 2.0f)
            };
            dl->AddConvexPolyFilled(arc, 4, b.color);
            dl->AddPolyline(arc, 4, IM_COL32(255, 225, 255, 230), ImDrawFlags_Closed, 1.2f);
        } else {
            // Peluru standar
            dl->AddRectFilled(ImVec2(bx - 2.5f, by - 9.0f),
                              ImVec2(bx + 2.5f, by + 6.0f),
                              b.color, 2.0f);
        }
    }

    void drawBuffOrb(ImDrawList* dl, float ox, float oy, const BuffOrb& orb) const {
        const ImU32 col = orbColor(orb.kind);
        const float pulse = orb.radius + 2.5f * std::sin(animTimer_ * 9.0f);
        dl->AddCircleFilled(ImVec2(ox, oy), pulse, IM_COL32(255, 255, 255, 35));
        dl->AddCircleFilled(ImVec2(ox, oy), orb.radius, col);
        dl->AddCircle(ImVec2(ox, oy), orb.radius, IM_COL32(255, 255, 255, 235), 18, 1.5f);

        const ImU32 iconCol = IM_COL32(255, 255, 255, 255);
        if (orb.kind == OrbKind::HealLife) {
            // Tanda '+' putih di tengah orb hijau
            dl->AddLine(ImVec2(ox - 5.5f, oy), ImVec2(ox + 5.5f, oy), iconCol, 2.4f);
            dl->AddLine(ImVec2(ox, oy - 5.5f), ImVec2(ox, oy + 5.5f), iconCol, 2.4f);
        } else if (orb.kind == OrbKind::RapidFire) {
            // Ikon petir / kilat putih di tengah orb cyan
            const ImVec2 bolt[4] = {
                ImVec2(ox + 1.5f, oy - 6.0f),
                ImVec2(ox - 4.0f, oy + 0.5f),
                ImVec2(ox + 0.5f, oy + 0.5f),
                ImVec2(ox - 1.5f, oy + 6.0f)
            };
            dl->AddPolyline(bolt, 4, iconCol, 0, 2.0f);
        } else if (orb.kind == OrbKind::Explosive) {
            // Ikon ledakan / tanda bintang 6 arah putih
            dl->AddLine(ImVec2(ox - 5.0f, oy), ImVec2(ox + 5.0f, oy), iconCol, 1.8f);
            dl->AddLine(ImVec2(ox - 3.5f, oy - 3.5f), ImVec2(ox + 3.5f, oy + 3.5f), iconCol, 1.8f);
            dl->AddLine(ImVec2(ox - 3.5f, oy + 3.5f), ImVec2(ox + 3.5f, oy - 3.5f), iconCol, 1.8f);
        } else if (orb.kind == OrbKind::SpreadShot) {
            // Ikon panah menyebar '^' putih
            dl->AddLine(ImVec2(ox - 5.0f, oy + 3.0f), ImVec2(ox, oy - 4.5f), iconCol, 2.0f);
            dl->AddLine(ImVec2(ox + 5.0f, oy + 3.0f), ImVec2(ox, oy - 4.5f), iconCol, 2.0f);
        }
    }

    void renderArena(const ImVec2& origin, const ImVec2& size) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 arenaMax(origin.x + size.x, origin.y + size.y);

        // Background arena hitam pekat dengan subtle grid merah
        dl->AddRectFilled(origin, arenaMax, IM_COL32(10, 5, 7, 255), 8.0f);
        for (float gx = 48.0f; gx < size.x; gx += 48.0f) {
            dl->AddLine(ImVec2(origin.x + gx, origin.y),
                        ImVec2(origin.x + gx, arenaMax.y),
                        IM_COL32(85, 16, 24, 38), 1.0f);
        }
        for (float gy = 48.0f; gy < size.y; gy += 48.0f) {
            dl->AddLine(ImVec2(origin.x, origin.y + gy),
                        ImVec2(arenaMax.x, origin.y + gy),
                        IM_COL32(85, 16, 24, 38), 1.0f);
        }
        dl->AddRect(origin, arenaMax, IM_COL32(195, 36, 54, 190), 8.0f, 0, 1.8f);

        if (hitFlashTimer_ > 0.0f) {
            const int alpha = static_cast<int>((hitFlashTimer_ / 0.22f) * 90.0f);
            dl->AddRectFilled(origin, arenaMax, IM_COL32(255, 35, 55, alpha), 8.0f);
        }

        // Render gelombang ledakan AoE dari peluru Explosive
        for (std::size_t i = 0; i < blasts_.size(); ++i) {
            const float ratio = std::max(0.0f, blasts_[i].life / blasts_[i].maxLife);
            const int ringAlpha = static_cast<int>(ratio * 210.0f);
            const int fillAlpha = static_cast<int>(ratio * 45.0f);
            dl->AddCircleFilled(ImVec2(origin.x + blasts_[i].x, origin.y + blasts_[i].y),
                                blasts_[i].radius,
                                IM_COL32(255, 125, 45, fillAlpha));
            dl->AddCircle(ImVec2(origin.x + blasts_[i].x, origin.y + blasts_[i].y),
                          blasts_[i].radius,
                          IM_COL32(255, 165, 70, ringAlpha), 28, 2.0f);
        }

        // Render orbs
        for (std::size_t i = 0; i < orbs_.size(); ++i) {
            drawBuffOrb(dl, origin.x + orbs_[i].x, origin.y + orbs_[i].y, orbs_[i]);
        }

        // Render mini enemy fighter jets
        ImFont* font = ImGui::GetFont();
        for (std::size_t i = 0; i < enemies_.size(); ++i) {
            if (!enemies_[i].alive) {
                continue;
            }
            drawMiniEnemyJet(dl, font,
                             origin.x + enemies_[i].x,
                             origin.y + enemies_[i].y,
                             enemies_[i]);
        }

        // Render peluru
        for (std::size_t i = 0; i < bullets_.size(); ++i) {
            drawBulletShape(dl,
                            origin.x + bullets_[i].x,
                            origin.y + bullets_[i].y,
                            bullets_[i]);
        }

        // Render partikel ledakan
        for (std::size_t i = 0; i < particles_.size(); ++i) {
            const float ratio = std::max(0.0f, particles_[i].life / particles_[i].maxLife);
            dl->AddCircleFilled(
                ImVec2(origin.x + particles_[i].x, origin.y + particles_[i].y),
                particles_[i].size * ratio, particles_[i].color);
        }

        // Render player fighter jet
        const bool blinkHide = (invulnTimer_ > 0.0f) &&
                               (static_cast<int>(animTimer_ * 14.0f) % 2 == 0);
        if (!blinkHide && !gameOver_) {
            const bool focusMode =
                ImGui::IsKeyDown(ImGuiKey_LeftShift) ||
                ImGui::IsKeyDown(ImGuiKey_RightShift) ||
                ImGui::IsKeyDown(ImGuiKey_LeftCtrl);
            drawPlayerFighterJet(dl,
                                 origin.x + playerX_ * size.x,
                                 origin.y + size.y - 30.0f,
                                 focusMode);
        }

        // Overlay Game Over
        if (gameOver_) {
            dl->AddRectFilled(origin, arenaMax, IM_COL32(10, 4, 6, 195), 8.0f);
            const char* title = "SYSTEM CRASHED - GAME OVER";
            const ImVec2 tSize = font->CalcTextSizeA(28.0f, 700.0f, 0.0f, title);
            dl->AddText(font, 28.0f,
                        ImVec2(origin.x + (size.x - tSize.x) * 0.5f,
                               origin.y + size.y * 0.40f),
                        IM_COL32(255, 72, 88, 255), title);

            char sub[64];
            std::snprintf(sub, sizeof(sub), "Final Score: %d   |   Tekan R untuk Main Lagi", score_);
            const ImVec2 sSize = font->CalcTextSizeA(18.0f, 700.0f, 0.0f, sub);
            dl->AddText(font, 18.0f,
                        ImVec2(origin.x + (size.x - sSize.x) * 0.5f,
                               origin.y + size.y * 0.52f),
                        IM_COL32(245, 240, 240, 255), sub);
        }
    }

    void drawFooterControls() {
        ImGui::TextColored(ImVec4(0.75f, 0.72f, 0.74f, 1.0f),
                           "Kontrol: [A/D / Panah] = Gerak   |   [Shift] = Slow/Focus   |   "
                           "[Space/Klik] = Tembak   |   [R] = Restart   |   [Esc] = Keluar");
    }
};