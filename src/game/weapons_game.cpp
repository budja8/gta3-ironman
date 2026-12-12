#include "weapons_game.h"
#include <cstring>
#include "fx.h"
#include "game_iii.h"
#include "log.h"
#include "suit_game.h"
#include "weapons.h"

using namespace gta;

namespace {

struct Weapon { int type, state, clip, total; unsigned timer; uint8_t rest[4]; }; // psdk CWeapon.h
static_assert(sizeof(ColPoint) == 0x28 && sizeof(Weapon) == WEAPON_Size, "tamaños del juego");

constexpr float kMuzzleClearance = 1.5f;   // m por delante de la mano donde nace el misil

WeaponsState g_weapons;
ArmState g_arms;
bool g_beam = false;                       // el rayo del pecho ocupa la puntería
bool g_allowed = false;
Vec3 g_aimDir{0, 1, 0};
uintptr_t g_soundPed = 0;                  // jugador cuya ranura 0 está cambiada para el sonido

void* P(uintptr_t a) { return reinterpret_cast<void*>(a); }

}  // namespace

bool LineOfSight(uintptr_t ped, Vec3 from, Vec3 to, ColPoint& hit, void*& entity) {
    using Fn = bool (*)(const Vec3&, const Vec3&, ColPoint&, void*&, bool, bool, bool, bool, bool, bool, bool);
    void*& ignore = Ref<void*>(IgnoreEntity_addr);
    void* const before = ignore;
    ignore = P(ped);
    entity = nullptr;
    const bool r = reinterpret_cast<Fn>(ProcessLineOfSight_addr)(
        from, to, hit, entity, true, true, true, true, true, true, false);   // como CWeapon::FireInstantHit
    ignore = before;
    return r && entity;
}

Vec3 AimDir(const FlightConfig& cfg) {
    const uintptr_t rwCam = Ref<uintptr_t>(TheCamera_addr + CAM_RwCamera);
    const float windowY = rwCam ? Ref<float>(rwCam + RWCAM_ViewWindowY) : 0.5f;
    return CrosshairDir(CameraFront(), CameraVec(CCAM_Up), windowY, cfg.crosshairY);
}

// Punto del mundo que tapa la mira.
Vec3 AimPoint(uintptr_t ped, const FlightConfig& cfg, Vec3 dir) {
    const Vec3 source = CameraVec(CCAM_Source);
    // Empezar a la altura del jugador: lo que haya entre la cámara y él no cuenta.
    const float skip = Dot(PedPos(ped) - source, dir);
    const Vec3 from = source + dir * (skip > 0 ? skip : 0);
    const Vec3 to = from + dir * cfg.gunRange;
    ColPoint hit;
    void* entity;
    return LineOfSight(ped, from, to, hit, entity) ? hit.point : to;
}

// Las matrices de los huesos son del último dibujo: se usa su posición relativa al cuerpo.
Vec3 BonePos(uintptr_t ped, const char* bone) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    void* atomic = clump ? FindBoneAtomic(clump, bone) : nullptr;
    if (!atomic) return PedPos(ped) + Vec3{0, 0, 0.4f};
    const uintptr_t frame = Ref<uintptr_t>(reinterpret_cast<uintptr_t>(atomic) + ATOMIC_Frame);
    const uintptr_t root = Ref<uintptr_t>(reinterpret_cast<uintptr_t>(clump) + CLUMP_Frame);
    return PedPos(ped) + (Ref<Vec3>(frame + FRAME_LtmPos) - Ref<Vec3>(root + FRAME_LtmPos));
}

// El audio elige la muestra según el arma en la mano, más tarde en este mismo frame.
void ShotSound(uintptr_t ped, int weaponType) {
    if (Ref<uint8_t>(ped + PED_CurrentWeapon) == 0) {
        Ref<int>(ped + PED_Weapons) = weaponType;
        g_soundPed = ped;
    }
    reinterpret_cast<void(__thiscall*)(void*, int, int, float)>(PlayOneShot_addr)(
        P(DMAudio_addr), Ref<int>(ped + PHYS_AudioEntity), SOUND_WeaponShot, 0.0f);
    reinterpret_cast<void (*)(int, int, void*, void*, int)>(RegisterEvent_addr)(
        EVENT_Gunshot, EVENT_EntityPed, P(ped), P(ped), 2000);
}

void BulletImpact(uintptr_t ped, void* victim, Vec3 from, Vec3 to, ColPoint& hit, Vec3 dir) {
    Weapon gun{WEAPONTYPE_M16, 0, 1, 1, 0, {}};
    const Vec3 flat = Normalize({dir.x, dir.y, 0});
    reinterpret_cast<void(__thiscall*)(Weapon*, void*, void*, Vec3*, Vec3*, ColPoint*, float, float)>(
        DoBulletImpact_addr)(&gun, P(ped), victim, &from, &to, &hit, flat.x, flat.y);
}

