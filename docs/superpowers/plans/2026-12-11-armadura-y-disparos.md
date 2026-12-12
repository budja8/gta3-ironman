# Modo armadura (truco, skin y disparos) — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Escribir `ironman` en el juego pone la armadura y activa vuelo, ametralladora y misiles, a pie y volando.

**Architecture:** Igual que la primera versión: reglas puras y probadas en `src/core/`, y una capa fina en `src/game/`. Se añaden tres módulos de juego: `suit` (skin y armas guardadas), `weapons` (disparos) y `crosshair` (mira). `hooks.cpp` solo los coordina.

**Tech Stack:** C++17, `g++` para tests, `i686-w64-mingw32-g++` para el `.asi`, Make.

**Spec:** `docs/superpowers/specs/2026-12-11-armadura-y-disparos-design.md`

## Global Constraints

- `gta3.exe` 1.0, DLL de 32 bits, enlazado estático; convive con los mods instalados.
- Sin el truco no cambia nada del juego: ni inventario, ni munición, ni ropa, ni controles.
- La skin no entra en el repositorio. Archivos esperados en el juego: `scripts/IronmanFlight/player.dff` y `skins/{ironman,mark42,patriot}.bmp`.
- Nuevas claves del `.ini`, sección `[Armor]`: `GunFireRate=12` (balas/s), `GunRange=300` (m), `MissileCooldown=1.0` (s), `MissileSpeed=90` (m/s, se suma a la del jugador), `MissileLife=3.0` (s), `Crosshair=1`, `CrosshairY=0.42` (fracción de pantalla desde arriba), `CrosshairSize=4` (px a 480 líneas).
- Valores ≤ 0 o no numéricos conservan el valor por defecto (`Crosshair` admite 0; `CrosshairY` va de 0 a 1).
- Toda dirección nueva va en `game_iii.h` con su fuente. La rama `spike/skin` solo se consulta; no se fusiona.

## Review Focus

1. **Escribir el código con mayúsculas, o con otras letras antes:** debe funcionar; a medias, no. Test en Task 1.
2. **Quitar la armadura en pleno vuelo:** el vuelo se cancela y la gravedad vuelve. Test en Task 1.
3. **Mantener el clic con FPS altos o con un tirón:** cadencia estable, sin ráfagas acumuladas. Test en Task 3.
4. **Disparar un misil pegado a una pared:** explota en la pared, no detrás ni en la mano. Manual en Task 4.
5. **Cargar partida, morir o cambiar de ropa con la armadura puesta:** sigue puesta y al quitarla vuelven ropa y armas correctas. Manual en Task 2.

## Direcciones nuevas (1.0)

