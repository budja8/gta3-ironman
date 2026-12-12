#include "beam.h"
#include <algorithm>

static void Enter(BeamState& s, BeamPhase phase) { s.phase = phase; s.time = 0; }

BeamOutput BeamStep(BeamState& s, const BeamInput& in, const FlightConfig& c) {
    constexpr float kEps = 1e-4f;
    const float dt = std::clamp(in.dt, 0.0f, 0.1f);
    const bool on = in.held && in.allowed;
    BeamOutput o{};

    if (!in.held) s.needRelease = false;
    else if (!in.allowed || s.phase == BeamPhase::Cooldown) s.needRelease = true;

    switch (s.phase) {
    case BeamPhase::Cooldown:
        s.time += dt;
        if (s.time + kEps >= c.beamCooldown) Enter(s, BeamPhase::Ready);
        break;
    case BeamPhase::Ready:
        if (!on || s.needRelease) break;
        Enter(s, BeamPhase::Charging);
        [[fallthrough]];
    case BeamPhase::Charging:
        if (!on) { Enter(s, BeamPhase::Ready); break; }
        s.time += dt;
        if (s.time + kEps >= c.beamCharge) { Enter(s, BeamPhase::Firing); o.started = true; }
        break;
    case BeamPhase::Firing:
        s.time += dt;
        if (!on || s.time + kEps >= c.beamDuration) {
            Enter(s, BeamPhase::Cooldown);
            s.needRelease = in.held;
        }
        break;
    }

    o.firing = s.phase == BeamPhase::Firing;
    o.busy = o.firing || s.phase == BeamPhase::Charging;
    if (o.firing) { o.charge = 1; o.damage = c.beamDamage * dt; }
    else if (o.busy) o.charge = std::min(1.0f, s.time / std::max(kEps, c.beamCharge));
    return o;
}
