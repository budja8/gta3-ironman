#pragma once
#include <cstdint>
#include "arm.h"
#include "config.h"
#include "flight.h"

// Mantiene la pose de vuelo (se llama cada frame tras ProcessControl).
void ApplyPose(uintptr_t ped, Pose pose, Pose previous, const FlightConfig& cfg);

// Inclina solo el RwFrame (lo que se dibuja); la matriz de física queda vertical.
void ApplyVisualTilt(uintptr_t ped, float tiltDeg);

// Extiende los brazos hacia worldDir sobre la animación en curso. Va en PreRender, tras la inclinación.
void ApplyArmAim(uintptr_t ped, Vec3 worldDir, const ArmState& arms, const FlightConfig& cfg);
