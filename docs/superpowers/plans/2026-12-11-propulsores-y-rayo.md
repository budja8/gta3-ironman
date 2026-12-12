# Propulsores y rayo del pecho — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Llamas, humo y luz en botas y palmas al volar, y un rayo continuo desde el pecho con el clic de la rueda.

**Architecture:** Como hasta ahora: reglas puras y probadas en `src/core/`, capa fina en `src/game/`. `thrusters` calcula cuánto emite cada propulsor y `beam` lleva los estados del rayo; `fx.*` envuelve los efectos del juego, y los usan `thrusters_game` y `beam_game`.

**Tech Stack:** C++17, `g++` para tests, `i686-w64-mingw32-g++` para el `.asi`, Make.

**Spec:** `docs/superpowers/specs/2026-12-11-propulsores-y-rayo-design.md`

## Global Constraints

- Solo efectos del juego: partículas, luces, coronas y estelas. Nada de dibujo propio.
- Las partículas se emiten **por segundo**, nunca por frame, con tope de 4 por propulsor y frame.
- Sin armadura, en coche, en pausa, en cinemática o en repetición no se emite nada y el clic de la rueda no se toca.
- Nuevas claves de `[Armor]`: `Thrusters=1`, `ThrusterSmoke=1`, `BeamCharge=1.0` (s), `BeamDuration=3.0` (s), `BeamCooldown=5.0` (s), `BeamDamage=1000` (por segundo; un coche tiene 1000 de vida).
- `BeamCharge` y `BeamCooldown` admiten 0; duración y daño deben ser > 0. Un valor inválido conserva el de por defecto.
- Cada dirección nueva va en `game_iii.h` con su fuente.

## Review Focus

1. **FPS muy altos, muy bajos o un tirón:** misma cantidad de humo y mismo daño por segundo. Tests en Tasks 1 y 3.
2. **Mantener el clic al acabar el rayo o durante la recarga:** no se encadena. Test en Task 3.
3. **Interrumpir el rayo (coche, muerte, armadura fuera):** se corta, y cuenta como usado si llegó a salir. Test en Task 3.
4. **Volar a 80 m/s:** las llamas siguen pegadas a las botas y no envuelven al personaje. Manual en Task 2.
5. **Ráfaga o misil y después rayo:** nunca salen a la vez. Manual en Task 4.

## Direcciones nuevas (1.0)

| Nombre | Dirección | Fuente |
|---|---|---|
| `CCoronas::RegisterCorona(id, r, g, b, a, pos, tamaño, distancia, tipo, flare, reflejo, LOS, estela, ángulo)` | `0x4FA080` | psdk y asm; máximo 56, se registra en cada frame |
| `CBulletTraces::AddTrace(from, to)`; reserva de 16, 0x1C cada una, existe en `+0x18`, contador en `+0x19` | `0x518E90`; `0x72B1B8` | asm |
| `CWorld::FindGroundZFor3DCoord(x, y, z, bool*)` | `0x4B3AE0` | psdk |
| `CVehicle::InflictDamage(autor, arma, daño)` (thiscall, `ret 0xC`) | `0x551950` | psdk y asm |
| Tipo de entidad: `(+0x50) & 7`; 2 = vehículo, 3 = ped | — | asm `0x55C790` (ped) |
| `MOUSE_Mmb = 0x2`; botón "mirar atrás" `CS_ShockButtonR = 0x26` | — | psdk |
| Partículas `SMOKE` 16, `CARFLAME` 21, `HELI_DUST` 46, `SPARK` 0 | — | `particle.cfg` |

---

### Task 1: Reglas de los propulsores (core)

**Files:** Create `src/core/thrusters.h`, `src/core/thrusters.cpp`, `tests/test_thrusters.cpp`. Modify `src/core/config.h`, `src/core/config.cpp`, `IronmanFlight.ini`.

**Interfaces — Produces:**
```cpp
enum Nozzle { BootLeft, BootRight, PalmLeft, PalmRight, NozzleCount };
struct ThrusterState { float flameDebt[NozzleCount] = {}, smokeDebt = 0; };
struct ThrusterInput { float dt; bool flying; float speed01; float leftArm, rightArm; };  // brazos: 0..1 de ArmState
struct ThrusterOutput { float power[NozzleCount]; int flames[NozzleCount]; int smoke; };
ThrusterOutput ThrusterStep(ThrusterState&, const ThrusterInput&, const FlightConfig&);
// FlightConfig gana: thrusters, thrusterSmoke, beamCharge, beamDuration, beamCooldown, beamDamage
```
Potencia de bota: `0.35 + 0.65·speed01`. De palma: 0,6 de la bota por `(1 - brazo)`. Llamas: 60 por segundo a potencia 1, proporcionales. Humo: desde `speed01 > 0.3`, hasta 25 por segundo.

