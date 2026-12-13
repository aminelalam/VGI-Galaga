# Galaga 3D · Guía de estudio del grupo 03

[Guías de la defensa y enlaces al código](docs/defensa/README.md) · [ZIP del equipo](docs/defensa/Galaga3D-guias-del-equipo.zip?raw=true) · [Guion de cinco minutos](docs/defensa/01-Guion-ensayo.pdf)

Para preparar la defensa, abre esta guía desde la carpeta del código y la [solución de Visual Studio](Entrega_Amin_VGI/entornsGrafics/Galaga3D.sln). Selecciona `EntornVGI` y sigue el recorrido de tu apartado. La columna de la derecha recoge el encargo del acta 7 para el prototipo posterior a la demo. Las actas identifican responsables y participantes del grupo. La autoría individual de una función concreta requiere otra evidencia, como su historial de cambios.

| Persona | Responsabilidad en el Control 2 | Encargo del 26 de noviembre |
| --- | --- | --- |
| Amin El Alam Tizniti | Diseño del juego y partículas de motores e impactos | Acordar con Pablo el radio de la órbita y los límites de aproximación. |
| Pablo Alonso López | Estado del arte y propuesta de animación del jefe | Comparar el aviso de un mismo ataque desde el frente y el lateral. |
| Ferran Fernandez Sobrino | Diseño de la interfaz con Iker y curvas de vuelo | Adaptar la vista esférica al ratón y comparar las curvas de retorno. |
| Iker Urruticoechea Puig | Implementación de la demo, disparos y colisiones | Hacer coincidir el morro, el disparo y el impacto desde distintos ángulos. |
| Oriol Pons Correro | Pruebas y propuesta de *instancing* | Comparar los controles con jugadores y valorar con Iker el coste de probar un joystick. |
| David Rodríguez Arenas | Memoria, presentación, pruebas con Oriol y propuesta de explosiones | Documentar cómo cambia la dificultad y qué decide el grupo tras probar el combate orbital. |

La tabla 1 del Control 2 estimaba el avance de cada propuesta a 26 de noviembre en un 70 % para las curvas, un 95 % para las partículas, un 100 % para disparos y colisiones, un 50 % para instancing y explosiones con geometry shader y un 55 % para la animación del jefe. El sorteo de pinturas figura como trabajo de todo el grupo. La salida de atacantes en fila, la abertura que se estrecha, los ataques globales del jefe y las distintas formas de la formación son ampliaciones pedidas después del Control 2. Cada integrante puede explicarlas desde su tema del acta.

## Cómo leer el código

La [hoja de C++](docs/defensa/05-Leer-el-codigo.pdf) explica la letra `f`, el operador `? :` y el signo de `side` con el control de una nave. En [moveEnemies](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1240) se ve el orden de cada paso. Primero se actualizan las posiciones, después se comprueban las líneas de tiro y por último se prepara la siguiente salida. El jefe orbital tiene su propio reloj.

## Mejoras implementadas en el vuelo y la cabina

| Mejora | Qué se ve y cómo explicarlo en la defensa |
| --- | --- |
| Enemigo bajo la mira | Pulsa **C** durante el combate y apunta con el ratón. Un círculo amarillo rodea en el radar al enemigo cuyo casco corta primero el rayo de la mira. Los puntos azules representan la formación y los naranjas señalan amenazas. Hemos ampliado el radar y reducido el tamaño del círculo para que deje ver los contactos vecinos. Si dos naves se superponen, se marca la de delante. Al apuntar al vacío, el círculo desaparece. [Mira y radar sobre el mismo enemigo](Capturas_final/65-cabina-radar.png) |
| Propulsores y deriva lateral | Mantén **D** para acelerar a la derecha. Se ilumina el panel izquierdo, del lado de la tobera que expulsa el gas. Suelta **D** y la luz se apaga mientras la nave sigue deslizándose. Al pulsar **A** para frenar, se enciende el panel derecho aunque la marca de deriva todavía indique movimiento hacia la derecha. [Aceleración](Capturas_final/66-cabina-empuje.png) · [Frenada](Capturas_final/67-cabina-frenada.png) |
| Giro orbital | Al soltar una flecha seguimos girando. Frenamos con la opuesta. Con Mayús + WASD ocurre lo mismo. El cuaternión conserva los ejes locales de la nave al pasar por encima del jefe. La cámara puede acompañar una vuelta completa sin saltar al cruzar el polo. [Vuelo invertido](Capturas_final/58-vuelo-invertido.png) |
| Cámara y avisos laterales | Ampliamos el campo vertical de la vista exterior de 42° a 55°. La cabina mantiene los 64° y ahora se puede activar en combate con **C**. Cuando un enemigo sale del encuadre, un indicador en el borde señala hacia dónde girar. Un indicador doble señala un contacto detrás de la nave. [Aviso fuera de campo](Capturas_final/63-aviso-fuera-de-campo.png) |
| Disparos enemigos | En formación, si una nave tapa a otra, el turno pasa a la siguiente que tenga tiro. En picado, cada nave vuelve a intentarlo hasta que dispara o empieza a regresar. El apartado de Iker explica cómo se elige al tirador. |
| Onda de choque y HUD | El frente luminoso permite seguir la expansión desde el jefe. Con las bandas superior e inferior más pequeñas, una sola barra indica por dónde pasa la onda. El rojo rayado marca el peligro, el verde señala la zona segura y la marca blanca sitúa la nave. [Contacto con la onda](Capturas_final/52-onda-contacto.png) · [Paso seguro](Capturas_final/53-onda-paso-seguro.png) |

## Amin · Reglas, distancia de combate y partículas

