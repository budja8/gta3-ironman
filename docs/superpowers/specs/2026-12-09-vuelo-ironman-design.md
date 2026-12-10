# Mod de vuelo tipo Iron Man para GTA III — Diseño

Fecha: 2026-12-09

## Intención y porqué

Un mod que convierte al jugador de GTA III en una "armadura" capaz de volar, al estilo Iron Man.
Es para un video del canal sobre **la evolución de los mods de Iron Man**: tiene que verse bien en
cámara (pasadas rápidas, picados, flotar frente a edificios) y ser un mod "de verdad" sobre el juego
original, instalable copiando archivos.

## Objetivos

- En tierra el personaje camina, corre y salta exactamente como en el juego normal.
- **Despegue:** mantener pulsada la tecla de **saltar** (Shift izq. por defecto en GTA III PC — verificar)
  durante ~0,4 s. Una pulsación corta sigue siendo un salto normal.
- **En vuelo:**
  - **Rueda del ratón = potencia/velocidad (acelerador).** Cada paso de rueda sube/baja la potencia en
    escalones; potencia 0 = flotar quieto (hover). La potencia se mantiene hasta que se cambie.
  - **Shift = subir, Ctrl = bajar** (velocidad vertical constante mientras se mantienen).
  - **Dirección horizontal = hacia donde mira la cámara** (yaw de la cámara). No hace falta pulsar W.
  - El personaje gira para encarar la dirección de vuelo.
- **Pose/animación** (solo animaciones existentes de `anim/ped.ifp`):
  - Flotando: `FALL_glide` (o `JUMP_glide` si se ve mejor), congelada/en bucle, cuerpo vertical.
  - Al ganar velocidad: el **modelo entero se inclina hacia delante** de forma progresiva según la
    velocidad, hasta casi horizontal a velocidad máxima, pasando a `EV_dive` a velocidad alta.
  - Transiciones suaves (interpolar inclinación; blend de animaciones).
- **Aterrizaje:** al bajar y tocar suelo, el vuelo termina y se vuelve a caminar automáticamente,
  **sin daño por caída** y sin animación de caída/derrumbe.
- **Choques:** chocar contra edificios/objetos en vuelo detiene el movimiento en esa dirección,
  sin muerte ni daño.
- Mientras se vuela, **Ctrl no dispara** (se reserva para bajar). El clic izquierdo sigue siendo disparar
  si el juego lo permite en ese estado (deseable, no obligatorio).

## No-objetivos (por ahora)

- Mandos/gamepad (solo teclado y ratón).
- Repulsores/armas propias, sonido de propulsores, partículas/fuego en manos y pies.
- Animación hecha a mano en Blender (posible "evolución" futura: reemplazar una entrada de `ped.ifp`).
- Modelo/skin de armadura.
- Compatibilidad con otras versiones del exe (1.1, Steam) o con re3.

## Anti-objetivos (fallaría aunque "funcione")

- Que el juego normal a pie cambie de alguna forma (saltos cortos rotos, Ctrl sin disparar en tierra).
- Que el jugador muera o se derrumbe al aterrizar o al chocar.
- Que el personaje se vea "deslizando" rígido sin pose de vuelo, o tiemble/parpadee entre animaciones.
- Cuelgues del juego o que requiera pasos de instalación raros.

## Restricciones

- Objetivo: **`gta3.exe` versión 1.0** (el de `Ironman/`, 2.383.872 bytes, 22-may-2002), con SilentPatchIII.
- Entrega: un **plugin `.asi`** cargado por **Ultimate ASI Loader** (`dinput8.dll`, ya instalado en `Ironman/`).
- **Entorno de pruebas y del video:** `Ironman/` con SilentPatchIII (una sola copia; el usuario elimina
  la versión vieja), CLEO, CheatMenuIII, modloader, WidescreenFix, LimitAdjuster, WindowedMode,
  IIILodLights y wrapper d3d9. **ClassicAxisIII se eliminó** (decisión del usuario): la cámara y el
  control a pie son los originales del juego. El mod debe convivir con el resto de este conjunto.