- [ ] **Step 1: tests que fallan**
  - `NoFlightNoThrust`: `flying=false` → todo a 0, y la deuda acumulada se borra.
  - `HoverIsSmallerThanFullSpeed`: potencia de bota 0,35 con `speed01=0` y 1 con `speed01=1`.
  - `ShootingArmShutsItsPalm`: `rightArm=1` → palma derecha 0; la izquierda no cambia.
  - `FlamesPerSecondIndependentOfFps`: 1 s a 30, 60 y 180 FPS, potencia 1 → 60 ± 1 por bota.
  - `HitchIsCapped`: `dt=2` → como mucho 4 llamas por propulsor, y el frame siguiente no arrastra la deuda.
  - `SmokeOnlyWhenFast`: `speed01=0.2` → 0 humo en 1 s; `speed01=1` → 25 ± 1; con `ThrusterSmoke=0` → 0.
  - `ThrustersOffInConfig`: `Thrusters=0` → todo a 0.
  - `FxDefaults`, `FxKeysParse`, `FxBadValues`: claves y reglas de Global Constraints.
- [ ] **Step 2:** `make test`. Esperado: no compila.
- [ ] **Step 3:** implementar y documentar las seis claves en el `.ini`.
- [ ] **Step 4:** `make test`. Esperado: PASS, incluidos los 69 anteriores.
- [ ] **Step 5:** commit `feat: reglas de los propulsores`.

### Task 2: Propulsores en el juego

**Files:** Create `src/game/fx.h`, `src/game/fx.cpp`, `src/game/thrusters_game.h`, `src/game/thrusters_game.cpp`. Modify `src/game/game_iii.h`, `src/game/hooks.cpp`, `src/game/weapons_game.cpp` (usa `fx`).

**Interfaces**
- Consumes: Task 1; `WeaponsArms()`, `FindBoneAtomic`.
- Produces:
```cpp
void FxParticle(int type, Vec3 pos, Vec3 velPerStep, float size, int lifeMs);   // 0 = valor del juego
void FxLight(Vec3 pos, float radius, float r, float g, float b);
void FxCorona(unsigned id, Vec3 pos, float size, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
bool BoneWorld(uintptr_t ped, const char* bone, Vec3 local, Vec3* pos, Basis* axes);  // LTM al día
void ThrustersRender(uintptr_t ped, const FlightConfig&, bool flying, bool tookOff, float speed01);
```

Comportamiento:
- Se llama desde `HookPreRender`, **después** de la inclinación y los brazos, para usar los huesos ya colocados. Con `TimeStep` 0 (pausa) no emite.
- Botas: de la suela, en dirección −`right` del cuerpo inclinado (hacia los pies). Palmas: del lado +Y de la mano, en la misma dirección.
- Llama `CARFLAME`: tamaño `0.10 + 0.12·potencia`, vida 60–140 ms, velocidad = la del jugador + 6 m/s hacia atrás. Humo `SMOKE`: tamaño 0,12, vida 600 ms, sin la velocidad del jugador, para que quede atrás.
- Corona naranja pequeña por propulsor, con ids fijos propios, y una luz naranja en las botas de radio `4 + 4·potencia`.
- Despegue: destello (corona y luz grandes, 0,2 s) y 12 `HELI_DUST` en círculo sobre el suelo, solo si está a menos de 3 m.

- [ ] **Step 1:** implementar y conectar.
- [ ] **Step 2:** `make test && make asi && make install`, y añadir las claves nuevas al `.ini` instalado. Esperado: PASS y sin avisos.
- [ ] **Step 3 (manual, usuario; capturas de día y de noche):**
  - Flotando: llamas cortas en botas y palmas. A velocidad máxima: largas y pegadas al cuerpo, con humo detrás.
  - El personaje no parece incendiado y la mira se ve bien.
  - Al disparar se apaga la palma de ese brazo.
  - Despegue con destello y polvo. Al aterrizar se apaga todo.
  - En pausa, coche, cinemática y repetición no quedan llamas. Los FPS no bajan.
- [ ] **Step 4:** commit `feat: propulsores en botas y palmas`.

### Task 3: Reglas del rayo (core)

**Files:** Create `src/core/beam.h`, `src/core/beam.cpp`, `tests/test_beam.cpp`.

**Interfaces — Produces:**
```cpp
enum class BeamPhase { Ready, Charging, Firing, Cooldown };
struct BeamState { BeamPhase phase = BeamPhase::Ready; float time = 0; bool needRelease = false; };
struct BeamInput { float dt; bool held, allowed; };
struct BeamOutput { float charge; bool firing, started; float damage; bool busy; };  // busy: bloquea las otras armas
BeamOutput BeamStep(BeamState&, const BeamInput&, const FlightConfig&);
```

