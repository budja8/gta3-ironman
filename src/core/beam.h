#pragma once
#include "config.h"

enum class BeamPhase { Ready, Charging, Firing, Cooldown };

struct BeamState {
    BeamPhase phase = BeamPhase::Ready;
    float time = 0;              // s dentro de la fase
    bool  needRelease = false;   // hay que soltar el botón antes de otra carga
};

struct BeamInput { float dt; bool held, allowed; };

struct BeamOutput {
    float charge;        // 0..1; 1 mientras dispara
    bool  firing, started;
    float damage;        // a aplicar este frame
    bool  busy;          // cargando o disparando: bloquea las otras armas
};

BeamOutput BeamStep(BeamState& s, const BeamInput& in, const FlightConfig& c);
