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
    CHECK_NEAR(r.last.velocity.z, DefaultConfig().verticalSpeed, 0.1);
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
    i.ascendHeld = true;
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

// ---- Task 4: movimiento, inclinación, pose ----

namespace {
void SetPower(FlightState& s, int p) {
    FlightInput i = In();
    i.wheelDelta = p >= 0 ? 1 : -1;
    for (int k = 0; k < (p >= 0 ? p : -p); ++k) FlightStep(s, i, DefaultConfig());
}
}  // namespace

TEST(ZeroPowerHovers) {
    FlightState s;
    TakeOff(s);
    RunResult r = Run(s, In(), 100);
    CHECK(r.last.velocity.LengthXY() < 0.01);
    CHECK(r.last.pose == Pose::Hover);
    CHECK_NEAR(r.last.tiltDeg, 0.0, 0.5);
}

TEST(FullPowerFollowsCamera) {
    FlightState s;
    TakeOff(s);
    SetPower(s, 10);
    FlightInput i = In();
    i.camForward = {1, 0, -0.5f};
    RunResult r = Run(s, i, 250);           // 5 s
    CHECK_NEAR(r.last.velocity.x, DefaultConfig().maxSpeed, 0.5);
    CHECK_NEAR(r.last.velocity.y, 0.0, 0.5);
    CHECK_NEAR(r.last.velocity.z, 0.0, 0.5);
    CHECK(r.last.pose == Pose::Dive);
    CHECK_NEAR(r.last.tiltDeg, 80.0, 1.0);
    CHECK_NEAR(r.last.heading, HeadingFromDir({1, 0, 0}), 0.01);
}

TEST(HeadingMatchesDirection) {
    CHECK_NEAR(HeadingFromDir({0, 1, 0}), 0.0, 1e-6);
    CHECK_NEAR(HeadingFromDir({-1, 0, 0}), 3.14159265 / 2, 1e-5);
}

TEST(SmoothAcceleration) {
    FlightState s;
    TakeOff(s);
    SetPower(s, 10);
    s.velocity = {0, 0, 0};
    RunResult r = Run(s, In(), 1);
    CHECK(r.last.velocity.LengthXY() < DefaultConfig().maxSpeed * 0.1);
    CHECK(r.last.velocity.LengthXY() > 0);
}

TEST(HalfPowerBelowDiveThreshold) {
    FlightState s;
    TakeOff(s);
    SetPower(s, 5);
    RunResult r = Run(s, In(), 250);
    CHECK_NEAR(r.last.velocity.LengthXY(), DefaultConfig().maxSpeed / 2, 0.5);
    CHECK(r.last.pose == Pose::Hover);
    CHECK_NEAR(r.last.tiltDeg, 40.0, 1.0);
}

TEST(VerticalCameraKeepsPreviousDirection) {
    FlightState s;
    TakeOff(s);
    SetPower(s, 10);
    FlightInput i = In();
    i.camForward = {1, 0, 0};
    Run(s, i, 250);
    i.camForward = {0, 0, -1};              // mirando recto hacia abajo
    RunResult r = Run(s, i, 50);
    CHECK_NEAR(r.last.velocity.x, DefaultConfig().maxSpeed, 0.5);
    CHECK(r.last.velocity.x == r.last.velocity.x);   // sin NaN
}

TEST(BothVerticalKeysCancel) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.ascendHeld = true;
    i.descendHeld = true;
    RunResult r = Run(s, i, 150);
    CHECK_NEAR(r.last.velocity.z, 0.0, 0.05);
}

TEST(WaterFloorClampsDescent) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.descendHeld = true;
    Run(s, i, 50);                          // ya bajando
    i.pedZ = DefaultConfig().waterMargin + 0.05f;   // a 5 cm del límite
    i.waterLevel = 0;
    RunResult r = Run(s, i, 1);
    CHECK(r.last.velocity.z >= 0);
}

TEST(LargeDtIsClamped) {
    FlightState a, b;
    TakeOff(a);
    TakeOff(b);
    SetPower(a, 10);
    SetPower(b, 10);
    a.velocity = b.velocity = {0, 0, 0};
    FlightInput big = In();
    big.dt = 2.0f;
    FlightInput clamp = In();
    clamp.dt = 0.1f;
    FlightOutput oa = FlightStep(a, big, DefaultConfig());
    FlightOutput ob = FlightStep(b, clamp, DefaultConfig());
    CHECK_NEAR(oa.velocity.y, ob.velocity.y, 1e-4);
    CHECK_NEAR(oa.tiltDeg, ob.tiltDeg, 1e-4);
}

// ---- Daño por aterrizaje según velocidad ----

namespace {
FlightOutput LandAt(Vec3 velocity, float verticalSpeed = 8) {
    FlightState s;
    TakeOff(s);
    Run(s, In(), 30);
    s.velocity = velocity;
    FlightInput ground = In();
    ground.onGround = true;
    FlightConfig c = DefaultConfig();
    c.verticalSpeed = verticalSpeed;
    return FlightStep(s, ground, c);
}
}  // namespace

TEST(SlowLandingNoDamage) {
    FlightOutput o = LandAt({0, 0, -8});
    CHECK(o.landed);
    CHECK_NEAR(o.landingDamage, 0.0, 1e-6);
}