- [ ] **Step 1: tests que fallan**
  - `ChargesThenFires`: mantenido 0,9 s → sin disparar y `charge` ≈ 0,9; a 1,1 s → `firing`, con un solo `started`.
  - `EarlyReleaseCostsNothing`: soltar a 0,5 s → `Ready`; volver a pulsar carga desde 0.
  - `StopsAtDuration`: mantenido 6 s → dispara 3 s ± 1 frame y pasa a `Cooldown`.
  - `ReleaseStopsBeam`: soltar a mitad del disparo → `Cooldown` en ese frame.
  - `HoldingDoesNotChain`: mantenido 20 s → un solo rayo. Soltar y pulsar tras la recarga → otro.
  - `PressDuringCooldownWaitsForRelease`: pulsar en plena recarga y mantener hasta que acabe → no carga.
  - `InterruptedWhileFiring`: `allowed=false` disparando → corte inmediato y `Cooldown`. Cargando → `Ready`, pero exige soltar.
  - `DamagePerSecondIndependentOfFps`: suma de `damage` en 1 s de rayo a 30 y 180 FPS → 1000 ± 5 %.
  - `HitchDoesNotSpikeDamage`: `dt=2` disparando → daño de ese frame ≤ 100.
  - `BusyWhileChargingOrFiring`: `busy` solo en esas dos fases.
- [ ] **Step 2:** `make test`. Esperado: no compila.
- [ ] **Step 3:** implementar; `dt` limitado a 0,1 s.
- [ ] **Step 4:** `make test`. Esperado: PASS.
- [ ] **Step 5:** commit `feat: reglas del rayo del pecho`.

### Task 4: Rayo en el juego

**Files:** Create `src/game/beam_game.h`, `src/game/beam_game.cpp`. Modify `src/game/game_iii.h`, `src/game/hooks.cpp`, `src/game/weapons_game.h`, `src/game/weapons_game.cpp`, `README.md`.

**Interfaces**
- Consumes: Tasks 2 y 3; `AimPoint`, `LineOfSight` y `AimDir`, que pasan a ser públicas en `weapons_game.h`.
- Produces: `void BeamUpdate(uintptr_t ped, const FlightConfig&, bool allowed);` (antes de `WeaponsUpdate`) `void BeamRender(uintptr_t ped);` (en `PreRender`) `bool BeamBusy();`

Comportamiento:
- **Entrada:** `MouseNew + 2`. Con armadura y fuera de vehículos, `SuppressPad` anula `CS_ShockButtonR`.
- **Exclusión:** `BeamBusy()` pone `allowed=false` en los disparos, sin ocultar la mira. `TurnToAim` también gira el cuerpo con el rayo.
- **Origen:** hueso `storso`, local `(0.14, 0.17, 0)`.
- **Carga:** corona blanca en el pecho que crece con `charge`, y luz blanca creciente.
- **Rayo:** del pecho a la mira. Si hay una pared entre el pecho y el punto, acaba ahí. Se dibuja en `BeamRender` con 10 estelas repartidas en un círculo de 4 cm: se reservan huecos libres de los 16, se reescriben sus extremos en cada frame y su contador se pone a 0 para que no se apaguen. Al terminar se liberan **solo las nuestras**. Los 6 restantes quedan para el resto del juego.
- **Impacto:** chispas y luz blanca. Cada 0,1 s un `DoBulletImpact` (autoría, reacción y estrellas). A vehículos, además, `InflictDamage` con el daño acumulado; a peds, `InflictDamage` con el autor y tipo explosión para derribarlos.
- **Sonido:** el disparo del juego al empezar, sin repetirlo en bucle.

- [ ] **Step 1:** implementar y conectar. README: control, claves nuevas y propulsores.
- [ ] **Step 2:** `make test && make asi && make install`. Esperado: PASS y sin avisos.
- [ ] **Step 3 (manual, usuario; capturas cargando y disparando):**
  - La carga brilla en el reactor; soltar antes la cancela.
  - El rayo sale del pecho, llega a la mira y no parpadea: a pie, flotando y a velocidad máxima.
  - Derriba gente, hace explotar un coche en torno a 1 s y da estrellas.
  - Dura 3 s y tarda 5 s en volver. Mantener el clic no lo repite.
  - Durante el rayo no salen balas ni misiles; después, sí.
  - Subir a un coche o quitarse la armadura lo corta sin dejar rastro.
  - "Mirar atrás" funciona sin armadura y en coche. Las estelas de otras armas se siguen viendo.
- [ ] **Step 4:** commit `feat: rayo del pecho`.
