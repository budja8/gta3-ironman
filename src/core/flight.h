#pragma once
#include "config.h"
#include "vec3.h"

enum class FlightMode { OnFoot, Flying };
enum class Pose { None, Hover, Dive };

struct FlightInput {
    float dt;            // segundos reales del frame
    bool  jumpHeld;      // acción "saltar" del CPad, mantenida
    bool  ascendHeld;    // tecla AscendKey mantenida
    bool  descendHeld;   // tecla DescendKey mantenida
    int   wheelDelta;    // +1 rueda arriba, -1 abajo, 0 nada (este frame)
    Vec3  camForward;    // forward de la cámara (no hace falta normalizar)
    bool  onGround;      // ped->bIsStanding
    bool  mustCancel;    // vehículo / muerte / arresto / cinemática / controles desactivados
    float pedZ;          // altura del ped
    float waterLevel;    // nivel de agua bajo el ped, o -1e9 si no hay
    bool  suitOn = true; // armadura puesta: sin ella no hay vuelo
};

struct FlightState {
    FlightMode mode = FlightMode::OnFoot;
    float jumpHeldTime = 0, flightTime = 0, graceTime = 0;
    int   power = 0;
    Vec3  velocity{0, 0, 0};   // m/s, velocidad suavizada actual
    float tiltDeg = 0;
    Vec3  lastDir{0, 1, 0};    // última dirección horizontal válida (unitaria)
    bool  takeoffLift = false; // saltar sigue subiendo hasta soltarlo tras el despegue
    bool  fireLatch = false;   // tras aterrizar/cancelar con DescendKey: no disparar hasta soltarlo
};

struct FlightOutput {
    bool  controlFlight;              // la capa de juego impone velocity/gravedad/heading
    bool  tookOff, landed, cancelled; // eventos de este frame
    Vec3  velocity;                   // m/s
    float heading;                    // rad, convención GTA
    float tiltDeg;
    Pose  pose;
    bool  suppressWheel;              // en vuelo la rueda es el acelerador
    bool  suppressFire;               // bloquear disparo asociado a DescendKey
    bool  invulnerable;               // vuelo o periodo de gracia
    float landingDamage;              // daño a aplicar este frame (solo con landed)
};

FlightOutput FlightStep(FlightState& s, const FlightInput& in, const FlightConfig& c);
float HeadingFromDir(Vec3 d);   // atan2(-d.x, d.y)
