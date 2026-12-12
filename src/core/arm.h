#pragma once
#include "vec3.h"

// Rotación de un hueso: filas como en RenderWare (right va a lo largo del brazo).
struct Basis { Vec3 right, up, at; };

Basis LocalToWorld(const Basis& local, const Basis& parentWorld);

// Rotación local que apunta el hueso a worldDir girándolo lo mínimo desde su postura de
// reposo: así el brazo se levanta sin retorcerse.
Basis LimbToward(const Basis& restLocal, const Basis& parentWorld, Vec3 worldDir);

// Orientación en el mundo de la mano estilo repulsor. En estos modelos +right son los dedos y
// +up la palma. raiseDeg: 0 = dedos hacia dir y palma abajo; 90 = dedos arriba y palma hacia dir.
Basis PalmOut(Vec3 worldDir, float raiseDeg);

Basis WorldToLocal(const Basis& world, const Basis& parentWorld);

Basis BlendBasis(const Basis& a, const Basis& b, float t);   // ortonormal para todo t en [0,1]

struct ArmState {
    float left = 0, right = 0;          // 0 = animación normal, 1 = extendido
    float leftHold = 0, rightHold = 0;  // s que seguirá arriba tras soltar
};
constexpr float kArmMoveTime = 0.15f, kArmHoldTime = 0.35f;

void ArmStep(ArmState& s, bool leftAim, bool rightAim, float dt);
inline bool ArmsAiming(const ArmState& s) { return s.leftHold > 0 || s.rightHold > 0; }
