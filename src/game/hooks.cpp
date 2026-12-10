#include "hooks.h"
#include <windows.h>
#include "game_iii.h"
#include "log.h"

using namespace gta;

namespace {

constexpr uintptr_t MouseNew_addr = 0x8809F0;   // psdk CPad.cpp NewMouseControllerState
constexpr int MOUSE_WheelUp = 0x3, MOUSE_WheelDown = 0x4;  // psdk CMouseControllerState.h

FlightConfig g_cfg;
using ProcessControlFn = void(__thiscall*)(void*);
ProcessControlFn g_origProcessControl = nullptr;

float g_probeTimer = 0;
int g_wheelAccum = 0;

void Probe(uintptr_t ped) {
    float dt = TimeStepSeconds();
    if (Ref<uint8_t>(MouseNew_addr + MOUSE_WheelUp)) ++g_wheelAccum;
    if (Ref<uint8_t>(MouseNew_addr + MOUSE_WheelDown)) --g_wheelAccum;
    g_probeTimer += dt;
    if (g_probeTimer < 1.0f) return;
    g_probeTimer = 0;
    Vec3 p = PedPos(ped);
    Vec3 f = CameraFront();
    Log("sonda pos=(%.1f,%.1f,%.1f) cam=(%.2f,%.2f,%.2f) salto=%d ctrl=%d rueda=%d de pie=%d aire=%d "
        "estado=%d salud=%.0f dt=%.4f agua=%.2f vehiculo=%d cinematica=%d controlesOff=%d modo=%d",
        p.x, p.y, p.z, f.x, f.y, f.z, PadButton(CS_ButtonSquare) != 0,
        (GetAsyncKeyState(g_cfg.descendKey) & 0x8000) != 0, g_wheelAccum,
        (Ref<uint8_t>(ped + PED_Flags0) & PED_bIsStanding) != 0,
        (Ref<uint8_t>(ped + PED_Flags1) & PED_bIsInTheAir) != 0, Ref<int>(ped + PED_State),
        Ref<float>(ped + PED_Health), dt, WaterLevelAt(p), Ref<uint8_t>(ped + PED_InVehicle),
        Ref<uint8_t>(CutsceneRunning_addr), Ref<uint8_t>(Pad0() + PAD_DisablePlayerControls),
        Ref<int16_t>(Pad0() + PAD_Mode));
}

void __fastcall HookProcessControl(void* self, void* /*edx*/) {
    uintptr_t ped = reinterpret_cast<uintptr_t>(self);
    if (ped == FindPlayerPed()) Probe(ped);
    g_origProcessControl(self);
}

}  // namespace

void InstallHooks(const FlightConfig& cfg) {
    g_cfg = cfg;
    g_origProcessControl = reinterpret_cast<ProcessControlFn>(
        PatchVtable(CPlayerPed_vtable + VT_ProcessControl * 4, reinterpret_cast<void*>(&HookProcessControl)));
    Log("hook ProcessControl instalado (original %p)", reinterpret_cast<void*>(g_origProcessControl));
}
