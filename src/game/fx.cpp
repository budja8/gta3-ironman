#include "fx.h"
#include "game_iii.h"
#include "suit_game.h"

using namespace gta;

void FxParticle(int type, Vec3 pos, Vec3 velocity, float size, int lifeMs) {
    const Vec3 perStep = velocity * (1.0f / 50.0f);
    using Fn = void* (*)(int, const Vec3&, const Vec3&, void*, float, int, int, int, int);
    reinterpret_cast<Fn>(AddParticle_addr)(type, pos, perStep, nullptr, size, 0, 0, 0, lifeMs);
}

void FxLight(Vec3 pos, float radius, float r, float g, float b) {
    using Fn = void (*)(int, Vec3, Vec3, float, float, float, float, int, int);
    reinterpret_cast<Fn>(AddLight_addr)(0, pos, Vec3{0, 0, 0}, radius, r, g, b, 0, 0);
}

void FxGroundLight(Vec3 pos, float radius, float reach, uint8_t r, uint8_t g, uint8_t b) {
    void* texture = Ref<void*>(ShadowExplosionTex_addr);
    if (!texture) return;
    using Fn = void (*)(int, void*, Vec3*, float, float, float, float, int, int, int, int, float, int, float);
    reinterpret_cast<Fn>(StoreShadow_addr)(SHADOW_Additive, texture, &pos, radius, 0, 0, -radius, 255, r, g, b,
                                           reach, 0, 1.0f);
}

void FxCorona(unsigned id, Vec3 pos, float size, uint8_t r, uint8_t g, uint8_t b) {
    using Fn = void (*)(unsigned, int, int, int, int, const Vec3&, float, float, int, int, int, int, int, float);
    reinterpret_cast<Fn>(RegisterCorona_addr)(id, r, g, b, 255, pos, size, 150.0f, CORONA_Star, 0, 0, 0, 0, 0.0f);
}

bool BoneWorld(uintptr_t ped, const char* bone, Vec3 local, Vec3* pos, Basis* axes) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    void* atomic = clump ? FindBoneAtomic(clump, bone) : nullptr;
    const uintptr_t frame = atomic ? Ref<uintptr_t>(reinterpret_cast<uintptr_t>(atomic) + ATOMIC_Frame) : 0;
    if (!frame) return false;
    const uintptr_t m = reinterpret_cast<uintptr_t (*)(uintptr_t)>(FrameGetLTM_addr)(frame);
    const Basis b{Ref<Vec3>(m), Ref<Vec3>(m + 0x10), Ref<Vec3>(m + 0x20)};
    if (pos) *pos = Ref<Vec3>(m + 0x30) + b.right * local.x + b.up * local.y + b.at * local.z;
    if (axes) *axes = b;
    return true;
}