| Nombre | Dirección | Fuente |
|---|---|---|
| Búfer de trucos (última tecla primero) | `0x885B90` | asm `0x492450` |
| `LoadAtomicFile2Return(path)` → clump | `0x4767C0` | psdk |
| `RpClumpForAllAtomics` / `RpAtomicSetGeometry(a, g, 0)` | `0x59EDD0` / `0x59EFA0` | asm |
| `GetFrameNodeName(frame)` | `0x527150` | psdk |
| `CTxdStore` Push / Pop / SetCurrent; ranura de skins | `0x527900` / `0x527910` / `0x5278C0`; `0x8F1AA0` | psdk; asm |
| `CWorld::Players[0]`; nombre de skin `+0x118` | `0x9412F0` | psdk |
| `CPlayerInfo::SetPlayerSkin` (thiscall) | `0x4A16D0` | psdk |
| `CPed::SetCurrentWeapon(int)` (thiscall) | `0x4CFA60` | psdk |
| `CPed`: `m_aWeapons +0x35C` (0x18 c/u, tipo en +0), arma actual `+0x498` (byte), objetivo `+0x30C`, audio `+0x64` | — | psdk |
| `CWorld::ProcessLineOfSight`; `pIgnoreEntity` | `0x4AF970`; `0x8F6494` | psdk |
| `CWeapon::DoBulletImpact` (thiscall, `ret 0x1C`) | `0x55F950` | psdk y asm |
| `CProjectileInfo::AddProjectile(creator, 8, pos, force)` | `0x55B030` | psdk y asm |
| Proyectiles: punteros `[32]`; info `[32]` de 0x1C (muere en +8, activo en +0xC) | `0x87C748`; `0x64ED50` | psdk y asm |
| `CExplosion::AddExplosion(victim, creator, 2, pos, 0)` | `0x5591C0` | psdk |
| `CStreaming::RequestModel` / `LoadAllRequestedModels` | `0x407EA0` / `0x40A440` | psdk |
| `cDMAudio::PlayOneShot(id, 0x2F, vol)`, objeto `0x95CDBE` | `0x57C840` | asm `0x55C7B5` |
| `CEventList::RegisterEvent(tipo, entidad, ent, criminal, ms)` | `0x475C50` | psdk |
| Llamada a `CHud::Draw`; `CSprite2d::DrawRect(rect, rgba)` | `0x48E420`; `0x51F970` | asm; psdk |
| `RsGlobal` (ancho +4, alto +8); menú activo | `0x8F4360`; `0x8F59D8+0x111` | psdk |
| Reloj del juego (ms) | `0x885B48` | psdk |

---

### Task 1: Reglas de la armadura (core)

**Files:** Create `src/core/suit.h`, `src/core/suit.cpp`, `tests/test_suit.cpp`. Modify `src/core/flight.h`, `src/core/flight.cpp`, `tests/test_flight.cpp`.

**Interfaces — Produces:**
```cpp
enum class Skin { None, Ironman, Mark42, Patriot };
Skin MatchCode(const char* buf, int len);      // búfer con la última tecla primero; None si no hay código
Skin ToggleSkin(Skin current, Skin typed);     // misma → None; otra → la escrita
const char* SkinFile(Skin s);                  // "ironman", "mark42", "patriot"; None → ""
// FlightInput gana: bool suitOn = true;
```

- [ ] **Step 1: tests que fallan**
  - `CodeMatchesNewestFirst`: `"NAMNORI"` → `Ironman`; `"namnoriXYZ"` → `Ironman`; `"24KRAM"` → `Mark42`; `"TOIRTAP"` → `Patriot`.
  - `CodeRejectsPartialOrStale`: `"NAMNOR"` con `len` 6, `"XNAMNORI"` y `""` → `None`.
  - `ToggleRules`: `(None,Ironman)`→`Ironman`; `(Ironman,Ironman)`→`None`; `(Ironman,Mark42)`→`Mark42`; `(Ironman,None)`→`Ironman`.
  - `NoSuitNoTakeoff`: `suitOn=false` y saltar mantenido 1 s → sin `tookOff`.
  - `RemovingSuitMidFlightCancels`: volando, `suitOn=false` → `cancelled`, `controlFlight==false`, `invulnerable==true`; pasado `landingGraceTime`, `invulnerable==false`.
- [ ] **Step 2:** `make test`. Esperado: no compila (faltan símbolos).
- [ ] **Step 3:** implementar. Quitar la armadura es una cancelación con `graceTime = landingGraceTime`.
- [ ] **Step 4:** `make test`. Esperado: todo PASS, incluidos los 37 anteriores.
- [ ] **Step 5:** commit `feat: reglas del truco y de la armadura`.

### Task 2: Ponerse y quitarse la armadura en el juego

**Files:** Create `src/game/suit.h`, `src/game/suit.cpp`. Modify `src/game/game_iii.h`, `src/game/hooks.cpp`, `src/game/main.cpp`.

**Interfaces**
- Consumes: Task 1.
- Produces: `void SuitInit(const std::string& modBase);` `void SuitUpdate(uintptr_t ped);` (una vez por frame, antes de leer la entrada) `bool SuitOn();` `void* FindBoneAtomic(void* clump, const char* lowerName);`

