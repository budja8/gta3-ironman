#pragma once
#include <cstdint>
#include "arm.h"
#include "vec3.h"

// Efectos que ya trae el juego. Velocidades en m/s; 0 en size o lifeMs = valor del juego.
void FxParticle(int type, Vec3 pos, Vec3 velocity, float size, int lifeMs);
void FxLight(Vec3 pos, float radius, float r, float g, float b);        // ilumina personas y coches
void FxGroundLight(Vec3 pos, float radius, float reach, uint8_t r, uint8_t g, uint8_t b);  // mancha de luz en el suelo
void FxCorona(unsigned id, Vec3 pos, float size, uint8_t r, uint8_t g, uint8_t b);         // registrar cada frame

// Punto y ejes de un hueso tal como se va a dibujar. Usar en PreRender, con la pose ya aplicada.
bool BoneWorld(uintptr_t ped, const char* bone, Vec3 local, Vec3* pos, Basis* axes);
