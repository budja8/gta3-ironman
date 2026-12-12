#include "arm.h"
#include <algorithm>
#include <cmath>

namespace {

Vec3 Unit(Vec3 v, Vec3 fallback) {
    const float len = v.Length();
    return len < 1e-5f ? fallback : v * (1.0f / len);
}

Vec3 Rotate(Vec3 v, Vec3 axis, float c, float s) {   // Rodrigues
    return v * c + Cross(axis, v) * s + axis * (Dot(axis, v) * (1 - c));
}

Basis RotateBasis(const Basis& b, Vec3 axis, float c, float s) {
    return {Rotate(b.right, axis, c, s), Rotate(b.up, axis, c, s), Rotate(b.at, axis, c, s)};
}

Basis Orthonormalize(Basis b) {   // los datos del modelo y de la animación traen redondeos
    b.right = Unit(b.right, {1, 0, 0});
    b.up = Unit(b.up - b.right * Dot(b.right, b.up), {0, 1, 0});
    b.at = Cross(b.right, b.up);
    return b;
}

void StepArm(float& amount, float& hold, bool aim, float dt) {
    hold = aim ? kArmHoldTime : std::max(0.0f, hold - dt);
    const float move = dt / kArmMoveTime;
    amount = std::clamp(amount + (hold > 0 ? move : -move), 0.0f, 1.0f);
}

}  // namespace

Basis LocalToWorld(const Basis& l, const Basis& p) {
    const auto row = [&p](Vec3 v) { return p.right * v.x + p.up * v.y + p.at * v.z; };
    return {row(l.right), row(l.up), row(l.at)};
}

Basis LimbToward(const Basis& restLocal, const Basis& p, Vec3 worldDir) {
    const Basis rest = Orthonormalize(restLocal);
    const Vec3 dir = Unit({Dot(worldDir, p.right), Dot(worldDir, p.up), Dot(worldDir, p.at)}, rest.right);
    const Vec3 cross = Cross(rest.right, dir);
    const float s = cross.Length(), c = Dot(rest.right, dir);
    if (s < 1e-4f) return c > 0 ? rest : RotateBasis(rest, rest.up, -1, 0);   // ya apunta, o media vuelta
    return Orthonormalize(RotateBasis(rest, cross * (1 / s), c, s));
}

Basis WorldToLocal(const Basis& w, const Basis& p) {
    const auto row = [&p](Vec3 v) { return Vec3{Dot(v, p.right), Dot(v, p.up), Dot(v, p.at)}; };
    return {row(w.right), row(w.up), row(w.at)};
}

Basis PalmOut(Vec3 worldDir, float raiseDeg) {
    const Vec3 dir = Unit(worldDir, {0, 1, 0});
    const Vec3 up = Unit(Vec3{0, 0, 1} - dir * dir.z, {0, 1, 0});   // arriba, perpendicular al tiro
    const float a = raiseDeg * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
    Basis h;
    h.right = dir * c + up * s;
    h.up = dir * s - up * c;
    h.at = Cross(h.right, h.up);
    return h;
}

Basis BlendBasis(const Basis& from, const Basis& to, float t) {
    const Basis a = Orthonormalize(from), b = Orthonormalize(to);
    // Giro único que lleva a→b, aplicado en la proporción t.
    const Vec3 twice = Cross(a.right, b.right) + Cross(a.up, b.up) + Cross(a.at, b.at);
    const float c = std::clamp((Dot(a.right, b.right) + Dot(a.up, b.up) + Dot(a.at, b.at) - 1) / 2, -1.0f, 1.0f);
    Vec3 axis;
    if (twice.Length() > 1e-3f) {
        axis = twice * (1 / twice.Length());
    } else if (c > 0) {
        return t < 0.5f ? a : b;   // prácticamente iguales
    } else {
        // Media vuelta: el eje es el que no cambia al sumar ambas orientaciones.
        Vec3 best = a.right + b.right;
        if ((a.up + b.up).Length() > best.Length()) best = a.up + b.up;
        if ((a.at + b.at).Length() > best.Length()) best = a.at + b.at;
        axis = Unit(best, a.up);
    }
    const float angle = std::acos(c) * t;
    return Orthonormalize(RotateBasis(a, axis, std::cos(angle), std::sin(angle)));
}

void ArmStep(ArmState& s, bool gun, bool missile, float dt) {
    dt = std::max(0.0f, dt);
    const bool atRest = s.right <= 0;
    StepArm(s.left, s.leftHold, gun, dt);
    StepArm(s.right, s.rightHold, gun || missile, dt);

    s.missileHold = missile ? kArmHoldTime : std::max(0.0f, s.missileHold - dt);
    // Sin nada pulsado la mano conserva su postura mientras baja el brazo.
    if (s.missileHold <= 0 && !gun) return;
    const float target = s.missileHold > 0 ? 1.0f : 0.0f;
    const float move = atRest ? 1.0f : dt / kArmMoveTime;
    s.handDrop = std::clamp(target, s.handDrop - move, s.handDrop + move);
}
