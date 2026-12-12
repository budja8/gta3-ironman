#pragma once
// Direcciones y offsets de gta3.exe 1.0 (GAME_10EN).
// "psdk" = plugin-sdk (DK22Pac) plugin_III/game_III/<archivo>.
// "asm"  = comprobado desensamblando gta3.exe 1.0 con objdump.
#include <cstdint>
#include "memory.h"
#include "vec3.h"

namespace gta {

// ---------------- Funciones ----------------
constexpr uintptr_t FindPlayerPed_addr      = 0x4A1150; // psdk common.cpp
constexpr uintptr_t BlendAnimation_addr     = 0x403710; // psdk CAnimManager.cpp (cdecl: clump, group, anim, delta)
constexpr uintptr_t GetWaterLevel_addr      = 0x555440; // asm: cdecl bool (x, y, z, float* out, bool); 5 llamadas
constexpr uintptr_t InflictDamage_addr     = 0x4EA420; // psdk CPed.cpp (thiscall bool: by, type, damage, piece, dir); 21 llamadas
constexpr uint8_t   InflictDamage_prologue[6] = {0xD9, 0x05, 0xB8, 0x9A, 0x5F, 0x00}; // asm: flds [0x5F9AB8]
constexpr int       WEAPONTYPE_FALL         = 21;       // psdk enums/eWeaponType.h
constexpr uintptr_t CPlayerPed_vtable       = 0x5FA500; // psdk CPlayerPed.h VTABLE_DESC
constexpr int       VT_ProcessControl       = 8;        // psdk CEntity.h orden; asm: slot = 0x4EFD90 (CPlayerPed::ProcessControl)
constexpr int       VT_PreRender            = 12;       // asm: slot = 0x4CFDD0 (CPed::PreRender)
constexpr int       VT_Render               = 13;       // asm: slot = 0x4D03F0 (CPed::Render)

// ---------------- Globales ----------------
constexpr uintptr_t Pads_addr               = 0x6F0360; // psdk CPad.cpp, CPad[2], tamaño 0xFC
constexpr uintptr_t TheCamera_addr          = 0x6FACF8; // psdk CCamera.cpp
constexpr uintptr_t TimeStep_addr           = 0x8E2CB4; // psdk CTimer.cpp ms_fTimeStep (pasos de 1/50 s)
constexpr uintptr_t CutsceneRunning_addr    = 0x95CCF5; // psdk CCutsceneMgr.cpp ms_running
constexpr uintptr_t GameVersionProbe_addr   = 0x5C1E70; // psdk shared/GameVersion.cpp

// ---------------- CPad (psdk CPad.h / CControllerState.h) ----------------
constexpr int PAD_NewState              = 0x00;
constexpr int CS_LeftShoulder2          = 0x0A;  // asm: CycleWeaponLeftJustDown lee NewState+0xA
constexpr int CS_RightShoulder1         = 0x0C;
constexpr int CS_RightShoulder2         = 0x0E;  // ciclo de arma derecha
constexpr int CS_ButtonSquare           = 0x1C;  // asm: JumpJustDown lee NewState+0x1C
constexpr int CS_ButtonCross            = 0x20;
constexpr int CS_ButtonCircle           = 0x22;
constexpr int CS_ShockButtonR           = 0x26;  // psdk CControllerState.h: mirar atrás
constexpr int PAD_Mode                  = 0xD4;  // asm: GetWeapon usa Mode 0/1->0x22, 2->0x20, 3->0x0C
constexpr int PAD_DisablePlayerControls = 0xDF;

// ---------------- Armadura: modelo, skin y trucos ----------------
constexpr uintptr_t CheatString_addr        = 0x885B90; // asm 0x492450: teclas, la última primero
constexpr int       CheatString_len         = 20;
constexpr uintptr_t LoadClumpFile_addr      = 0x4767C0; // psdk CFileLoader::LoadAtomicFile2Return; asm: lee un clump
constexpr uintptr_t ClumpForAllAtomics_addr = 0x59EDD0; // asm: recorre clump+8
constexpr uintptr_t AtomicSetGeometry_addr  = 0x59EFA0; // asm: (atomic, geometry, flags), con conteo de referencias
constexpr uintptr_t GeometryAddRef_addr     = 0x5ACF40; // asm: ++refCount (+0xE)
constexpr uintptr_t GeometryDestroy_addr    = 0x5ACF50; // psdk RpGeometryDestroy; asm: --refCount y libera en 0
constexpr uintptr_t FrameNodeName_addr      = 0x527150; // psdk NodeName.cpp
constexpr uintptr_t PushCurrentTxd_addr     = 0x527900; // psdk CTxdStore.cpp
constexpr uintptr_t PopCurrentTxd_addr      = 0x527910; // psdk CTxdStore.cpp
constexpr uintptr_t SetCurrentTxd_addr      = 0x5278C0; // psdk CTxdStore.cpp
constexpr uintptr_t SkinTxdSlot_addr        = 0x8F1AA0; // asm 0x59BA00 (GetSkinTexture)
constexpr uintptr_t Player0_addr            = 0x9412F0; // psdk CWorld.cpp Players[0]
constexpr int       PI_SkinName             = 0x118;    // psdk CPlayerInfo.h, char[32]
constexpr uintptr_t SetPlayerSkin_addr      = 0x4A16D0; // psdk CPlayerInfo.cpp (thiscall)
constexpr int       ATOMIC_Frame            = 0x04;     // RwObject.parent
constexpr int       ATOMIC_Geometry         = 0x18;     // asm 0x59EFAA

// ---------------- Armas del ped ----------------
constexpr uintptr_t SetCurrentWeapon_addr = 0x4CFA60;   // psdk CPed.cpp (thiscall, int)
constexpr int PED_Weapons       = 0x35C;  // psdk CPed.h, 13 ranuras CWeapon
constexpr int WEAPON_Size       = 0x18;   // psdk CWeapon.h: tipo 0x0, estado 0x4, cargador 0x8, total 0xC, timer 0x10
constexpr int WEAPON_AmmoTotal  = 0x0C;
constexpr int PED_StoredWeapon  = 0x494;  // psdk CPed.h (arma guardada al subir a un coche)
constexpr int PED_CurrentWeapon = 0x498;  // psdk CPed.h, uint8
constexpr int PED_SelectedWeapon = 0x554; // psdk CPlayerPed.h, uint8; asm 0x4F2526: si difiere de la actual, se reequipa
constexpr int WEAPON_SlotCount  = 13;

// ---------------- Disparos ----------------
constexpr uintptr_t MouseNew_addr          = 0x8809F0; // psdk CPad.cpp NewMouseControllerState
constexpr int MOUSE_Lmb = 0x0, MOUSE_Rmb = 0x1, MOUSE_Mmb = 0x2, MOUSE_WheelUp = 0x3, MOUSE_WheelDown = 0x4; // psdk CMouseControllerState.h
constexpr uintptr_t ProcessLineOfSight_addr = 0x4AF970; // psdk CWorld.cpp
constexpr uintptr_t IgnoreEntity_addr      = 0x8F6494; // psdk CWorld::pIgnoreEntity
constexpr uintptr_t DoBulletImpact_addr    = 0x55F950; // psdk CWeapon.cpp (thiscall); asm: victim nulo = solo estela
constexpr uintptr_t AddProjectile_addr     = 0x55B030; // psdk CProjectileInfo.cpp
constexpr uintptr_t Projectiles_addr       = 0x87C748; // psdk ms_apProjectile[32]
constexpr uintptr_t ProjectileInfo_addr    = 0x64ED50; // asm 0x55B7CE: gaProjectileInfo[32]
constexpr int PROJ_Count = 32, PROJ_InfoSize = 0x1C, PROJ_DestroyTime = 0x8, PROJ_Active = 0xC; // psdk CProjectileInfo.h
constexpr uintptr_t AddExplosion_addr      = 0x5591C0; // psdk CExplosion.cpp (víctima, autor, tipo, pos, retardo)
constexpr int       EXPLOSION_ROCKET       = 2;        // psdk eExplosionType.h
constexpr uintptr_t AddParticle_addr       = 0x50D140; // psdk CParticle.cpp
constexpr int       PARTICLE_Gunflash      = 0xC;      // asm 0x563B2F (FireOneInstantHitRound)
constexpr int PARTICLE_Smoke = 16, PARTICLE_Carflame = 21, PARTICLE_HeliDust = 46; // psdk tParticleType.h; particle.cfg
constexpr uintptr_t RegisterCorona_addr    = 0x4FA080; // psdk CCoronas.cpp; máximo 56, hay que registrarla cada frame
constexpr int       CORONA_Star            = 0;        // psdk CCoronas.h TYPE_STAR
constexpr uintptr_t StoreShadow_addr       = 0x513750; // psdk CShadows::StoreShadowToBeRendered (con textura)
constexpr int       SHADOW_Additive        = 2;        // psdk CShadows.h: suma luz al suelo
constexpr uintptr_t ShadowExplosionTex_addr = 0x8F2A00; // psdk CShadows.cpp gpShadowExplosionTex
constexpr uintptr_t FindGroundZ_addr       = 0x4B3AE0; // psdk CWorld::FindGroundZFor3DCoord
constexpr uintptr_t AddLight_addr          = 0x510790; // psdk CPointLights.cpp
constexpr uintptr_t RequestModel_addr      = 0x407EA0; // psdk CStreaming.cpp
constexpr uintptr_t LoadRequested_addr     = 0x40A440; // psdk CStreaming::LoadAllRequestedModels
constexpr uintptr_t StreamingInfo_ref      = 0x40A4AD; // psdk CStreaming.cpp: operando con &ms_aInfoForModel
constexpr int       STREAM_KeepInMemory    = 0x8;      // psdk CStreamingInfo.h
constexpr int       MODEL_MISSILE          = 179;      // data/default.ide
constexpr uintptr_t DMAudio_addr           = 0x95CDBE; // psdk cDMAudio.cpp
constexpr uintptr_t PlayOneShot_addr       = 0x57C840; // psdk cDMAudio.cpp (thiscall)
constexpr int       SOUND_WeaponShot       = 0x2F;     // asm 0x55C7C3 (CWeapon::Fire)
constexpr uintptr_t RegisterEvent_addr     = 0x475C50; // psdk CEventList.cpp
constexpr int EVENT_Gunshot = 4, EVENT_EntityPed = 1;  // psdk eEventType.h, eEventEntity.h
constexpr uintptr_t TimeMs_addr            = 0x885B48; // psdk CTimer.cpp
constexpr int WEAPONTYPE_M16 = 6, WEAPONTYPE_ROCKETLAUNCHER = 8, WEAPONTYPE_EXPLOSION = 18; // psdk eWeaponType.h
constexpr uintptr_t BulletTraces_addr      = 0x72B1B8; // asm 0x518E90 (CBulletTraces::aTraces)
constexpr int       BulletTraces_count     = 16;       // asm 0x518EA4; brillo en +0x1A (balas: 25-56)
constexpr uintptr_t VehicleInflictDamage_addr = 0x551950; // psdk CVehicle.cpp (thiscall); asm: sin vida explota al momento
constexpr int ENT_TypeFlags = 0x50, ENTITY_Vehicle = 2, ENTITY_Ped = 3; // asm 0x55C78C: 3 bits bajos
constexpr int PHYS_AudioEntity = 0x64;                 // psdk CPhysical.h
constexpr int CLUMP_Frame = 0x04, FRAME_LtmPos = 0x80; // RwObject.parent; RwFrame: ltm 0x50 + pos 0x30

// ---------------- Mira ----------------
constexpr uintptr_t HudDrawCall_addr  = 0x48E420;      // asm: call CHud::Draw (0x5052A0), tras la lógica y el audio
constexpr uintptr_t DrawRect_addr     = 0x51F970;      // psdk CSprite2d::DrawRect(CRect const&, CRGBA const&)
constexpr uintptr_t RsGlobal_addr     = 0x8F4360;      // psdk RenderWare.cpp: ancho +4, alto +8
constexpr uintptr_t ReplayMode_addr   = 0x95CD5B;      // psdk CReplay::Mode; asm 0x5052E0: 1 = reproduciendo
constexpr uintptr_t MenuActive_addr   = 0x8F59D8 + 0x111; // psdk CMenuManager.h m_bMenuActive

// ---------------- CEntity / CPhysical / CPed ----------------
constexpr int ENT_Matrix          = 0x04;   // psdk CPlaceable.h; CMatrix: right 0x0, up(forward) 0x10, at(up) 0x20, pos 0x30
constexpr int ENT_RwClump         = 0x4C;   // psdk CEntity.h
constexpr int PHYS_MoveSpeed      = 0x78;   // psdk CPhysical.h (CVector, unidades / paso de 1/50 s)
constexpr int PHYS_DamageImpulse  = 0x10C;  // psdk CPhysical.h m_fDamageImpulse (golpes por colisión)
constexpr int PHYS_Flags          = 0x122;  // psdk CPhysical.h: bit0 bIsHeavy, bit1 bAffectedByGravity, bit3 bIsInWater
constexpr uint8_t PHYS_bAffectedByGravity = 1 << 1;
constexpr uint8_t PHYS_bIsInWater         = 1 << 3;
constexpr int PED_Flags0          = 0x154;  // psdk CPed.h: bit0 bIsStanding, bit1 bWasStanding
constexpr int PED_Flags1          = 0x155;  // psdk CPed.h: bit3 bIsInTheAir, bit4 bIsLanding
constexpr uint8_t PED_bIsStanding = 1 << 0;
constexpr uint8_t PED_bIsInTheAir = 1 << 3;
constexpr uint8_t PED_bIsLanding  = 1 << 4;
constexpr int PED_State           = 0x224;  // psdk CPed.h m_ePedState
constexpr int PED_LastState       = 0x228;  // psdk CPed.h m_eLastPedState
constexpr int PED_Health          = 0x2C0;  // psdk CPed.h
constexpr int PED_HeadingCurrent  = 0x2DC;  // psdk CPed.h m_fHeadingCurrent (m_fRotationCur en re3)
constexpr int PED_HeadingGoal     = 0x2E0;  // psdk CPed.h m_fHeadingGoal
constexpr int PED_InVehicle       = 0x314;  // psdk CPed.h m_bInVehicle

// ePedState (psdk CPed.h)
enum PedState : int {
    PEDSTATE_IDLE = 1, PEDSTATE_JUMP = 35, PEDSTATE_FALL = 36, PEDSTATE_GETUP = 37,
    PEDSTATE_DRIVING = 44, PEDSTATE_PASSENGER = 45, PEDSTATE_DIE = 48, PEDSTATE_DEAD = 49,
    PEDSTATE_CARJACK = 50, PEDSTATE_DRAG_FROM_CAR = 51, PEDSTATE_ENTER_CAR = 52,
    PEDSTATE_STEAL_CAR = 53, PEDSTATE_EXIT_CAR = 54, PEDSTATE_ARRESTED = 56,
};

// ---------------- CCamera / CCam ----------------
constexpr int CAM_ActiveCam = 0x76;    // psdk CCamera.h (uint8)
constexpr int CAM_Cams      = 0x1A4;   // psdk CCamera.h m_asCams
constexpr int CCAM_Size     = 0x1A4;   // psdk CCam.h
constexpr int CCAM_Front    = 0x140;   // psdk CCam.h m_vecFront
constexpr int CCAM_Source   = 0x14C;   // psdk CCam.h m_vecSource
constexpr int CCAM_Up       = 0x164;   // psdk CCam.h m_vecUp
constexpr int CAM_RwCamera  = 0x7A0;   // psdk CCamera.h m_pRwCamera
constexpr int RWCAM_ViewWindowY = 0x6C; // asm 0x5A52B0 (RwCameraSetViewWindow)

// ---------------- Animaciones (psdk enums/eAnimations.h, grupo 0 = MAN) ----------------
constexpr int ANIM_GROUP_MAN  = 0;
constexpr int ANIM_IDLE_STANCE = 3;
constexpr int ANIM_FALL_GLIDE = 152;
constexpr int ANIM_EV_DIVE    = 156;
constexpr int ASSOC_Speed       = 0x24;   // psdk CAnimBlendAssociation.h m_fSpeed
constexpr int ASSOC_CurrentTime = 0x20;
constexpr int ASSOC_Flags       = 0x30;   // int
constexpr int ASSOC_REPEAT      = 0x2;    // psdk CAnimBlendAssociation.h
constexpr uintptr_t AssocSetCurrentTime_addr = 0x401700; // psdk CAnimBlendAssociation.cpp (thiscall, float)
constexpr uintptr_t MatrixUpdateRW_addr      = 0x4B8EC0; // psdk CMatrix.cpp; asm: copia a m_pAttachMatrix (+0x40) y RwMatrixUpdate
constexpr uintptr_t EntityUpdateRwFrame_addr = 0x474330; // psdk CEntity.cpp; asm: RwFrameUpdateObjects(clump->parent)

constexpr uintptr_t FrameGetLTM_addr         = 0x5A1CE0; // psdk RenderWare.cpp (pone al día la jerarquía si hace falta)
constexpr uintptr_t FrameUpdateObjects_addr  = 0x5A1C60; // psdk RenderWare.cpp
constexpr uintptr_t RwMatrixUpdate_addr      = 0x5A28E0; // psdk RenderWare.cpp
constexpr int       FRAME_Modelling          = 0x10;     // RwFrame: RwObject 8 + enlace 8

// ---------------- Accesores ----------------
inline uintptr_t FindPlayerPed() { return reinterpret_cast<uintptr_t (*)()>(FindPlayerPed_addr)(); }
inline uintptr_t Pad0() { return Pads_addr; }
inline int16_t& PadButton(int off) { return Ref<int16_t>(Pad0() + PAD_NewState + off); }

inline bool ReplayPlaying() { return Ref<uint8_t>(ReplayMode_addr) == 1; }
inline bool InVehicle(uintptr_t ped) { return Ref<uint8_t>(ped + PED_InVehicle) != 0; }
inline void SetCurrentWeapon(uintptr_t ped, int type) {
    Ref<uint8_t>(ped + PED_SelectedWeapon) = static_cast<uint8_t>(type);
    reinterpret_cast<void(__thiscall*)(void*, int)>(SetCurrentWeapon_addr)(reinterpret_cast<void*>(ped), type);
}

inline Vec3& PedPos(uintptr_t ped) { return Ref<Vec3>(ped + ENT_Matrix + 0x30); }
inline Vec3& MoveSpeed(uintptr_t ped) { return Ref<Vec3>(ped + PHYS_MoveSpeed); }

inline Vec3 CameraVec(int field) {
    uint8_t active = Ref<uint8_t>(TheCamera_addr + CAM_ActiveCam);
    return Ref<Vec3>(TheCamera_addr + CAM_Cams + active * CCAM_Size + field);
}
inline Vec3 CameraFront() { return CameraVec(CCAM_Front); }

inline float TimeStepSeconds() { return Ref<float>(TimeStep_addr) / 50.0f; }

inline float WaterLevelAt(Vec3 p) {
    float out = -1e9f;
    using Fn = bool (*)(float, float, float, float*, bool);
    if (!reinterpret_cast<Fn>(GetWaterLevel_addr)(p.x, p.y, p.z, &out, false)) return -1e9f;
    return out;
}

inline void* BlendAnimation(void* clump, int group, int anim, float delta) {
    using Fn = void* (*)(void*, int, int, float);
    return reinterpret_cast<Fn>(BlendAnimation_addr)(clump, group, anim, delta);
}

inline void AssocSetCurrentTime(uintptr_t assoc, float t) {
    reinterpret_cast<void(__thiscall*)(void*, float)>(AssocSetCurrentTime_addr)(reinterpret_cast<void*>(assoc), t);
}

inline void MatrixUpdateRW(uintptr_t matrix) {
    reinterpret_cast<void(__thiscall*)(void*)>(MatrixUpdateRW_addr)(reinterpret_cast<void*>(matrix));
}

inline void EntityUpdateRwFrame(uintptr_t ent) {
    reinterpret_cast<void(__thiscall*)(void*)>(EntityUpdateRwFrame_addr)(reinterpret_cast<void*>(ent));
}

}  // namespace gta