[Guía de Amin](docs/defensa/personas/Galaga3D-Amin.pdf) · [Onda del jefe](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L826) · [Zona de peligro](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossAttack.h#L31) · [Cambio de sector](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L245)

En [Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp), sigue `startRun → startSector → finishSector → chooseUpgrade`. La simulación decide cuándo se ha cumplido el objetivo y qué puede instalarse. La pantalla lee ese estado. Por ejemplo, si eliges escudo por segunda vez aumenta el nivel del módulo que ya llevas. `moduleDestination` localiza su ranura. Esta separación permite probar las reglas incluso sin abrir una ventana.

Para explicar un impacto, sigue `Game3D::addEffect` y después `buildWorld` y `draw` en [ParticleRenderer.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/ParticleRenderer.h). La simulación calcula en qué fracción del recorrido de la bala ocurre el primer contacto. Interpola las tres coordenadas en ese instante y ahí nacen las chispas. El renderizador calcula cómo se dispersan y se apagan las chispas según su edad y envía los puntos a un VBO dinámico. La suma de luz usa `GL_SRC_ALPHA, GL_ONE`. La profundidad queda activada para que un ala tape una chispa que ha quedado detrás. Durante esa pasada se desactiva la escritura de profundidad para que los halos no se tapen entre sí.

**Referencias de movimiento.** Al soltar D en la cabina, el panel se apaga y seguimos viendo pasar partículas. El polvo próximo ocupa posiciones del mundo y se desplaza más deprisa en pantalla que las estrellas del fondo. Al acercarse o alejarse demasiado, pierde intensidad. En el corredor, el polvo también avanza hacia el piloto.

**Al enseñarlo.** Golpea una nave blindada. Las chispas permiten reconocer el acierto aunque la nave sobreviva. Para el jefe, dibuja un centro, la posición del jugador y el radio entre ambos. El prototipo empieza a 16 unidades. **R** permite aproximarse hasta 7 y **F** alejarse hasta 22. El límite interior reserva espacio frente al casco y el exterior mantiene el combate al alcance. Acercarse cambia la distancia que recorre el proyectil y el tiempo para esquivar. Anota el radio al comparar dos intentos.

## Pablo · Leer el ataque del jefe

[Guía de Pablo](docs/defensa/personas/Galaga3D-Pablo.pdf) · [Cámara](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h#L32) · [Giro orbital](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossOrbit.h#L46) · [Alas](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.vert#L26)

Antes de apuntar, el jugador necesita reconocer que el jefe va a disparar. Busca `startBoss`, `moveEnemies` y `fireEnemy` en [Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp). En el prototipo, `updateBossWave` decide el instante de la salva y `fireEnemy` crea los proyectiles. Comprueba dónde pasa de tres a cinco tiros al llegar a media vida. En [Renderer3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer3D.cpp) busca `warningPulse`, que cambia el aspecto de la malla durante el aviso.

**Ataque global del prototipo.** En [BossAttack.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossAttack.h), `BossWave` distingue aviso, expansión y descanso. El aviso dura 1,55 s. Después, el primer pulso se expande desde el jefe por todo el cinturón ecuatorial. Hay que subir o bajar de latitud antes de que llegue. El siguiente cubre los dos casquetes polares y deja paso cerca del ecuador. Desplazarse alrededor del jefe a una altura constante no evita la onda si sigues en su franja. En el primer jefe de Normal el descanso dura 2,8 s. A los 0,60 s de descanso dispara una salva dirigida. Desde la amenaza 2 añade otra a los 0,60 s de empezar la expansión. Para esquivarlas, cambia el azimut mientras buscas la franja segura. [Onda del jefe](Capturas_final/43-jefe-ataque-global.png)

**Cómo avisa el jefe.** En el Control 2 (p. 14) teníamos las poses de las alas. Ahora se levantan hasta 19° durante los 1,55 s de aviso y bajan en los primeros 0,38 s de la expansión. En `Mesh3D` cada vértice lleva una marca de ala izquierda, derecha o cuerpo fijo. En el [shader de vértices](Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.vert) giramos cada ala y sus normales alrededor de su anclaje. El elipsoide de colisión se mantiene fijo. [Inicio del aviso](Capturas_final/68-alas-reposo.png) · [Final de la carga](Capturas_final/69-alas-carga.png)

**Al enseñarlo.** Compara el mismo aviso del jefe desde el frente y el lateral. Durante las salvas dirigidas, fíjate en el momento en que el jefe dispara y en el espacio que deja para esquivar. Compara después una salva de tres, con la vida del jefe por encima de la mitad, y una de cinco. [Vista frontal](Capturas_final/41-jefe-frontal.png) · [Vista lateral](Capturas_final/42-jefe-lateral.png)

## Ferran · Cámara, interfaz y trayectorias

[Guía de Ferran](docs/defensa/personas/Galaga3D-Ferran.pdf) · [Elección de la fila](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1413) · [Bézier y P₂](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L404) · [Empalme en G](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L397) · [Catmull-Rom](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L113)

La cadena de dibujo está en [Renderer3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer3D.cpp) y en [galaga3d.vert](Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.vert). La matriz `model` coloca cada malla en el mundo, `view` representa la cámara y `projection` aplica la proyección. El vértice termina en `projection * view * model * vec4(position, 1)`. En la portada se transforma la misma nave que se utiliza para jugar. Los botones y las cartas se dibujan a continuación en [Renderer2D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer2D.cpp). Puedes pulsar **F2** para ver los triángulos de la nave mientras se balancea.

### Qué cambiamos en la cámara

En la demo de Windows del 30 de noviembre (`2aa1113`) ya podíamos rodear la formación y el jefe. El 11 de diciembre (`39f0bcc`) ampliamos el encuadre exterior, suavizamos el giro con el teclado y añadimos la cabina al combate. Para comparar las vistas hay que mantener la misma posición del piloto.

| Ajuste | Demo del 30 de noviembre | Versión actual |
| --- | --- | --- |
| Campo de visión exterior | 42° en vertical y 68,6° en horizontal | 55° en vertical y 85,6° en horizontal. Ganamos 13° en vertical y unos 17° en horizontal. |
| Cabina | 64° en vertical, solo en el corredor | Conserva los 64° y ahora **C** permite usarla en formación y contra el jefe. En el corredor entra automáticamente. |
| Giro con una flecha | El giro se detenía en unos 0,17 s al soltar desde el máximo. | Se alcanzan 1,25 rad/s en 0,25 s. Al soltar se mantiene el giro. Con la tecla opuesta se frena en 0,125 s desde el máximo y quedan 0,14 s para soltar antes de invertir el giro. |
| Dos flechas a la vez | Cada eje recibía la orden completa. | Normalizamos la diagonal para mantener el mismo límite de giro combinado. |
| Al recibir daño | La imagen temblaba también en la cabina del corredor. | El temblor dura hasta 0,35 s en la vista exterior. En cabina queda el aviso rojo y la cámara permanece estable. |

**Cuánto más vemos.** En la imagen 16:9 del juego, el ángulo que damos a `glm::perspective` es el vertical. A una distancia frontal d, el alto visible es `2 × d × tan(ángulo / 2)`. A 10 unidades de la cámara pasamos de ver 7,68 a 10,41 unidades de alto. Eso supone **un 35,6 % más de alto y de ancho** en el mismo plano. Así podemos seguir un picado durante más tiempo sin alejar la cámara. [GameCamera3D.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h) · [Giro y frenado](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp)

**Dónde está la cámara.** En formación, la vista exterior sigue a 11 unidades detrás del piloto y 2,2 por encima. Apunta al centro del bloque más el 55 % del desplazamiento lateral de la nave y el 75 % del vertical. Si nos movemos 4 unidades a la derecha, el punto al que mira la cámara se desplaza 2,2. Frente al jefe está 7 unidades detrás y 2,3 por encima, y apunta al centro del jefe. Estas distancias ya eran las mismas en noviembre. La nueva cabina de combate sitúa el ojo 0,10 unidades por delante del piloto y 0,25 por encima, con la orientación de la nave. Al cambiar de vista se recalcula el rayo del ratón. [Cambio de cámara con C](Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameView3D.cpp) · [Cabina](Capturas_final/65-cabina-radar.png)

**Si perdemos una nave de vista.** En combate aparecen hasta tres avisos en el borde. Se da prioridad a los picados, después a las naves en aviso, a las que vuelven y al resto de la formación. A igualdad de prioridad se señala la más cercana. La marca doble indica que el contacto está detrás de la cámara. [OffscreenContacts.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/OffscreenContacts.h) · [Ejemplo en pantalla](Capturas_final/63-aviso-fuera-de-campo.png)

### Cómo conseguimos dar la vuelta completa

En el primer prototipo orbital (`e8611e5`) guardábamos dos ángulos. El giro horizontal era libre y limitábamos la elevación a ±1,05 radianes (unos ±60°). Al llegar a ese límite no podíamos seguir subiendo. Antes de publicar la demo de noviembre ya habíamos sustituido ese tope por una orientación con cuaterniones. Eso nos permite atravesar los polos y dar una vuelta vertical de 360° sin que la cámara cambie de golpe de orientación.

El centro de la formación está en `(0, 20, 0)`. Las columnas siguen el eje X, las filas el Y y las capas el Z. Las flechas izquierda y derecha hacen girar la nave sobre el eje que pasa por su techo. Las flechas arriba y abajo la hacen girar sobre el eje de las alas. Con Mayús pulsada, A/D y W/S producen esos mismos giros mientras apuntas con el ratón. `BossOrbit::turn` compone ambos en un cuaternión unitario. GLM convierte el cuaternión en una base de tres vectores perpendiculares que indican dónde están la derecha, el frente y el techo del piloto. Al pasar por un polo, la cámara y la malla siguen usando ese mismo techo. A media vuelta vertical se vuela boca abajo y a la vuelta completa se recupera la orientación de partida. La latitud que lee el jefe sale de la posición en la esfera y siempre está entre −90° y +90°, incluso durante una segunda vuelta. [BossOrbit.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossOrbit.h) · [Vuelo invertido](Capturas_final/58-vuelo-invertido.png)

En el combate orbital, cada píxel del fondo toma su dirección en el mundo de la rotación y la apertura de la cámara. El shader mezcla tres proyecciones de la misma textura con pesos suaves según esa dirección, de modo que la nebulosa pasa sobre el piloto al invertir la nave y los indicadores del HUD siguen fijos en pantalla. [Renderer2D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer2D.cpp)

**Mandos y radio de vuelo.** En formación empezamos con un radio de 22 unidades. WASD desplaza la nave en el plano de tiro y **R** y **F** ajustan el radio entre 15 y 30. Frente al jefe empezamos a 16 unidades, podemos acercarnos hasta 7 o alejarnos hasta 22 y WASD nos mueve sobre la esfera. El ratón apunta independientemente del giro con el teclado. El radio mide la órbita de la nave y es distinto de la distancia de la cámara al piloto. [Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp) · [BossOrbit.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossOrbit.h)

### Cómo sale una fila en picado

**Cómo se reparte la maniobra.** En el primer sector de Normal cada nave tarda 7,70 s desde que despega. Las seguidoras salen cada 0,70 s. La fila guarda una sola ruta y cada nave la recorre con su propio reloj. Si cae la primera, las demás siguen sin cambiar de horario.

| Desde el despegue | Recorrido |
| --- | --- |
| 0 a 1,55 s | Una Bézier de grado cuatro lleva la nave de su puesto S a la puerta G. En `orbitalDocking` combinamos dos cúbicas para calcularla. |
| 1,55 a 3,39 s | Los dos primeros tramos de Catmull–Rom llegan al punto donde estaba el piloto cuando se encendió el aviso. |
| 3,39 a 6,15 s | Los tres tramos siguientes rodean la formación hasta la puerta de vuelta. |
| 6,15 a 7,70 s | Otra Bézier devuelve cada nave a su propio puesto. |

**Por qué se veía un giro brusco con continuidad C¹.** Compartir posición y velocidad en la unión evita un salto justo en ese punto. Un instante después, la dirección puede cambiar muy deprisa. La [variante centrípeta](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L120) separa los nudos según la raíz de la distancia y calcula una tangente común en cada nudo interior. En las dos puertas fijamos la tangente para enlazar con la Bézier.

**Cómo se calcula el tiempo.** En órbita, [prepareClock](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L170) divide cada tramo en 16 partes. Para cada parte suma la distancia recorrida y diez veces el giro en radianes. Reparte los 1,84 s de la ida y los 2,76 s de la vuelta según esos pesos. [columnPosition](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L374) interpola el avance entre muestras para que la velocidad coincida a ambos lados de cada unión. En el recorrido clásico, más corto, usamos seis partes y una unidad de distancia por radián.

**Una prueba que podemos repetir.** Con el piloto quieto en el primer ataque de la semilla 1, medimos la dirección de la trayectoria en tres dimensiones. Comparamos el primer y el último milisegundo de cada ventana de 100 ms. El giro máximo de la ruta compartida pasó de 103,91° a 39,05°. La [prueba de regresión](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/tests/EnemyFlightChecks.h#L124) avisa si llega a 45°. La orientación del morro se calcula aparte en `turnHull`.

**Cómo calculamos los vectores relativos.** En el código guardamos los controles en coordenadas del mundo. Para explicarlos desde el puesto S de una nave, restamos S a cada control. En la salida, los cinco controles son S, S, S + 4,5 n, H y G. Al restar S quedan 0, 0, 4,5 n, H − S y G − S. La normal exterior n depende del borde elegido. En las diapositivas 4 a 6 seguimos a la fila 0 de la capa superior del [prisma de la semilla 2](Capturas_final/71-prisma-primera-fila.png). La normal vale (0; −1; 0). Las cinco naves salen a Z = 2,65 y comparten el punto G = (−2; 6,2; 2,65). Desde la primera, el vector hasta G es (3,3; −8,5; 0). Desde la quinta es (−7,3; −8,5; 0).

**Qué se repite y qué cambia.** En la diapositiva 5 comparamos las matrices de controles relativos de las naves 1 y 5. Las dos primeras filas son nulas porque el puesto inicial se repite para salir del reposo. La tercera es P₂ − S = 4,5 n. P₂ es un punto distinto para cada nave y ambas comparten la misma normal de salida. H y G son comunes en el mundo. Al restarles el puesto de cada nave, en este ejemplo solo cambia la X. La primera obtiene +3,3 y la quinta −7,3.

**Qué pasa con una fila rodeada.** Se busca el borde ocupado de la capa elegida. Una fila interior espera si tiene otra delante en esa dirección. P₂ orienta el arranque y la nave puede girar antes de pasar a su altura. Las 4,5 unidades miden la distancia al control. En la diapositiva 6 seguimos a la nave 1 hasta la unión con Catmull-Rom.

**Por qué coinciden las velocidades.** Los puntos vecinos de G en Catmull–Rom son Q₀ y Q₂. Elegimos la velocidad de paso v = (Q₂ − Q₀) / (2 · 0,92). Los 0,92 s son una referencia para la puerta. En el prisma, G → Q₂ dura 1,10 s y Q₂ → Q₃ dura 0,74 s. En Q₂ coinciden las velocidades de entrada y salida, aproximadamente (2,65; −1,24; 7,96) unidades/s. Al terminar la Bézier, la velocidad es 4(G − H) / 1,55. Al igualarlas obtenemos H = G − (1,55 / 4) v. En la vuelta cambiamos el signo y recorremos la Bézier al revés. Si sube la dificultad aceleramos el reloj de las dos curvas por igual, así que conservamos el empalme.

En la demo del Control 2 el regreso todavía usaba Bézier. Para relacionarlo con la figura 2 del control, señala qué puntos interpola Catmull–Rom en el giro del grupo y qué puntos de control fijan la tangente de las Bézier en los extremos.

## Iker · Simulación, disparo e impacto

[Guía de Iker](docs/defensa/personas/Galaga3D-Iker.pdf) · [Puntería](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h#L69) · [Impactos](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1579) · [Tiro libre](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyAim.h#L61)

**Cómo detener la órbita.** Pulsa →, suelta y observa cómo sigues girando. Para parar pulsa ← y suéltala cuando se detenga la imagen. Si la mantienes, arrancas hacia la izquierda. Funciona igual en vertical y con Mayús + WASD, tanto en las formaciones como frente al jefe. El ratón sigue libre para apuntar. En diagonal se puede frenar un eje y seguir girando en el otro. La rapidez angular conjunta está limitada a 1,25 rad/s.

En `moveWithInertia` compartimos el cálculo de la deriva y el frenado con A y D. Al frenar desde el giro máximo recorremos 1,25 × 0,125 / 2 = 0,078 rad, unos 4,48°. Si llevamos la mitad de velocidad, tardamos la mitad en parar. Durante una pausa el giro queda congelado. Al cambiar de sector o reaparecer, el juego borra la velocidad y la espera de los dos ejes.

**Empuje y frenado.** Con el motor básico, A y D aceleran lateralmente hasta 6 unidades/s en 0,25 s. Al soltar la tecla, la tobera se apaga y la velocidad lateral se conserva. A velocidad máxima, la nave tarda 0,125 s en frenar y recorre 0,375 unidades hacia el lado por el que avanzaba, frente a las 0,50 de antes. Si además subes, la distancia lateral es la misma. Tienes 0,14 s para soltar el contramando con la nave parada. Si lo mantienes, arrancas en sentido contrario. El desplazamiento vertical con W y S conserva el frenado al soltar. En una órbita, el desplazamiento tangencial dividido por el radio da el ángulo recorrido en radianes. [Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp)

Se puede calcular el recorrido a mano. Con aceleración constante durante un intervalo Δt, el desplazamiento es `(v₀ + v₁) · Δt / 2`. Si la nave alcanza la velocidad solicitada antes de acabar el paso, se suma el tramo a velocidad constante. Desde reposo, medio segundo de empuje recorre 0,75 unidades mientras acelera y 1,50 a velocidad máxima, en total **2,25 unidades**. En el eje lateral, la demo clásica también utiliza los propulsores. GLM aporta las operaciones de vectores, matrices y cuaterniones. El juego fija la aceleración, integra la velocidad por tramos y cancela la componente que empuja contra un límite. [OrbitChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h)

**Cabina de combate.** Pulsa C para cambiar de vista. En el radar, los contactos de delante aparecen arriba y los de detrás, abajo. Los trazos indican su altura y un círculo amarillo rodea al enemigo que está bajo la mira. En el corredor, un rombo marca la siguiente abertura. La barra de deriva indica la velocidad lateral. El panel del lado del propulsor activo se ilumina en azul tanto al acelerar como al frenar. Durante la deriva libre, ambos paneles quedan apagados. [Cabina de combate](Capturas_final/65-cabina-radar.png)

**Del píxel al impacto.** Mueve el ratón para situar la mira y dispara con el botón izquierdo. `AimAtClientPoint` convierte el píxel de la ventana al área de juego, descontando las bandas de los bordes. `camera3d::pointerRay` usa la misma vista y proyección que dibujan la escena. Aplica la inversa de `projection × view` al punto de la mira en el plano cercano y en el lejano. Tras dividir por la coordenada homogénea de cada punto, la recta que los une define el rayo en el mundo. La simulación vuelve a calcularlo después del movimiento de ese paso, de modo que puedes girar y disparar a la vez. `pointerTarget` elige el primer casco vivo cortado por el rayo. Si pasa por espacio libre, toma un punto del plano transversal que pasa por el centro del sector. [GameView3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameView3D.cpp) · [GameCamera3D.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h) · [Proyección y desproyección en GLM](https://glm.g-truc.net/0.9.9/api/a00666.html)

El rayo sale de la cámara y la bala nace en el cañón. Para que coincidan en el blanco, `firePlayer` calcula la dirección desde la boca hasta el punto elegido. La bala conserva su velocidad cuando el piloto se aparta. En cada paso, `resolveContacts` comprueba el segmento que ha recorrido frente al movimiento del blanco. La selección y el impacto usan `enemyHitTime` con la misma geometría del casco. Para el jefe, dividir cada coordenada relativa por el semieje correspondiente permite probar su elipsoide como una esfera unidad. Los semiejes miden 3 unidades de ancho, 2,3 de fondo y 1,5 de alto. Así se puede acertar en el ala y pasar por encima del fuselaje con dos tiros próximos. [Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp) · [Mira sobre un casco descentrado](Capturas_final/59-mira-raton.png)

### Cómo se elige qué enemigo dispara

**En formación, el turno pasa a la siguiente nave.** Si una compañera tapa el tiro, la nave bloqueada no dispara ni guarda una bala para después. En un picado sí vuelve a intentarlo mientras sigue bajando.

| Situación | Qué ocurre si una compañera tapa la trayectoria |
| --- | --- |
| En su puesto o con el aviso de salida encendido | La simulación prueba con la siguiente nave en esa misma salva. Si ninguna puede disparar, se pierde la salva y vuelve a empezar la espera. |
| En picado | Cuando su reloj de picado supera 1 s, la nave prueba en cada paso de simulación. Si recupera la línea de tiro y está bien orientada, dispara una vez. Al iniciar el regreso pierde la oportunidad. |
| Durante la entrada o el regreso | La nave no participa en las salvas de la formación. |

**De quién es el turno.** Al crear la formación recorremos las capas, dentro de cada capa las filas y dentro de cada fila las columnas. `nextAttacker` empieza en el primer puesto ocupado. En cada salva recorremos la lista en ese orden, volviendo al principio si hace falta y sin probar dos veces con la misma nave. Solo un disparo efectivo consume una plaza. La próxima salva comienza después de la última nave que consiguió disparar. Si nadie disparó, se conserva el punto de partida. La distancia al jugador no decide el turno.

Por ejemplo, si el orden es A, B, C y B tapa a A, en la primera salva de Normal puede disparar B. Si destruimos B justo después, A no dispara en ese instante. En la siguiente salva probamos primero con C. Cuando volvamos a A, podrá disparar si tiene vía libre.

**Cuántas pueden disparar.** La primera formación de Normal espera 3,8 s para la primera salva y 2,30 s entre las siguientes. En amenaza 1 puede disparar una nave por salva, en amenazas 2 y 3 hasta dos y desde la 4 hasta tres. Los tiros en picado van por separado. Su reloj se acelera con la dificultad, de modo que el segundo de espera del picado dura menos tiempo real en las vueltas avanzadas. El jefe sigue su propio patrón de ondas y salvas. [Selección en `moveEnemies`](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp) · [CombatPace.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/CombatPace.h)

**Cómo comprobamos si tiene tiro.** El morro de las abejas y los escarabajos apunta hacia −Y en el modelo. En su puesto siguen al piloto. En picado se orientan según la tangente de la trayectoria. `turnHull` gira el morro y el techo de la nave hasta 4 rad/s en el primer sector de Normal. El giro se acelera al mismo ritmo que el vuelo.

1. `facesTarget` comprueba que la dirección desde la boca del cañón hasta el piloto forme un ángulo de como máximo **22,5°** con el morro. El cono completo mide 45°.
2. `clearShot` calcula en 3D el punto del segmento entre el cañón y el piloto más cercano al centro de cada compañera viva que ya ha aparecido. Si esa distancia es menor o igual que la suma de los radios del casco y del proyectil, bloquea el tiro. Para una nave normal el límite es **0,76 + 0,17 = 0,93 unidades**.
3. `fireEnemy` crea el proyectil solo si se cumplen ambas condiciones. Una nave situada más adelante puede dejar el tiro libre si está desplazada en altura o hacia un lado. El bloqueo se comprueba al disparar. Si una compañera cruza después, el proyectil enemigo no le hace daño.

En la versión orbital importa la posición real de los cascos. La comprobación de la primera nave viva de cada columna, `isFrontOfColumn`, se usa en el modo clásico. [EnemyAim.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyAim.h) · [Pruebas desde los cuatro lados del bloque](Entrega_Amin_VGI/entornsGrafics/tests/EnemyAimChecks.h)

**Al enseñarlo.** Rodea un cuadrado con Mayús + D hasta verlo de lado. Apunta con el ratón al primer casco de una columna y dispara con el botón izquierdo. Cuando cae la nave exterior, la misma mira permite alcanzar a la siguiente. Para explicar la onda del jefe, invierte la nave cerca del ecuador y observa el detector. `BossWave::crosses` usa la latitud física en el instante en que la onda alcanza al piloto e incluye el tamaño de su casco. [Disparo desde la retaguardia](Capturas_final/56-disparo-trasero.png) · [OrbitChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h)

## Oriol · Pruebas e instancing

[Guía de Oriol](docs/defensa/personas/Galaga3D-Oriol.pdf) · [Frenada](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1073) · [Radar](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer2D.cpp#L589) · [Pruebas de vuelo](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h#L160)

[Game3DTests.cpp](Entrega_Amin_VGI/entornsGrafics/tests/Game3DTests.cpp) ejercita reglas y colisiones sin GPU. [DemoVerification.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/DemoVerification.cpp) comprueba el recorrido por ventanas MFC y fotogramas OpenGL. Una captura preparada sirve para inspeccionar una situación repetible. Una partida con controles ordinarios sirve para comprobar que se puede llegar a ella jugando. En `VerifyDemoRendering` se identifica el origen de las capturas.

Para probar las formaciones se cuentan las celdas ocupadas por fila y por capa y se comparan sus coordenadas con los puestos de salida y regreso. `runEnemyFlightChecks` sigue también al líder y a sus seguidores a lo largo de la misma curva y comprueba el regreso cuando cae el primero. `checkBlockOrbit` sitúa al piloto en las cuatro caras del cuadrado y comprueba qué casco queda expuesto después de cada baja. Para probar la puntería del enemigo se interpone un compañero entre el tirador y el piloto y se repite el intento al retirarlo. [EnemyFlightChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/EnemyFlightChecks.h) · [OrbitChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h) · [EnemyAimChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/EnemyAimChecks.h)

En `checkFlightDynamics` se dan vueltas verticales completas en los dos sentidos, en formación y frente al jefe. En cada paso se comparan los ejes de cámara con los del paso anterior y la latitud con la altura real de la nave. También se mide cuánto avanza al soltar el mando o al invertirlo a 30, 60 y 120 pasos por segundo. Las pruebas del puntero distinguen entre disparar desde el cañón y seleccionar el blanco desde la cámara. El verificador gráfico recorre el paso por un polo y dispara con el ratón desde la retaguardia. [OrbitChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h) · [PointerAimChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/PointerAimChecks.h) · [DemoVerification.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/DemoVerification.cpp)

Para el corredor, `checkMeteorWalls` repite una semilla y luego la cambia para comprobar el estrechamiento y la variación de los huecos. `checkBossAttacks` comprueba las zonas peligrosas y seguras de cada onda y 55 s de esquiva en las dos dificultades y a tres frecuencias de simulación. [MeteorChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/MeteorChecks.h) · [BossAttackChecks.h](Entrega_Amin_VGI/entornsGrafics/tests/BossAttackChecks.h)

En `checkCombatProgression` medimos cuándo despega la primera nave, la velocidad de los disparos y el intervalo entre salvas. También contamos los tiros del jefe durante una onda a 30, 60 y 120 pasos por segundo. [Pruebas del juego](Entrega_Amin_VGI/entornsGrafics/tests/Game3DTests.cpp)

En [Mesh3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Mesh3D.cpp), `upload` carga una malla una vez y `draw` llama a `glDrawElements`. En el bucle de enemigos de `Renderer3D::draw`, cada llamada a `instance` coloca una copia con su propia matriz. El *instancing* de OpenGL agruparía varios enemigos compatibles en una llamada `glDrawElementsInstanced`, con valores propios de cada copia. El control anotaba una primera prueba y dejaba pendiente medir su coste. Una comparación válida requiere la misma formación, cámara y resolución, varios fotogramas y recuento de llamadas de dibujo. [GL-3, pp. 71–72](docuemntacion/GL-3.%20Primitives%20Gràfiques.pdf)

**Con otra persona al teclado.** Pídele que se desplace del frente al lateral del jefe, señale adónde saldrá el próximo tiro y vuelva a su posición inicial. Anota la maniobra o la tecla que le ha generado dudas. Es un resultado distinto al de una prueba automática. El joystick queda como propuesta del acta.

## David · Efectos, dificultad y evidencias

[Guía de David](docs/defensa/personas/Galaga3D-David.pdf) · [Entrada y simulación](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameView3D.cpp#L507) · [Dificultad](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/Entrega_Amin_VGI/entornsGrafics/EntornVGI/CombatPace.h#L11) · [Figuras](https://github.com/aminelalam/VGI-Galaga/blob/ce0ffde20506c2a692bf5df2a665fa3f467ed41c/docs/defensa/modelos.py#L14)

Para explicar una explosión conviene seguir un impacto real. Las chispas que muestra el juego salen de `addEffect` y se dibujan como `GL_POINTS`. La propuesta del acta plantea un *geometry shader* que recibe una primitiva y puede emitir otras desplazadas. Por ejemplo, cada triángulo de una nave destruida podría separarse del casco en la dirección de su normal. En el programa de mallas del juego se enlazan el [vertex shader](Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.vert) y el [fragment shader](Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.frag). Presenta las chispas como el efecto jugable y la fragmentación como trabajo propuesto en el control. [GL-2, sección 6, pp. 90–96](docuemntacion/GL-2.%20Shaders.pdf)

**Cómo sube la dificultad.** [CombatPace.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/CombatPace.h) usa la vuelta y el orden de la formación. En la segunda formación aumentan la velocidad, la frecuencia de disparo y la vida de los escarabajos. Al derrotar al jefe sube la amenaza. En Difícil empezamos en amenaza 2, con una base de 6 × 6. [Aviso al entrar en el sector 5](Capturas_final/70-ritmo-segunda-vuelta.png)

| Sector de Normal | Velocidad de vuelo respecto al sector 1 | Vida de abeja / escarabajo | Intervalo entre salvas | Máximo de tiradores | Vida del jefe de esa vuelta |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | Inicial | 1 / 2 | 2,30 s | 1 | 64 |
| 2 | +10 % | 1 / 3 | 2,06 s | 1 | 64 |
| 5 | +19 % | 2 / 4 | 1,87 s | 2 | 120 |
| 9 | +33 % | 4 / 7 | 1,58 s | 2 | 176 |
| 13 | +45 % | 5 / 9 | 1,36 s | 3 | 232 |

El primer jefe tarda 6,50 s entre dos avisos consecutivos. El siguiente tarda unos 5,71 s. Mantenemos el aviso de las alas y aceleramos la expansión de la onda y la recuperación. El vuelo enemigo llega como máximo al doble de la velocidad inicial, los tiros a 15 unidades/s y el jefe a 360 puntos de vida.

**Cómo se construyen las figuras.** La incursión baraja el cuadrado, el prisma y la pirámide en los tres primeros combates de cada grupo de cinco. Los dos siguientes recuperan la flecha y la escalera, también en orden aleatorio. En Normal la base mide 5 × 5 y en Difícil, 6 × 6. La distancia entre los centros extremos se mantiene en 10,6 unidades a lo ancho y a lo profundo. Entre vecinos quedan por tanto 2,65 unidades en Normal y 2,12 en Difícil. El cuadrado llena una sola capa a Z = 0. El prisma y la pirámide usan las alturas −2,65, 0 y +2,65. Para decidir si hay nave en una celda, `occupiedFormationSlot` mide cuántos puestos la separan del borde más próximo. [EnemyFlight.h](Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h)

| Figura | Distribución de abajo arriba | Normal | Difícil |
| --- | --- | ---: | ---: |
| Cuadrado | Una planta completa, con el interior ocupado | 25 | 36 |
| Flecha o escalera | Las columnas de una misma planta se desplazan en profundidad y altura | 25 | 36 |
| Prisma | Dos perímetros completos unidos por las cuatro esquinas de la capa central | 16 + 4 + 16 = 36 | 20 + 4 + 20 = 44 |
| Pirámide | Base llena, un perímetro retraído una celda y una coronación retraída dos celdas | 25 + 8 + 1 = 34 | 36 + 12 + 4 = 52 |

Al dar el aviso, el juego escoge un borde ocupado de una sola capa. Las naves de ese borde se ordenan de un extremo al otro. En el primer sector Normal parten a intervalos de 0,70 s. En un prisma o una pirámide, primero se apartan del borde y después se incorporan a la curva común. Así la primera puede girar mientras la última aún está dejando su puesto. [Trayectorias y separación](Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h)

**Para escribir la memoria.** En una captura frontal pueden solaparse varias naves. Gira un cuarto de vuelta y sube para distinguir las cuatro columnas verticales del prisma de los tres pisos decrecientes de la pirámide. Identifica el modo y la figura antes de comparar el número de enemigos. En el corredor, anota la distancia entre huecos consecutivos y el margen que queda al frenar. Para cada figura del informe indica el sector, la acción del piloto y si la captura procede de una partida o de un caso preparado. [Prisma](Capturas_final/60-prisma.png) · [Pirámide](Capturas_final/61-piramide.png)

## Guion de partida para explicar el prototipo

1. **Rodea la formación antes del aviso.** Empieza en Normal y mantén Mayús + D para ver la formación de lado. Si te toca un cuadrado, cuenta 16 naves en el borde y nueve en el interior. En el prisma busca las dos bases huecas y las cuatro naves intermedias. En la pirámide sigue la reducción de cada piso. Mantén un giro vertical hasta pasar sobre el conjunto y quedar boca abajo. Continúa en el mismo sentido para regresar al encuadre inicial. Las naves conservan sus puestos y giran sus propios cascos hacia el piloto. [Cuadrado en perspectiva](Capturas_final/57-bloque-en-perspectiva.png) · [Prisma](Capturas_final/60-prisma.png) · [Pirámide](Capturas_final/61-piramide.png) · [Vuelo invertido](Capturas_final/58-vuelo-invertido.png)
2. **Deja salir una fila y abre un hueco.** A los cinco segundos del primer sector de Normal aparece el aviso. Muévete con WASD y observa cómo las atacantes pasan por el punto en el que estabas y regresan a sus celdas. Para probar el tiro, sitúate de lado o por detrás, coloca la mira sobre una nave descentrada y dispara con el botón izquierdo. El casco visible protege al que tiene detrás. Al destruirlo se puede repetir el tiro desde la misma posición. [Picado en fila](Capturas_final/37-picados-en-fila.png) · [Regreso](Capturas_final/50-regreso-batallon.png) · [Mira del ratón](Capturas_final/59-mira-raton.png)
3. **Sector 3, corredor en cabina.** Sigue el hueco con WASD o las flechas y compara las primeras dos paredes. `Game3D::spawnMeteorWall` elige el centro siguiente con una secuencia aleatoria propia para la partida y el sector. Lo limita a 3,25 unidades del anterior para que el motor básico pueda alcanzarlo. Las cuatro rocas vecinas delimitan el paso. La primera pared en Normal deja 2,54 unidades de ancho entre los bordes de las dos rocas opuestas. Las siguientes se aproximan a un mínimo de 1,52. La nave ocupa un diámetro de 0,76, por lo que queda margen aun en ciclos avanzados. La posición del hueco y el tamaño de las rocas exteriores pueden variar, y se puede repetir una situación en las pruebas fijando la semilla. `moveObstacles` acerca la pared en el eje **−Y**. En cabina, cuatro marcas azules indican el hueco más próximo y un rótulo muestra su ancho. Las dos capturas sitúan la pared a la misma distancia de la cámara para que la perspectiva no falsee la comparación. [Primera abertura](Capturas_final/38-paso-inicial.png) · [Abertura más estrecha](Capturas_final/39-paso-estrecho.png)
4. **Sector 4, jefe en órbita.** Usa las flechas o Mayús + WASD para rodear al jefe. Con WASD a secas recorrerás la esfera con aceleración y frenado. Prueba **R** y **F** manteniendo el ángulo, apunta con el ratón y dispara con el botón izquierdo. **Espacio** también dispara y **Q** lanza el misil cuando está cargado. En el pulso ecuatorial, desplaza la marca blanca hacia cualquiera de los extremos verdes. En la descarga polar, busca la franja verde central antes de que llegue el frente. Si estás boca abajo, fíjate en el detector para relacionar los mandos locales con los polos físicos del jefe. [Onda del jefe](Capturas_final/43-jefe-ataque-global.png)

## De Blender al fotograma de la portada

1. Los modelos originales ya existían en Blender cuando se renderizaron los sprites de la prueba 2D. [Naves_2D_fuente.blend](Recursos_Galaga3D/blender/Naves_2D_fuente.blend) es la copia dedicada con las tres escenas. El [manifiesto de procedencia](Recursos_Galaga3D/modelos/procedencia_naves_2d.json) identifica la fuente y los archivos generados.
2. [exportar_naves_2d.py](Recursos_Galaga3D/scripts/exportar_naves_2d.py) se ejecuta **dentro de Blender**, que proporciona `bpy`. En `export_root` se recorren las piezas de la nave, se triangulan y se conserva el centrado del objeto raíz. La escala uniforme 0,75 adapta el tamaño sin deformar la silueta. El OBJ guarda vértices, normales, coordenadas de textura e índices de caras. El MTL guarda las propiedades de cada material.
3. `verify_saved_obj` relee el OBJ exportado y comprueba la orientación de las caras y la conectividad de las aristas. El exportador también compara sus coordenadas con la fuente transformada. El [README de los modelos](Recursos_Galaga3D/modelos/README.md) documenta asistencia de Codex en la adaptación y la exportación.
4. En C++, sigue `ModelLibrary::initialize → Mesh3D::loadObj → upload → draw`. El VBO contiene atributos de los vértices, el EBO guarda índices y el VAO describe cómo leerlos. La portada actualiza la traslación y el giro con el tiempo y vuelve a dibujar con la misma geometría. El selector y el vuelo también reutilizan esas mallas. [GL-3, pp. 8, 31 y 53](docuemntacion/GL-3.%20Primitives%20Gràfiques.pdf)

Si quieres reproducir la exportación después de modificar un modelo, esta orden se ejecuta desde la raíz con Blender en el PATH.

```powershell
blender --background --factory-startup --python-exit-code 1 --python Recursos_Galaga3D/scripts/exportar_naves_2d.py
```

El script de la fuente tiene dos salidas. Para los botones dibuja los caracteres de Vera Bold en un atlas y guarda el avance de cada letra en `interfaz.txt`. Para la portada rasteriza «GALAGA 3D» a 184 px en `titulo.png`. El contorno se guarda en el canal alfa. El filtrado lineal y los mipmaps suavizan el borde al reducirlo. El HUD dibuja dos rectángulos con esa textura, uno cian ligeramente desplazado y otro marfil encima. Comparten el VAO de la interfaz. [Generador de la fuente](Recursos_Galaga3D/scripts/generar_fuente_interfaz.py) · [Portada en 4:3](Capturas_final/51-portada-4x3.png)

Para cambiar una regla C++ basta con compilar. [build-demo.cmd](build-demo.cmd) llama a [build-demo.ps1](scripts/build-demo.ps1), que localiza MSBuild, compila la solución en x64 y ejecuta las pruebas de lógica. La opción `-Verify` abre el verificador gráfico y `-Package` reúne el ejecutable, recursos y DLL para distribuirlo. Se puede compilar y probar el juego con los modelos que ya vienen exportados.

## VAO, iluminación y rendimiento del portátil

**Cuántos VAO hay.** El juego tiene **18 VAO** desde la portada hasta el jefe. Un VAO recuerda cómo leer los atributos de vértice y qué búfer proporciona los índices. Las 25 naves de un cuadrado en Normal comparten las mallas de abeja y escarabajo. Al dibujar cada casco, el programa envía otra matriz de modelo. Esa diferencia se ve en el contador de llamadas. [Mesh3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Mesh3D.cpp) · [Especificación del VAO de Khronos](https://github.com/KhronosGroup/OpenGL-Registry/blob/main/extensions/ARB/ARB_vertex_array_object.txt)

| Uso | VAO | Qué contiene |
| --- | ---: | --- |
| Mallas estáticas | 15 | Tres naves jugables, tres enemigos y dos versiones de menor detalle. Completan la biblioteca el escenario, el asteroide, la cabina, el campo de estrellas, los dos proyectiles y el cubo. Cada malla tiene un VBO y un EBO. |
| Partículas | 1 | Motores e impactos comparten un VBO dinámico con sitio para 768 puntos y una llamada de dibujo cuando hay partículas visibles. |
| Onda de choque | 1 | El shader construye franjas de una esfera a partir de los índices de vértice e instancia. El radio y las latitudes proceden del ataque del jefe. |
| Fondo e interfaz | 1 | Los rectángulos, los botones y las letras comparten formato de vértice. Dos rótulos consecutivos del mismo atlas se dibujan en un lote, respetando el orden de transparencia. |

**Qué hace el portátil.** Windows identifica la placa como **ASUSTeK M3407GA**. El procesador es un **Ryzen AI 7 445** y el contexto OpenGL de la demo identifica la **Radeon 840M** integrada. La CPU calcula posiciones, colisiones y matrices y envía el trabajo de dibujo. La GPU transforma vértices, rasteriza triángulos y calcula el color de los fragmentos. Ambas utilizan memoria del sistema. Las mallas se cargan al iniciar y el juego actualiza los búferes que cambian, como las partículas y el HUD. [Ficha del procesador de AMD](https://www.amd.com/en/products/processors/laptop/ryzen/ai-400-series/amd-ryzen-ai-7-445.html) · [Memoria compartida en gráficos integrados](https://www.amd.com/en/resources/support-articles/faqs/pa-280.html)

**Medición del 13 de diciembre.** Release x64, OpenGL 4.6, 1280 × 720 y MSAA de cuatro muestras. En cada escena fija se dibujaron diez fotogramas de calentamiento y se midieron los sesenta siguientes. Las dos primeras columnas son tiempos de GPU obtenidos con `GL_TIME_ELAPSED`. El reloj de pared incluye la preparación de las llamadas y la espera de `glFinish`. El percentil 95 ayuda a ver los fotogramas lentos que oculta la mediana. [Informe del ejecutable](Capturas_final/render-report.txt) · [Consultas de tiempo de Khronos](https://github.com/KhronosGroup/OpenGL-Registry/blob/main/extensions/ARB/ARB_timer_query.txt)

| Escena | GPU mediana | GPU p95 | Pared mediana | Pared p95 | Llamadas de malla / partículas / interfaz y fondo |
| --- | ---: | ---: | ---: | ---: | ---: |
| Portada | 1,390 ms | 1,475 ms | 1,610 ms | 1,821 ms | 1 / 1 / 15 |
| Cuadrado de 25 naves | 1,655 ms | 2,257 ms | 2,102 ms | 2,816 ms | 30 / 1 / 13 |
| Pirámide de 52 naves | 1,345 ms | 1,418 ms | 1,804 ms | 2,144 ms | 58 / 1 / 13 |
| Jefe con onda ecuatorial | 2,380 ms | 3,161 ms | 2,907 ms | 3,862 ms | 6 / 1 / 13 |

Para sostener 60 fotogramas por segundo hay 16,67 ms entre imágenes. Compara ese presupuesto con el percentil 95 de cada escena, especialmente con la pirámide en Difícil. Durante una partida también cuentan la simulación, la presentación de la ventana y la sincronización con el monitor. Para repetir la medición en otro equipo, ejecuta `build-demo.cmd -Configuration Release -Verify` y busca las cuatro filas `PROFILE` en el informe del directorio `bin/x64/Release/verification`. [Verificador](Entrega_Amin_VGI/entornsGrafics/EntornVGI/DemoVerification.cpp)

**Qué ilumina la onda.** Un punto de luz representa la parte del frente más próxima al piloto dentro de la banda que emite. Su color es ámbar en el ecuador y violeta en los polos. En el *fragment shader*, el producto escalar de la normal y la dirección de la luz determina la parte difusa de Lambert. La dirección reflejada y la del observador determinan el brillo especular de Phong. A distancia `d`, la intensidad local se multiplica por `1 / (1 + 0,10 d + 0,035 d²)`. La prueba ilumina una cara a dos y siete unidades y después sitúa la luz detrás para comprobar el resultado. El efecto reutiliza la pasada de las mallas. [Shader del juego](Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.frag) · [VGI-6, atenuación pp. 16–18 y Phong pp. 25–28](docuemntacion/VGI-6.%20Iluminacio.pdf)

**Qué mostrar en clase.** En el primer pulso, deja la nave en el ecuador. La raya blanca queda en el tramo rojo de la barra y el casco baja de 100 a 78 cuando cruza el frente. En otro intento, sube durante la carga hasta llevar la raya al tramo verde. Al cruzar el mismo radio conservarás los 100 puntos. Los límites de color incluyen el margen del casco. [Contacto en el ecuador](Capturas_final/52-onda-contacto.png) · [Paso por encima del frente](Capturas_final/53-onda-paso-seguro.png)

Para una iteración de **dos semanas**, el alcance que podéis defender se concentra en un rótulo de mayor resolución, la lectura del detector, una luz puntual y su verificación sobre el equipo de clase. En la presentación podéis enlazar cada cambio con su captura o su medición.

## Fuentes del reparto

- **Control núm. 2, grupo 03, 26 de noviembre de 2026.** Pp. 1–2, responsables y participantes. P. 3, figura 2 y comparación de las curvas. Pp. 5, 7 y 9, dificultad del corredor en la demo original. P. 10, reparto de la prueba orbital. P. 14, tabla 1 y avance de cada técnica en aquella fecha. P. 15, plan de pruebas.
- **Acta 6, 19 de noviembre.** P. 2, normalización del movimiento y propuesta de retorno. P. 3, disparos, combo y barrido. P. 4, estelas, chispas y reparto. **Acta 7, 26 de noviembre.** P. 2, alternativas de vuelo y primera prueba con el jefe. P. 3, responsables y cómo comprobar cada tarea. El grupo dejó para después de probarlo la decisión sobre incorporar la órbita al juego definitivo.
