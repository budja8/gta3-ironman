#include <windows.h>
#include <cstring>
#include <string>
#include "log.h"
#include "hooks.h"
#include "game_iii.h"
#include "config.h"
#include <fstream>
#include <sstream>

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
    return *reinterpret_cast<const unsigned int*>(gta::GameVersionProbe_addr) == 0x53E58955u;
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

        std::ifstream f(base + ".ini");
        std::stringstream ss;
        if (f) ss << f.rdbuf();
        else Log("no se encontró %s.ini, usando valores por defecto", base.c_str());
        FlightConfig cfg = ParseConfig(ss.str());
        Log("config: Enabled=%d MaxSpeed=%.1f PowerSteps=%d DescendKey=0x%X",
            cfg.enabled, cfg.maxSpeed, cfg.powerSteps, cfg.descendKey);
        InstallHooks(cfg);
    }
    return TRUE;
}
