#include "thrusters_game.h"
#include <cmath>
#include "fx.h"
#include "game_iii.h"
#include "thrusters.h"
#include "weapons_game.h"

using namespace gta;

namespace {

constexpr unsigned kCoronaBase = 0x1A0F0000;   // ids propios, uno por propulsor y otro para el destello
constexpr float kJetSpeed = 6.0f;              // m/s respecto al cuerpo
constexpr float kBurstTime = 0.2f;             // s de destello al despegar

struct NozzleDef { const char* bone; Vec3 local; };
// Suela: el eje right del pie baja hacia ella. Palma: lado +up de la mano.
constexpr NozzleDef kNozzles[NozzleCount] = {
    {"sfootl", {0.14f, 0.02f, 0}}, {"sfootr", {0.14f, 0.02f, 0}},
    {"slhand", {0.05f, 0.04f, 0}}, {"srhand", {0.05f, 0.04f, 0}},
};

ThrusterState g_state;
float g_burst = 0;

uint8_t Byte(float v) { return static_cast<uint8_t>(v < 0 ? 0 : v > 255 ? 255 : v); }

}  // namespace

void ThrustersRender(uintptr_t ped, const FlightConfig& cfg, bool flying, float speed01) {
    const ArmState& arms = WeaponsArms();
    const float dt = TimeStepSeconds();
    const ThrusterOutput out = ThrusterStep(g_state, {dt, flying, speed01, arms.left, arms.right}, cfg);
    g_burst = flying ? std::fmax(0.0f, g_burst - dt) : 0;
    if (!flying || !cfg.thrusters) return;

    const Vec3 bodyVel = MoveSpeed(ped) * 50.0f;
    const uintptr_t root = Ref<uintptr_t>(Ref<uintptr_t>(ped + ENT_RwClump) + CLUMP_Frame);
    const Vec3 toFeet = Ref<Vec3>(reinterpret_cast<uintptr_t (*)(uintptr_t)>(FrameGetLTM_addr)(root) + 0x20) * -1.0f;
    const float burst = g_burst / kBurstTime;

    Vec3 feet{0, 0, 0};
    for (int n = 0; n < NozzleCount; ++n) {
        Vec3 pos;
        Basis axes;
        if (!BoneWorld(ped, kNozzles[n].bone, kNozzles[n].local, &pos, &axes)) return;
        const bool boot = n == BootLeft || n == BootRight;
        if (boot) feet = feet + pos * 0.5f;
        const float power = out.power[n];
        if (power <= 0.01f) continue;
        const Vec3 dir = boot ? axes.right : toFeet;
        for (int i = 0; i < out.flames[n]; ++i)
            FxParticle(PARTICLE_Carflame, pos, bodyVel + dir * kJetSpeed, 0.10f + 0.12f * power,
                       static_cast<int>(60 + 80 * power));
        FxCorona(kCoronaBase + n, pos + dir * 0.05f, 0.15f + 0.25f * power + 0.8f * burst, 255, Byte(140 + 80 * burst),
                 Byte(50 + 150 * burst));
    }

    // Humo en el sitio por el que se pasa: no lleva la velocidad del cuerpo y queda atrás.
    for (int i = 0; i < out.smoke; ++i) FxParticle(PARTICLE_Smoke, feet + toFeet * 0.4f, {0, 0, 0}, 0.12f, 600);

    const float light = 4.0f + 4.0f * out.power[BootLeft] + 6.0f * burst;
    FxLight(feet, light, 1.0f, 0.55f, 0.2f);
    FxGroundLight(feet, light * 0.6f, 6.0f, 200, 110, 40);
}

void ThrustersTakeoff(uintptr_t ped, const FlightConfig& cfg) {
    if (!cfg.thrusters) return;
    g_burst = kBurstTime;
    const Vec3 p = PedPos(ped);
    bool found = false;
    const float z = reinterpret_cast<float (*)(float, float, float, bool*)>(FindGroundZ_addr)(p.x, p.y, p.z, &found);
    if (!found || p.z - z > 3.0f) return;
    for (int i = 0; i < 12; ++i) {
        const float a = static_cast<float>(i) * 6.2831853f / 12;
        const Vec3 out{std::cos(a), std::sin(a), 0};
        FxParticle(PARTICLE_HeliDust, Vec3{p.x, p.y, z + 0.1f} + out * 0.4f, out * 5.0f, 0.3f, 400);
    }
}