Comportamiento:
- **Skin:** método del spike (`git show spike/skin:src/game/suit_spike.cpp`): emparejar partes por nombre de hueso, guardar las mallas originales, `SetPlayerSkin`. Si cambia el clump del ped, se reaplica. Si falta `player.dff`, se anota en el log y no se cambia malla ni textura, pero `SuitOn()` es true.
- **Detección:** al reconocer un código, se borra el primer carácter del búfer para no repetirlo.
- **Armas:** al ponérsela se recuerda el arma actual y se llama a `SetCurrentWeapon(0)`. Mientras está puesta y a pie, si la actual deja de ser 0 (por recoger un arma), se vuelve a 0. Al quitarla se restaura la recordada. Nunca se tocan munición ni ranuras.
- **Controles:** con armadura y fuera de vehículos se anulan en el pad disparo, apuntar (`RightShoulder1`, 0x0C) y cambio de arma (0x0A, 0x0E). En vehículos no se anula nada.
- `FlightInput.suitOn = SuitOn()`.

- [ ] **Step 1:** implementar y conectar.
- [ ] **Step 2:** `make test && make asi && make install`. Esperado: PASS y sin avisos.
- [ ] **Step 3 (manual, usuario):**
  - Sin código: mantener Shift no despega, y las armas funcionan como siempre.
  - Con un arma en la mano, `ironman`: aparece la armadura, desaparece el arma y se puede volar.
  - `mark42` y `patriot` cambian la skin; repetir el código la quita y vuelven ropa, arma y munición.
  - Quitarla volando: el jugador cae.
  - Cargar partida, morir y usar un coche con la armadura puesta: sigue puesta y sin cuelgues.
- [ ] **Step 4:** commit `feat: armadura en vivo con los trucos ironman, mark42 y patriot`.

### Task 3: Reglas de disparo y puntería (core)

**Files:** Create `src/core/weapons.h`, `src/core/weapons.cpp`, `tests/test_weapons.cpp`. Modify `src/core/config.h`, `src/core/config.cpp`, `tests/test_config.cpp`, `IronmanFlight.ini`.

**Interfaces — Produces:**
```cpp
struct WeaponsState { float gunTimer = 0, missileTimer = 0; bool leftNext = true; };
struct WeaponsInput { float dt; bool gunHeld, missileHeld, allowed; };
struct WeaponsOutput { bool fireGun, gunLeft, fireMissile, aiming; };  // aiming: algún botón pulsado y permitido
WeaponsOutput WeaponsStep(WeaponsState&, const WeaponsInput&, const FlightConfig&);
Vec3 Normalize(Vec3 v);                               // vector nulo → {0,1,0}
Vec3 CrosshairDir(Vec3 front, Vec3 up, float viewWindowY, float yFrac);  // normalize(front + up*(1-2*yFrac)*viewWindowY)
Vec3 MissileVelocity(Vec3 dir, Vec3 playerVel, float speed);  // m/s: dir * (speed + max(0, dot(playerVel,dir)))
// FlightConfig gana: gunFireRate, gunRange, missileCooldown, missileSpeed, missileLife, crosshair, crosshairY, crosshairSize
```

