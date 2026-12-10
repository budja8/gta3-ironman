# Vuelo Iron Man para GTA III — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Un plugin `IronmanFlight.asi` para `gta3.exe` 1.0 que permite despegar manteniendo saltar y volar con rueda = potencia, Shift = subir, Ctrl = bajar, con pose inclinada según la velocidad.

**Architecture:** Dos capas. `src/core/` es C++ portable sin dependencias del juego (configuración `.ini` y máquina de estados/física del vuelo). Se compila nativo en Linux y se prueba con tests unitarios. `src/game/` es la capa Windows-only: direcciones y offsets de GTA III 1.0, hooks (lectura de entrada tras `CPad::UpdatePads`, aplicar vuelo tras `CPlayerPed::ProcessControl`, inclinación solo en el render), animaciones y log. La capa de juego traduce el estado del juego a `FlightInput`, llama a `FlightStep` y aplica el `FlightOutput`.

**Tech Stack:** C++17; `g++` nativo para los tests; `i686-w64-mingw32-g++` (paquete `mingw-w64-gcc`) para el `.asi`; Make; Wine para ejecutar el juego. Las direcciones y layouts se toman de plugin-sdk (DK22Pac), solo como referencia de lectura.

**Spec:** `docs/superpowers/specs/2026-12-09-vuelo-ironman-design.md`

## Global Constraints

- Ejecutable objetivo: `gta3.exe` 1.0 de `Ironman/`, 2.383.872 bytes. Otras versiones del exe no se soportan.
- DLL de 32 bits (i686), enlazada estáticamente (`-static -static-libgcc -static-libstdc++`), con extensión `.asi`. La carga Ultimate ASI Loader (`dinput8.dll`, ya instalado).
- Ruta de instalación: `/mnt/1TB/Juegos/GTA/3.Grand Theft Auto III/Ironman/scripts/IronmanFlight.asi` + `IronmanFlight.ini`.
- Debe convivir con SilentPatchIII, CLEO, CheatMenuIII, modloader, WidescreenFix, LimitAdjuster, WindowedMode, IIILodLights y el wrapper d3d9. ClassicAxisIII ya no está.
- A pie no cambia nada: saltar, disparar con Ctrl y cambiar de arma con la rueda funcionan igual que en el juego normal.
- Solo teclado y ratón.
- Solo animaciones existentes de `anim/ped.ifp`: `FALL_glide` para flotar y `EV_dive` para la velocidad alta.
- Todo valor ajustable vive en `IronmanFlight.ini`, sección `[Flight]`, con estos defaults: `Enabled=1`, `TakeoffHoldTime=0.4`, `PowerSteps=10`, `MaxSpeed=50.0` (m/s), `VerticalSpeed=8.0` (m/s), `Acceleration=3.0` (1/s, tasa de suavizado), `MaxTiltDeg=80.0`, `TiltRate=4.0` (1/s), `DiveThreshold=0.6` (fracción de `MaxSpeed`), `MinFlightTime=0.5` (s), `LandingGraceTime=1.0` (s), `DescendKey=0xA2` (VK_LCONTROL), `WaterMargin=1.0` (m), `Log=1`.
- Unidades del juego: 1 unidad = 1 m. `m_vecMoveSpeed` está en unidades por paso de 1/50 s, así que `moveSpeed = m_s / 50`.
- Convención de heading en GTA: `heading = atan2(-dir.x, dir.y)`, en radianes.
- El código fuente de plugin-sdk se descarga en el scratchpad (fuera del repo) y solo se lee. No se compila ni se ejecuta nada de él.

## Decisiones del plan (a criterio del constructor según el spec)

