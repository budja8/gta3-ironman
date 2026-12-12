#pragma once
#include <cstdint>
#include <string>

void SuitInit(const std::string& modBase);   // ruta del .asi sin extensión
void SuitUpdate(uintptr_t ped);              // una vez por frame, antes de leer la entrada
bool SuitOn();
// Parte del cuerpo por nombre de hueso en minúsculas ("srhand"); nullptr si no está.
void* FindBoneAtomic(void* clump, const char* lowerName);
