#include <windows.h>
#include <cstring>
#include <string>
#include "log.h"
#include "suit_game.h"
#include "hooks.h"
#include "crosshair.h"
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
        std::ifstream f(base + ".ini");
        std::stringstream ss;
        if (f) ss << f.rdbuf();
        FlightConfig cfg = ParseConfig(ss.str());
        if (cfg.log) LogOpen((base + ".log").c_str());
        Log("IronmanFlight cargado%s", f ? "" : " (sin .ini, valores por defecto)");
        if (!IsGta3V10()) {
            Log("exe no es 1.0, desactivado");
            return TRUE;
        }
        Log("gta3.exe 1.0 detectado");
        Log("config: Enabled=%d MaxSpeed=%.1f PowerSteps=%d VerticalSpeed=%.1f AscendKey=0x%X DescendKey=0x%X",
            cfg.enabled, cfg.maxSpeed, cfg.powerSteps, cfg.verticalSpeed, cfg.ascendKey, cfg.descendKey);
        if (!cfg.enabled) return TRUE;   // Enabled=0: no se toca nada del juego
        SuitInit(base);
        InstallHooks(cfg);
        CrosshairInstall(cfg);
    }
    return TRUE;
}
