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
    int   descendKey;        // código VK
    float waterMargin;       // m
    bool  log;
    float diveAnimTime;      // s: fotograma congelado de EV_dive
    float glideAnimSpeed;    // velocidad de FALL_glide (0 = congelada)
    float safeLandingSpeed;  // m/s: aterrizar por debajo no hace daño
    float landingDamageAtMax;// daño al aterrizar a maxSpeed (lineal desde safeLandingSpeed)
};

FlightConfig DefaultConfig();
FlightConfig ParseConfig(const std::string& iniText);
