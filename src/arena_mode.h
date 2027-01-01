#pragma once

enum class ArenaMode {
    Off        = 0, // Vanilla single-player
    GangWar    = 1, // Gangs control streets + high ped density + no cops
    TotalChaos = 2  // Gangs everywhere + full street riot + max density + no cops
};

struct ArenaState {
    ArenaMode mode  = ArenaMode::Off;
    bool showHud    = true;
    float refillFlash = 0.0f;
};

extern ArenaState g_arena;

namespace ArenaCtrl {
    void Step(float dt);
}