- Desarrollo en **Linux (CachyOS)**; el juego se ejecuta con Wine/Proton. Compilación cruzada con
  **mingw-w64 i686** (32 bits). Sin MSVC disponible.
- C++. Se puede usar plugin-sdk (DK22Pac) si compila con mingw; si no, direcciones 1.0 escritas a mano
  (referencia: re3 y plugin-sdk para nombres/direcciones de `CPed`, `CPad`, `CCamera`, `CAnimManager`).
- Entrada: preferir el estado del juego (`CPad`: estado de rueda del ratón del frame, salto) sobre
  leer el teclado de Windows directamente, para respetar la configuración de controles del usuario.
  Ctrl/descenso puede leerse como tecla cruda si no existe acción equivalente.

## Enfoques considerados

1. **Plugin `.asi` sobre el exe 1.0 — ELEGIDO.** Mod auténtico del juego original (encaja con el video),
   instalable copiando archivos, y puede leer la rueda, inclinar la matriz del ped, congelar animaciones
   y anular el estado de caída. Coste: depuración más difícil (direcciones de memoria, Wine).
2. **Modificar re3.** Lo más cómodo (código con nombres, nativo en Linux), pero ya no es un mod del
   juego original, re3 tiene problemas legales (DMCA) y otros no podrían probarlo fácilmente.
   Queda solo como posible banco de pruebas para entender el código del juego.
3. **Script CLEO.** Descartado: CLEO de GTA III no lee la rueda del ratón ni puede inclinar al ped.

## Decisiones tomadas con el usuario

- `.asi` sobre exe 1.0.
- Mantener saltar para despegar; rueda = velocidad; Shift sube; Ctrl baja.
- Dirección por cámara; poses existentes + inclinación; aterrizaje automático sin daño;
  choques sin muerte; fuera de alcance lo listado en no-objetivos.

## Decisiones tomadas por Claude tras la revisión (corregibles)

- **Siempre activo**, con interruptor `Enabled=1` en el `.ini` para desactivarlo sin borrar el `.asi`.
  En GTA III mantener saltar no hace nada, así que despegar sin querer es poco probable.
  El despegue ocurre en mitad del salto: si Shift sigue pulsado ~0,4 s después de iniciar el salto, se pasa a vuelo.
- **Shift mantenido tras despegar pasa directamente a "subir"**, sin tener que soltarlo.
- **Rueda:** en tierra sigue cambiando de arma como siempre. En vuelo controla la potencia, y el cambio
  de arma por rueda se bloquea. La potencia empieza en 0 (flotar) cada vez que se despega.
- **Tecla de bajar:** la tecla se configura en el `.ini` y por defecto es Ctrl izq. Mientras se vuela se bloquea la acción
  de disparo asociada a esa tecla. Despegue y subida usan la acción "saltar" de `CPad`, que respeta lo que el usuario haya configurado.

## A criterio del constructor

- Valores concretos: tiempo de mantener para despegar (~0,4 s orientativo), nº de escalones de potencia,
  velocidad máxima, velocidad vertical, ángulo máximo de inclinación, umbral para cambiar a `EV_dive`.
  Ajustar a ojo para que se vea bien en video; dejarlos en un `.ini` junto al `.asi` facilita afinarlos.
- Cómo anular la gravedad/estado de caída (p. ej. estado del ped, `bAffectedByGravity`, reescribir
  velocidad cada frame) y cómo detectar suelo/choques (colisión del juego vs. raycast).
- Cómo evitar que el juego reinicie la animación cada frame o fuerce `FALL_fall`.
- Comportamiento en casos límite: entrar en agua (GTA III mata al tocar agua), entrar/salir de vehículos,
  cutscenes/misiones, muerte o arresto en vuelo — elegir lo más sensato (p. ej. cancelar vuelo).