- **Invulnerabilidad:** durante el vuelo y `LandingGraceTime` segundos después de aterrizar, la salud del jugador no puede bajar. Si baja en un frame, se restaura. Esto cubre "sin daño al aterrizar ni al chocar".
- **Agua:** volando, la altura no puede bajar de `waterLevel + WaterMargin`. Al llegar a ese límite la velocidad vertical negativa se anula y se puede rozar el agua sin morir. El vuelo no se cancela por el agua.
- **Cancelación inmediata, sin animación**, al entrar en un vehículo, morir o ser arrestado, empezar una cinemática, o cuando el script desactiva los controles del jugador.
- **Aterrizaje:** ocurre si el ped está apoyado en el suelo (`bIsStanding`), la velocidad vertical deseada es ≤ 0 y lleva volando al menos `MinFlightTime`.
- **`dt`** se limita a un máximo de 0,1 s, para que un tirón de FPS o un alt-tab no lancen al jugador lejos.

## Review Focus

1. **Toque corto de Shift:** debe ser un salto normal y no debe despegar. Prueba: `TapJumpDoesNotTakeOff` (Task 3).
2. **Ctrl a pie:** debe seguir disparando, y la rueda a pie debe seguir cambiando de arma. La supresión de entrada solo actúa en vuelo. Prueba: `SuppressionOnlyWhileFlying` (Task 3) + verificación manual (Task 5).
3. **Bajar hacia el agua:** el jugador debe quedar flotando sobre ella y no morir. Prueba: `WaterFloorClampsDescent` (Task 4).
4. **Cinemática o fallo de misión en pleno vuelo:** el vuelo se cancela y la gravedad queda restaurada. Prueba: `CancelRestoresOnFoot` (Task 3) + verificación manual (Task 7).
5. **Tirón de FPS (dt grande):** no debe teletransportar ni dar saltos de velocidad. Prueba: `LargeDtIsClamped` (Task 4).

---

## Estructura de archivos

```
Ironman-mod-src/
  Makefile                      # targets: test, asi, install, clean
  IronmanFlight.ini             # ini por defecto (se copia al instalar)
  src/core/vec3.h               # struct Vec3 + operaciones mínimas
  src/core/config.h/.cpp        # FlightConfig, ParseConfig
  src/core/flight.h/.cpp        # FlightState/Input/Output, FlightStep
  src/game/game_iii.h           # direcciones y offsets 1.0 (cada uno con su fuente)
  src/game/memory.h             # helpers: Read/Write, patch de CALL/vtable
  src/game/log.h/.cpp           # log a IronmanFlight.log
  src/game/hooks.cpp            # hooks de pad, ProcessControl, render
  src/game/anim.cpp             # poses: blend/congelado de FALL_glide / EV_dive
  src/game/main.cpp             # DllMain: carga ini, instala hooks
  tests/test_main.cpp           # runner mínimo (macro CHECK, sin dependencias)
  tests/test_config.cpp
  tests/test_flight.cpp
  README.md                     # instalación y controles (para el video/descarga)
```

---

### Task 1: Toolchain, esqueleto y ASI que se carga

**Prerrequisito (lo hace el usuario):** `sudo pacman -S mingw-w64-gcc`.

**Files:**
- Create: `Makefile`, `tests/test_main.cpp`, `src/game/log.h`, `src/game/log.cpp`, `src/game/main.cpp`, `.gitignore` (`build/`)

**Interfaces:**
- Produces: `void LogOpen(const char* path); void Log(const char* fmt, ...);` (escribe y hace flush en cada línea). Macro de test `CHECK(cond)` y `CHECK_NEAR(a, b, eps)`; `main` ejecuta todos los tests registrados con `TEST(name)` e imprime `N passed, M failed`, con exit code ≠ 0 si alguno falla.
- Makefile: `make test` compila `src/core/*.cpp tests/*.cpp` con `g++ -std=c++17 -Wall -Wextra` y ejecuta `build/tests`. `make asi` genera `build/IronmanFlight.asi`. `make install` copia el `.asi` y el `.ini` a la carpeta `scripts/` del juego (`GAME_DIR` con la ruta de Global Constraints como default). El `.ini` solo se copia si no existe ya.

