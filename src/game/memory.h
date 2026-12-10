#pragma once
#include <windows.h>
#include <cstdint>

template <typename T> inline T& Ref(uintptr_t addr) { return *reinterpret_cast<T*>(addr); }

// Reemplaza un puntero de vtable. Devuelve el original (encadena con otros mods).
inline void* PatchVtable(uintptr_t slotAddr, void* fn) {
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(slotAddr), 4, PAGE_EXECUTE_READWRITE, &old);
    void* orig = Ref<void*>(slotAddr);
    Ref<void*>(slotAddr) = fn;
    VirtualProtect(reinterpret_cast<void*>(slotAddr), 4, old, &old);
    return orig;
}

// Reemplaza el destino de un CALL rel32 (E8). Devuelve el destino original, o nullptr si no es un E8.
inline void* PatchCall(uintptr_t callSite, void* fn) {
    if (Ref<uint8_t>(callSite) != 0xE8) return nullptr;
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(callSite), 5, PAGE_EXECUTE_READWRITE, &old);
    uintptr_t orig = callSite + 5 + Ref<int32_t>(callSite + 1);
    Ref<int32_t>(callSite + 1) = static_cast<int32_t>(reinterpret_cast<uintptr_t>(fn) - (callSite + 5));
    VirtualProtect(reinterpret_cast<void*>(callSite), 5, old, &old);
    return reinterpret_cast<void*>(orig);
}
