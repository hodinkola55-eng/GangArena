#include "sa_arena.h"
#include "arena_mode.h"
#include "cbug_trainer.h"
#include "hud.h"

namespace {
    using EndScene_t = HRESULT (STDMETHODCALLTYPE*)(IDirect3DDevice9*);
    static volatile bool g_running = false;
    static HANDLE        g_worker  = nullptr;
    static EndScene_t    g_origEnd = nullptr;
    static void**        g_vtbl    = nullptr;
    static bool          g_hooked  = false;

    static HRESULT STDMETHODCALLTYPE HookedEndScene(IDirect3DDevice9* dev) {
        if (g_running && SA::IsOfflineSingleplayer()) {
            static DWORD lastTick = 0;
            DWORD now = GetTickCount();
            if (lastTick == 0) lastTick = now;
            float dt = (now - lastTick) / 1000.0f;
            if (dt < 0.001f) dt = 0.001f;
            if (dt > 0.05f)  dt = 0.05f;
            lastTick = now;

            ArenaCtrl::Step(dt);
            CBugTrainer::Step(dt);
            ArenaHud::Render(dev);
        }
        return g_origEnd(dev);
    }

    static bool InstallHook(IDirect3DDevice9* dev) {
        if (!dev || g_hooked) return g_hooked;
        void** vtbl = *reinterpret_cast<void***>(dev);
        if (!vtbl || !SA::IsReadable(reinterpret_cast<uintptr_t>(&vtbl[42]), sizeof(void*))) return false;
        DWORD oldProt = 0;
        if (!VirtualProtect(&vtbl[42], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) return false;
        g_vtbl    = vtbl;
        g_origEnd = reinterpret_cast<EndScene_t>(vtbl[42]);
        vtbl[42]  = reinterpret_cast<void*>(HookedEndScene);
        VirtualProtect(&vtbl[42], sizeof(void*), oldProt, &oldProt);
        g_hooked = true;
        return true;
    }

    static void RemoveHook() {
        if (!g_hooked || !g_vtbl || !g_origEnd) return;
        DWORD oldProt = 0;
        if (VirtualProtect(&g_vtbl[42], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
            g_vtbl[42] = reinterpret_cast<void*>(g_origEnd);
            VirtualProtect(&g_vtbl[42], sizeof(void*), oldProt, &oldProt);
        }
        g_hooked = false;
    }

    static DWORD WINAPI WorkerThread(LPVOID) {
        Sleep(800);
        if (!SA::IsOfflineSingleplayer()) return 0;
        while (g_running) {
            Sleep(350);
            if (!g_hooked) {
                IDirect3DDevice9* dev = SA::GetD3DDevice();
                if (dev) InstallHook(dev);
            }
        }
        RemoveHook();
        return 0;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        g_running = true;
        g_worker = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_running = false;
        if (g_worker) { CloseHandle(g_worker); g_worker = nullptr; }
    }
    return TRUE;
}
