#include "weapons.h"
#include <algorithm>

WeaponsOutput WeaponsStep(WeaponsState& s, const WeaponsInput& in, const FlightConfig& c) {
    WeaponsOutput o{};
    const float dt = std::max(0.0f, in.dt);
    s.gunTimer -= dt;
    s.missileTimer = std::max(0.0f, s.missileTimer - dt);

    const bool gun = in.allowed && in.gunHeld;
    const bool missile = in.allowed && in.missileHeld;
    o.aiming = gun || missile;

    if (gun && s.gunTimer <= 1e-4f) {
        const float period = 1.0f / c.gunFireRate;
        o.fireGun = true;
        o.gunLeft = s.leftNext;
        s.leftNext = !s.leftNext;
        // El retraso de este frame se descuenta del siguiente para no bajar la cadencia con pocos
        // FPS; si fue un tirón, se olvida para no soltar una ráfaga.
        s.gunTimer = s.gunTimer < -period ? period : s.gunTimer + period;
    } else if (!gun) {
        s.gunTimer = std::max(0.0f, s.gunTimer);
    }

    if (missile && s.missileTimer <= 1e-4f) {
        o.fireMissile = true;
        s.missileTimer = c.missileCooldown;
    }
    return o;
}

Vec3 Normalize(Vec3 v) {
    const float len = v.Length();
    if (len < 1e-6f) return {0, 1, 0};
    return v * (1.0f / len);
}

Vec3 CrosshairDir(Vec3 front, Vec3 up, float viewWindowY, float yFrac) {
    return Normalize(front + up * ((1.0f - 2.0f * yFrac) * viewWindowY));
}

Vec3 MissileVelocity(Vec3 dir, Vec3 playerVel, float speed) {
    const float along = dir.x * playerVel.x + dir.y * playerVel.y + dir.z * playerVel.z;
    return dir * (speed + std::max(0.0f, along));
}

Shot GunShot(Vec3 chest, Vec3 hand, Vec3 target, Vec3 aimDir) {
    const float kMinGap = 0.2f;   // m
    if (Dot(target - hand, aimDir) < kMinGap) return {chest, aimDir};
    return {hand, Normalize(target - hand)};
}
