#pragma once
#include <windows.h>

enum class TimingGrade {
    None = 0,
    Perfect, // 30..95 ms (green)
    Good,    // 96..160 ms (yellow)
    Miss     // <30 ms or >160 ms (red)
};

struct CBugTrainerState {
    int lastMs        = 0;     // Last measured LMB -> C interval (ms)
    int streak        = 0;     // Current Perfect/Good streak
    int bestStreak    = 0;     // Best streak this session
    TimingGrade grade = TimingGrade::None;
    float feedbackAge = 9.0f;  // Seconds since last measured +C
    int crouchVk      = 'C';   // Configurable crouch key
};

extern CBugTrainerState g_cbug;

namespace CBugTrainer {
    void Step(float dt);
}