- [ ] **Step 1: tests que fallan**
  - `ArmorDefaults`, `ArmorKeysParse`, `ArmorBadValuesKeepDefault`: las claves y reglas de Global Constraints; una clave de `[Armor]` dentro de `[Flight]` se ignora.
  - `GunFiresImmediatelyAndAtRate`: pulsado 1 s a `dt=1/180` → 12 o 13 disparos, el primero en el frame 1. Igual a `dt=1/30`.
  - `GunAlternatesArms`: cuatro disparos → izquierda, derecha, izquierda, derecha.
  - `HitchDoesNotBurst`: un frame con `dt=2` → como mucho 1 disparo, y el siguiente no llega antes de `1/12` s.
  - `MissileCooldown`: pulsado 2,5 s → 3 misiles. Soltar y pulsar antes de 1 s no adelanta el siguiente.
  - `NotAllowedNeverFires`: `allowed=false` → ningún disparo y `aiming==false`.
  - `CrosshairCentre`: `yFrac=0.5` → `front`. `yFrac=0.42` con `up={0,0,1}` → `z > 0` y longitud 1.
  - `MissileOutrunsPlayer`: jugador a 80 m/s en la misma dirección → 170 m/s; volando en sentido contrario → 90.
- [ ] **Step 2:** `make test`. Esperado: no compila.
- [ ] **Step 3:** implementar y añadir `[Armor]` comentada en español al `.ini`.
- [ ] **Step 4:** `make test`. Esperado: PASS.
- [ ] **Step 5:** commit `feat: cadencia, puntería y ajustes de las armas de la armadura`.

### Task 4: Disparos y mira en el juego

**Files:** Create `src/game/weapons_game.h`, `src/game/weapons_game.cpp`, `src/game/crosshair.h`, `src/game/crosshair.cpp`. Modify `src/game/game_iii.h`, `src/game/hooks.cpp`, `src/game/main.cpp`.

**Interfaces**
- Consumes: Tasks 2 y 3.
- Produces: `void WeaponsUpdate(uintptr_t ped, const FlightConfig&);` (tras `ProcessControl`) `void WeaponsBeforeControl(uintptr_t ped);` `bool WeaponsAiming(Vec3* dir);` `void CrosshairInstall(const FlightConfig&);`

Comportamiento:
- **`allowed`:** armadura puesta, fuera de vehículo, sin cinemática, controles activos y ped vivo. Botones leídos del estado del ratón del juego (`MouseNew` +0 izquierdo, +1 derecho).
- **Punto de mira:** rayo desde la cámara con `CrosshairDir`, empezando a la distancia del jugador para no chocar con lo que haya entre medias. `viewWindowY` se lee de la `RwCamera`, así respeta la pantalla ancha. Si no choca, el punto es a `GunRange`.
- **Origen:** posición del hueso `slhand` o `srhand` (LTM de su frame, `+0x50`, posición `+0x30`).
- **Bala:** `ProcessLineOfSight` de la mano al punto, con `pIgnoreEntity = ped` solo durante la llamada. Después `DoBulletImpact` con un `CWeapon` propio de tipo M16 (6) y el jugador como autor. Se llama también sin impacto: dibuja la estela. Cada ráfaga registra `EVENT_GUNSHOT` (4).
- **Sonido:** el juego elige la muestra según el arma actual al procesar el audio, más tarde en el frame. Por eso, al disparar, la ranura 0 toma el tipo 6 u 8 y `WeaponsBeforeControl` la devuelve a 0 antes del siguiente `ProcessControl`, y también el hook del HUD, que corre después del audio (asm `0x48E49B`–`0x48E5F9`), para que el icono no parpadee.
- **Misil:** pedir y cargar el modelo 179. Si hay pared a menos de 1,5 m de la mano, `AddExplosion` tipo 2 en ella. Si no, llamar a `AddProjectile` a 1,5 m de la mano (con el jugador, el cohete toma la dirección de la cámara: asm `0x55B320`). Al proyectil nuevo se le escribe la orientación hacia la mira, `MissileVelocity/50` en `+0x78` y `reloj + MissileLife` en su info.
- **Explosiones propias:** el hook de `InflictDamage` ignora el tipo 18 si el autor es el jugador y la armadura está puesta.
- **Giro a pie:** mientras apunta y no vuela, heading actual y objetivo = `HeadingFromDir(dir)`.
- **Mira:** `PatchCall(0x48E420)`; tras el HUD original dibuja un cuadrado blanco de borde negro en `(0.5, CrosshairY)`. Solo si `allowed`, sin menú y con `Crosshair=1`.

