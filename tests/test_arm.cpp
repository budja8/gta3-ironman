#include "arm.h"
#include "test_main.h"

namespace {
const Basis kIdentity{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
const Basis kTurned{{0, 1, 0}, {-1, 0, 0}, {0, 0, 1}};          // 90° en z
const Basis kRest{{-0.92f, -0.18f, 0.348f}, {0.27f, -0.937f, 0.229f}, {0.285f, 0.305f, 0.909f}};
const Vec3 kDirs[] = {{0, 1, 0}, {0, 0, 1}, {0, -1, 0}, {1, 0, 0}, {-1, 0, 0}, {0.92f, 0.18f, -0.348f}};

void CheckOrthonormal(const Basis& b) {
    CHECK_NEAR(b.right.Length(), 1, 1e-4);
    CHECK_NEAR(b.up.Length(), 1, 1e-4);
    CHECK_NEAR(b.at.Length(), 1, 1e-4);
    CHECK_NEAR(Dot(b.right, b.up), 0, 1e-4);
    CHECK_NEAR(Dot(b.right, b.at), 0, 1e-4);
    CHECK_NEAR(Dot(Cross(b.right, b.up), b.at), 1, 1e-4);       // sin espejo
}
}  // namespace

TEST(LimbPointsAtTarget) {
    for (const Basis& parent : {kIdentity, kTurned})
        for (Vec3 d : kDirs) {
            d = d * (1 / d.Length());
            const Basis w = LocalToWorld(LimbToward(kRest, parent, d), parent);
            CHECK_NEAR(Dot(w.right, d), 1, 1e-4);
        }
}

TEST(LimbBasisIsOrthonormal) {   // incluye la dirección opuesta al reposo (última de kDirs)
    for (Vec3 d : kDirs) CheckOrthonormal(LimbToward(kRest, kTurned, d * (1 / d.Length())));
}

TEST(LimbAtRestDoesNotTwist) {
    const Basis b = LimbToward(kRest, kIdentity, kRest.right * (1 / kRest.right.Length()));
    CHECK_NEAR(Dot(b.up, kRest.up), 1, 2e-3);
}

TEST(BlendStaysOrthonormal) {
    const Basis target = LimbToward(kRest, kIdentity, {0.92f, 0.18f, -0.348f});   // media vuelta
    for (float t : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) CheckOrthonormal(BlendBasis(kRest, target, t));
    CHECK_NEAR(Dot(BlendBasis(kRest, target, 1).right, target.right), 1, 1e-4);
    CHECK_NEAR(Dot(BlendBasis(kRest, target, 0).right, kRest.right), 1, 2e-3);
}

TEST(AimEasesInAndOut) {
    ArmState s;
    ArmStep(s, true, true, 0.075f);
    CHECK_NEAR(s.left, 0.5, 1e-4);
    ArmStep(s, true, true, 0.075f);
    CHECK_NEAR(s.left, 1, 1e-4);
    CHECK_NEAR(s.right, 1, 1e-4);
    ArmStep(s, false, false, 0.3f);             // aún dentro de la espera
    CHECK_NEAR(s.left, 1, 1e-4);
    CHECK(ArmsAiming(s));
    ArmStep(s, false, false, 0.1f);
    CHECK(!ArmsAiming(s));
    ArmStep(s, false, false, 0.2f);
    CHECK_NEAR(s.left, 0, 1e-4);
    ArmStep(s, true, true, 2.0f);
    CHECK(s.left <= 1);
    ArmStep(s, false, false, 2.0f);
    CHECK(s.left >= 0);
}

TEST(MissileOnlyRaisesRightArm) {
    ArmState s;
    ArmStep(s, false, true, 0.01f);             // un clic de un frame
    for (int i = 0; i < 20; ++i) ArmStep(s, false, false, 0.01f);
    CHECK_NEAR(s.right, 1, 1e-4);
    CHECK_NEAR(s.left, 0, 1e-4);
}

TEST(HandDropsForMissileOnly) {
    ArmState s;
    ArmStep(s, false, true, 0.01f);
    CHECK_NEAR(s.handDrop, 1, 1e-4);            // desde reposo sube ya doblada
    for (int i = 0; i < 45; ++i) ArmStep(s, false, false, 0.01f);
    CHECK(s.right > 0 && s.right < 1);
    CHECK_NEAR(s.handDrop, 1, 1e-4);            // y baja igual, sin pasar por la palma
    ArmState g;
    ArmStep(g, true, false, 0.2f);
    CHECK_NEAR(g.handDrop, 0, 1e-4);
    ArmStep(g, true, true, 0.075f);             // misil en plena ráfaga: transición suave
    CHECK_NEAR(g.handDrop, 0.5, 1e-4);
    ArmStep(g, true, true, 0.1f);
    CHECK_NEAR(g.handDrop, 1, 1e-4);
    for (int i = 0; i < 60; ++i) ArmStep(g, true, false, 0.01f);
    CHECK_NEAR(g.handDrop, 0, 1e-4);            // sigue la ráfaga: vuelve la palma
}

TEST(NegativeRaiseBendsHandDown) {
    const Basis h = PalmOut({0, 1, 0}, -60);
    CheckOrthonormal(h);
    CHECK(h.right.z < -0.8f);                   // dedos abajo
    CHECK(h.right.y > 0);
    CHECK(h.up.y < 0);                          // palma hacia el cuerpo
}

TEST(PalmFacesTarget) {
    for (Vec3 d : kDirs) {                      // incluye vertical hacia arriba
        d = d * (1 / d.Length());
        const Basis h = PalmOut(d, 90);
        CheckOrthonormal(h);
        CHECK_NEAR(Dot(h.up, d), 1, 1e-4);
    }
    CHECK_NEAR(PalmOut({0, 1, 0}, 90).right.z, 1, 1e-4);      // dedos arriba
    const Basis flat = PalmOut({0, 1, 0}, 0);
    CHECK_NEAR(flat.right.y, 1, 1e-4);                        // dedos al frente
    CHECK_NEAR(flat.up.z, -1, 1e-4);                          // palma abajo
    CheckOrthonormal(PalmOut({0, 0, -1}, 80));
}

TEST(WorldToLocalRoundTrip) {
    const Basis w = PalmOut({0.6f, 0.8f, 0}, 80);
    const Basis back = LocalToWorld(WorldToLocal(w, kTurned), kTurned);
    CHECK_NEAR(Dot(back.right, w.right), 1, 1e-4);
    CHECK_NEAR(Dot(back.up, w.up), 1, 1e-4);
}
