#pragma once
#include <cstdint>
#include "config.h"

// Rayo del pecho. Después de ProcessControl y antes de WeaponsUpdate.
void BeamUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed);
void BeamRender(uintptr_t ped);   // en PreRender, con la pose ya aplicada
void BeamReset();                 // jugador nuevo: sin carga ni recarga heredadas
bool BeamBusy();                  // cargando o disparando: las otras armas esperan
