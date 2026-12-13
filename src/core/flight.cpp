#include "flight.h"
#include <algorithm>
#include <cmath>

float HeadingFromDir(Vec3 d) { return std::atan2(-d.x, d.y); }

static FlightOutput OnFootOutput(const FlightState& s, const FlightInput& in) {
    FlightOutput o{};
    o.heading = HeadingFromDir(in.camForward);
    o.pose = Pose::None;
    o.invulnerable = s.graceTime > 0;
    o.suppressFire = s.fireLatch;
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
    const float dt = std::clamp(in.dt, 0.0f, 0.1f);

    if (!c.enabled) {
        if (s.mode == FlightMode::Flying) EnterOnFoot(s);
        s.graceTime = 0;
        s.fireLatch = false;
        return OnFootOutput(s, in);
    }

    if (s.mode == FlightMode::OnFoot) {
        s.graceTime = std::max(0.0f, s.graceTime - dt);
        if (!in.descendHeld) s.fireLatch = false;
        if (in.mustCancel || !in.suitOn || !in.jumpHeld) {
            s.jumpHeldTime = 0;
            return OnFootOutput(s, in);
        }
        s.jumpHeldTime += dt;
        if (s.jumpHeldTime + 1e-4f < c.takeoffHoldTime) return OnFootOutput(s, in);
        // Despegue
        EnterOnFoot(s);
        s.mode = FlightMode::Flying;
        s.takeoffLift = true;
        s.graceTime = 0;
        FlightOutput o = OnFootOutput(s, in);
        o.tookOff = true;
        o.controlFlight = true;
        o.pose = Pose::Hover;
        o.suppressWheel = o.suppressFire = o.invulnerable = true;
        return o;
    }

    // --- En vuelo ---
    if (in.mustCancel || !in.suitOn) {
        EnterOnFoot(s);
        // Quitarse la armadura en el aire da un instante de gracia; morir o subir a un coche, no.
        s.graceTime = in.mustCancel ? 0 : c.landingGraceTime;
        s.fireLatch = in.descendHeld;
        FlightOutput o = OnFootOutput(s, in);
        o.cancelled = true;
        return o;
    }

    s.flightTime += dt;
    s.power = std::clamp(s.power + in.wheelDelta, 0, c.powerSteps);

    if (!in.jumpHeld) s.takeoffLift = false;
    const bool ascend = in.ascendHeld || s.takeoffLift;
    float targetZ = 0;
    if (ascend && !in.descendHeld) targetZ = c.verticalSpeed;
    else if (in.descendHeld && !ascend) targetZ = -c.verticalSpeed;

    if (in.onGround && targetZ <= 0 && s.flightTime >= c.minFlightTime) {
        const float impact = s.velocity.Length();
        // Bajar solo con la tecla nunca hace daño, por rápido que se configure.
        const float safe = std::max(c.safeLandingSpeed, c.verticalSpeed);
        const float range = std::max(1e-3f, c.maxSpeed - safe);
        const float damage = std::clamp((impact - safe) / range, 0.0f, 1.0f) * c.landingDamageAtMax;
        EnterOnFoot(s);
        s.graceTime = c.landingGraceTime;
        s.fireLatch = in.descendHeld;
        FlightOutput o = OnFootOutput(s, in);
        o.landed = true;
        o.landingDamage = damage;
        return o;
    }

    // Dirección horizontal: la de la cámara, o la anterior si la cámara mira en vertical.
    const float camXY = in.camForward.LengthXY();
    if (camXY > 1e-3f) s.lastDir = {in.camForward.x / camXY, in.camForward.y / camXY, 0};

    const float speed = c.maxSpeed * static_cast<float>(s.power) / static_cast<float>(c.powerSteps);
    Vec3 target = s.lastDir * speed;
    target.z = targetZ;

    const float k = std::min(1.0f, c.acceleration * dt);
    s.velocity = s.velocity + (target - s.velocity) * k;

    // No bajar por debajo del agua + margen.
    if (s.velocity.z < 0 && in.pedZ + s.velocity.z * dt < in.waterLevel + c.waterMargin)
        s.velocity.z = 0;

    const float hSpeed = s.velocity.LengthXY();
    const float tiltTarget = c.maxTiltDeg * std::min(1.0f, hSpeed / c.maxSpeed);
    s.tiltDeg += (tiltTarget - s.tiltDeg) * std::min(1.0f, c.tiltRate * dt);

    FlightOutput o{};
    o.controlFlight = true;
    o.velocity = s.velocity;
    o.heading = hSpeed > 0.5f ? HeadingFromDir(s.velocity) : HeadingFromDir(s.lastDir);
    o.tiltDeg = s.tiltDeg;
    o.pose = hSpeed >= c.diveThreshold * c.maxSpeed ? Pose::Dive : Pose::Hover;
    o.suppressWheel = o.suppressFire = o.invulnerable = true;
    return o;
}
