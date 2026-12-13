# IronmanFlight — modo Iron Man para GTA III

![Iron Man volando sobre la bahía de Portland](docs/img/vuelo.jpg)

Plugin `.asi` que convierte al jugador en Iron Man. Escribe **`ironman`** durante la partida y
te pones la armadura: vuelas, disparas con las palmas y lanzas misiles desde el antebrazo, a pie y
en el aire. Escríbelo otra vez para quitártela. Sin la armadura, el juego no cambia.

![Despegue desde un callejón hasta volar sobre la ciudad](docs/img/despegue.gif)

| Propulsores | Ametralladora |
|---|---|
| ![Flotando sobre la autopista con las llamas en botas y palmas](docs/img/propulsores.jpg) | ![Disparando con las dos palmas mientras explota un camión](docs/img/ametralladora.jpg) |
| **Misiles** | **Rayo del pecho** |
| ![Apuntando con el antebrazo a un coche de policía](docs/img/misil.jpg) | ![Disparando el rayo del pecho en vuelo, de noche](docs/img/rayo.jpg) |

## Requisitos

- **GTA III versión 1.0** (`gta3.exe` de 2.383.872 bytes). Otras versiones no están soportadas:
  el mod lo detecta y se desactiva solo.
- **Ultimate ASI Loader** (`dinput8.dll` en la carpeta del juego).

## Instalación

