#include <windows.h>
#include <cstring>
#include <string>
#include "log.h"

// Ruta del .asi sin extensión, p. ej. "...\scripts\IronmanFlight"
static std::string ModuleBasePath(HMODULE mod) {
    char buf[MAX_PATH] = {};
    GetModuleFileNameA(mod, buf, MAX_PATH);
    std::string p(buf);
    size_t dot = p.find_last_of('.');
    if (dot != std::string::npos) p.resize(dot);
    return p;
}

// fuente: plugin-sdk shared/GameVersion.cpp (GTA3 GAME_10EN)
static bool IsGta3V10() {
    return *reinterpret_cast<const unsigned int*>(0x5C1E70) == 0x53E58955u;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        std::string base = ModuleBasePath(inst);
        LogOpen((base + ".log").c_str());
        Log("IronmanFlight cargado");
        if (!IsGta3V10()) {
            Log("exe no es 1.0, desactivado");
            return TRUE;
        }
        Log("gta3.exe 1.0 detectado");
    }
    return TRUE;
}
