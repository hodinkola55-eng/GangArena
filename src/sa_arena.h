#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif

#include <windows.h>
#include <d3d9.h>
#include <cstdint>

namespace SA {
    // Verified GTA SA 1.0 US (14,383,616 bytes / 13.7 MB) addresses
    static constexpr uintptr_t ADDR_FIND_PLAYER_PED     = 0x56E210;
    static constexpr uintptr_t ADDR_FIND_PLAYER_VEHICLE = 0x56E0D0;
    static constexpr uintptr_t ADDR_D3D9_DEVICE         = 0xC97C28;

    static constexpr uintptr_t ADDR_CAR_DENSITY_MULT    = 0x8A5B20;
    static constexpr uintptr_t ADDR_PED_DENSITY_MULT    = 0x8D2530;
    static constexpr uintptr_t ADDR_CHEAT_GANGS_EVERY   = 0x96915A;
    static constexpr uintptr_t ADDR_CHEAT_GANGS_STREETS = 0x96915B;
    static constexpr uintptr_t ADDR_CHEAT_NEVER_WANTED  = 0x969171;
    static constexpr uintptr_t ADDR_CHEAT_PEDS_RIOT     = 0x969175;

    static constexpr size_t OFF_PED_HEALTH     = 0x540;
    static constexpr size_t OFF_PED_MAX_HEALTH = 0x544;
    static constexpr size_t OFF_PED_ARMOUR     = 0x548;

    using FindPlayerPed_t     = void* (__cdecl*)(int);
    using FindPlayerVehicle_t = void* (__cdecl*)(int, bool);

    // Strictly offline single-player GTA SA only (auto-disables if SA-MP is loaded!)
    inline bool IsOfflineSingleplayer() {
        if (GetModuleHandleA("gta_sa.exe") == nullptr) return false;
        if (GetModuleHandleA("samp.dll") != nullptr) return false;
        return true;
    }

    inline bool IsReadable(uintptr_t addr, size_t size) {
        if (addr < 0x10000) return false;
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == 0) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
        uintptr_t end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        return (addr + size) <= end;
    }

    inline IDirect3DDevice9* GetD3DDevice() {
        if (!IsOfflineSingleplayer() || !IsReadable(ADDR_D3D9_DEVICE, sizeof(void*))) return nullptr;
        return *reinterpret_cast<IDirect3DDevice9**>(ADDR_D3D9_DEVICE);
    }

    inline void* FindPlayerPed() {
        if (!IsOfflineSingleplayer() || !IsReadable(ADDR_FIND_PLAYER_PED, 16)) return nullptr;
        __try {
            return reinterpret_cast<FindPlayerPed_t>(ADDR_FIND_PLAYER_PED)(-1);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

    inline bool IsPlayerOnFoot() {
        if (!IsOfflineSingleplayer() || !IsReadable(ADDR_FIND_PLAYER_VEHICLE, 16)) return false;
        __try {
            return reinterpret_cast<FindPlayerVehicle_t>(ADDR_FIND_PLAYER_VEHICLE)(-1, false) == nullptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }

    inline void RefillPlayerVitals() {
        void* ped = FindPlayerPed();
        if (!ped) return;
        float maxHp = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(ped) + OFF_PED_MAX_HEALTH);
        if (maxHp < 100.0f) maxHp = 100.0f;
        *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(ped) + OFF_PED_HEALTH) = maxHp;
        *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(ped) + OFF_PED_ARMOUR) = 100.0f;
    }

    inline void SetByteFlag(uintptr_t addr, bool on) {
        if (IsReadable(addr, 1)) *reinterpret_cast<uint8_t*>(addr) = on ? 1 : 0;
    }

    inline void SetDensities(float carMult, float pedMult) {
        if (IsReadable(ADDR_CAR_DENSITY_MULT, sizeof(float))) *reinterpret_cast<float*>(ADDR_CAR_DENSITY_MULT) = carMult;
        if (IsReadable(ADDR_PED_DENSITY_MULT, sizeof(float))) *reinterpret_cast<float*>(ADDR_PED_DENSITY_MULT) = pedMult;
    }
}