- [ ] **Step 1:** implementar y conectar.
- [ ] **Step 2:** `make test && make asi && make install`. Esperado: PASS y sin avisos.
- [ ] **Step 3 (manual, usuario):**
  - La mira solo se ve con la armadura, y no en coche, menú ni cinemática.
  - Balas y misiles dan donde marca la mira: a pie, flotando y a velocidad máxima.
  - Suenan y tienen estela; herir gente da estrellas.
  - A velocidad máxima el misil se aleja del jugador.
  - Misil al suelo cerca y contra una pared pegada: explota ahí y no quita vida.
  - Sin armadura, las armas del juego y sus sonidos siguen igual.
- [ ] **Step 4:** commit `feat: ametralladora, misiles y mira de la armadura`.

### Task 5: Brazos extendidos al disparar

**Files:** Create `src/core/arm.h`, `src/core/arm.cpp`, `tests/test_arm.cpp`. Modify `src/game/anim.h`, `src/game/anim.cpp`, `src/game/hooks.cpp`.

**Interfaces — Produces:**
```cpp
struct Basis { Vec3 right, up, at; };
Basis LimbToward(const Basis& parentWorld, Vec3 worldDir);  // rotación local con el eje right apuntando a worldDir
float ApproachAim(float current, bool aiming, float dt);    // 0..1, tarda 0,15 s en cada sentido
void ApplyArmAim(uintptr_t ped, Vec3 worldDir, float amount, bool left, bool right);
```
En estos modelos el eje `right` de cada hueso va a lo largo del brazo (el siguiente hueso está en `x`).

- [ ] **Step 1: tests que fallan**
  - `LimbPointsAtTarget`: con padre identidad y con padre girado 90°, `parent * local.right` ≈ dirección (eps 1e-4), para adelante, arriba y atrás.
  - `LimbBasisIsOrthonormal`: los tres ejes unitarios y perpendiculares, también con la dirección paralela al `up` del padre.
  - `AimEasesInAndOut`: de 0 a 1 en 0,15 s y vuelta; nunca sale de [0,1], ni con `dt=2`.
- [ ] **Step 2:** `make test`. Esperado: no compila.
- [ ] **Step 3:** implementar. En `HookPreRender`, después de la inclinación: mezclar la rotación de `supperarm*` con `LimbToward` según `amount`, enderezar `slowerarm*` y actualizar los frames. Ametralladora: dos brazos. Solo misil: el derecho.
- [ ] **Step 4:** `make test && make asi && make install`. Esperado: PASS y sin avisos.
- [ ] **Step 5 (manual, usuario):** capturas disparando a pie, flotando y a velocidad máxima. Los brazos apuntan a la mira sin deformarse ni temblar, y vuelven a su sitio al soltar. **Si no queda bien tras dos ajustes:** quitar `ApplyArmAim` y usar `WEAPON_AK_body` congelada al apuntar.
- [ ] **Step 6:** commit `feat: brazos extendidos al disparar`.

### Task 6: README y cierre

**Files:** Modify `README.md`.

- [ ] **Step 1:** actualizar el README: códigos, controles de disparo, tabla `[Armor]`, y sección **Skin** con crédito a JURA, el enlace <https://www.gtainside.com/gta3/skins/79319-iron-man-gta-iii>, que no se incluye en el repo, y dónde copiar cada archivo. Corregir que el vuelo ahora requiere el truco.
- [ ] **Step 2:** comprobar que no entró la skin: `git ls-files | grep -iE '\.(dff|bmp|txd|rar)$'`. Esperado: sin resultados.
- [ ] **Step 3:** `make test && make asi`. Esperado: PASS y sin avisos.
- [ ] **Step 4:** commit `docs: README del modo armadura`.
