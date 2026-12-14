# Galaga 3D · Defensa del grupo 03

[Descargar el ZIP del equipo](Galaga3D-guias-del-equipo.zip?raw=true) · [Presentación con notas](Galaga-3D.pptx?raw=true) · [Guion del ensayo](01-Guion-ensayo.pdf)

La presentación dura cinco minutos, incluida la prueba de cabina. En el guion, **Ver código** abre la parte del juego que se explica en cada intervención. En los PDF, los nombres de los archivos al pie de cada tema llevan a la línea correspondiente. Si la vista previa de GitHub no permite pulsarlos, descarga el PDF.

## Turnos y guías individuales

| Guía | Turno | Diapositivas | Código para preparar la defensa |
| --- | --- | --- | --- |
| [David](personas/Galaga3D-David.pdf) | 0:00–0:40 | 1 y 2 | [Entrada y simulación](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameView3D.cpp#L507) · [Dificultad](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/CombatPace.h#L11) · [Figuras](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/docs/defensa/modelos.py#L14) |
| [Pablo](personas/Galaga3D-Pablo.pdf) | 0:40–1:20 | 3 | [Cámara](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h#L32) · [Giro orbital](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossOrbit.h#L46) · [Alas](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/shaders/galaga3d.vert#L26) |
| [Amin](personas/Galaga3D-Amin.pdf) | 1:20–2:00 | 3 | [Onda del jefe](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L827) · [Zona de peligro](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossAttack.h#L31) · [Cambio de sector](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L246) |
| [Ferran](personas/Galaga3D-Ferran.pdf) | 2:00–3:15 | 4 a 6 | [Elección de la fila](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1431) · [Bézier y P₂](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L404) · [Empalme en G](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L397) · [Catmull-Rom](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L113) |
| [Iker](personas/Galaga3D-Iker.pdf) | 3:15–4:20 | 7 | [Puntería](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h#L69) · [Impactos](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1597) · [Tiro libre](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyAim.h#L61) |
| [Oriol](personas/Galaga3D-Oriol.pdf) | 4:20–5:00 | 8 | [Frenada](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1075) · [Radar](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Renderer2D.cpp#L589) · [Pruebas de vuelo](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/tests/OrbitChecks.h#L160) |

## Material de consulta

- [Cómo leer el código](05-Leer-el-codigo.pdf) explica los decimales, las condiciones y el ejemplo de un punto de control en una página.
- [Defensa por personas](02-Defensa-por-personas.pdf) recoge las seis intervenciones, los encargos de las actas y las preguntas de cada integrante.
- [Manual general](03-Manual-general.pdf) reúne el funcionamiento del juego, el flujo de recursos y las pruebas con un índice temático.
- [Matemáticas del juego](04-Matematicas-del-juego.pdf) incluye el ejemplo de las naves 1 y 5 y el cálculo de las velocidades en Q₂ y en G.
- [Guía del proyecto](../../GUIA_EQUIPO.md) relaciona los apartados de la memoria con el código y las capturas.

## Cómo ensayar el giro y el picado

**Diapositiva 3.** Mantén la flecha derecha y suéltala. El giro continúa. Con la izquierda puedes [frenar y detenerte](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1075). Si la mantienes después de la pausa de 0,14 s, girarás en sentido contrario. Mayús + WASD funciona igual.

**Diapositiva 4.** Empieza en la [captura del prisma](../../Capturas_final/71-prisma-primera-fila.png), con la órbita detenida a radio 30. En la capa superior, la cara elegida tiene normal (0, −1). El [índice del puesto](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L220) es el opuesto del número de fila. El juego [conserva el máximo y todos los empates](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1469). En la página 10 de la guía de Ferran se ve qué ocurre si queda una sola nave en el borde.

Sigue el azul desde S hasta G. La [proyección de la cámara](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/GameCamera3D.h#L80) deja G dentro de la pantalla en esta vista. Su posición en la imagen depende del punto de vista. Desde G sigue el naranja hasta Q₂ y después hasta Q₃, que es [la posición del piloto cuando se dio el aviso](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L331). La captura lleva la trayectoria de ida superpuesta. La página 4 de la guía de Ferran explica cómo leerla.

**Diapositiva 5.** Compara S₁ y S₅, los extremos de la misma fila del prisma. El puesto de salida, H y G están a Z = 2,65. Por eso, al restar el puesto de cada nave, toda la columna Z de la Bézier vale cero. Las páginas 5 y 8 explican por qué coinciden las tres primeras filas de las matrices de Bézier y cambian las dos últimas. En la 9 se calcula una posición a mitad de la curva.

**Diapositiva 6.** Distingue la [separación entre nudos](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L120) del [reparto de segundos](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L149). Sigue a la nave 1. G − S₁ = (3,3; −8,5; 0) enlaza las dos tablas. La ida dura 1,84 s. Aunque sus tramos duren 1,10 y 0,74 s, al pasar por Q₂ se usan la misma tangente y el mismo [ritmo de avance](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L202). El vector velocidad coincide a ambos lados. En las páginas 11 a 15 se desarrolla el cálculo y se comprueba la continuidad C¹ en Q₂ y en G.

Con el piloto quieto en la primera salida de la semilla 1, el cambio máximo de dirección en 100 ms bajó de 104° a 39°. La duración de cada maniobra sigue siendo 7,70 s a velocidad base. Podéis abrir el [cálculo del tiempo](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L170) y la [prueba del giro](https://github.com/aminelalam/VGI-Galaga/blob/c567b3a943e15841d405b60028e9aa3ba189d618/Entrega_Amin_VGI/entornsGrafics/tests/EnemyFlightChecks.h#L124).

## Salidas por arriba y por abajo

Los enlaces del ejemplo apuntan a la [versión de la captura](https://github.com/aminelalam/VGI-Galaga/commit/c567b3a943e15841d405b60028e9aa3ba189d618). En la [versión jugable](../../TrabajoFinal/Galaga3D-TrabajoFinal-Windows.zip?raw=true), el prisma y la pirámide también pueden atacar por el techo o por la base. En el turno frontal, [attackFace](../../Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L248-L269) elige esa salida cuando el piloto está a 60° o más por encima o por debajo del plano XY. En la diapositiva 4 está a 54,1°, así que la fila sigue saliendo hacia −Y.

[launchAttackLine](../../Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp#L1431-L1498) elige la capa ocupada y una sola fila. [polarWaypoints](../../Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h#L353-L381) calcula la ruta vertical. Las cinco [pruebas de salida y regreso](../../Entrega_Amin_VGI/entornsGrafics/tests/EnemyFlightChecks.h#L90-L169) forman parte de las 239 comprobaciones de lógica.

## Figuras de las naves

Para reproducir las tres figuras de las naves, ejecuta `python docs/defensa/modelos.py` desde la raíz con NumPy y Pillow instalados. Las imágenes se guardan en `build/figuras`.
