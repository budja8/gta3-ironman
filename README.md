# IronmanFlight — vuelo tipo Iron Man para GTA III

Plugin `.asi` que deja volar al jugador como una armadura de Iron Man. A pie el juego no cambia;
manteniendo **saltar** se despega.

## Requisitos

- **GTA III versión 1.0** (`gta3.exe` de 2.383.872 bytes). Otras versiones no están soportadas:
  el mod lo detecta y se desactiva solo.
- **Ultimate ASI Loader** (`dinput8.dll` en la carpeta del juego).

## Instalación

Copia `IronmanFlight.asi` y `IronmanFlight.ini` a la carpeta `scripts/` del juego
(o a la carpeta raíz, si tu ASI Loader carga desde ahí).

## Controles (solo teclado y ratón)

| Acción | Control |
|---|---|
| Despegar | Mantener **Shift** (saltar) ~0,4 s |
| Subir | **Shift** |
| Bajar | **Ctrl izquierdo** (configurable) |
| Potencia / velocidad | **Rueda del ratón** (0 = flotar quieto) |
| Dirección | Hacia donde mira la **cámara** |
| Aterrizar | Bajar hasta tocar el suelo |

En vuelo la rueda no cambia de arma y Ctrl no dispara (el clic izquierdo sí).
El jugador no recibe daño mientras vuela ni durante 1 s después de aterrizar, **salvo el del propio
aterrizaje**: tocar el suelo por encima de `SafeLandingSpeed` hace daño proporcional a la velocidad
(a velocidad máxima, 100 de daño). Para aterrizar sin daño, frena con la rueda y baja con Ctrl.
Sobre el agua el vuelo no baja más allá de `WaterMargin` metros.
El vuelo se cancela al subir a un vehículo, morir, ser arrestado o empezar una cinemática.

**Aviso:** si empieza una cinemática mientras vuelas, al volver al juego puedes caer y recibir daño
(incluso morir si estabas muy alto). Además, si tienes *saltar* asignado a Espacio, mantenerlo para
despegar puede saltarse la cinemática.

## Ajustes (`IronmanFlight.ini`, sección `[Flight]`)

| Clave | Por defecto | Qué hace |
|---|---|---|
| `Enabled` | 1 | 0 desactiva el mod |
| `TakeoffHoldTime` | 0.4 | Segundos manteniendo saltar para despegar |
| `PowerSteps` | 10 | Pasos de rueda entre flotar y potencia máxima |
| `MaxSpeed` | 80.0 | Velocidad máxima (m/s) |
| `VerticalSpeed` | 8.0 | Velocidad de subida/bajada (m/s) |
| `Acceleration` | 4.0 | Rapidez para alcanzar la velocidad deseada |
| `MaxTiltDeg` | 80.0 | Inclinación del cuerpo a velocidad máxima (grados) |
| `TiltRate` | 4.0 | Rapidez de la inclinación |
| `DiveThreshold` | 0.6 | Fracción de `MaxSpeed` a partir de la cual se usa la pose de picado |
| `MinFlightTime` | 0.5 | Segundos mínimos en el aire antes de poder aterrizar |
| `LandingGraceTime` | 1.0 | Segundos de invulnerabilidad tras aterrizar |
| `DescendKey` | 0xA2 | Tecla de bajar (código virtual de Windows; 0xA2 = Ctrl izq.) |
| `WaterMargin` | 2.0 | Altura mínima sobre el agua (m) |
| `Log` | 1 | Escribe `IronmanFlight.log` |
| `DiveAnimTime` | 0.15 | Fotograma (s) congelado de la animación de picado `EV_dive` |
| `SafeLandingSpeed` | 15.0 | Velocidad (m/s) por debajo de la cual aterrizar no hace daño |
| `LandingDamageAtMax` | 100.0 | Daño al aterrizar a `MaxSpeed` (0 = nunca) |
| `GlideAnimSpeed` | 0.0 | Velocidad de la animación `FALL_glide` al flotar (0 = congelada) |

## Compilar (Linux)

Requiere `g++` y `mingw-w64-gcc`.

```sh
make test      # tests de la lógica de vuelo
make asi       # build/IronmanFlight.asi
make install   # copia a GAME_DIR/scripts (ver Makefile)
```
