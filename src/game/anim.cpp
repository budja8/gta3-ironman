#include "anim.h"
#include <cmath>
#include "game_iii.h"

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