- [ ] **Step 1:** Crear un test trivial `TEST(HarnessWorks){ CHECK(1+1==2); }` y ejecutar `make test`. Esperado: `1 passed, 0 failed`.
- [ ] **Step 2:** `main.cpp` con `DllMain`: en `DLL_PROCESS_ATTACH` abre `IronmanFlight.log` junto al `.asi` (ruta obtenida con `GetModuleFileNameA` del propio módulo) y escribe `IronmanFlight cargado`. Además comprueba la versión del exe leyendo un byte conocido de 1.0 tomado de plugin-sdk (`plugin::GetGameVersion`). Si no coincide, registra `exe no es 1.0, desactivado` y no instala nada.
- [ ] **Step 3:** `make asi && make install`. Esperado: compila sin warnings y aparece el `.asi` en `Ironman/scripts/`.
- [ ] **Step 4 (manual, usuario):** abrir el juego y salir. Esperado: `Ironman/scripts/IronmanFlight.log` contiene `IronmanFlight cargado` y el juego funciona igual que antes.
- [ ] **Step 5:** commit `build: esqueleto, harness de tests y ASI que se carga`.

### Task 2: Configuración `.ini`

**Files:**
- Create: `src/core/config.h`, `src/core/config.cpp`, `tests/test_config.cpp`, `IronmanFlight.ini`

**Interfaces:**
- Produces:
  ```cpp
  struct FlightConfig { bool enabled; float takeoffHoldTime; int powerSteps; float maxSpeed;
    float verticalSpeed; float acceleration; float maxTiltDeg; float tiltRate; float diveThreshold;
    float minFlightTime; float landingGraceTime; int descendKey; float waterMargin; bool log; };
  FlightConfig DefaultConfig();
  FlightConfig ParseConfig(const std::string& iniText);   // parte de DefaultConfig()
  ```
  `ParseConfig` es portable a propósito (no usa `GetPrivateProfileString`), para poder probarla en Linux. La capa de juego lee el archivo y le pasa el texto.

- [ ] **Step 1: tests que fallan**
  - `DefaultsMatchSpec`: cada campo es igual al default de Global Constraints.
  - `OverridesKnownKeys`: `"[Flight]\nMaxSpeed=70\nPowerSteps=5\n"` → `maxSpeed==70`, `powerSteps==5`, el resto queda en su default.
  - `IgnoresCommentsWhitespaceAndCase`: `"; c\n[flight]\n  maxspeed = 30 \r\n"` → `maxSpeed==30`.
  - `HexKey`: `"[Flight]\nDescendKey=0x11\n"` → `descendKey==0x11`.
  - `BadValuesKeepDefault`: `MaxSpeed=abc`, `PowerSteps=0` o `-3` → se mantiene el default (`powerSteps` necesita ≥ 1, `maxSpeed` > 0).
  - `OtherSectionsIgnored`: una clave `MaxSpeed` dentro de `[Other]` no se aplica.
- [ ] **Step 2:** `make test`. Esperado: FAIL (los símbolos no existen).
- [ ] **Step 3:** implementar `DefaultConfig` y `ParseConfig` en `config.cpp`. Escribir `IronmanFlight.ini` con todos los defaults y un comentario por clave, en español.
- [ ] **Step 4:** `make test`. Esperado: todo PASS.
- [ ] **Step 5:** commit `feat: configuración desde IronmanFlight.ini`.

### Task 3: Máquina de estados del vuelo (despegue, aterrizaje, cancelación, supresión de entrada)

**Files:**
- Create: `src/core/vec3.h`, `src/core/flight.h`, `src/core/flight.cpp`, `tests/test_flight.cpp`

