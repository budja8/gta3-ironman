#include "anim.h"
#include <cmath>
#include "game_iii.h"
#include "suit_game.h"

using namespace gta;

void ApplyPose(uintptr_t ped, Pose pose, Pose previous, const FlightConfig& cfg) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    if (!clump) return;
    if (pose == Pose::None) {
        if (previous != Pose::None) BlendAnimation(clump, ANIM_GROUP_MAN, ANIM_IDLE_STANCE, 4.0f);
        return;
    }
    const int id = pose == Pose::Dive ? ANIM_EV_DIVE : ANIM_FALL_GLIDE;
    const uintptr_t a = reinterpret_cast<uintptr_t>(BlendAnimation(clump, ANIM_GROUP_MAN, id, 4.0f));
    if (!a) return;
    if (pose == Pose::Dive) {
        if (pose != previous) AssocSetCurrentTime(a, cfg.diveAnimTime);
        Ref<float>(a + ASSOC_Speed) = 0.0f;
    } else {
        Ref<int>(a + ASSOC_Flags) |= ASSOC_REPEAT;
        Ref<float>(a + ASSOC_Speed) = cfg.glideAnimSpeed;
    }
}

void ApplyVisualTilt(uintptr_t ped, float tiltDeg) {
    const uintptr_t m = ped + ENT_Matrix;
    const Vec3 right = Ref<Vec3>(m + 0x00), fwd = Ref<Vec3>(m + 0x10), up = Ref<Vec3>(m + 0x20);
    const float t = tiltDeg * 3.14159265f / 180.0f, c = std::cos(t), s = std::sin(t);
    // Cabeza hacia delante: gira forward/up alrededor del eje right.
    Ref<Vec3>(m + 0x10) = fwd * c - up * s;
    Ref<Vec3>(m + 0x20) = up * c + fwd * s;
    MatrixUpdateRW(m);
    EntityUpdateRwFrame(ped);
    // Restaurar la matriz de física (vertical); el RwFrame conserva la inclinación.
    Ref<Vec3>(m + 0x00) = right;
    Ref<Vec3>(m + 0x10) = fwd;
    Ref<Vec3>(m + 0x20) = up;
}

namespace {

// Postura de reposo de los brazos respecto al torso (frames de player.dff; igual en el modelo original).
constexpr Basis kRestLeft{{-0.92f, -0.18f, 0.34f}, {0.27f, -0.94f, 0.23f}, {0.28f, 0.31f, 0.91f}};
constexpr Basis kRestRight{{-0.92f, -0.18f, -0.34f}, {0.27f, -0.93f, -0.23f}, {-0.28f, -0.31f, 0.91f}};
constexpr Basis kStraight{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

uintptr_t BoneFrame(void* clump, const char* name) {
    void* atomic = FindBoneAtomic(clump, name);
    return atomic ? Ref<uintptr_t>(reinterpret_cast<uintptr_t>(atomic) + ATOMIC_Frame) : 0;
}

Basis ReadBasis(uintptr_t m) { return {Ref<Vec3>(m), Ref<Vec3>(m + 0x10), Ref<Vec3>(m + 0x20)}; }

Basis WorldBasis(uintptr_t frame) {
    return ReadBasis(reinterpret_cast<uintptr_t (*)(uintptr_t)>(FrameGetLTM_addr)(frame));
}

void WriteRotation(uintptr_t frame, const Basis& b) {
    const uintptr_t m = frame + FRAME_Modelling;
    Ref<Vec3>(m) = b.right;
    Ref<Vec3>(m + 0x10) = b.up;
    Ref<Vec3>(m + 0x20) = b.at;
    reinterpret_cast<void* (*)(uintptr_t)>(RwMatrixUpdate_addr)(m);
    reinterpret_cast<void* (*)(uintptr_t)>(FrameUpdateObjects_addr)(frame);
}

void AimArm(void* clump, const char* upperName, const char* lowerName, const char* handName,
            const Basis& rest, Vec3 dir, float amount, float handRaiseDeg) {
    if (amount <= 0) return;
    const uintptr_t upper = BoneFrame(clump, upperName), lower = BoneFrame(clump, lowerName);
    const uintptr_t torso = upper ? Ref<uintptr_t>(upper + 4) : 0;   // RwObject.parent
    if (!torso || !lower) return;
    const Basis torsoWorld = WorldBasis(torso);
    const float t = amount * amount * (3 - 2 * amount);              // arranque y frenada suaves
    WriteRotation(upper, BlendBasis(ReadBasis(upper + FRAME_Modelling), LimbToward(rest, torsoWorld, dir), t));
    WriteRotation(lower, BlendBasis(ReadBasis(lower + FRAME_Modelling), kStraight, t));
    const uintptr_t hand = BoneFrame(clump, handName);
    if (!hand) return;
    const Basis palm = WorldToLocal(PalmOut(dir, handRaiseDeg), WorldBasis(lower));
    WriteRotation(hand, BlendBasis(ReadBasis(hand + FRAME_Modelling), palm, t));
}

}  // namespace

void ApplyArmAim(uintptr_t ped, Vec3 worldDir, const ArmState& arms, const FlightConfig& cfg) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    if (!clump || (arms.left <= 0 && arms.right <= 0)) return;
    const float rightHand = cfg.handRaiseDeg + (-cfg.missileHandDropDeg - cfg.handRaiseDeg) * arms.handDrop;
    AimArm(clump, "supperarml", "slowerarml", "slhand", kRestLeft, worldDir, arms.left, cfg.handRaiseDeg);
    AimArm(clump, "supperarmr", "slowerarmr", "srhand", kRestRight, worldDir, arms.right, rightHand);
}
