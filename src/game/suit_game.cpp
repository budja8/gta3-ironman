#include "suit_game.h"
#include <windows.h>
#include <cctype>
#include <cstring>
#include <map>
#include <vector>
#include "game_iii.h"
#include "log.h"
#include "suit.h"

using namespace gta;

namespace {

using AtomicCB = void* (*)(void*, void*);
using AtomicMap = std::map<std::string, void*>;
struct SavedPart { void* atomic; void* geometry; };

std::string g_modelPath;
Skin g_skin = Skin::None;
void* g_armorClump = nullptr;         // modelo de la armadura; se carga una vez y se reutiliza
void* g_seenClump = nullptr;          // último clump del jugador visto con la armadura puesta
void* g_swappedClump = nullptr;       // clump cuyas mallas están cambiadas
std::vector<SavedPart> g_savedParts;
bool g_skinApplied = false;
std::string g_appliedSkin;            // skin de armadura que pusimos
char g_clothesSkin[33] = {};          // skin que llevaba el jugador
int g_savedWeapon = 0;
bool g_restoreWeapon = false;

uintptr_t At(void* p, int off) { return reinterpret_cast<uintptr_t>(p) + off; }
char* PlayerSkinName() { return reinterpret_cast<char*>(Player0_addr + PI_SkinName); }
void SetSkin(const char* name) {
    reinterpret_cast<void(__thiscall*)(void*, const char*)>(SetPlayerSkin_addr)(
        reinterpret_cast<void*>(Player0_addr), name);
}
void SetGeometry(void* atomic, void* geometry) {
    reinterpret_cast<void* (*)(void*, void*, unsigned)>(AtomicSetGeometry_addr)(atomic, geometry, 0);
}
bool FileExists(const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

void* CollectCB(void* atomic, void* data) {
    void* frame = Ref<void*>(At(atomic, ATOMIC_Frame));
    const char* n = frame ? reinterpret_cast<const char* (*)(void*)>(FrameNodeName_addr)(frame) : nullptr;
    std::string name = n ? n : "";
    for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    (*static_cast<AtomicMap*>(data))[name] = atomic;
    return atomic;
}

AtomicMap PartsOf(void* clump) {
    AtomicMap m;
    reinterpret_cast<void* (*)(void*, AtomicCB, void*)>(ClumpForAllAtomics_addr)(clump, CollectCB, &m);
    return m;
}

bool LoadArmorModel() {
    if (g_armorClump) return true;
    if (!FileExists(g_modelPath)) {
        Log("armadura: falta %s, se usa el aspecto normal", g_modelPath.c_str());
        return false;
    }
    reinterpret_cast<void (*)()>(PushCurrentTxd_addr)();
    reinterpret_cast<void (*)(int)>(SetCurrentTxd_addr)(Ref<int>(SkinTxdSlot_addr));
    g_armorClump = reinterpret_cast<void* (*)(const char*)>(LoadClumpFile_addr)(g_modelPath.c_str());
    reinterpret_cast<void (*)()>(PopCurrentTxd_addr)();
    if (!g_armorClump) Log("armadura: no se pudo leer el modelo");
    return g_armorClump != nullptr;
}

void SwapParts(void* clump) {
    if (clump == g_swappedClump) return;
    const AtomicMap body = PartsOf(clump), armor = PartsOf(g_armorClump);
    g_savedParts.clear();
    for (const auto& [name, atomic] : body) {
        const auto it = armor.find(name);
        if (it == armor.end()) continue;
        g_savedParts.push_back({atomic, Ref<void*>(At(atomic, ATOMIC_Geometry))});
        SetGeometry(atomic, Ref<void*>(At(it->second, ATOMIC_Geometry)));
    }
    g_swappedClump = clump;
    Log("armadura: %d de %d partes", static_cast<int>(g_savedParts.size()), static_cast<int>(body.size()));
}

void RestoreLook(void* clump) {
    if (clump && clump == g_swappedClump)
        for (const SavedPart& p : g_savedParts) SetGeometry(p.atomic, p.geometry);
    g_savedParts.clear();
    g_swappedClump = nullptr;
    if (g_skinApplied) SetSkin(g_clothesSkin);
    g_skinApplied = false;
}

// Modelo y textura van juntos: el .bmp está dibujado para el modelo de la armadura.
void ApplyLook(void* clump) {
    const std::string name = SkinFile(g_skin);
    const std::string bmp = "skins\\" + name + ".bmp";
    if (!FileExists(bmp)) Log("armadura: falta %s, se usa el aspecto normal", bmp.c_str());
    if (!FileExists(bmp) || !LoadArmorModel()) { RestoreLook(clump); return; }
    // Al cargar partida el juego vuelve a poner la skin del menú: esa es la ropa que hay que recordar.
    const bool wearingOurs = g_skinApplied && g_appliedSkin == PlayerSkinName();
    if (!wearingOurs) std::memcpy(g_clothesSkin, PlayerSkinName(), 32);
    if (!wearingOurs || g_appliedSkin != name) SetSkin(name.c_str());
    g_appliedSkin = name;
    g_skinApplied = true;
    SwapParts(clump);
}

int CurrentWeapon(uintptr_t ped) { return Ref<uint8_t>(ped + PED_CurrentWeapon); }

int WeaponToRemember(uintptr_t ped) {
    const int stored = Ref<int>(ped + PED_StoredWeapon);
    // En un coche el arma actual puede ser la de disparar por la ventanilla.
    if (InVehicle(ped) && stored >= 0 && stored < WEAPON_SlotCount) return stored;
    return CurrentWeapon(ped);
}

bool StillHasWeapon(uintptr_t ped, int w) {
    if (w <= 0 || w >= WEAPON_SlotCount) return false;
    const uintptr_t slot = ped + PED_Weapons + w * WEAPON_Size;
    return Ref<int>(slot) == w && (w == 1 || Ref<int>(slot + WEAPON_AmmoTotal) > 0);   // 1 = bate
}

Skin ReadTypedCode() {
    char* buf = reinterpret_cast<char*>(CheatString_addr);
    const Skin typed = MatchCode(buf, CheatString_len);
    if (typed != Skin::None) buf[0] = ' ';   // no repetir con el mismo tecleo
    return typed;
}

}  // namespace

void SuitInit(const std::string& modBase) { g_modelPath = modBase + "\\player.dff"; }

bool SuitOn() { return g_skin != Skin::None; }

void* FindBoneAtomic(void* clump, const char* lowerName) {
    const AtomicMap parts = PartsOf(clump);
    const auto it = parts.find(lowerName);
    return it == parts.end() ? nullptr : it->second;
}

void SuitUpdate(uintptr_t ped) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    if (!clump) return;

