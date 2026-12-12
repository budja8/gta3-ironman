# Modo armadura: truco, skin y disparos — Diseño

Fecha: 2026-12-11. Amplía `2026-12-09-vuelo-ironman-design.md`.

## Intención

Que se sienta como **llevar la armadura puesta**: escribes `ironman`, cambias de aspecto y obtienes
vuelo, ametralladora y misiles, a pie y en el aire. Sin el truco, GTA III queda intacto. Es para el
video sobre la evolución de los mods de Iron Man y para publicarlo después.

## Objetivos

**Truco (decidido con el usuario)**
- `ironman` pone la armadura; escribirlo otra vez la quita.
- `mark42` y `patriot` hacen lo mismo con su skin (propuesta aceptada). Con una armadura puesta,
  el código de otra cambia de skin sin quitarla; repetir el código de la actual la quita.
- Sin armadura no hay vuelo ni disparos. **Cambia lo anterior**, donde el vuelo estaba siempre activo.
- Al cargar partida se conserva la armadura. Al cerrar el juego, no.

**Skin**
- Cambia modelo y textura en vivo, sin reemplazar archivos del juego. Al quitarla vuelve la ropa
  que llevaba el jugador. Probado en el juego (rama `spike/skin`): 16/16 partes, coche y carga de
  partida incluidos.
- Si faltan archivos de la skin: los poderes se activan igual con el aspecto normal y se anota en el log.
- En cinemáticas sale el personaje normal.

**Ametralladora: clic izquierdo mantenido**
- Extiende los dos brazos y dispara alternando izquierda y derecha, con fogonazo, sonido y estela.
- Daño de la M16. Alcance propio, mayor que los 75 m originales.

**Misil: clic derecho**
- Sale del antebrazo derecho, uno por segundo. Explota como el cohete del juego.
- Su velocidad se suma a la del jugador: el cohete original va a 62,5 m/s y el vuelo a 80, así que
  sin esto el jugador alcanzaría sus propios misiles.

**Comunes a los disparos**
- Munición infinita. Van al punto que marca la mira, a pie y volando.
- Mira: punto pequeño, algo por encima del personaje. Solo visible con la armadura y fuera de
  coches, menús y cinemáticas.
- A pie, el cuerpo gira hacia donde se dispara y se puede caminar mientras.
- Las explosiones propias no dañan al jugador mientras lleva la armadura. El resto del daño a pie es normal.
- Herir gente o dañar coches da nivel de búsqueda, como con un arma normal.
- En un coche no hay disparos de armadura.
- Las armas normales no se pueden usar con la armadura; inventario y munición quedan iguales al quitarla.

## No-objetivos

Mando; efectos y sonido de propulsores; misiles teledirigidos; sobrecalentamiento; armadura en
cinemáticas; elegir skin desde un menú.

## Anti-objetivos

- Que cambie algo del juego sin el truco, incluidos inventario, munición y ropa.
- Que un misil mate al que lo dispara, o explote en su propia mano.
- Disparos que no van adonde marca la mira.
- Que se rompa el vuelo ya aprobado.
- Cuelgues al poner o quitar la armadura, cargar partida o cambiar de ropa.

## Restricciones

- Las de la primera versión: exe 1.0, `.asi` de 32 bits, mingw, convivir con los mods instalados.
- **La skin no se incluye en el repositorio.** El paquete es de otro autor (firma "JURA") y no trae
  permiso de redistribución. El README da crédito y enlaza
  <https://www.gtainside.com/gta3/skins/79319-iron-man-gta-iii>, con los pasos de instalación:
  `player.dff` en `scripts/IronmanFlight/` y los tres `.bmp` en `skins/`.

## Enfoques considerados

**Skin**
1. **Cambio en vivo — ELEGIDO.** Se intercambia la malla de cada parte del cuerpo, emparejada por
   nombre de hueso. Conserva esqueleto y animaciones, y es reversible.
2. Reemplazo con modloader: fácil, pero la armadura estaría siempre puesta.

**Disparos**
1. **Funciones internas del juego con puntería propia — ELEGIDO.** Igual a pie que volando y sin
   tocar el inventario. Coste: programar mira y brazos.
2. M16 y lanzacohetes invisibles: heredan alcance corto y animaciones de arma, y en vuelo
   probablemente fallan.

## Lo que se sabe del juego (1.0, comprobado en el ejecutable)

| Qué | Dónde |
|---|---|
| Teclas de trucos, la última primero | `0x885B90` |
| Cargar clump / recorrer partes / cambiar malla | `0x4767C0` / `0x59EDD0` / `0x59EFA0` |
| `CPlayerInfo::SetPlayerSkin` | `0x4A16D0` |
| `CWorld::ProcessLineOfSight` | `0x4AF970` |
| `CWeapon::DoBulletImpact`: estela, daño y reacción, con autor | `0x55F950` |
| `CProjectileInfo::AddProjectile`: el cohete (tipo 8) sale según la matriz del que dispara | `0x55B030` |
| Modelo `missile` = 179; hay que pedirlo antes | `default.ide` |

- Para las balas se usa `DoBulletImpact` y no `FireOneInstantHitRound` (`0x563B00`), porque esta
  última no recibe quién dispara.
- El cohete sigue otra ruta si el jugador tiene un objetivo fijado (`CPed+0x30C`): hay que evitarla.

## A criterio del constructor

- Cadencia, alcance, velocidad del misil, posición y tamaño de la mira: valores en el `.ini`.
- Cómo levantar los brazos. Es **lo más incierto**: si no queda bien al superponerlo a las
  animaciones, usar una pose de disparo existente de `ped.ifp`.
- Casos límite: cambio de ropa por misión con la armadura puesta (se reaplica), muerte o arresto
  (se conserva), quitarla en pleno vuelo (el vuelo se cancela y el jugador cae; recibe un segundo
  de gracia, no inmunidad hasta el suelo).
