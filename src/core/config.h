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
};

FlightConfig DefaultConfig();
FlightConfig ParseConfig(const std::string& iniText);
