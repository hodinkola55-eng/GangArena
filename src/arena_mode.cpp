#include "arena_mode.h"
#include "sa_arena.h"

ArenaState g_arena;

namespace {
    static bool IsKeyJust(int vk, bool& prev) {
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        bool just = down && !prev;
        prev = down;
        return just;
    }

    static void ApplyArenaMode() {
        switch (g_arena.mode) {
            case ArenaMode::Off:
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_EVERY,   false);
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_STREETS, false);
                SA::SetByteFlag(SA::ADDR_CHEAT_PEDS_RIOT,     false);
                SA::SetByteFlag(SA::ADDR_CHEAT_NEVER_WANTED,  false);
                SA::SetDensities(1.0f, 1.0f);
                break;

            case ArenaMode::GangWar:
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_EVERY,   true);
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_STREETS, true);
                SA::SetByteFlag(SA::ADDR_CHEAT_PEDS_RIOT,     false);
                SA::SetByteFlag(SA::ADDR_CHEAT_NEVER_WANTED,  true);
                SA::SetDensities(0.35f, 2.2f);
                break;

            case ArenaMode::TotalChaos:
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_EVERY,   true);
                SA::SetByteFlag(SA::ADDR_CHEAT_GANGS_STREETS, true);
                SA::SetByteFlag(SA::ADDR_CHEAT_PEDS_RIOT,     true);
                SA::SetByteFlag(SA::ADDR_CHEAT_NEVER_WANTED,  true);
                SA::SetDensities(0.25f, 2.6f);
                break;
        }
    }
}

namespace ArenaCtrl {
    void Step(float dt) {
        static bool prevModeKey = false, prevRefillKey = false, prevHudKey = false;
        static DWORD lastSticky = 0;

        if (IsKeyJust(VK_F6, prevHudKey)) {
            g_arena.showHud = !g_arena.showHud;
        }

        // F10: Cycle Off -> Gang War -> Total Chaos
        if (IsKeyJust(VK_F10, prevModeKey)) {
            int next = (static_cast<int>(g_arena.mode) + 1) % 3;
            g_arena.mode = static_cast<ArenaMode>(next);
            ApplyArenaMode();
        }

        // F11: Offline training HP + Armour refill
        if (IsKeyJust(VK_F11, prevRefillKey)) {
            SA::RefillPlayerVitals();
            g_arena.refillFlash = 1.0f;
        }

        DWORD now = GetTickCount();
        if (g_arena.mode != ArenaMode::Off && (now - lastSticky >= 600)) {
            lastSticky = now;
            ApplyArenaMode();
        }

        if (g_arena.refillFlash > 0.0f) {
            g_arena.refillFlash = (g_arena.refillFlash > dt * 3.0f) ? (g_arena.refillFlash - dt * 3.0f) : 0.0f;
        }
    }
}