**Interfaces:**
- Consumes: `FlightConfig` (Task 2).
- Produces:
  ```cpp
  struct Vec3 { float x, y, z; };   // +, -, * escalar, Length(), LengthXY()
  enum class FlightMode { OnFoot, Flying };
  enum class Pose { None, Hover, Dive };
  struct FlightInput {
    float dt;            // segundos reales del frame
    bool  jumpHeld;      // acción "saltar" del CPad, mantenida
    bool  descendHeld;   // tecla DescendKey mantenida
    int   wheelDelta;    // +1 rueda arriba, -1 abajo, 0 nada (este frame)
    Vec3  camForward;    // forward de la cámara (no hace falta normalizar)
    bool  onGround;      // ped->bIsStanding
    bool  mustCancel;    // vehículo / muerte / arresto / cinemática / controles desactivados
    float pedZ;          // altura del ped
    float waterLevel;    // nivel de agua bajo el ped, o -1e9 si no hay
  };
  struct FlightState {
    FlightMode mode = FlightMode::OnFoot;
    float jumpHeldTime = 0, flightTime = 0, graceTime = 0;
    int   power = 0;
    Vec3  velocity{0,0,0};   // m/s, la velocidad suavizada actual
    float tiltDeg = 0;
  };
  struct FlightOutput {
    bool  controlFlight;     // true: la capa de juego impone velocity/gravedad/heading
    bool  tookOff, landed, cancelled;   // eventos de este frame
    Vec3  velocity;          // m/s
    float heading;           // rad, convención GTA
    float tiltDeg;
    Pose  pose;
    bool  suppressWheel;     // bloquear cambio de arma por rueda
    bool  suppressFire;      // bloquear disparo asociado a DescendKey
    bool  invulnerable;      // vuelo o periodo de gracia
  };
  FlightOutput FlightStep(FlightState& s, const FlightInput& in, const FlightConfig& c);
  float HeadingFromDir(Vec3 d);   // atan2(-d.x, d.y)
  ```
  Si `c.enabled == false`, `FlightStep` devuelve siempre `controlFlight=false` y no cambia el modo.

- [ ] **Step 1: tests que fallan** (cada uno simula frames de `dt=0.02` con un helper `Run(state, input, frames)`):
  - `TapJumpDoesNotTakeOff`: `jumpHeld` durante 0,3 s y luego soltado → el modo sigue `OnFoot` y nunca hay `tookOff`.
  - `HoldJumpTakesOff`: `jumpHeld` durante 0,42 s → `tookOff` en exactamente un frame. Después: `mode==Flying`, `power==0`, `controlFlight==true`.
  - `HeldJumpAfterTakeoffClimbs`: con Shift aún pulsado justo después de despegar → `velocity.z > 0` y tiende a `verticalSpeed`.
  - `DescendHeldGoesDown`: volando con `descendHeld` → `velocity.z < 0`.
  - `WheelAdjustsPowerClamped`: `wheelDelta=+1` 15 veces → `power==10`. `-1` 15 veces → `power==0`.
  - `PowerResetsOnEachTakeoff`: volar, poner `power=5`, aterrizar, volver a despegar → `power==0`.
  - `LandsWhenStandingAndNotClimbing`: volando más de `minFlightTime`, `onGround=true`, sin Shift → `landed`, `mode==OnFoot`, `invulnerable` sigue true durante `landingGraceTime` y después es false.
  - `NoLandingRightAfterTakeoff`: `onGround=true` en los primeros 0,3 s de vuelo → no aterriza.
  - `NoLandingWhileClimbing`: `onGround=true` con `jumpHeld` → no aterriza.
  - `CancelRestoresOnFoot`: volando con `mustCancel=true` → `cancelled`, `mode==OnFoot`, `controlFlight==false`. Con `mustCancel` activo tampoco se puede despegar.
  - `SuppressionOnlyWhileFlying`: a pie, con rueda y Ctrl → `suppressWheel==false` y `suppressFire==false`. Volando → ambos true.
  - `DisabledDoesNothing`: con `enabled=false` y Shift mantenido 1 s → nunca despega.
- [ ] **Step 2:** `make test`. Esperado: FAIL.
- [ ] **Step 3:** implementar `FlightStep` (solo la parte de modos, potencia y eventos; la velocidad horizontal puede quedar en 0 hasta la Task 4) y `HeadingFromDir`.
- [ ] **Step 4:** `make test`. Esperado: PASS.
- [ ] **Step 5:** commit `feat: máquina de estados de vuelo`.

### Task 4: Movimiento, inclinación y pose

**Files:**
- Modify: `src/core/flight.cpp`
- Test: `tests/test_flight.cpp`

**Interfaces:**
- Consumes/Produces: las mismas firmas de la Task 3, sin cambios.

