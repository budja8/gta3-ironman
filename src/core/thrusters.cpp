#include "thrusters.h"
#include <algorithm>

namespace {
constexpr float kFlamesPerSecond = 60, kSmokePerSecond = 25;
constexpr float kIdlePower = 0.35f, kPalmShare = 0.6f, kSmokeFrom = 0.3f;
constexpr int kMaxPerFrame = 4;

// Convierte un ritmo por segundo en partículas enteras; un tirón no deja deuda.
int Emit(float& debt, float perSecond, float dt) {
    debt += perSecond * dt;
    const int n = static_cast<int>(debt);
    if (n > kMaxPerFrame) { debt = 0; return kMaxPerFrame; }
    debt -= static_cast<float>(n);
    return n;
}
}  // namespace

ThrusterOutput ThrusterStep(ThrusterState& s, const ThrusterInput& in, const FlightConfig& c) {
    ThrusterOutput o{};
    if (!in.flying || !c.thrusters) { s = ThrusterState{}; return o; }
    const float dt = std::max(0.0f, in.dt), speed = std::clamp(in.speed01, 0.0f, 1.0f);

    const float boot = kIdlePower + (1 - kIdlePower) * speed;
    o.power[BootLeft] = o.power[BootRight] = boot;
    o.power[PalmLeft] = boot * kPalmShare * (1 - std::clamp(in.leftArm, 0.0f, 1.0f));
    o.power[PalmRight] = boot * kPalmShare * (1 - std::clamp(in.rightArm, 0.0f, 1.0f));
    for (int n = 0; n < NozzleCount; ++n) o.flames[n] = Emit(s.flameDebt[n], kFlamesPerSecond * o.power[n], dt);

    const float smoke = c.thrusterSmoke && speed > kSmokeFrom ? (speed - kSmokeFrom) / (1 - kSmokeFrom) : 0;
    o.smoke = Emit(s.smokeDebt, kSmokePerSecond * smoke, dt);
    return o;
}
