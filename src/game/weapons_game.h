#pragma once
#include <cstdint>
#include "arm.h"
#include "config.h"
#include "vec3.h"

// Devuelve la ranura 0 a su tipo real si se cambió para el sonido. Antes de ProcessControl y del HUD.
void WeaponsRestoreSlot();
// Después de ProcessControl. `allowed`: armadura puesta, a pie o volando, con control y vivo.
void WeaponsUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed);
bool WeaponsAiming(Vec3* dir);   // dirección de la mira al disparar y un instante después
bool WeaponsAllowed();           // para la mira
Vec3 WeaponsAimDir();            // última dirección de la mira (para bajar los brazos)
const ArmState& WeaponsArms();   // cuánto están levantados los brazos
