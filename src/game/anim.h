#pragma once
#include <cstdint>
#include "config.h"
#include "flight.h"

// Mantiene la pose de vuelo (se llama cada frame tras ProcessControl).
void ApplyPose(uintptr_t ped, Pose pose, Pose previous, const FlightConfig& cfg);

// Inclina solo el RwFrame (lo que se dibuja); la matriz de física queda vertical.
void ApplyVisualTilt(uintptr_t ped, float tiltDeg);
