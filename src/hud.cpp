#include "hud.h"
#include "arena_mode.h"
#include "cbug_trainer.h"
#include "sa_arena.h"
#include <cstdint>

namespace {
    struct HudVertex { float x, y, z, rhw; DWORD color; };
    static constexpr DWORD HUD_FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;

    static DWORD Argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
        return (DWORD(a) << 24) | (DWORD(r) << 16) | (DWORD(g) << 8) | DWORD(b);
    }

    static void DrawRect(IDirect3DDevice9* dev, float x, float y, float w, float h, DWORD col) {
        if (w <= 0.0f || h <= 0.0f) return;
        HudVertex v[4] = {
            { x, y, 0.0f, 1.0f, col }, { x + w, y, 0.0f, 1.0f, col },
            { x, y + h, 0.0f, 1.0f, col }, { x + w, y + h, 0.0f, 1.0f, col }
        };
        dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(HudVertex));
    }

    static void DrawOutline(IDirect3DDevice9* dev, float x, float y, float w, float h, float t, DWORD col) {
        DrawRect(dev, x, y, w, t, col);
        DrawRect(dev, x, y + h - t, w, t, col);
        DrawRect(dev, x, y, t, h, col);
        DrawRect(dev, x + w - t, y, t, h, col);
    }

    static void DrawDigit(IDirect3DDevice9* dev, int d, float x, float y, float w, float h, float t, DWORD col) {
        static const uint8_t segs[10] = {
            0b1111110, 0b0110000, 0b1101101, 0b1111001, 0b0110011,
            0b1011011, 0b1011111, 0b1110000, 0b1111111, 0b1111011
        };
        if (d < 0 || d > 9) return;
        uint8_t m = segs[d];
        float half = h * 0.5f, gap = t * 0.2f;
        if (m & (1 << 6)) DrawRect(dev, x + gap, y, w - gap * 2, t, col);
        if (m & (1 << 5)) DrawRect(dev, x + w - t, y + gap, t, half - gap * 1.2f, col);
        if (m & (1 << 4)) DrawRect(dev, x + w - t, y + half + gap * 0.2f, t, half - gap * 1.2f, col);
        if (m & (1 << 3)) DrawRect(dev, x + gap, y + h - t, w - gap * 2, t, col);
        if (m & (1 << 2)) DrawRect(dev, x, y + half + gap * 0.2f, t, half - gap * 1.2f, col);
        if (m & (1 << 1)) DrawRect(dev, x, y + gap, t, half - gap * 1.2f, col);
        if (m & (1 << 0)) DrawRect(dev, x + gap, y + half - t * 0.5f, w - gap * 2, t, col);
    }
}