    const Skin before = g_skin;
    g_skin = ToggleSkin(before, ReadTypedCode());
    if (g_skin != before) {
        if (before == Skin::None) {
            g_savedWeapon = g_restoreWeapon ? g_savedWeapon : WeaponToRemember(ped);
            g_restoreWeapon = false;
        }
        if (SuitOn()) ApplyLook(clump);
        else { RestoreLook(clump); g_restoreWeapon = true; }
        g_seenClump = clump;
        Log("armadura: %s", SuitOn() ? SkinFile(g_skin) : "quitada");
    } else if (SuitOn() && clump != g_seenClump) {
        // Partida cargada o cambio de ropa: el juego creó otro modelo del jugador.
        g_seenClump = clump;
        if (WeaponToRemember(ped) != 0) g_savedWeapon = WeaponToRemember(ped);
        ApplyLook(clump);
    }

    if (InVehicle(ped)) return;   // las armas del coche no se tocan
    if (SuitOn()) {
        if (CurrentWeapon(ped) != 0 || Ref<uint8_t>(ped + PED_SelectedWeapon) != 0) SetCurrentWeapon(ped, 0);
    } else if (g_restoreWeapon) {
        g_restoreWeapon = false;
        if (StillHasWeapon(ped, g_savedWeapon)) SetCurrentWeapon(ped, g_savedWeapon);
    }
}