namespace {

void Flash(Vec3 pos) {
    FxParticle(PARTICLE_Gunflash, pos, {0, 0, 0}, 0, 0);
    FxLight(pos, 5.0f, 1.0f, 0.8f, 0.0f);
}

void FireBullet(uintptr_t ped, Vec3 target, bool left, const FlightConfig& cfg) {
    const Vec3 hand = BonePos(ped, left ? "slhand" : "srhand"), chest = PedPos(ped);
    Shot shot = GunShot(chest, hand, target, g_aimDir);
    ColPoint blocked;
    void* blocker;
    if (LineOfSight(ped, chest, hand, blocked, blocker)) shot = {chest, g_aimDir};   // la mano atraviesa algo
    Vec3 from = shot.from;
    const Vec3 dir = shot.dir;
    Vec3 to = from + dir * cfg.gunRange;   // algo más allá del punto, para que el rayo lo alcance
    ColPoint hit{};
    void* victim = nullptr;
    if (!LineOfSight(ped, from, to, hit, victim)) victim = nullptr;
    BulletImpact(ped, victim, from, to, hit, dir);
    Flash(hand);
    ShotSound(ped, WEAPONTYPE_M16);
}

bool MissileModelReady() {
    const uintptr_t state = Ref<uintptr_t>(StreamingInfo_ref) + MODEL_MISSILE * 20 + 8;
    if (Ref<uint8_t>(state) == 1) return true;
    reinterpret_cast<void (*)(int, int)>(RequestModel_addr)(MODEL_MISSILE, STREAM_KeepInMemory);
    reinterpret_cast<void (*)(bool)>(LoadRequested_addr)(false);
    return Ref<uint8_t>(state) == 1;
}

void FireMissile(uintptr_t ped, Vec3 target, const FlightConfig& cfg) {
    // Sale del dorso del antebrazo: algo detrás de la muñeca y por encima del brazo.
    const Vec3 wrist = BonePos(ped, "srhand");
    const Vec3 aim = Normalize(target - wrist);
    const Vec3 muzzle = wrist - aim * 0.12f + Normalize(Cross(Cross(aim, {0, 0, 1}), aim)) * 0.10f;
    const Vec3 dir = Normalize(target - muzzle);
    const Vec3 start = muzzle + dir * kMuzzleClearance;
    ColPoint hit;
    void* entity;
    // Desde el cuerpo, por si el brazo ya atraviesa la pared.
    if (LineOfSight(ped, PedPos(ped), muzzle, hit, entity) || LineOfSight(ped, muzzle, start, hit, entity)) {
        reinterpret_cast<bool (*)(void*, void*, int, const Vec3&, unsigned)>(AddExplosion_addr)(
            nullptr, P(ped), EXPLOSION_ROCKET, hit.point, 0);
        ShotSound(ped, WEAPONTYPE_ROCKETLAUNCHER);
        return;
    }
    if (!MissileModelReady()) { Log("misil: modelo no disponible"); return; }

    bool wasActive[PROJ_Count];
    for (int i = 0; i < PROJ_Count; ++i)
        wasActive[i] = Ref<uint8_t>(ProjectileInfo_addr + i * PROJ_InfoSize + PROJ_Active) != 0;
    if (!reinterpret_cast<bool (*)(void*, int, Vec3, float)>(AddProjectile_addr)(
            P(ped), WEAPONTYPE_ROCKETLAUNCHER, start, 0.0f))
        return;
    for (int i = 0; i < PROJ_Count; ++i) {
        const uintptr_t info = ProjectileInfo_addr + i * PROJ_InfoSize;
        const uintptr_t missile = Ref<uintptr_t>(Projectiles_addr + i * 4);
        if (wasActive[i] || !Ref<uint8_t>(info + PROJ_Active) || !missile) continue;
        // El juego lo orienta con la cámara; se corrige hacia la mira y se le suma nuestra velocidad.
        const Vec3 right = Normalize(Cross(dir, {0, 0, 1}));
        Ref<Vec3>(missile + ENT_Matrix + 0x00) = right;
        Ref<Vec3>(missile + ENT_Matrix + 0x10) = dir;
        Ref<Vec3>(missile + ENT_Matrix + 0x20) = Cross(right, dir);
        MoveSpeed(missile) = MissileVelocity(dir, MoveSpeed(ped) * 50.0f, cfg.missileSpeed) * (1.0f / 50.0f);
        Ref<unsigned>(info + PROJ_DestroyTime) =
            Ref<unsigned>(TimeMs_addr) + static_cast<unsigned>(cfg.missileLife * 1000.0f);
        break;
    }
    Flash(muzzle);
    ShotSound(ped, WEAPONTYPE_ROCKETLAUNCHER);
}

}  // namespace

void WeaponsRestoreSlot() {
    if (!g_soundPed) return;
    Ref<int>(g_soundPed + PED_Weapons) = 0;
    g_soundPed = 0;
}

bool WeaponsAllowed() { return g_allowed; }

bool WeaponsAiming(Vec3* dir) {
    const bool aiming = g_allowed && (g_beam || ArmsAiming(g_arms));
    if (aiming && dir) *dir = g_aimDir;
    return aiming;
}

Vec3 WeaponsAimDir() { return g_aimDir; }

const ArmState& WeaponsArms() { return g_arms; }

void WeaponsUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed, bool beamBusy) {
    g_allowed = allowed;          // la mira se ve también durante el rayo
    g_beam = beamBusy;
    allowed = allowed && !beamBusy;
    WeaponsInput in{};
    in.dt = TimeStepSeconds();
    in.gunHeld = Ref<uint8_t>(MouseNew_addr + MOUSE_Lmb) != 0;
    in.missileHeld = Ref<uint8_t>(MouseNew_addr + MOUSE_Rmb) != 0;
    in.allowed = allowed;
    const WeaponsOutput out = WeaponsStep(g_weapons, in, cfg);
    if (!allowed) g_arms.leftHold = g_arms.rightHold = g_arms.missileHold = 0;
    ArmStep(g_arms, allowed && in.gunHeld, allowed && in.missileHeld, in.dt);
    if (WeaponsAiming(nullptr)) g_aimDir = AimDir(cfg);
    if (!out.fireGun && !out.fireMissile) return;

    const Vec3 target = AimPoint(ped, cfg, g_aimDir);
    if (out.fireGun) FireBullet(ped, target, out.gunLeft, cfg);
    if (out.fireMissile) FireMissile(ped, target, cfg);
}
