#include "hooks.h"
#include <windows.h>
#include <cmath>
#include "anim.h"
#include "beam_game.h"
#include "flight.h"
#include "game_iii.h"
#include "log.h"
#include "suit.h"
#include "suit_game.h"
#include "thrusters_game.h"
#include "weapons_game.h"

using namespace gta;

FlightState g_state;
FlightOutput g_out{};

namespace {

constexpr int CS_LeftStickX = 0x0, CS_LeftStickY = 0x2;                    // psdk CControllerState.h

FlightConfig g_cfg;
using ProcessControlFn = void(__thiscall*)(void*);
ProcessControlFn g_origProcessControl = nullptr;
ProcessControlFn g_origPreRender = nullptr;   // misma firma: thiscall void(void)
Pose g_prevPose = Pose::None;
using InflictDamageFn = bool(__thiscall*)(void*, void*, int, float, int, uint8_t);
InflictDamageFn g_origInflictDamage = nullptr;
bool g_allowDamage = false;   // true mientras aplicamos nuestro propio daño de aterrizaje
bool g_wasTilted = false;
float g_safeHealth = 0;

bool IsCancelState(int st) {
    switch (st) {
    case PEDSTATE_DRIVING: case PEDSTATE_PASSENGER: case PEDSTATE_DIE: case PEDSTATE_DEAD:
    case PEDSTATE_CARJACK: case PEDSTATE_DRAG_FROM_CAR: case PEDSTATE_ENTER_CAR:
    case PEDSTATE_STEAL_CAR: case PEDSTATE_EXIT_CAR: case PEDSTATE_ARRESTED:
        return true;
    default:
        return false;
    }
}

int FireButtonOffset() {
    switch (Ref<int16_t>(Pad0() + PAD_Mode)) {   // asm: jump table de CPad::GetWeapon
    case 2: return CS_ButtonCross;
    case 3: return CS_RightShoulder1;
    default: return CS_ButtonCircle;
    }
}

FlightInput ReadInput(uintptr_t ped) {
    const bool controlsOff = Ref<uint8_t>(Pad0() + PAD_DisablePlayerControls) != 0;
    FlightInput in{};
    in.dt = TimeStepSeconds();
    in.jumpHeld = !controlsOff && PadButton(CS_ButtonSquare) != 0;
    in.ascendHeld = !controlsOff && (GetAsyncKeyState(g_cfg.ascendKey) & 0x8000) != 0;
    in.descendHeld = !controlsOff && (GetAsyncKeyState(g_cfg.descendKey) & 0x8000) != 0;
    in.wheelDelta = (Ref<uint8_t>(MouseNew_addr + MOUSE_WheelUp) ? 1 : 0) -
                    (Ref<uint8_t>(MouseNew_addr + MOUSE_WheelDown) ? 1 : 0);
    in.camForward = CameraFront();
    in.onGround = (Ref<uint8_t>(ped + PED_Flags0) & PED_bIsStanding) != 0;
    in.mustCancel = controlsOff || Ref<uint8_t>(ped + PED_InVehicle) != 0 ||
                    IsCancelState(Ref<int>(ped + PED_State)) || Ref<uint8_t>(CutsceneRunning_addr) != 0;
    Vec3 p = PedPos(ped);
    in.pedZ = p.z;
    in.waterLevel = WaterLevelAt(p);
    in.suitOn = SuitOn();
    return in;
}

// Bloquea en el pad lo que no debe actuar con la armadura puesta o durante el vuelo.
void SuppressPad(uintptr_t ped, const FlightInput& in) {
    const bool suit = SuitOn() && !InVehicle(ped);   // a pie o volando: las armas normales no se usan
    if (suit) {
        PadButton(CS_LeftShoulder2) = 0;    // cambio de arma
        PadButton(CS_RightShoulder2) = 0;
        PadButton(CS_RightShoulder1) = 0;   // apuntar
        // Ese clic es el rayo del pecho; mirar atrás con el teclado sigue funcionando.
        if (Ref<uint8_t>(MouseNew_addr + MOUSE_Mmb)) PadButton(CS_ShockButtonR) = 0;
    }
    if (suit || (g_out.suppressFire && in.descendHeld)) PadButton(FireButtonOffset()) = 0;
    if (g_out.controlFlight) {
        PadButton(CS_ButtonSquare) = 0;   // que el juego no inicie un salto en el aire
        PadButton(CS_LeftStickX) = 0;     // sin animación de caminar: la dirección la da la cámara
        PadButton(CS_LeftStickY) = 0;
    }
}

void SetUprightHeading(uintptr_t ped, float h) {
    Ref<float>(ped + PED_HeadingCurrent) = h;
    Ref<float>(ped + PED_HeadingGoal) = h;
    const float c = std::cos(h), s = std::sin(h);
    const uintptr_t m = ped + ENT_Matrix;
    Ref<Vec3>(m + 0x00) = {c, s, 0};      // right
    Ref<Vec3>(m + 0x10) = {-s, c, 0};     // forward
    Ref<Vec3>(m + 0x20) = {0, 0, 1};      // up
}

// A pie el cuerpo mira hacia donde se dispara, pero sigue caminando hacia donde diga el jugador:
// el juego mueve al personaje según su rumbo, así que se le devuelve el suyo antes de cada frame.
float g_walkHeading = 0;
bool g_turnedToAim = false;

void RestoreWalkHeading(uintptr_t ped) {
    if (!g_turnedToAim) return;
    g_turnedToAim = false;
    if (PadButton(CS_LeftStickX) || PadButton(CS_LeftStickY)) {
        const float goal = Ref<float>(ped + PED_HeadingGoal);
        SetUprightHeading(ped, g_walkHeading);
        Ref<float>(ped + PED_HeadingGoal) = goal;
    }
}

void TurnToAim(uintptr_t ped) {
    Vec3 dir;
    if (g_out.controlFlight || !WeaponsAiming(&dir)) return;
    g_walkHeading = Ref<float>(ped + PED_HeadingCurrent);
    SetUprightHeading(ped, HeadingFromDir(dir));
    g_turnedToAim = true;
}

void ApplyFlight(uintptr_t ped) {
    uint8_t& phys = Ref<uint8_t>(ped + PHYS_Flags);
    if (g_out.landed || g_out.cancelled) {
        phys |= PHYS_bAffectedByGravity;
        if (g_out.landed) MoveSpeed(ped) = {0, 0, 0};   // frenar al tocar suelo
        if (g_out.landed && g_out.landingDamage > 0 && g_origInflictDamage) {
            g_allowDamage = true;
            g_origInflictDamage(reinterpret_cast<void*>(ped), nullptr, WEAPONTYPE_FALL, g_out.landingDamage, 0, 0);
            g_allowDamage = false;
            g_safeHealth = Ref<float>(ped + PED_Health);   // la gracia no deshace este daño
            Log("aterrizaje fuerte: daño %.0f, salud %.0f", g_out.landingDamage, g_safeHealth);
        }
        if (g_out.landed) Log("aterrizaje");
        else Log("vuelo cancelado: estado=%d salud=%.0f vehiculo=%d cinematica=%d controlesOff=%d",
                 Ref<int>(ped + PED_State), Ref<float>(ped + PED_Health), Ref<uint8_t>(ped + PED_InVehicle),
                 Ref<uint8_t>(CutsceneRunning_addr), Ref<uint8_t>(Pad0() + PAD_DisablePlayerControls));
    }
    if (!g_out.controlFlight) return;
    if (g_out.tookOff) { Log("despegue"); ThrustersTakeoff(ped, g_cfg); }

    phys &= ~(PHYS_bAffectedByGravity | PHYS_bIsInWater);   // sin gravedad; la cámara no cree que nadamos
    Ref<uint8_t>(ped + PED_Flags1) &= ~(PED_bIsInTheAir | PED_bIsLanding);
    int& st = Ref<int>(ped + PED_State);
    if (st == PEDSTATE_JUMP || st == PEDSTATE_FALL || st == PEDSTATE_GETUP) st = PEDSTATE_IDLE;
    MoveSpeed(ped) = g_out.velocity * (1.0f / 50.0f);
    SetUprightHeading(ped, g_out.heading);
}

void __fastcall HookProcessControl(void* self, void* /*edx*/) {
    const uintptr_t ped = reinterpret_cast<uintptr_t>(self);
    if (ped != FindPlayerPed()) { g_origProcessControl(self); return; }

    // Cargar partida / nueva partida crea otro CPlayerPed: no heredar el vuelo del anterior.
    static uintptr_t lastPed = 0;
    if (ped != lastPed) {
        if (lastPed) Log("nuevo jugador: estado de vuelo reiniciado");
        lastPed = ped;
        g_state = FlightState{};
        g_out = FlightOutput{};
        g_safeHealth = 0;
        g_prevPose = Pose::None;
        g_wasTilted = false;
        g_turnedToAim = false;
        BeamReset();
    }

    WeaponsRestoreSlot();
    SuitUpdate(ped);
    const FlightInput in = ReadInput(ped);
    static bool loggedDescend = false;
    if (in.descendHeld && !loggedDescend) { loggedDescend = true; Log("tecla de bajar detectada"); }
    g_out = FlightStep(g_state, in, g_cfg);
    SuppressPad(ped, in);
    if (g_out.controlFlight) g_turnedToAim = false;
    RestoreWalkHeading(ped);

    float& health = Ref<float>(ped + PED_Health);
    if (g_out.invulnerable) {
        if (g_out.tookOff || g_safeHealth <= 0) g_safeHealth = health;
        if (health > g_safeHealth) g_safeHealth = health;   // botiquines sí suman
        if (health < g_safeHealth) health = g_safeHealth;
        // El daño por choque se aplica dentro de ProcessControl a partir de este impulso y puede
        // matar en el acto (estado DIE) antes de que restauremos la salud: se anula antes.
        Ref<float>(ped + PHYS_DamageImpulse) = 0.0f;
    } else {
        g_safeHealth = 0;
    }

    g_origProcessControl(self);

    if (g_out.invulnerable && health < g_safeHealth) health = g_safeHealth;
    ApplyFlight(ped);
    ApplyPose(ped, g_out.pose, g_prevPose, g_cfg);
    g_prevPose = g_out.pose;
    // Con el estado ya actualizado: este frame pudo morir o empezar a subir a un coche.
    const bool canShoot = g_cfg.enabled && SuitOn() && !ReadInput(ped).mustCancel;
    BeamUpdate(ped, g_cfg, canShoot);
    WeaponsUpdate(ped, g_cfg, canShoot, BeamBusy());
    TurnToAim(ped);
}

bool __fastcall HookInflictDamage(void* self, void* /*edx*/, void* by, int type, float damage, int piece,
                                  uint8_t dir) {
    if (!g_allowDamage && g_out.invulnerable && reinterpret_cast<uintptr_t>(self) == FindPlayerPed())
        return false;
    // Con la armadura puesta, las explosiones propias no hacen daño.
    if (type == WEAPONTYPE_EXPLOSION && by == self && SuitOn() && reinterpret_cast<uintptr_t>(self) == FindPlayerPed())
        return false;
    return g_origInflictDamage(self, by, type, damage, piece, dir);
}

void __fastcall HookPreRender(void* self, void* /*edx*/) {
    g_origPreRender(self);
    const uintptr_t ped = reinterpret_cast<uintptr_t>(self);
    if (ped != FindPlayerPed()) return;
    if (ReplayPlaying()) {   // la repetición trae su propia postura; solo se mantiene el aspecto
        SuitKeepLook(ped);
        return;
    }
    if (g_out.controlFlight && g_out.tiltDeg > 0.1f) {
        ApplyVisualTilt(ped, g_out.tiltDeg);
        g_wasTilted = true;
    } else if (g_wasTilted) {
        ApplyVisualTilt(ped, 0.0f);   // devuelve el dibujo a vertical una vez
        g_wasTilted = false;
    }
    if (SuitOn() && !InVehicle(ped)) ApplyArmAim(ped, WeaponsAimDir(), WeaponsArms(), g_cfg);
    BeamRender(ped);
    ThrustersRender(ped, g_cfg, g_out.controlFlight, g_out.velocity.Length() / g_cfg.maxSpeed);
}

}  // namespace

void InstallHooks(const FlightConfig& cfg) {
    g_cfg = cfg;
    g_origProcessControl = reinterpret_cast<ProcessControlFn>(
        PatchVtable(CPlayerPed_vtable + VT_ProcessControl * 4, reinterpret_cast<void*>(&HookProcessControl)));
    g_origPreRender = reinterpret_cast<ProcessControlFn>(
        PatchVtable(CPlayerPed_vtable + VT_PreRender * 4, reinterpret_cast<void*>(&HookPreRender)));
    g_origInflictDamage = reinterpret_cast<InflictDamageFn>(DetourFunction(
        InflictDamage_addr, InflictDamage_prologue, 6, reinterpret_cast<void*>(&HookInflictDamage)));
    if (!g_origInflictDamage) Log("AVISO: no se pudo enganchar InflictDamage (prólogo inesperado)");
    Log("hooks instalados (ProcessControl %p, PreRender %p)", reinterpret_cast<void*>(g_origProcessControl),
        reinterpret_cast<void*>(g_origPreRender));
}
