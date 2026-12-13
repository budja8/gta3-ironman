# Propulsores y rayo del pecho — Diseño

Fecha: 2026-12-11. Amplía `2026-12-11-armadura-y-disparos-design.md`.

## Intención

Que se vea qué te impulsa al volar y que la armadura tenga un ataque especial. Es para el video
sobre la evolución de los mods de Iron Man: tiene que lucir en pantalla.

## Objetivos

**Propulsores (solo volando, con la armadura)**
- Llamas en botas y palmas, hacia atrás respecto al cuerpo. Flotando, cortas; crecen con la velocidad.
- Estela de humo al ir rápido. Al despegar, destello y polvo en el suelo.
- Luz sobre lo que haya cerca, que de noche se note.
- El brazo que dispara apaga su propulsor; al bajar, vuelve.
- Solo visual: no queman al jugador ni a nadie.

**Rayo del pecho (a pie y volando)**
- Se mantiene el **clic de la rueda**. El pecho brilla cada vez más durante 1 s; después sale un rayo
  continuo del reactor a la mira, de hasta 3 s mientras se mantenga.
- Soltar antes de la carga lo cancela, sin recarga. Si llegó a disparar, tarda 5 s en poder repetirse;
  mantener el botón no lo encadena: hay que soltar y volver a pulsar.
- Daña lo primero que toca: derriba gente y hace explotar un coche en torno a 1 s. Da nivel de
  búsqueda como cualquier arma. Alcance: el de la ametralladora.
- Mientras carga o dispara no salen balas ni misiles. A pie, el cuerpo gira hacia la mira.
- Se corta al quitarse la armadura, subir a un coche, morir o empezar una cinemática.
- Con la armadura, fuera de coches, ese clic deja de ser "mirar atrás". En coche y sin armadura, igual que siempre.

## No-objetivos

Sonido de vuelo; gráficos o texturas propios; medidor de carga en pantalla; atravesar varios
enemigos; daño de los propulsores; colores por armadura.

## Anti-objetivos

- Que parezca que el jugador se está quemando: las llamas salen de los propulsores, no lo envuelven.
- Que el efecto tape la mira o al personaje.
- Llamas o estelas pegadas al aterrizar, en pausa, en repeticiones o al cargar partida.
- Bajadas de FPS, o que el humo deje sin partículas al resto del juego.
- Que cambie el vuelo, la ametralladora o los misiles ya aprobados.

## Restricciones

Las anteriores. Además, **solo efectos que ya trae el juego**, elegido por el usuario.

## Enfoques considerados

1. Luz dibujada por el mod: chorros y rayo blanco-azulados, gruesos. Más trabajo y ajuste.
   Era la recomendación.
2. **Efectos del juego — ELEGIDO por el usuario.** Llamas naranjas de coche incendiado, humo, luces
   y estelas de bala. Más rápido; a cambio, el rayo es más fino y los colores son los del juego.

## Lo que se sabe del juego (1.0)

- Partículas con `AddParticle` (`0x50D140`): `FLAME` 10, `CARFLAME` 21 (0,75 s de vida), `SMOKE` 16,
  `PEDFOOT_DUST` 45, `HELI_DUST` 46. El radio de `FLAME` y `CARFLAME` es de 0,8 m: hay que pasarles un
  tamaño menor. Su vida es larga para 80 m/s, así que hay que darles la velocidad del jugador.
- Luces: `AddLight` (`0x510790`), ya usada. Brillos: `CCoronas::RegisterCorona` (`0x4FA080`), por id y
  con color; hay que registrarlos en cada frame.
- Estelas de bala: solo **16 a la vez** en todo el juego (`0x72B1B8`, 0x1C cada una), con grosor fijo
  y vida aleatoria. El rayo será un haz de varias juntas, renovadas para que no parpadee.
- El reactor está pintado en la malla `Storso`, en local `(0.14, +Y delantero, 0)`. La palma es el lado
  +Y de `SLhand`/`SRhand`. Botas: `Sfootl`/`Sfootr`.
- Daño: `DoBulletImpact` para el golpe, las chispas y la autoría; `CVehicle::InflictDamage`
  (`0x551950`: autor, arma, daño) para rematar vehículos.

## A criterio del constructor

- Cantidad, tamaño y vida de las partículas, **por segundo y no por frame**: el juego va a unos 180 FPS.
- Ajustes nuevos en el `.ini`: activar propulsores, humo, y carga, duración, recarga y daño del rayo.
- El brillo del pecho usa una corona del juego, para que la carga se note también de día.
- Tiempos y estados del rayo como regla pura con tests, igual que las otras armas.
- Las llamas se dibujan desde los huesos ya colocados por la pose y la inclinación de ese frame.
