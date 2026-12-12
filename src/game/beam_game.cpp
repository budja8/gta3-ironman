#include "beam_game.h"
#include <cmath>
#include "beam.h"
#include "fx.h"
#include "game_iii.h"
#include "weapons.h"
#include "weapons_game.h"

using namespace gta;

namespace {

constexpr int kBeamTraces = 10;                 // de las 16 del juego; el resto, para las demás armas
constexpr float kBeamRadius = 0.04f;            // m
constexpr float kHitInterval = 0.1f;            // s entre golpes
constexpr Vec3 kReactor{0.14f, 0.17f, 0};       // en el hueso storso; +Y es el frente del pecho
constexpr unsigned kCoronaChest = 0x1A0F0010, kCoronaHit = 0x1A0F0011;

struct Trace { Vec3 from, to; uint8_t exists, counter, intensity, pad; };   // psdk CBulletTrace.h
static_assert(sizeof(Trace) == 0x1C, "tamaño del juego");
struct OwnTrace { int slot; Vec3 to; };   // el juego acorta las estelas moviendo `from`, nunca `to`

BeamState g_beam;
BeamOutput g_out{};
Vec3 g_target{0, 0, 0};
bool g_hitSomething = false;
float g_hitTimer = 0, g_pendingDamage = 0;
OwnTrace g_own[kBeamTraces];
int g_ownCount = 0;

Trace* Traces() { return reinterpret_cast<Trace*>(BulletTraces_addr); }
bool Same(Vec3 a, Vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

// Suelta solo las nuestras: si una caducó, su hueco puede ser ya de la bala de otro.
void ReleaseTraces() {
    for (int i = 0; i < g_ownCount; ++i) {
        Trace& t = Traces()[g_own[i].slot];
        if (t.exists && Same(t.to, g_own[i].to)) t.exists = 0;
    }
    g_ownCount = 0;
}

void DrawBeam(Vec3 from, Vec3 to) {
    const Vec3 dir = Normalize(to - from);
    const Vec3 side = Normalize(Cross(dir, std::fabs(dir.z) < 0.9f ? Vec3{0, 0, 1} : Vec3{1, 0, 0}));
    const Vec3 up = Cross(side, dir);
    for (int slot = 0; slot < BulletTraces_count && g_ownCount < kBeamTraces; ++slot) {
        Trace& t = Traces()[slot];
        if (t.exists) continue;
        const float a = static_cast<float>(g_ownCount) * 6.2831853f / kBeamTraces;
        const Vec3 off = (side * std::cos(a) + up * std::sin(a)) * kBeamRadius;
        // Contador 0: el juego no la acorta. Si dejamos de renovarla, se apaga sola.
        t = Trace{from + off, to + off, 1, 0, 255, 0};
        g_own[g_ownCount++] = {slot, t.to};
    }
}

void Hit(uintptr_t ped, void* victim, Vec3 from, ColPoint& hit, float damage) {
    const Vec3 dir = Normalize(hit.point - from);
    BulletImpact(ped, victim, from, hit.point, hit, dir);   // chispas, reacción, autoría y estrellas
    if (!victim) return;
    const int type = Ref<uint8_t>(reinterpret_cast<uintptr_t>(victim) + ENT_TypeFlags) & 7;
    if (type == ENTITY_Vehicle) {
        reinterpret_cast<void(__thiscall*)(void*, void*, int, float)>(VehicleInflictDamage_addr)(
            victim, reinterpret_cast<void*>(ped), WEAPONTYPE_M16, damage);
    } else if (type == ENTITY_Ped) {
        // Como explosión: los derriba.
        reinterpret_cast<bool(__thiscall*)(void*, void*, int, float, int, int)>(InflictDamage_addr)(
            victim, reinterpret_cast<void*>(ped), WEAPONTYPE_EXPLOSION, damage, 0, 0);
    }
}

}  // namespace

void BeamReset() {
    ReleaseTraces();
    g_beam = BeamState{};
    g_out = BeamOutput{};
}

bool BeamBusy() { return g_out.busy; }

void BeamUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed) {
    const float dt = TimeStepSeconds();
    g_out = BeamStep(g_beam, {dt, Ref<uint8_t>(MouseNew_addr + MOUSE_Mmb) != 0, allowed}, cfg);
    if (!g_out.firing) {
        g_hitTimer = g_pendingDamage = 0;
        ReleaseTraces();   // también si el jugador ya no se dibuja (coche, cinemática)
        return;
    }

    const Vec3 aim = AimDir(cfg);
    const Vec3 chest = BonePos(ped, "storso");
    const Shot shot = GunShot(chest, chest, AimPoint(ped, cfg, aim), aim);
    ColPoint hit{};
    void* victim = nullptr;
    g_target = shot.from + shot.dir * cfg.gunRange;
    g_hitSomething = LineOfSight(ped, shot.from, g_target, hit, victim);
    if (g_hitSomething) g_target = hit.point;
    if (g_out.started) ShotSound(ped, WEAPONTYPE_ROCKETLAUNCHER);

    g_pendingDamage += g_out.damage;
    g_hitTimer -= dt;
    if (g_hitTimer > 0) return;
    g_hitTimer = kHitInterval;
    if (g_hitSomething) Hit(ped, victim, shot.from, hit, g_pendingDamage);
    g_pendingDamage = 0;   // lo que no toca a nadie no se acumula para el siguiente
}

void BeamRender(uintptr_t ped) {
    ReleaseTraces();
    if (!g_out.busy) return;
    Vec3 chest;
    if (!BoneWorld(ped, "storso", kReactor, &chest, nullptr)) return;
    const float c = g_out.charge;
    FxCorona(kCoronaChest, chest, 0.1f + 0.5f * c + (g_out.firing ? 0.4f : 0.0f), 220, 235, 255);
    FxLight(chest, 2.0f + 6.0f * c, 0.8f * c, 0.9f * c, c);
    if (!g_out.firing) return;
    DrawBeam(chest, g_target);
    if (!g_hitSomething) return;
    FxCorona(kCoronaHit, g_target, 0.8f, 220, 235, 255);
    FxLight(g_target, 8.0f, 0.8f, 0.9f, 1.0f);
}
