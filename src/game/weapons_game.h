#pragma once
#include <cstdint>
#include "arm.h"
#include "config.h"
#include "vec3.h"

struct ColPoint { Vec3 point; uint8_t rest[0x28 - sizeof(Vec3)]; };   // psdk CColPoint.h

// Devuelve la ranura 0 a su tipo real si se cambió para el sonido. Antes de ProcessControl y del HUD.
void WeaponsRestoreSlot();
// Después de ProcessControl. `allowed`: armadura puesta, a pie o volando, con control y vivo.
void WeaponsUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed, bool beamBusy);
bool WeaponsAiming(Vec3* dir);   // dirección de la mira al disparar y un instante después
bool WeaponsAllowed();           // para la mira
Vec3 WeaponsAimDir();            // última dirección de la mira (para bajar los brazos)
const ArmState& WeaponsArms();   // cuánto están levantados los brazos

// Piezas comunes a las armas de la armadura.
Vec3 AimDir(const FlightConfig& cfg);                                   // de la cámara a la mira
Vec3 AimPoint(uintptr_t ped, const FlightConfig& cfg, Vec3 dir);        // punto del mundo bajo la mira
Vec3 BonePos(uintptr_t ped, const char* bone);                          // usable fuera de PreRender
bool LineOfSight(uintptr_t ped, Vec3 from, Vec3 to, ColPoint& hit, void*& entity);
void BulletImpact(uintptr_t ped, void* victim, Vec3 from, Vec3 to, ColPoint& hit, Vec3 dir);
void ShotSound(uintptr_t ped, int weaponType);                          // y avisa a los peatones
