#include "suit_game.h"
#include <windows.h>
#include <cctype>
#include <cstring>
#include <vector>
#include "armor_swap.h"
#include "game_iii.h"
#include "log.h"
#include "suit.h"

using namespace gta;

namespace {

using AtomicCB = void* (*)(void*, void*);

std::string g_modelPath;
Skin g_skin = Skin::None;
void* g_armorClump = nullptr;         // modelo de la armadura; se carga una vez y se reutiliza
std::vector<BodyPart> g_armorParts;
ArmorSwap g_swap;
bool g_lookOk = false;                // false: faltan archivos, no reintentar cada frame
bool g_skinApplied = false;
std::string g_appliedSkin;            // skin de armadura que pusimos
char g_clothesSkin[33] = {};          // skin que llevaba el jugador
int g_savedWeapon = 0;
uintptr_t g_lastPed = 0;              // último jugador visto a pie con la armadura
bool g_restoreWeapon = false;

uintptr_t At(void* p, int off) { return reinterpret_cast<uintptr_t>(p) + off; }
char* PlayerSkinName() { return reinterpret_cast<char*>(Player0_addr + PI_SkinName); }
void SetSkin(const char* name) {
    reinterpret_cast<void(__thiscall*)(void*, const char*)>(SetPlayerSkin_addr)(
        reinterpret_cast<void*>(Player0_addr), name);
}
struct GameGeometryOps : GeometryOps {
    void Set(void* atomic, void* geometry) override {
        reinterpret_cast<void* (*)(void*, void*, unsigned)>(AtomicSetGeometry_addr)(atomic, geometry, 0);
    }
    void AddRef(void* g) override { reinterpret_cast<void (*)(void*)>(GeometryAddRef_addr)(g); }
    void Release(void* g) override { reinterpret_cast<int (*)(void*)>(GeometryDestroy_addr)(g); }
} g_ops;
bool FileExists(const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

void* CollectCB(void* atomic, void* data) {
    void* frame = Ref<void*>(At(atomic, ATOMIC_Frame));
    const char* n = frame ? reinterpret_cast<const char* (*)(void*)>(FrameNodeName_addr)(frame) : nullptr;
    std::string name = n ? n : "";
    for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    static_cast<std::vector<BodyPart>*>(data)->push_back({atomic, name, Ref<void*>(At(atomic, ATOMIC_Geometry))});
    return atomic;
}

std::vector<BodyPart> PartsOf(void* clump) {
    std::vector<BodyPart> m;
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
    if (g_armorClump) g_armorParts = PartsOf(g_armorClump);
    else Log("armadura: no se pudo leer el modelo");
    return g_armorClump != nullptr;
}

void RestoreLook(void* clump) {
    g_swap.Take(PartsOf(clump), g_armorParts, g_ops);
    // Si la skin ya no es la nuestra, el jugador eligió otra en el menú: se respeta.
    if (g_skinApplied && g_appliedSkin == PlayerSkinName()) SetSkin(g_clothesSkin);
    g_skinApplied = false;
}

// Modelo y textura van juntos: el .bmp está dibujado para el modelo de la armadura.
// Devuelve false si faltan archivos (se queda el aspecto normal).
bool ApplyLook(void* clump) {
    const std::string name = SkinFile(g_skin);
    const std::string bmp = "skins\\" + name + ".bmp";
    if (!FileExists(bmp)) Log("armadura: falta %s, se usa el aspecto normal", bmp.c_str());
    if (!FileExists(bmp) || !LoadArmorModel()) { RestoreLook(clump); return false; }
    // Al cargar partida o en el menú el juego puede poner otra skin: esa es la ropa a recordar.
    const bool wearingOurs = g_skinApplied && g_appliedSkin == PlayerSkinName();
    if (!wearingOurs) std::memcpy(g_clothesSkin, PlayerSkinName(), 32);
    if (!wearingOurs || g_appliedSkin != name) SetSkin(name.c_str());
    g_appliedSkin = name;
    g_skinApplied = true;
    const std::vector<BodyPart> body = PartsOf(clump);
    if (!g_swap.Worn(body, g_armorParts)) {
        const int n = g_swap.Put(body, g_armorParts, g_ops);
        Log("armadura: %d de %d partes", n, static_cast<int>(body.size()));
        if (n == 0) { RestoreLook(clump); return false; }   // modelo sin huesos conocidos
    }
    return true;
}

// ¿Cambió el juego el cuerpo o la skin por su cuenta? Se mira el contenido, no la dirección: un
// cuerpo nuevo suele ocupar la misma memoria que el anterior.
bool LookIntact(void* clump) {
    return g_swap.Worn(PartsOf(clump), g_armorParts) && g_appliedSkin == PlayerSkinName();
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
    for (const BodyPart& p : PartsOf(clump))
        if (p.bone == lowerName) return p.atomic;
    return nullptr;
}

bool SuitKeepLook(uintptr_t ped) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    if (!clump || !SuitOn() || !g_lookOk || LookIntact(clump)) return false;
    Log("armadura: el juego cambió el cuerpo, se vuelve a poner");
    g_lookOk = ApplyLook(clump);
    return true;
}

void SuitUpdate(uintptr_t ped) {
    void* clump = Ref<void*>(ped + ENT_RwClump);
    if (!clump) return;

    bool newBody = false;
    const Skin before = g_skin;
    g_skin = ToggleSkin(before, ReadTypedCode());
    if (g_skin != before) {
        if (before == Skin::None) {
            g_savedWeapon = g_restoreWeapon ? g_savedWeapon : WeaponToRemember(ped);
            g_restoreWeapon = false;
            g_lastPed = ped;
        }
        if (SuitOn()) g_lookOk = ApplyLook(clump);
        else { RestoreLook(clump); g_restoreWeapon = true; }
        Log("armadura: %s", SuitOn() ? SkinFile(g_skin) : "quitada");
    } else {
        newBody = SuitKeepLook(ped);
    }

    if (InVehicle(ped)) return;   // las armas del coche no se tocan
    if (SuitOn()) {
        // Partida cargada con otra arma en la mano: recordar esa.
        if ((newBody || ped != g_lastPed) && WeaponToRemember(ped) != 0) g_savedWeapon = WeaponToRemember(ped);
        g_lastPed = ped;
        if (CurrentWeapon(ped) != 0 || Ref<uint8_t>(ped + PED_SelectedWeapon) != 0) SetCurrentWeapon(ped, 0);
    } else if (g_restoreWeapon) {
        g_restoreWeapon = false;
        if (StillHasWeapon(ped, g_savedWeapon)) SetCurrentWeapon(ped, g_savedWeapon);
    }
}
