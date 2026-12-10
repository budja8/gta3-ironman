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

// Desvía el inicio de una función con un JMP. `stolen` bytes del prólogo se copian a un trampolín
// (deben ser independientes de la posición). Si otro mod ya puso un JMP ahí, se encadena con él.
// Devuelve el puntero para llamar al original, o nullptr si el prólogo no es el esperado.
inline void* DetourFunction(uintptr_t addr, const uint8_t* expected, int stolen, void* fn) {
    void* orig = nullptr;
    if (Ref<uint8_t>(addr) == 0xE9) {
        orig = reinterpret_cast<void*>(addr + 5 + Ref<int32_t>(addr + 1));
    } else {
        for (int i = 0; i < stolen; ++i)
            if (Ref<uint8_t>(addr + i) != expected[i]) return nullptr;
        uint8_t* tramp = static_cast<uint8_t*>(
            VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!tramp) return nullptr;
        for (int i = 0; i < stolen; ++i) tramp[i] = expected[i];
        tramp[stolen] = 0xE9;
        *reinterpret_cast<int32_t*>(tramp + stolen + 1) =
            static_cast<int32_t>((addr + stolen) - (reinterpret_cast<uintptr_t>(tramp) + stolen + 5));
        orig = tramp;
    }
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(addr), stolen, PAGE_EXECUTE_READWRITE, &old);
    Ref<uint8_t>(addr) = 0xE9;
    Ref<int32_t>(addr + 1) = static_cast<int32_t>(reinterpret_cast<uintptr_t>(fn) - (addr + 5));
    for (int i = 5; i < stolen; ++i) Ref<uint8_t>(addr + i) = 0x90;
    VirtualProtect(reinterpret_cast<void*>(addr), stolen, old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), stolen);
    return orig;
}
