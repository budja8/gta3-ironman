#include "test_main.h"
#include "flight.h"

namespace {

FlightInput In() {
    FlightInput i{};
    i.dt = 0.02f;
    i.camForward = {0, 1, 0};
    i.pedZ = 10;
    i.waterLevel = -1e9f;
    return i;
}

struct RunResult { int tookOff = 0, landed = 0, cancelled = 0; FlightOutput last{}; };

RunResult Run(FlightState& s, const FlightInput& in, int frames,
              const FlightConfig& c = DefaultConfig()) {
    RunResult r;
    for (int f = 0; f < frames; ++f) {
        r.last = FlightStep(s, in, c);
        r.tookOff += r.last.tookOff;
        r.landed += r.last.landed;
        r.cancelled += r.last.cancelled;
    }
    return r;
}

// Despega (Shift 0,5 s) y suelta Shift.
void TakeOff(FlightState& s) {
    FlightInput i = In();
    i.jumpHeld = true;
    Run(s, i, 25);
    Run(s, In(), 1);
}

}  // namespace

TEST(TapJumpDoesNotTakeOff) {
    FlightState s;
    FlightInput i = In();
    i.jumpHeld = true;
    RunResult a = Run(s, i, 15);            // 0,3 s
    RunResult b = Run(s, In(), 50);         // suelta
    CHECK(a.tookOff + b.tookOff == 0);
    CHECK(s.mode == FlightMode::OnFoot);
}

TEST(HoldJumpTakesOff) {
    FlightState s;
    FlightInput i = In();
    i.jumpHeld = true;
    RunResult r = Run(s, i, 21);            // 0,42 s
    CHECK(r.tookOff == 1);
    CHECK(s.mode == FlightMode::Flying);
    CHECK(s.power == 0);
    CHECK(r.last.controlFlight);
}

TEST(HeldJumpAfterTakeoffClimbs) {
    FlightState s;
    FlightInput i = In();
    i.jumpHeld = true;
    Run(s, i, 21);
    RunResult r = Run(s, i, 1);
    CHECK(r.last.velocity.z > 0);
    r = Run(s, i, 100);                     // 2 s más
    CHECK_NEAR(r.last.velocity.z, 8.0, 0.1);
}

TEST(DescendHeldGoesDown) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.descendHeld = true;
    RunResult r = Run(s, i, 10);
    CHECK(r.last.velocity.z < 0);
}

TEST(WheelAdjustsPowerClamped) {
    FlightState s;
    TakeOff(s);
    FlightInput up = In();
    up.wheelDelta = 1;
    Run(s, up, 15);
    CHECK(s.power == 10);
    FlightInput down = In();
    down.wheelDelta = -1;
    Run(s, down, 15);
    CHECK(s.power == 0);
}

TEST(WheelIgnoredOnFoot) {
    FlightState s;
    FlightInput up = In();
    up.wheelDelta = 1;
    Run(s, up, 5);
    CHECK(s.power == 0);
}

TEST(PowerResetsOnEachTakeoff) {
    FlightState s;
    TakeOff(s);
    FlightInput up = In();
    up.wheelDelta = 1;
    Run(s, up, 5);
    CHECK(s.power == 5);
    FlightInput ground = In();
    ground.onGround = true;
    RunResult r = Run(s, ground, 30);
    CHECK(r.landed == 1);
    TakeOff(s);
    CHECK(s.mode == FlightMode::Flying);
    CHECK(s.power == 0);
}

TEST(LandsWhenStandingAndNotClimbing) {
    FlightState s;
    TakeOff(s);
    Run(s, In(), 30);                       // > minFlightTime
    FlightInput ground = In();
    ground.onGround = true;
    RunResult r = Run(s, ground, 1);
    CHECK(r.landed == 1);
    CHECK(s.mode == FlightMode::OnFoot);
    CHECK(!r.last.controlFlight);
    CHECK(r.last.invulnerable);
    r = Run(s, ground, 45);                 // 0,9 s: aún en gracia
    CHECK(r.last.invulnerable);
    r = Run(s, ground, 10);                 // 1,1 s
    CHECK(!r.last.invulnerable);
}

TEST(NoLandingRightAfterTakeoff) {
    FlightState s;
    TakeOff(s);
    FlightInput ground = In();
    ground.onGround = true;
    RunResult r = Run(s, ground, 10);       // 0,2 s más (total < 0,5 s de vuelo)
    CHECK(r.landed == 0);
    CHECK(s.mode == FlightMode::Flying);
}

TEST(NoLandingWhileClimbing) {
    FlightState s;
    TakeOff(s);
    Run(s, In(), 30);
    FlightInput i = In();
    i.onGround = true;
    i.jumpHeld = true;
    RunResult r = Run(s, i, 10);
    CHECK(r.landed == 0);
    CHECK(s.mode == FlightMode::Flying);
}

TEST(CancelRestoresOnFoot) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.mustCancel = true;
    RunResult r = Run(s, i, 1);
    CHECK(r.cancelled == 1);
    CHECK(s.mode == FlightMode::OnFoot);
    CHECK(!r.last.controlFlight);
    CHECK(!r.last.invulnerable);
    FlightInput hold = In();
    hold.jumpHeld = true;
    hold.mustCancel = true;
    r = Run(s, hold, 50);
    CHECK(r.tookOff == 0);
}

TEST(SuppressionOnlyWhileFlying) {
    FlightState s;
    FlightInput i = In();
    i.wheelDelta = 1;
    i.descendHeld = true;
    RunResult r = Run(s, i, 1);
    CHECK(!r.last.suppressWheel);
    CHECK(!r.last.suppressFire);
    TakeOff(s);
    r = Run(s, i, 1);
    CHECK(r.last.suppressWheel);
    CHECK(r.last.suppressFire);
}

TEST(DisabledDoesNothing) {
    FlightConfig c = DefaultConfig();
    c.enabled = false;
    FlightState s;
    FlightInput i = In();
    i.jumpHeld = true;
    RunResult r = Run(s, i, 50, c);
    CHECK(r.tookOff == 0);
    CHECK(!r.last.controlFlight);
    CHECK(s.mode == FlightMode::OnFoot);
}