1. Descarga el `.zip` de [Releases](https://github.com/budja8/gta3-ironman/releases) y copia su
   carpeta `scripts/` dentro de la carpeta del juego. Si tu ASI Loader carga desde la carpeta raíz,
   copia ahí los archivos.
2. Descarga la skin como se explica abajo. Sin ella los poderes funcionan igual, pero con el
   aspecto normal del personaje.

### La skin de la armadura

El modelo y las texturas son obra de **JURA** y **no se incluyen en este repositorio**.
Descárgalos de la página del autor:

**<https://www.gtainside.com/gta3/skins/79319-iron-man-gta-iii>**

Copia los archivos así. **No** hace falta seguir las instrucciones originales ni modificar
`gta3.img`: este mod carga el modelo por su cuenta.

| Archivo del paquete | Dónde copiarlo |
|---|---|
| `player.dff` | `scripts/IronmanFlight/player.dff` (crea la carpeta junto al `.asi`) |
| `skin/ironman.bmp`, `skin/mark42.bmp`, `skin/patriot.bmp` | `skins/` |

`playerh.dff` no se usa.

## Códigos

Se escriben durante la partida, como cualquier truco.

| Código | Armadura |
|---|---|
| `ironman` | Iron Man |
| `mark42` | Mark 42 |
| `patriot` | Iron Patriot |

Repetir el código de la armadura puesta la quita; escribir otro cambia de skin. Al ponértela se
guarda el arma que llevabas y al quitártela la recuperas con la misma munición. La armadura se
conserva al cargar partida o morir, pero no al cerrar el juego. Si te la quitas volando, te caes.
En las cinemáticas aparece el personaje normal.

## Controles (solo teclado y ratón)

| Acción | Control |
|---|---|
| Despegar | Mantener la tecla de **saltar** ~0,4 s; si la sigues manteniendo, sigues subiendo |
| Subir | **E** (configurable) |
| Bajar | **Q** (configurable) |
| Potencia / velocidad | **Rueda del ratón** (0 = flotar quieto) |
| Dirección | Hacia donde mira la **cámara** |
| Aterrizar | Bajar hasta tocar el suelo |
| Ametralladora | Mantener **clic izquierdo** |
| Misil | **Clic derecho** (uno por segundo) |
| Rayo del pecho | Mantener **clic de la rueda**: carga 1 s y dispara hasta 3 s; recarga en 5 s |

Los disparos van al punto blanco de la pantalla y la munición es infinita. Tus propias explosiones
no te quitan vida mientras llevas la armadura; a pie, el resto del daño es el normal. Disparar a
gente y coches da estrellas, como con cualquier arma. Con la armadura no se usan las armas normales,
y dentro de un vehículo no hay disparos de armadura. Mientras carga o dispara el rayo no salen balas
ni misiles. Con la armadura puesta, ese clic deja de servir para mirar atrás, salvo en un vehículo;
la tecla de mirar atrás sigue funcionando.

El jugador no recibe daño mientras vuela ni durante 1 s después de aterrizar, **salvo el del propio
aterrizaje**: tocar el suelo por encima de `SafeLandingSpeed` hace daño proporcional a la velocidad
(a velocidad máxima, 100 de daño). Para aterrizar sin daño, frena con la rueda y baja con Q:
bajar solo con esa tecla nunca hace daño.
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
| `VerticalSpeed` | 20.0 | Velocidad de subida/bajada (m/s) |
| `Acceleration` | 4.0 | Rapidez para alcanzar la velocidad deseada |
| `MaxTiltDeg` | 80.0 | Inclinación del cuerpo a velocidad máxima (grados) |
| `TiltRate` | 4.0 | Rapidez de la inclinación |
| `DiveThreshold` | 0.6 | Fracción de `MaxSpeed` a partir de la cual se usa la pose de picado |
| `MinFlightTime` | 0.5 | Segundos mínimos en el aire antes de poder aterrizar |
| `LandingGraceTime` | 1.0 | Segundos de invulnerabilidad tras aterrizar |
| `AscendKey` | 0x45 | Tecla de subir (código virtual de Windows; 0x45 = E) |
| `DescendKey` | 0x51 | Tecla de bajar (0x51 = Q) |
| `WaterMargin` | 2.0 | Altura mínima sobre el agua (m) |
| `Log` | 1 | Escribe `IronmanFlight.log` |
| `DiveAnimTime` | 0.15 | Fotograma (s) congelado de la animación de picado `EV_dive` |
| `SafeLandingSpeed` | 15.0 | Velocidad (m/s) por debajo de la cual aterrizar no hace daño |
| `LandingDamageAtMax` | 100.0 | Daño al aterrizar a `MaxSpeed` (0 = nunca) |
| `GlideAnimSpeed` | 0.0 | Velocidad de la animación `FALL_glide` al flotar (0 = congelada) |

### Sección `[Armor]`

| Clave | Por defecto | Qué hace |
|---|---|---|
| `GunFireRate` | 12 | Balas por segundo |
| `GunRange` | 300 | Alcance de las balas (m) |
| `MissileCooldown` | 1.0 | Segundos entre misiles |
| `MissileSpeed` | 90 | Velocidad del misil (m/s); se suma a la del jugador |
| `MissileLife` | 3.0 | Segundos de vuelo antes de explotar solo |
| `Crosshair` | 1 | 0 oculta la mira |
| `CrosshairY` | 0.42 | Altura de la mira (0 = arriba, 1 = abajo) |
| `CrosshairSize` | 4 | Tamaño de la mira |
| `HandRaise` | 80 | Cuánto se levanta la mano con la ametralladora (0–90 grados) |
| `Thrusters` | 1 | 0 quita las llamas y la luz de botas y palmas |
| `ThrusterSmoke` | 1 | 0 quita la estela de humo |
| `BeamCharge` | 1.0 | Segundos de carga del rayo |
| `BeamDuration` | 3.0 | Segundos que dura el rayo |
| `BeamCooldown` | 5.0 | Segundos de recarga |
| `BeamDamage` | 1000 | Daño por segundo, además del de las balas (unos 500); un coche tiene 1000 de vida |
| `MissileHandDrop` | 60 | Cuánto baja la mano al lanzar un misil (0–90 grados) |

## Compilar (Linux)

Requiere `g++` y `mingw-w64-gcc`.

```sh
make test      # tests de la lógica de vuelo, armas y poses
make asi       # build/IronmanFlight.asi
make install   # copia a GAME_DIR/scripts (ver Makefile)
```

## Créditos

- Skin de la armadura (modelo y texturas): **JURA**, en
  [GTAinside](https://www.gtainside.com/gta3/skins/79319-iron-man-gta-iii).
- Direcciones y estructuras del juego: [plugin-sdk](https://github.com/DK22Pac/plugin-sdk).

## Licencia

Copyright (C) 2026 budja8. Código bajo la [GNU GPL v3](LICENSE), sin garantía: puedes usarlo,
modificarlo y compartirlo, pero si distribuyes el mod o una versión tuya debes mantener este aviso
de autoría y publicar el código fuente con la misma licencia.

La licencia cubre solo el código de este repositorio, no la skin de JURA ni los archivos del juego.

Mod de aficionado sin relación con Rockstar Games ni Marvel.