Reglas (con valores del spec y Global Constraints):
- Velocidad objetivo horizontal = `normalizeXY(camForward) * maxSpeed * power / powerSteps`. Si `camForward` no tiene componente XY, se mantiene la dirección anterior.
- Velocidad objetivo vertical = `+verticalSpeed` con Shift, `-verticalSpeed` con Ctrl, 0 con ninguno o con ambos.
- Suavizado: `v += (target - v) * min(1, acceleration * dt)`, aplicado por componente.
- Heading = `HeadingFromDir(velocity)` si `LengthXY(velocity) > 0.5`; si no, `HeadingFromDir(camForward)`.
- `tiltTarget = maxTiltDeg * LengthXY(velocity) / maxSpeed`, y `tiltDeg` se acerca a él con `min(1, tiltRate*dt)`.
- `pose = Dive` si `LengthXY(velocity) >= diveThreshold * maxSpeed`; si no, `Hover`. A pie, `None`.
- Agua: si `pedZ + velocity.z*dt < waterLevel + waterMargin` y `velocity.z < 0`, se fija `velocity.z = 0`.
- `dt` se limita a `[0, 0.1]` antes de cualquier cálculo.

- [ ] **Step 1: tests que fallan**
  - `ZeroPowerHovers`: volando con `power=0` durante 2 s → `LengthXY(velocity) < 0.01`, `pose==Hover`, `tiltDeg` cerca de 0.
  - `FullPowerFollowsCamera`: `power=10`, `camForward=(1,0,-0.5)` durante 5 s → velocidad ≈ `(50,0,0)` (eps 0.5; la componente z de la cámara no afecta), `pose==Dive`, `tiltDeg` ≈ 80 (eps 1).
  - `HeadingMatchesDirection`: `HeadingFromDir({0,1,0})==0`, `HeadingFromDir({-1,0,0})≈+π/2`.
  - `SmoothAcceleration`: un frame de 0,02 s desde parado con potencia máxima → `LengthXY < maxSpeed * 0.1`.
  - `HalfPowerBelowDiveThreshold`: `power=5` y velocidad estable → `pose==Hover` (0,5 < 0,6), `tiltDeg` ≈ 40.
  - `BothVerticalKeysCancel`: Shift + Ctrl → `velocity.z` tiende a 0.
  - `WaterFloorClampsDescent`: `pedZ=1.5`, `waterLevel=0`, `descendHeld` → `velocity.z >= 0` en la salida.
  - `LargeDtIsClamped`: un frame con `dt=2.0` desde parado y potencia máxima → mismo resultado que con `dt=0.1`.
- [ ] **Step 2:** `make test`. Esperado: FAIL en los tests nuevos.
- [ ] **Step 3:** implementar las reglas en `FlightStep`.
- [ ] **Step 4:** `make test`. Esperado: todo PASS (también los de la Task 3).
- [ ] **Step 5:** commit `feat: movimiento, inclinación y pose del vuelo`.

### Task 5: Direcciones del juego y sonda de solo lectura

**Files:**
- Create: `src/game/game_iii.h`, `src/game/memory.h`, `src/game/hooks.cpp` (solo el hook de pad, en modo sonda)
- Modify: `src/game/main.cpp`

