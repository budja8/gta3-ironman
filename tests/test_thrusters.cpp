#include <algorithm>
#include "test_main.h"
#include "thrusters.h"

namespace {
struct Sum { int flames[NozzleCount] = {}, smoke = 0, maxFlames = 0; ThrusterOutput last{}; };

Sum Run(ThrusterState& s, ThrusterInput in, int frames, const FlightConfig& c = DefaultConfig()) {
    Sum r;
    for (int i = 0; i < frames; ++i) {
        r.last = ThrusterStep(s, in, c);
        for (int n = 0; n < NozzleCount; ++n) {
            r.flames[n] += r.last.flames[n];
            r.maxFlames = std::max(r.maxFlames, r.last.flames[n]);
        }
        r.smoke += r.last.smoke;
    }
    return r;
}
ThrusterInput Fly(float fps, float speed01) { return {1 / fps, true, speed01, 0, 0}; }

void CheckOff(const ThrusterOutput& o) {
    for (int n = 0; n < NozzleCount; ++n) CHECK(o.power[n] == 0 && o.flames[n] == 0);
    CHECK(o.smoke == 0);
}
}  // namespace

TEST(NoFlightNoThrust) {
    ThrusterState s;
    Run(s, Fly(180, 1), 1);                  // deja deuda
    CHECK(s.flameDebt[BootLeft] > 0);
    ThrusterInput in = Fly(180, 1);
    in.flying = false;
    CheckOff(Run(s, in, 1).last);
    CHECK(s.flameDebt[BootLeft] == 0 && s.smokeDebt == 0);
}

TEST(HoverIsSmallerThanFullSpeed) {
    ThrusterState s;
    CHECK_NEAR(Run(s, Fly(60, 0), 1).last.power[BootLeft], 0.35, 1e-5);
    CHECK_NEAR(Run(s, Fly(60, 1), 1).last.power[BootRight], 1, 1e-5);
    CHECK_NEAR(Run(s, Fly(60, 1), 1).last.power[PalmLeft], 0.6, 1e-5);
    CHECK_NEAR(Run(s, Fly(60, 1.5f), 1).last.power[BootLeft], 1, 1e-5);
}

TEST(ShootingArmShutsItsPalm) {
    ThrusterState s;
    ThrusterInput in = Fly(60, 1);
    in.rightArm = 1;
    Sum r = Run(s, in, 60);
    CHECK(r.last.power[PalmRight] == 0 && r.flames[PalmRight] == 0);
    CHECK_NEAR(r.last.power[PalmLeft], 0.6, 1e-5);
}

TEST(FlamesPerSecondIndependentOfFps) {
    for (int fps : {30, 60, 180}) {
        ThrusterState s;
        Sum r = Run(s, Fly(fps, 1), fps);
        CHECK_NEAR(r.flames[BootLeft], 60, 1);
        CHECK_NEAR(r.flames[BootRight], 60, 1);
    }
}

TEST(HitchIsCapped) {
    ThrusterState s;
    CHECK(Run(s, Fly(0.5f, 1), 1).maxFlames <= 4);
    CHECK(Run(s, Fly(180, 1), 1).maxFlames <= 1);
}

TEST(SmokeOnlyWhenFast) {
    ThrusterState s;
    CHECK(Run(s, Fly(60, 0.2f), 60).smoke == 0);
    CHECK_NEAR(Run(s, Fly(60, 1), 60).smoke, 25, 1);
    FlightConfig c = DefaultConfig();
    c.thrusterSmoke = false;
    CHECK(Run(s, Fly(60, 1), 60, c).smoke == 0);
}

TEST(ThrustersOffInConfig) {
    ThrusterState s;
    FlightConfig c = DefaultConfig();
    c.thrusters = false;
    CheckOff(Run(s, Fly(60, 1), 10, c).last);
}

TEST(FxDefaults) {
    FlightConfig c = DefaultConfig();
    CHECK(c.thrusters && c.thrusterSmoke);
    CHECK_NEAR(c.beamCharge, 1, 1e-6);
    CHECK_NEAR(c.beamDuration, 3, 1e-6);
    CHECK_NEAR(c.beamCooldown, 5, 1e-6);
    CHECK_NEAR(c.beamDamage, 1000, 1e-6);
}

TEST(FxKeysParse) {
    FlightConfig c = ParseConfig("[Armor]\nThrusters=0\nThrusterSmoke=0\nBeamCharge=0\nBeamDuration=2\n"
                                 "BeamCooldown=0\nBeamDamage=500\n");
    CHECK(!c.thrusters && !c.thrusterSmoke);
    CHECK_NEAR(c.beamCharge, 0, 1e-6);
    CHECK_NEAR(c.beamDuration, 2, 1e-6);
    CHECK_NEAR(c.beamCooldown, 0, 1e-6);
    CHECK_NEAR(c.beamDamage, 500, 1e-6);
}

TEST(FxBadValues) {
    FlightConfig c = ParseConfig("[Armor]\nBeamCharge=-1\nBeamDuration=0\nBeamCooldown=x\nBeamDamage=0\n");
    CHECK_NEAR(c.beamCharge, 1, 1e-6);
    CHECK_NEAR(c.beamDuration, 3, 1e-6);
    CHECK_NEAR(c.beamCooldown, 5, 1e-6);
    CHECK_NEAR(c.beamDamage, 1000, 1e-6);
}