namespace ArenaHud {
    void Render(IDirect3DDevice9* dev) {
        if (!dev || !g_arena.showHud) return;
        if (!SA::IsPlayerOnFoot() && g_arena.mode == ArenaMode::Off) return;
        if (dev->TestCooperativeLevel() != D3D_OK) return;

        D3DVIEWPORT9 vp{};
        if (FAILED(dev->GetViewport(&vp)) || vp.Width < 320 || vp.Height < 240) return;

        DWORD oldAlphaBlend = 0, oldSrcBlend = 0, oldDstBlend = 0;
        DWORD oldZEnable = 0, oldCull = 0, oldLighting = 0, oldFVF = 0;
        DWORD oldColorOp = 0, oldColorArg1 = 0, oldAlphaOp = 0, oldAlphaArg1 = 0;
        IDirect3DBaseTexture9* oldTex = nullptr;
        IDirect3DPixelShader9* oldPS = nullptr;
        IDirect3DVertexShader9* oldVS = nullptr;

        dev->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
        dev->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
        dev->GetRenderState(D3DRS_DESTBLEND, &oldDstBlend);
        dev->GetRenderState(D3DRS_ZENABLE, &oldZEnable);
        dev->GetRenderState(D3DRS_CULLMODE, &oldCull);
        dev->GetRenderState(D3DRS_LIGHTING, &oldLighting);
        dev->GetFVF(&oldFVF);
        dev->GetTexture(0, &oldTex);
        dev->GetTextureStageState(0, D3DTSS_COLOROP, &oldColorOp);
        dev->GetTextureStageState(0, D3DTSS_COLORARG1, &oldColorArg1);
        dev->GetTextureStageState(0, D3DTSS_ALPHAOP, &oldAlphaOp);
        dev->GetTextureStageState(0, D3DTSS_ALPHAARG1, &oldAlphaArg1);
        dev->GetPixelShader(&oldPS);
        dev->GetVertexShader(&oldVS);

        dev->SetPixelShader(nullptr);
        dev->SetVertexShader(nullptr);
        dev->SetTexture(0, nullptr);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        dev->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        dev->SetFVF(HUD_FVF);

        // Top-left sleek panel (never overlaps BikeShifter HUD at bottom-right!)
        float X = 26.0f, Y = 26.0f, W = 216.0f, H = 74.0f;

        DWORD gradeCol = Argb(210, 110, 130, 165);
        if (g_cbug.feedbackAge < 2.2f) {
            if (g_cbug.grade == TimingGrade::Perfect) gradeCol = Argb(255, 70, 235, 130);
            else if (g_cbug.grade == TimingGrade::Good) gradeCol = Argb(255, 255, 200, 55);
            else if (g_cbug.grade == TimingGrade::Miss) gradeCol = Argb(255, 255, 70, 65);
        }
        if (g_arena.refillFlash > 0.1f) gradeCol = Argb(255, 80, 210, 255);

        DrawRect(dev, X, Y, W, H, Argb(200, 14, 16, 22));
        DrawOutline(dev, X, Y, W, H, 2.0f, gradeCol);

        // Measured +C ms (3 digits, left side)
        int ms = g_cbug.lastMs;
        if (ms > 999) ms = 999;
        float dw = 15.0f, dh = 28.0f, dt = 3.2f, sp = 5.0f;
        DWORD dimCol = Argb(40, 120, 135, 160);
        DrawDigit(dev, (ms / 100) % 10, X + 14.0f,                 Y + 12.0f, dw, dh, dt, ms >= 100 ? gradeCol : dimCol);
        DrawDigit(dev, (ms / 10) % 10,  X + 14.0f + (dw + sp),     Y + 12.0f, dw, dh, dt, ms >= 10  ? gradeCol : dimCol);
        DrawDigit(dev, ms % 10,         X + 14.0f + (dw + sp) * 2, Y + 12.0f, dw, dh, dt, gradeCol);

        // Streak counter (2 digits, right side)
        int st = g_cbug.streak > 99 ? 99 : g_cbug.streak;
        DWORD stCol = st > 0 ? Argb(255, 110, 215, 255) : Argb(110, 110, 125, 150);
        DrawDigit(dev, (st / 10) % 10, X + W - 50.0f, Y + 12.0f, 13.0f, 24.0f, 2.8f, st >= 10 ? stCol : dimCol);
        DrawDigit(dev, st % 10,        X + W - 32.0f, Y + 12.0f, 13.0f, 24.0f, 2.8f, stCol);

        // Timing target bar (0..200 ms, green sweet spot 30..95 ms)
        float bx = X + 14.0f, by = Y + 48.0f, bw = W - 28.0f, bh = 8.0f;
        DrawRect(dev, bx, by, bw, bh, Argb(200, 38, 42, 56));
        DrawRect(dev, bx + bw * (30.0f / 200.0f), by, bw * (65.0f / 200.0f), bh, Argb(145, 55, 210, 110));
        if (g_cbug.feedbackAge < 3.0f) {
            float pos = static_cast<float>(ms > 200 ? 200 : ms) / 200.0f;
            DrawRect(dev, bx + pos * (bw - 4.0f), by - 2.0f, 4.0f, bh + 4.0f, Argb(255, 255, 255, 255));
        }

        // Arena mode indicator bar at bottom (Off=grey, GangWar=green, TotalChaos=red)
        DWORD aCol = (g_arena.mode == ArenaMode::Off) ? Argb(110, 80, 90, 110)
                   : (g_arena.mode == ArenaMode::GangWar ? Argb(245, 75, 230, 125) : Argb(250, 255, 65, 60));
        int blocks = (g_arena.mode == ArenaMode::Off) ? 0 : (g_arena.mode == ArenaMode::GangWar ? 2 : 4);
        for (int i = 0; i < 4; ++i) {
            DrawRect(dev, bx + i * 48.0f, Y + 61.0f, 42.0f, 5.0f, i < blocks ? aCol : Argb(65, 55, 62, 78));
        }

        dev->SetPixelShader(oldPS);
        dev->SetVertexShader(oldVS);
        if (oldPS) oldPS->Release();
        if (oldVS) oldVS->Release();
        dev->SetTexture(0, oldTex);
        if (oldTex) oldTex->Release();
        dev->SetFVF(oldFVF);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
        dev->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
        dev->SetRenderState(D3DRS_DESTBLEND, oldDstBlend);
        dev->SetRenderState(D3DRS_ZENABLE, oldZEnable);
        dev->SetRenderState(D3DRS_CULLMODE, oldCull);
        dev->SetRenderState(D3DRS_LIGHTING, oldLighting);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, oldColorOp);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, oldColorArg1);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, oldAlphaOp);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, oldAlphaArg1);
    }
}