**Interfaces:**
- Produces, en `game_iii.h`, accesores con la dirección y el offset de cada campo. Cada uno lleva un comentario `// fuente: plugin-sdk <archivo>`:
  - `CPlayerPed* FindPlayerPed()`; `CPad* CPad_GetPad(int)`; campos de `CPad`: `NewState`, `OldState`, `NewMouseControllerState.WHEELUP/WHEELDN`; la acción de saltar (la que lee `CPad::JumpJustDown`) y la de disparar (la que lee `CPad::GetWeapon`).
  - Campos de `CPed`/`CPhysical`/`CEntity`: posición (`m_matrix.pos`), `m_vecMoveSpeed`, `bAffectedByGravity`, `bIsStanding`, `m_fRotationCur`, `m_fRotationDest`, `m_nPedState`, `m_fHealth`, `bInVehicle`, `m_pRwClump`.
  - `TheCamera` → vector forward de la cámara activa.
  - `CTimer::ms_fTimeStep` (en pasos de 1/50 s; `dt = timeStep / 50`).
  - `CWaterLevel::GetWaterLevel(float x, float y, float z, float* out, bool)`.
  - `CCutsceneMgr::ms_running`, la comprobación de "controles del jugador desactivados" (`CPad::DisablePlayerControls` o `CPlayerInfo`) y el estado de muerte/arresto (`PED_DIE`, `PED_DEAD`, `PED_ARRESTED` o `CPlayerInfo::m_WBState`).
  - `CAnimManager::BlendAnimation(RpClump*, int group, int animId, float delta)` y los IDs `ANIM_FALL_GLIDE`, `ANIM_EV_DIVE` y `ANIM_IDLE_STANCE` (de `eAnimations` en plugin-sdk III).
  - Funciones a enganchar: `CPad::UpdatePads` (call site en el bucle principal), la entrada de `ProcessControl` en la vtable de `CPlayerPed` y la de `Render` (o `PreRender`) en la vtable de `CPed`/`CPlayerPed`.
- `memory.h`: `template<T> T& Ref(uintptr_t addr)`, `void* PatchCall(uintptr_t callSite, void* fn)` (devuelve el destino original), `void* PatchVtable(uintptr_t slotAddr, void* fn)` (devuelve el original). Ambas usan `VirtualProtect`.

- [ ] **Step 1:** descargar plugin-sdk (`git clone --depth 1 https://github.com/DK22Pac/plugin-sdk`) en un directorio nuevo del scratchpad. Solo se lee, no se compila. Copiar a `game_iii.h` las direcciones y offsets de la lista anterior, citando la fuente de cada uno. Si alguno no está en plugin-sdk, anotarlo como `// SIN VERIFICAR` e informarlo.
- [ ] **Step 2:** enganchar `CPad::UpdatePads` en modo sonda: llamar al original y después, una vez por segundo, registrar en el log la posición del jugador, el forward de la cámara, `jumpHeld`, `descendHeld`, la rueda acumulada, `bIsStanding`, la salud, `dt` y el nivel de agua.
- [ ] **Step 3:** `make asi && make install`.
- [ ] **Step 4 (manual, usuario):** cargar una partida, caminar, mirar alrededor, saltar, mover la rueda, pulsar Ctrl y meterse junto al agua. Revisar juntos el log. Esperado: valores coherentes (la cámara cambia al girar, `jumpHeld` es 1 mientras se mantiene Shift, la rueda cuenta, `bIsStanding` es 0 en el aire) y ningún crash.
- [ ] **Step 5:** commit `feat: direcciones de GTA III 1.0 y sonda de entrada`.

### Task 6: Vuelo jugable (física, entrada, invulnerabilidad)

**Files:**
- Modify: `src/game/hooks.cpp`, `src/game/main.cpp`

**Interfaces:**
- Consumes: `FlightStep`, `FlightConfig`, `ParseConfig` (Tasks 2-4); accesores de `game_iii.h` (Task 5).
- Produces: `static FlightState g_state; static FlightOutput g_out;` (el último resultado), que lee la Task 7.

Comportamiento:
- **Hook de pad** (tras el `UpdatePads` original): construye `FlightInput` y llama a `FlightStep` una vez por frame. Después, si `g_out.suppressWheel`, pone a 0 `WHEELUP/WHEELDN` en el estado nuevo; si `g_out.suppressFire`, pone a 0 el botón de disparo en el estado nuevo. Así `ProcessControl` del jugador no los ve en ese frame.
- **Hook de `CPlayerPed::ProcessControl`** (llama primero al original): si `g_out.controlFlight`, aplica `bAffectedByGravity=false`, `m_vecMoveSpeed = velocity/50`, `m_fRotationCur = m_fRotationDest = heading` y pone el ped en un estado neutro (el que evite que el juego aplique `FALL_fall` o daño por caída; elegirlo según plugin-sdk y comprobarlo en el juego). Con `tookOff`, corta el estado de salto. Con `landed` o `cancelled`, restaura `bAffectedByGravity=true`.
- **Invulnerabilidad:** si `g_out.invulnerable`, guarda la salud antes de `ProcessControl` y, si bajó, la restaura después.
- Las colisiones con edificios las resuelve el propio juego, que aplica `m_vecMoveSpeed` después de `ProcessControl`.

