#pragma once
#include "config.h"
#include "vec3.h"

struct WeaponsState {
    float gunTimer = 0;       // s hasta poder disparar la siguiente bala
    float missileTimer = 0;   // s hasta poder lanzar el siguiente misil
    bool  leftNext = true;
};

struct WeaponsInput {
    float dt;
    bool  gunHeld, missileHeld;
    bool  allowed;            // armadura puesta, fuera de coches y cinemáticas, vivo
};

struct WeaponsOutput {
    bool fireGun, gunLeft;
    bool fireMissile;
    bool aiming;              // algún botón de disparo pulsado y permitido
};

// Como mucho una bala y un misil por llamada, aunque el frame haya sido muy largo.
WeaponsOutput WeaponsStep(WeaponsState& s, const WeaponsInput& in, const FlightConfig& c);

Vec3 Normalize(Vec3 v);       // vector nulo → {0,1,0}

// Dirección que pasa por la mira: yFrac es su altura en pantalla (0 arriba, 1 abajo).
Vec3 CrosshairDir(Vec3 front, Vec3 up, float viewWindowY, float yFrac);

// m/s. Suma la velocidad del jugador en la dirección de tiro: nunca alcanza a su misil.
Vec3 MissileVelocity(Vec3 dir, Vec3 playerVel, float speed);

// Origen y dirección de una bala. Si el blanco está más cerca que la mano, sale del pecho.
struct Shot { Vec3 from, dir; };
Shot GunShot(Vec3 chest, Vec3 hand, Vec3 target, Vec3 aimDir);
