#include "flight.h"
#include <algorithm>
#include <cmath>

float HeadingFromDir(Vec3 d) { return std::atan2(-d.x, d.y); }

static FlightOutput OnFootOutput(const FlightState& s, const FlightInput& in) {
    FlightOutput o{};
    o.heading = HeadingFromDir(in.camForward);
    o.pose = Pose::None;
    o.invulnerable = s.graceTime > 0;
    return o;
}

static void EnterOnFoot(FlightState& s) {
    s.mode = FlightMode::OnFoot;
    s.jumpHeldTime = 0;
    s.flightTime = 0;
    s.power = 0;
    s.velocity = {0, 0, 0};
    s.tiltDeg = 0;
}

FlightOutput FlightStep(FlightState& s, const FlightInput& in, const FlightConfig& c) {
    const float dt = in.dt;

    if (!c.enabled) {
        if (s.mode == FlightMode::Flying) EnterOnFoot(s);
        s.graceTime = 0;
        return OnFootOutput(s, in);
    }

    if (s.mode == FlightMode::OnFoot) {
        s.graceTime = std::max(0.0f, s.graceTime - dt);
        if (in.mustCancel || !in.jumpHeld) {
            s.jumpHeldTime = 0;
            return OnFootOutput(s, in);
        }
        s.jumpHeldTime += dt;
        if (s.jumpHeldTime + 1e-4f < c.takeoffHoldTime) return OnFootOutput(s, in);
        // Despegue
        EnterOnFoot(s);
        s.mode = FlightMode::Flying;
        s.graceTime = 0;
        FlightOutput o = OnFootOutput(s, in);
        o.tookOff = true;
        o.controlFlight = true;
        o.pose = Pose::Hover;
        o.suppressWheel = o.suppressFire = o.invulnerable = true;
        return o;
    }

    // --- En vuelo ---
    if (in.mustCancel) {
        EnterOnFoot(s);
        s.graceTime = 0;
        FlightOutput o = OnFootOutput(s, in);
        o.cancelled = true;
        return o;
    }

    s.flightTime += dt;
    s.power = std::clamp(s.power + in.wheelDelta, 0, c.powerSteps);

    float targetZ = 0;
    if (in.jumpHeld && !in.descendHeld) targetZ = c.verticalSpeed;
    else if (in.descendHeld && !in.jumpHeld) targetZ = -c.verticalSpeed;

    if (in.onGround && targetZ <= 0 && s.flightTime >= c.minFlightTime) {
        EnterOnFoot(s);
        s.graceTime = c.landingGraceTime;
        FlightOutput o = OnFootOutput(s, in);
        o.landed = true;
        return o;
    }

    const float k = std::min(1.0f, c.acceleration * dt);
    Vec3 target{0, 0, targetZ};
    s.velocity = s.velocity + (target - s.velocity) * k;

    FlightOutput o{};
    o.controlFlight = true;
    o.velocity = s.velocity;
    o.heading = HeadingFromDir(in.camForward);
    o.tiltDeg = s.tiltDeg;
    o.pose = Pose::Hover;
    o.suppressWheel = o.suppressFire = o.invulnerable = true;
    return o;
}
