# Capturas de Galaga 3D final

Imágenes del ejecutable con las naves Flecha, Delta y Doble Motor. Se conservan las mismas mallas del 2D; las skins cambian su aspecto. La colección incluye nueve skins.

Las capturas se obtienen del render OpenGL real. Algunas usan estados preparados para mostrar una opción o un efecto; otras pertenecen al recorrido de un piloto automático. No se presentan como una partida humana.

## Menú, naves y skins

![Menú de selección de nave](01-final-menu.png)

| Vista | Capturas |
| --- | --- |
| Hangar con el aspecto original | [Hangar](04-hangar-original.png) |
| Ejemplos de skins | [Ion Cian](05-skin-1.png) · [Amatista](05-skin-4.png) · [Supernova](05-skin-8.png) |
| Geometría de las naves | [Vista frontal](32-original-geometry.png) · [Vista girada](33-original-geometry-side.png) |

El catálogo utiliza un perfil preparado con las nueve skins desbloqueadas para poder compararlas. La galería de geometría también es un estado preparado; muestra el volumen de los modelos desde distintos ángulos.

## Slots y equipamiento de una skin

Esta secuencia parte de los 120 créditos iniciales del perfil. El giro descuenta su coste y revela el premio; después se puede equipar una skin disponible desde el hangar.

![Resultado del giro de slots](09-slots-result.png)

[Antes del giro](07-slots-ready.png) · [Rodillos en movimiento](08-slots-spinning.png) · [Resultado](09-slots-result.png). La [skin equipada](11-hangar-equipped.png) se muestra después con el perfil de catálogo preparado.

## Vida y regeneración

Estas dos imágenes usan un estado preparado con 35 puntos de vida para que se aprecien la barra, la espera tras recibir daño y la recuperación posterior. Sirven para inspeccionar el HUD y la regeneración.

[Vida dañada](12-health-damaged.png) · [Vida regenerándose](13-health-regenerating.png)

## Mejoras y progresión

El piloto automático completa doce sectores, incluidos tres jefes, utilizando los controles normales de vuelo y disparo. Las ofertas de mejora se eligen mediante los mensajes de teclado de la ventana; no se eliminan enemigos ni se fuerza el avance de nivel para obtener ese recorrido.

![Elección de una mejora y tres ranuras de equipo](20-upgrade-2.png)

| Momento | Captura |
| --- | --- |
| Elección de mejoras | [Ofertas y ranuras](20-upgrade-2.png) |
| Sector 3 | [Recorrido automático](21-level-3.png) |
| Sector 8 | [Recorrido automático](21-level-8.png) |
| Sector 12 | [Recorrido automático](21-level-12.png) |

La derrota se comprueba en otra partida, dejando la nave sin mover ni disparar hasta agotar su vida: [derrota natural por inactividad](34-natural-defeat.png).

## Combate y formato de pantalla

Las dos vistas siguientes muestran el combate al empezar otra incursión y disparar con controles normales. Permiten comparar el HUD y su encuadre en 16:9 y 4:3, con las ranuras todavía vacías. Los módulos equipados se ven en la captura del sector 12.

![Combate con barra de vida y equipo](30-final-combat.png)

[Combate en 16:9](30-final-combat.png) · [Combate en 4:3](31-final-combat-4x3.png)

El [informe de verificación](render-report.txt) recoge las comprobaciones del render y del recorrido automático. Las imágenes se conservan sin retoques.
