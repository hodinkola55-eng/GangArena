#include "cbug_trainer.h"
#include "sa_arena.h"

CBugTrainerState g_cbug;

namespace {
    static bool prevLmb = false;
    static bool prevC   = false;
    static DWORD lastShotTick = 0;
    static bool waitingForCrouch = false;
}

namespace CBugTrainer {
    // Purely passive timing meter: NEVER sends keys, NEVER automates shooting!
    void Step(float dt) {
        g_cbug.feedbackAge += dt;
        if (!SA::IsPlayerOnFoot()) {
            waitingForCrouch = false;
            return;
        }

        DWORD now = GetTickCount();
        bool rmbDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        bool lmbDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool cDown   = (GetAsyncKeyState(g_cbug.crouchVk) & 0x8000) != 0;

        bool lmbJust = lmbDown && !prevLmb;
        bool cJust   = cDown && !prevC;
        prevLmb = lmbDown;
        prevC   = cDown;

        // Player fired while aiming -> start timing window
        if (lmbJust && rmbDown) {
            lastShotTick = now;
            waitingForCrouch = true;
        }

        // Player manually pressed C -> measure actual human reaction interval!
        if (cJust && waitingForCrouch) {
            int ms = static_cast<int>(now - lastShotTick);
            waitingForCrouch = false;
            if (ms <= 450) {
                g_cbug.lastMs = ms;
                g_cbug.feedbackAge = 0.0f;
                if (ms >= 30 && ms <= 95) {
                    g_cbug.grade = TimingGrade::Perfect;
                    g_cbug.streak++;
                    if (g_cbug.streak > g_cbug.bestStreak) g_cbug.bestStreak = g_cbug.streak;
                } else if (ms > 95 && ms <= 165) {
                    g_cbug.grade = TimingGrade::Good;
                    g_cbug.streak++;
                    if (g_cbug.streak > g_cbug.bestStreak) g_cbug.bestStreak = g_cbug.streak;
                } else {
                    g_cbug.grade = TimingGrade::Miss;
                    g_cbug.streak = 0;
                }
            }
        }

        // Expire waiting window if player didn't press C after shooting
        if (waitingForCrouch && (now - lastShotTick > 450)) {
            waitingForCrouch = false;
        }
    }
}
