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
constexpr int PAD_Mode                  = 0xD4;  // asm: GetWeapon usa Mode 0/1->0x22, 2->0x20, 3->0x0C
constexpr int PAD_DisablePlayerControls = 0xDF;

// ---------------- Armadura: modelo, skin y trucos ----------------
constexpr uintptr_t CheatString_addr        = 0x885B90; // asm 0x492450: teclas, la última primero
constexpr int       CheatString_len         = 20;
constexpr uintptr_t LoadClumpFile_addr      = 0x4767C0; // psdk CFileLoader::LoadAtomicFile2Return; asm: lee un clump
constexpr uintptr_t ClumpForAllAtomics_addr = 0x59EDD0; // asm: recorre clump+8
constexpr uintptr_t AtomicSetGeometry_addr  = 0x59EFA0; // asm: (atomic, geometry, flags), con conteo de referencias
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

// ---------------- Accesores ----------------
inline uintptr_t FindPlayerPed() { return reinterpret_cast<uintptr_t (*)()>(FindPlayerPed_addr)(); }
inline uintptr_t Pad0() { return Pads_addr; }
inline int16_t& PadButton(int off) { return Ref<int16_t>(Pad0() + PAD_NewState + off); }

inline bool InVehicle(uintptr_t ped) { return Ref<uint8_t>(ped + PED_InVehicle) != 0; }
inline void SetCurrentWeapon(uintptr_t ped, int type) {
    Ref<uint8_t>(ped + PED_SelectedWeapon) = static_cast<uint8_t>(type);
    reinterpret_cast<void(__thiscall*)(void*, int)>(SetCurrentWeapon_addr)(reinterpret_cast<void*>(ped), type);
}

inline Vec3& PedPos(uintptr_t ped) { return Ref<Vec3>(ped + ENT_Matrix + 0x30); }
inline Vec3& MoveSpeed(uintptr_t ped) { return Ref<Vec3>(ped + PHYS_MoveSpeed); }

inline Vec3 CameraFront() {
    uint8_t active = Ref<uint8_t>(TheCamera_addr + CAM_ActiveCam);
    return Ref<Vec3>(TheCamera_addr + CAM_Cams + active * CCAM_Size + CCAM_Front);
}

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
