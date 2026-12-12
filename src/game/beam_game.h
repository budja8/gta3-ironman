#pragma once
#include <cstdint>
#include "config.h"

// Rayo del pecho. Después de ProcessControl y antes de WeaponsUpdate.
void BeamUpdate(uintptr_t ped, const FlightConfig& cfg, bool allowed);
void BeamRender(uintptr_t ped);   // en PreRender, con la pose ya aplicada
bool BeamBusy();                  // cargando o disparando: las otras armas esperan
