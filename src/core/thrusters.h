#pragma once
#include "config.h"

enum Nozzle { BootLeft, BootRight, PalmLeft, PalmRight, NozzleCount };

struct ThrusterState {
    float flameDebt[NozzleCount] = {};   // fracción de partícula pendiente
    float smokeDebt = 0;
};

struct ThrusterInput {
    float dt;
    bool  flying;
    float speed01;              // velocidad / MaxSpeed
    float leftArm, rightArm;    // 0..1: cuánto apunta cada brazo (apaga su palma)
};

struct ThrusterOutput {
    float power[NozzleCount];   // 0..1
    int   flames[NozzleCount];  // partículas a emitir este frame
    int   smoke;
};

ThrusterOutput ThrusterStep(ThrusterState& s, const ThrusterInput& in, const FlightConfig& c);
