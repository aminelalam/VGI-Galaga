# Capturas de la segunda demo

El verificador genera estas imágenes desde el render OpenGL del juego. Para el recorrido por sectores controla la nave con movimiento, disparo y selección de mejoras. En el hangar y las pruebas de equipo también prepara estados concretos para mostrar las pinturas y los límites de las ranuras.

## Elección de nave

![Las tres naves disponibles antes de despegar](01-final-menu.png)

En el [hangar](04-hangar-original.png) puedes ver la nave elegida y cambiarle la pintura. El verificador abre las nueve pinturas para comparar el resultado. En la galería aparecen [Ion Cian](05-skin-1.png), [Amatista](05-skin-4.png), [Supernova](05-skin-8.png) y [la pintura equipada](11-hangar-equipped.png). Las [mallas de frente](32-original-geometry.png) y [en ángulo](33-original-geometry-side.png) muestran la forma de las naves con su geometría original.

## Mejoras y ranuras

![Una mejora entre sectores con el equipo actual debajo](20-upgrade-2.png)

Cada una de estas tres capturas parte de una nave con todas las ranuras ocupadas.

| Estado del equipo | Lo que ve el jugador |
| --- | --- |
| Un módulo está al máximo | [Dos mejoras disponibles](22-two-equipped-offers.png) |
| Queda por mejorar el escudo | [Una sola carta, que sube el escudo en su ranura](23-last-shield-upgrade.png) |
| Los tres módulos están al máximo | [Recompensa de créditos y botón para continuar](24-maxed-equipment.png) |

## Combate, esquiva y jefe

![El HUD en un combate de la demo](30-final-combat.png)

El piloto automático atraviesa el [tramo de asteroides del sector 3](21-level-3.png) y combate con los jefes de los [sectores 8](21-level-8.png) y [12](21-level-12.png). Otra partida empieza con la nave inmóvil para comprobar la [pantalla de derrota](34-natural-defeat.png). El HUD también se comprueba en [formato 4:3](31-final-combat-4x3.png).

Para ver la regeneración se parte de una nave con 35 puntos de vida. La [primera captura](12-health-damaged.png) muestra la espera tras el impacto. La [segunda](13-health-regenerating.png) muestra la vida recuperándose después de cinco segundos.

## Sorteo de pinturas

La secuencia empieza con los 120 créditos iniciales. Puedes ver la pantalla [antes del giro](07-slots-ready.png), [con los rodillos en marcha](08-slots-spinning.png) y [cuando aparece el premio](09-slots-result.png).

El [informe de ejecución](render-report.txt) recoge el origen de cada captura, la resolución y las comprobaciones efectuadas.
