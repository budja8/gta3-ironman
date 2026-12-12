#include <algorithm>
#include "beam.h"
#include "test_main.h"

namespace {
struct R { int firing = 0, started = 0; float damage = 0, maxDamage = 0; BeamOutput last{}; };

R Run(BeamState& s, float seconds, bool held, bool allowed = true, int fps = 100) {
    R r;
    const int frames = static_cast<int>(seconds * fps + 0.5f);
    for (int i = 0; i < frames; ++i) {
        r.last = BeamStep(s, {1.0f / fps, held, allowed}, DefaultConfig());
        r.firing += r.last.firing;
        r.started += r.last.started;
        r.damage += r.last.damage;
        r.maxDamage = std::max(r.maxDamage, r.last.damage);
    }
    return r;
}
}  // namespace

TEST(ChargesThenFires) {
    BeamState s;
    R r = Run(s, 0.9f, true);
    CHECK(r.firing == 0);
    CHECK_NEAR(r.last.charge, 0.9, 0.011);
    r = Run(s, 0.2f, true);
    CHECK(r.last.firing);
    CHECK(r.started == 1);
    CHECK_NEAR(r.last.charge, 1, 1e-5);
}

TEST(EarlyReleaseCostsNothing) {
    BeamState s;
    Run(s, 0.5f, true);
    Run(s, 0.01f, false);
    CHECK(s.phase == BeamPhase::Ready);
    CHECK(Run(s, 0.9f, true).firing == 0);
    CHECK(Run(s, 0.2f, true).started == 1);
}

TEST(StopsAtDuration) {
    BeamState s;
    R r = Run(s, 6, true);
    CHECK_NEAR(r.firing, 300, 1);
    CHECK(s.phase == BeamPhase::Cooldown);
    CHECK(r.last.charge == 0);
}

TEST(ReleaseStopsBeam) {
    BeamState s;
    Run(s, 2, true);
    CHECK(!Run(s, 0.01f, false).last.firing);
    CHECK(s.phase == BeamPhase::Cooldown);
}

TEST(HoldingDoesNotChain) {
    BeamState s;
    CHECK(Run(s, 20, true).started == 1);
    Run(s, 0.01f, false);
    CHECK(Run(s, 1.1f, true).started == 1);
}

TEST(PressDuringCooldownWaitsForRelease) {
    BeamState s;
    Run(s, 2, true);
    Run(s, 1, false);
    R r = Run(s, 10, true);
    CHECK(r.started == 0);
    CHECK(!r.last.busy);
}

TEST(InterruptedWhileFiring) {
    BeamState s;
    Run(s, 2, true);
    CHECK(!Run(s, 0.01f, true, false).last.firing);
    CHECK(s.phase == BeamPhase::Cooldown);
    BeamState c;
    Run(c, 0.5f, true);
    Run(c, 0.01f, true, false);
    CHECK(c.phase == BeamPhase::Ready);
    CHECK(Run(c, 3, true).started == 0);     // sigue pulsado: no arranca solo
}

TEST(DamagePerSecondIndependentOfFps) {
    for (int fps : {30, 180}) {
        BeamState s;
        Run(s, 1.1f, true, true, fps);
        CHECK_NEAR(Run(s, 1, true, true, fps).damage, 1000, 50);
    }
}

TEST(HitchDoesNotSpikeDamage) {
    BeamState s;
    Run(s, 1.5f, true);
    CHECK(BeamStep(s, {2.0f, true, true}, DefaultConfig()).damage <= 100.01f);
}

TEST(BusyWhileChargingOrFiring) {
    BeamState s;
    CHECK(!Run(s, 0.1f, false).last.busy);
    CHECK(Run(s, 0.5f, true).last.busy);
    CHECK(Run(s, 1, true).last.busy);
    CHECK(!Run(s, 0.1f, false).last.busy);
}
