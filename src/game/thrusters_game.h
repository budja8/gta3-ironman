#pragma once
#include <cstdint>
#include "config.h"

// En PreRender, después de colocar la pose: las llamas salen de los huesos ya dibujados.
void ThrustersRender(uintptr_t ped, const FlightConfig& cfg, bool flying, float speed01);
void ThrustersTakeoff(uintptr_t ped, const FlightConfig& cfg);   // destello y polvo