- [ ] **Step 1:** implementar los dos hooks. Quitar el log de sonda o dejarlo detrás de `Log=1` con eventos (`despegue`, `aterrizaje`, `cancelado`) en lugar de volcados por segundo.
- [ ] **Step 2:** `make test && make asi && make install`. Esperado: tests PASS y compilación sin warnings.
- [ ] **Step 3 (manual, usuario):** en el juego:
  - Un toque corto de Shift da un salto normal; Ctrl a pie dispara; la rueda a pie cambia de arma.
  - Mantener Shift despega y sigue subiendo.
  - Con la rueda, a potencia 0 se flota quieto; al subirla se va hacia donde mira la cámara; a máxima va rápido.
  - Ctrl baja y no dispara; la rueda no cambia de arma en vuelo.
  - Al chocar contra un edificio a máxima velocidad se para sin morir.
  - Aterrizar en la calle y en una azotea: se vuelve a caminar sin daño.
  - Bajar sobre el agua: se queda flotando encima.
  - Resultado esperado: todo lo anterior se cumple. Las poses todavía no son las finales.
- [ ] **Step 4:** commit `feat: vuelo jugable`.

### Task 7: Poses, inclinación visual, cancelaciones e instalación final

**Files:**
- Create: `src/game/anim.cpp`, `README.md`
- Modify: `src/game/hooks.cpp`

**Interfaces:**
- Consumes: `g_out.pose`, `g_out.tiltDeg`, `g_out.tookOff/landed/cancelled` (Task 6); `BlendAnimation` y los IDs de animación (Task 5).
- Produces: `void ApplyPose(CPed* ped, Pose pose, Pose previous);` en `anim.cpp`.

Comportamiento:
- `ApplyPose`: al cambiar de pose hace blend (delta ≈ 4.0) a `FALL_glide` (Hover) o `EV_dive` (Dive) y deja la animación congelada en un fotograma que se vea bien en vuelo (velocidad de la asociación = 0, sin que el juego la termine). Con `landed`/`cancelled` hace blend a `ANIM_IDLE_STANCE`. El juego no debe reemplazar la pose cada frame: si lo hace, reaplicarla tras `ProcessControl`.
- **Inclinación visual:** en el hook de render del ped, si `controlFlight`, rotar la matriz del ped `tiltDeg` hacia delante alrededor de su eje derecho, actualizar el RwFrame, llamar al render original y restaurar la matriz. La matriz de física/colisión nunca queda inclinada.
- **Cancelaciones (`mustCancel`)** en el `FlightInput` de la Task 6: ped en vehículo, ped muerto o arrestado, `CCutsceneMgr::ms_running`, controles desactivados.
- **README.md** (en español): qué hace el mod, requisitos (exe 1.0 + Ultimate ASI Loader), instalación (copiar 2 archivos a `scripts/`), controles y la tabla del `.ini`.

- [ ] **Step 1:** implementar `ApplyPose`, la inclinación en el render y las cancelaciones.
- [ ] **Step 2:** `make test && make asi && make install`. Esperado: tests PASS y compilación sin warnings.
- [ ] **Step 3 (manual, usuario):**
  - Flotando se ve la pose `FALL_glide`, vertical y sin parpadeos.
  - Al acelerar, el cuerpo se inclina de forma progresiva hasta casi horizontal con `EV_dive`.
  - Al aterrizar vuelve a la postura de pie normal.
  - Empezar una misión con cinemática, subir a un coche estando en vuelo bajo y morir en vuelo (CheatMenu) cancelan el vuelo sin colgar el juego.
  - Se repite la lista de la Task 6, Step 3, por si hay regresiones.
- [ ] **Step 4:** commit `feat: poses de vuelo, inclinación visual, cancelaciones y README`.