TEST(LandingDamageScalesWithSpeed) {
    FlightOutput half = LandAt({47.5f, 0, 0});     // a mitad de camino entre 15 y 80
    CHECK(half.landed);
    CHECK_NEAR(half.landingDamage, 50.0, 0.5);
    FlightOutput full = LandAt({0, 80, 0});
    CHECK_NEAR(full.landingDamage, 100.0, 0.5);
    FlightOutput diag = LandAt({30, 0, -40});      // |v| = 50, cuenta la velocidad total
    CHECK_NEAR(diag.landingDamage, 100.0 * (50 - 15) / 65.0, 0.5);
}

TEST(NoLandingDamageOnOtherFrames) {
    FlightState s;
    TakeOff(s);
    s.velocity = {80, 0, 0};
    RunResult r = Run(s, In(), 5);
    CHECK_NEAR(r.last.landingDamage, 0.0, 1e-6);
    FlightInput cancel = In();
    cancel.mustCancel = true;
    r = Run(s, cancel, 1);
    CHECK(r.cancelled == 1);
    CHECK_NEAR(r.last.landingDamage, 0.0, 1e-6);
}

// ---- Revisión final: Ctrl mantenido al aterrizar no debe disparar ----

TEST(FireSuppressedAfterLandingUntilDescendReleased) {
    FlightState s;
    TakeOff(s);
    Run(s, In(), 30);
    FlightInput land = In();
    land.onGround = true;
    land.descendHeld = true;                 // aterriza bajando con Ctrl
    RunResult r = Run(s, land, 1);
    CHECK(r.landed == 1);
    CHECK(r.last.suppressFire);
    r = Run(s, land, 100);                   // sigue con Ctrl pulsado 2 s, ya a pie
    CHECK(r.last.suppressFire);
    FlightInput release = In();
    release.onGround = true;
    r = Run(s, release, 1);                  // suelta Ctrl
    CHECK(!r.last.suppressFire);
    r = Run(s, land, 1);                     // vuelve a pulsarlo: ahora sí dispara
    CHECK(!r.last.suppressFire);
}

TEST(FireSuppressedAfterCancelUntilDescendReleased) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.descendHeld = true;
    i.mustCancel = true;
    RunResult r = Run(s, i, 1);
    CHECK(r.cancelled == 1);
    CHECK(r.last.suppressFire);
    i.descendHeld = false;
    r = Run(s, i, 1);
    CHECK(!r.last.suppressFire);
}

// ---- Armadura: el vuelo solo existe con ella puesta ----

TEST(NoSuitNoTakeoff) {
    FlightState s;
    FlightInput i = In();
    i.suitOn = false;
    i.jumpHeld = true;
    RunResult r = Run(s, i, 50);
    CHECK(r.tookOff == 0);
    CHECK(s.mode == FlightMode::OnFoot);
}

TEST(RemovingSuitMidFlightCancels) {
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.suitOn = false;
    RunResult r = Run(s, i, 1);
    CHECK(r.cancelled == 1);
    CHECK(!r.last.controlFlight);
    CHECK(r.last.invulnerable);
    r = Run(s, i, 55);                      // 1,1 s
    CHECK(!r.last.invulnerable);
}

// ---- Subir y bajar con teclas propias ----

TEST(AscendAndDescendKeysUseVerticalSpeed) {
    FlightConfig c = DefaultConfig();
    c.verticalSpeed = 33;
    FlightState s;
    TakeOff(s);
    FlightInput i = In();
    i.ascendHeld = true;
    CHECK_NEAR(Run(s, i, 150, c).last.velocity.z, 33.0, 0.1);
    i.ascendHeld = false;
    i.descendHeld = true;
    CHECK_NEAR(Run(s, i, 150, c).last.velocity.z, -33.0, 0.1);
}

TEST(JumpLiftsOnlyUntilReleasedAfterTakeoff) {
    FlightState s;
    FlightInput jump = In();
    jump.jumpHeld = true;
    jump.onGround = true;
    RunResult r = Run(s, jump, 80);          // sigue pulsado tras despegar: sube y no aterriza
    CHECK(r.tookOff == 1);
    CHECK(r.landed == 0);
    CHECK(r.last.velocity.z > 5);
    Run(s, In(), 1);                         // suelta
    jump.onGround = false;
    CHECK_NEAR(Run(s, jump, 150).last.velocity.z, 0.0, 0.05);   // ya no sube
}

TEST(AscendKeyDoesNotTakeOff) {
    FlightState s;
    FlightInput i = In();
    i.ascendHeld = true;
    CHECK(Run(s, i, 100).tookOff == 0);
}

TEST(DescendingAtVerticalSpeedNeverHurts) {
    for (float v : {8.0f, 20.0f, 40.0f, 80.0f, 120.0f}) {
        FlightOutput o = LandAt({0, 0, -v}, v);
        CHECK(o.landed);
        CHECK_NEAR(o.landingDamage, 0.0, 1e-3);
    }
    CHECK(LandAt({80, 0, -80}, 80).landingDamage <= 100.01f);   // nunca más que el máximo
}
