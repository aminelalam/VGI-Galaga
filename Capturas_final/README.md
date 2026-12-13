# Capturas de Galaga 3D · Trabajo final

El verificador genera estas imágenes desde el render OpenGL del juego. Para el recorrido por sectores controla la nave con movimiento, disparo y selección de mejoras. En el hangar y las pruebas de equipo también prepara estados concretos para mostrar las pinturas y los límites de las ranuras.

## Portada y sonido

![Menú principal con Iniciar partida, Hangar, Ajustes y Salir](00-portada.png)

El rótulo de la portada se rasteriza a mayor tamaño para que conserve el contorno también al reducir la ventana. [Portada en un monitor 4:3](51-portada-4x3.png)

En **Ajustes** puedes bajar la música y seguir oyendo los disparos, o activar el silencio general. También puedes abrir este panel durante una pausa. [Ver los controles de sonido](00-ajustes-audio.png)

## Elección de nave y dificultad

![Las tres naves disponibles antes de despegar](01-final-menu.png)

La pirámide más grande de la demo reúne 52 enemigos en tres alturas. [Ver la pirámide en Difícil](62-piramide-dificil.png)

Antes de despegar puedes alternar entre Normal y Difícil. En Difícil empiezas con 36, 44 o 52 enemigos según la figura y pueden disparar dos por salva si tienen línea de tiro. El indicador de amenaza comienza en 2 y sube a 3 tras derrotar al primer jefe. [Ver el modo difícil en vuelo](35-modo-dificil.png)

En el [sector 5 de Normal](70-ritmo-segunda-vuelta.png) comienza la segunda vuelta. El aviso indica que las naves se mueven un 19 % más rápido que en el sector 1 y que disparan una salva cada 1,9 s.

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

El cuadrado de Normal tiene cinco naves a lo ancho y cinco en profundidad. En la vista oblicua se distinguen los nueve puestos interiores. Al rodearlo, los blindados que estaban al fondo quedan delante del jugador. [Vista oblicua](57-bloque-en-perspectiva.png) · [Frente](47-formacion-cuadrada.png) · [Flanco](54-bloque-lateral.png) · [Retaguardia](55-bloque-retaguardia.png)

La [primera fila del prisma](71-prisma-primera-fila.png) corresponde al primer aviso del sector 1 con la semilla 2. A radio 30 y con la órbita ya frenada, la cámara abarca la salida hasta G y el paso por la posición del piloto. La diapositiva 4 añade las curvas sobre esta imagen.

En el prisma se ven dos marcos cuadrados unidos por sus cuatro esquinas. En la pirámide, las naves de las alturas superiores se acercan al centro. La captura invertida muestra la misma pirámide tras cruzar un polo. [Prisma de 36 naves](60-prisma.png) · [Pirámide de 34 naves](61-piramide.png) · [Vuelo invertido](58-vuelo-invertido.png)

La mira amarilla está sobre un blindado fuera del centro. Para repetir el tiro, rodea la formación con las flechas o con Mayús + WASD, apunta con el ratón al casco y haz clic izquierdo. La segunda imagen muestra el impacto. [Antes del disparo](59-mira-raton.png) · [Impacto desde la retaguardia](56-disparo-trasero.png)

Después de las tres primeras formaciones vuelven la flecha y la escalera. Aquí se muestran en los sectores 6 y 9 de una misma semilla. [Flecha](44-formacion-cuna.png) · [Escalera](45-formacion-escalera.png)

| Mecánica | Qué observar en las dos capturas |
| --- | --- |
| Ataque en formación | [Se ilumina la fila que mira al jugador](36-aviso-vanguardia.png), [entra en picado en columna](37-picados-en-fila.png) y [regresa en columna](50-regreso-batallon.png). |
| Salidas por los lados | En la misma partida, primero sale la columna del [flanco derecho](48-flanco-derecho.png) y después la del [izquierdo](49-flanco-izquierdo.png). |
| Vuelo de combate | [Chorro lateral al empujar hacia la derecha](64-propulsor-lateral.png) y [vista de cabina con radar y mira sobre un enemigo](65-cabina-radar.png). |
| Propulsores desde la cabina | [Panel izquierdo al acelerar hacia la derecha](66-cabina-empuje.png) y [panel derecho al frenar esa misma deriva](67-cabina-frenada.png). |
| Contactos fuera de campo | [El indicador señala la dirección de un atacante que sale del encuadre](63-aviso-fuera-de-campo.png). Un doble ángulo indica retaguardia. |
| Corredor de meteoritos | [El primer hueco deja margen a ambos lados de la nave](38-paso-inicial.png). En una pared posterior, [el hueco cambia de posición y se estrecha](39-paso-estrecho.png). |
| Órbita alrededor del jefe | Empieza frente al jefe y gira con el teclado hasta verlo de lado. [Vista frontal](41-jefe-frontal.png) · [Vista lateral](42-jefe-lateral.png) |
| Ataques globales | [El cinturón ámbar](43-jefe-ataque-global.png) deja libres las latitudes altas. [La onda violeta de los polos](46-jefe-descarga-polar.png) deja paso cerca del ecuador. |
| Barra de latitud de la onda | [En el ecuador, el pulso resta 22 puntos de vida](52-onda-contacto.png). [Por encima de la franja, la nave conserva los 100](53-onda-paso-seguro.png). |

El piloto automático atraviesa el [tramo de asteroides del sector 3](21-level-3.png) y combate con los jefes de los [sectores 8](21-level-8.png) y [12](21-level-12.png). Otra partida empieza con la nave inmóvil para comprobar la [pantalla de derrota](34-natural-defeat.png). El HUD también se comprueba en [formato 4:3](31-final-combat-4x3.png).

Para ver la regeneración se parte de una nave con 35 puntos de vida. La [primera captura](12-health-damaged.png) muestra la espera tras el impacto. La [segunda](13-health-regenerating.png) muestra la vida recuperándose después de cinco segundos.

## Cómo avisa el jefe

La cámara se mantiene fija. Compara las alas [al empezar el aviso](68-alas-reposo.png) y [tras 1,50 segundos de carga](69-alas-carga.png). El centro del casco permanece en su sitio mientras suben las dos alas. Cuando se expande la onda, vuelven a bajar.

## Sorteo de pinturas

La secuencia empieza con los 120 créditos iniciales. Puedes ver la pantalla [antes del giro](07-slots-ready.png), [con los rodillos en marcha](08-slots-spinning.png) y [cuando aparece el premio](09-slots-result.png).

El [informe de ejecución](render-report.txt) recoge el origen de cada captura, la resolución y las comprobaciones efectuadas.
