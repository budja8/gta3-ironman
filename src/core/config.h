#pragma once
#include <string>

struct FlightConfig {
    bool  enabled;
    float takeoffHoldTime;   // s
    int   powerSteps;
    float maxSpeed;          // m/s
    float verticalSpeed;     // m/s
    float acceleration;      // 1/s
    float maxTiltDeg;
    float tiltRate;          // 1/s
    float diveThreshold;     // fracción de maxSpeed
    float minFlightTime;     // s
    float landingGraceTime;  // s
    int   ascendKey, descendKey;   // códigos VK
    float waterMargin;       // m
    bool  log;
    float diveAnimTime;      // s: fotograma congelado de EV_dive
    float glideAnimSpeed;    // velocidad de FALL_glide (0 = congelada)
    float safeLandingSpeed;  // m/s: aterrizar por debajo no hace daño
    float landingDamageAtMax;// daño al aterrizar a maxSpeed (lineal desde safeLandingSpeed)
    // Sección [Armor]
    float gunFireRate;       // balas/s
    float gunRange;          // m
    float missileCooldown;   // s
    float missileSpeed;      // m/s, se suma a la del jugador
    float missileLife;       // s
    bool  crosshair;
    float crosshairY;        // fracción de pantalla desde arriba
    float handRaiseDeg;      // 0 = mano recta, 90 = palma de frente
    float missileHandDropDeg;// cuánto baja la mano al lanzar un misil
    bool  thrusters, thrusterSmoke;
    float beamCharge, beamDuration, beamCooldown;  // s
    float beamDamage;        // por segundo
    float crosshairSize;     // px con 480 líneas de alto
};

FlightConfig DefaultConfig();
FlightConfig ParseConfig(const std::string& iniText);
