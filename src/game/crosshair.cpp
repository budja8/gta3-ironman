#include "crosshair.h"
#include <algorithm>
#include "game_iii.h"
#include "log.h"
#include "weapons_game.h"

using namespace gta;

namespace {

FlightConfig g_cfg;
void (*g_origHudDraw)() = nullptr;

struct Rect { float left, bottom, right, top; };   // psdk CRect.h
struct Rgba { uint8_t r, g, b, a; };

void Square(float cx, float cy, float half, Rgba color) {
    const Rect r{cx - half, cy + half, cx + half, cy - half};
    reinterpret_cast<void (*)(const Rect&, const Rgba&)>(DrawRect_addr)(r, color);
}

void HookHudDraw() {
    WeaponsRestoreSlot();   // el audio ya corrió: que el HUD vea el arma real
    g_origHudDraw();
    if (!g_cfg.crosshair || !WeaponsAllowed() || Ref<uint8_t>(MenuActive_addr) || ReplayPlaying()) return;
    const uintptr_t ped = FindPlayerPed();
    if (!ped || InVehicle(ped)) return;
    const float w = static_cast<float>(Ref<int>(RsGlobal_addr + 4));
    const float h = static_cast<float>(Ref<int>(RsGlobal_addr + 8));
    const float half = std::max(1.0f, g_cfg.crosshairSize * h / 480.0f / 2);
    const float border = std::max(1.0f, h / 720.0f);
    Square(w * 0.5f, h * g_cfg.crosshairY, half + border, {0, 0, 0, 200});
    Square(w * 0.5f, h * g_cfg.crosshairY, half, {255, 255, 255, 255});
}

}  // namespace

void CrosshairInstall(const FlightConfig& cfg) {
    g_cfg = cfg;
    g_origHudDraw = reinterpret_cast<void (*)()>(PatchCall(HudDrawCall_addr, reinterpret_cast<void*>(&HookHudDraw)));
    if (!g_origHudDraw) Log("AVISO: no se pudo enganchar el HUD; no habrá mira");
}
