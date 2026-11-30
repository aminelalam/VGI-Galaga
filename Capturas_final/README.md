# Capturas de Galaga 3D · Trabajo final

El verificador genera estas imágenes desde el render OpenGL del juego. Para el recorrido por sectores controla la nave con movimiento, disparo y selección de mejoras. En el hangar y las pruebas de equipo también prepara estados concretos para mostrar las pinturas y los límites de las ranuras.

## Portada y sonido

![Menú principal con Iniciar partida, Hangar, Ajustes y Salir](00-portada.png)

El rótulo de la portada se rasteriza a mayor tamaño para que conserve el contorno también al reducir la ventana. [Portada en un monitor 4:3](51-portada-4x3.png)

En **Ajustes** puedes bajar la música y seguir oyendo los disparos, o activar el silencio general. También puedes abrir este panel durante una pausa. [Ver los controles de sonido](00-ajustes-audio.png)

## Elección de nave y dificultad

![Las tres naves disponibles antes de despegar](01-final-menu.png)

Antes de despegar puedes alternar entre Normal y Difícil. En el primer sector del modo difícil salen 25 naves y pueden disparar dos a la vez si ambas te tienen a tiro. El indicador de amenaza comienza en 2 y sube a 3 tras derrotar al primer jefe. [Ver el modo difícil en vuelo](35-modo-dificil.png)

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

![Puntuación, nave y equipo durante el combate](30-final-combat.png)

El cuadrado tiene cuatro naves a lo ancho y cuatro en profundidad. En la vista oblicua se distinguen los cuatro puestos interiores. Al rodear el bloque, los blindados verdes que se veían al fondo quedan delante del jugador. Los colores permiten seguir la misma fila mientras cada nave gira en su puesto. [Vista oblicua](57-bloque-en-perspectiva.png) · [Frente](47-formacion-cuadrada.png) · [Flanco](54-bloque-lateral.png) · [Retaguardia](55-bloque-retaguardia.png)

Desde la retaguardia, a la altura de los enemigos, se superponen los cuatro cascos de cada columna. La chispa azul señala el blindado que recibe el primer tiro. Con otras semillas, los mismos dieciséis puestos forman una flecha o una escalera. [Impacto en la última fila](56-disparo-trasero.png) · [Flecha](44-formacion-cuna.png) · [Escalera](45-formacion-escalera.png)

| Mecánica | Qué observar en las dos capturas |
| --- | --- |
| Ataque en formación | [Se ilumina la fila que mira al jugador](36-aviso-vanguardia.png), [entra en picado en columna](37-picados-en-fila.png) y [regresa en columna](50-regreso-batallon.png). |
| Salidas por los lados | En la misma partida, primero sale la columna del [flanco derecho](48-flanco-derecho.png) y después la del [izquierdo](49-flanco-izquierdo.png). |
| Corredor de meteoritos | [El primer hueco deja margen a ambos lados de la nave](38-paso-inicial.png). En una pared posterior, [el hueco cambia de posición y se estrecha](39-paso-estrecho.png). |
| Órbita alrededor del jefe | [Vista frontal al comenzar el combate](41-jefe-frontal.png). Tras arrastrar con el ratón, [la cámara muestra al jefe desde un lateral](42-jefe-lateral.png). |
| Ataques globales | [El cinturón ámbar](43-jefe-ataque-global.png) deja libres las latitudes altas. [La onda violeta de los polos](46-jefe-descarga-polar.png) deja paso cerca del ecuador. |
| Visor a la distancia de la nave | [En el ecuador, el pulso resta 22 puntos de vida](52-onda-contacto.png). [Por encima de la franja, la nave conserva los 100](53-onda-paso-seguro.png). |

El piloto automático atraviesa el [tramo de asteroides del sector 3](21-level-3.png) y combate con los jefes de los [sectores 8](21-level-8.png) y [12](21-level-12.png). Otra partida empieza con la nave inmóvil para comprobar la [pantalla de derrota](34-natural-defeat.png). El HUD también se comprueba en [formato 4:3](31-final-combat-4x3.png).

Para ver la regeneración se parte de una nave con 35 puntos de vida. La [primera captura](12-health-damaged.png) muestra la espera tras el impacto. La [segunda](13-health-regenerating.png) muestra la vida recuperándose después de cinco segundos.

## Sorteo de pinturas

La secuencia empieza con los 120 créditos iniciales. Puedes ver la pantalla [antes del giro](07-slots-ready.png), [con los rodillos en marcha](08-slots-spinning.png) y [cuando aparece el premio](09-slots-result.png).

El [informe de ejecución](render-report.txt) recoge el origen de cada captura, la resolución y las comprobaciones efectuadas.
