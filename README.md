# Galaga 3D · Prototipo del trabajo final

Elige una nave, sobrevive a las formaciones y decide qué tres módulos te acompañarán hasta el final de la incursión. Este prototipo amplía el Control 2 en C++ con MFC y OpenGL para Windows x64.

**[Guía de estudio por integrante](GUIA_EQUIPO.md)** · [Capturas del juego](Capturas_final/README.md) · [Versión presentada en el Control 2](https://github.com/aminelalam/VGI-Galaga/tree/demo/control-2)

![Portada con Iniciar partida, Hangar, Ajustes y Salir](Capturas_final/00-portada.png)

## Jugar

1. Abre **INICIAR.cmd** o haz doble clic en **Galaga3D.exe** dentro de la carpeta **Galaga3D-TrabajoFinal**. Si usas el ZIP, extrae primero la carpeta completa.
2. En la portada pulsa **Iniciar partida**. Elige **Normal** o **Difícil**, selecciona **Flecha**, **Delta** o **Doble Motor** y pulsa **Despegar**. Con el teclado, usa **Tab** para alternar la dificultad, **1–3** para elegir nave e **Intro** para despegar.
3. En la primera oleada, usa **WASD** para alinear la mira con una nave y **Espacio** para disparar. Arrastra con el botón izquierdo o usa las **flechas** para rodear a los enemigos. **Q** lanza el misil especial cuando termina de recargarse.

En Normal empiezas con 16 enemigos. El cuadrado tiene cuatro columnas a lo ancho y cuatro filas en profundidad. Los puestos permanecen fijos mientras cada nave gira el morro hacia ti. Para ver las cuatro naves interiores, sube un poco la cámara y mira el bloque en diagonal. Para atacar por detrás, rodéalo media vuelta, baja hasta el plano de las naves y alinea la mira con una columna. El primer casco que encuentres protegerá a los que tiene detrás hasta que lo destruyas. [El bloque en perspectiva](Capturas_final/57-bloque-en-perspectiva.png) · [Disparo desde la retaguardia](Capturas_final/56-disparo-trasero.png)

Espera sin disparar y fíjate en el borde que se ilumina. La primera fila atacante sale por el lado que da al jugador. Sus naves se incorporan una detrás de otra al picado, comparten el giro y regresan a sus puestos. En las siguientes salidas intervienen los flancos derecho e izquierdo según el lado desde el que miras la formación al darse el aviso. Para disparar desde su puesto, cada enemigo tiene que apuntarte y tener el tiro libre de compañeros. También encontrarás formaciones en flecha y escalera. En el sector 3 entras en la cabina y esquivas las paredes de meteoritos por un hueco cada vez más estrecho. [Flecha](Capturas_final/44-formacion-cuna.png) · [Escalera](Capturas_final/45-formacion-escalera.png) · [Salida por el flanco](Capturas_final/48-flanco-derecho.png)

En el cuarto sector entras en órbita alrededor del jefe. **Arrastra con el botón izquierdo** o usa **WASD / flechas** para rodearlo. **R** reduce el radio y **F** lo aumenta. El cañón apunta hacia el jefe desde tu posición actual.

El **pulso ecuatorial** naranja se esquiva subiendo o bajando. La **descarga polar** violeta deja paso cerca del ecuador. En el visor de la derecha, la barra superior indica si tu altura es segura. En la inferior, la marca de color avanza hasta la raya blanca de tu nave. Cuando se juntan, el frente está a tu distancia. Entre ondas, el jefe lanza una salva que puedes esquivar girando a un lado. [Impacto en el ecuador](Capturas_final/52-onda-contacto.png) · [Esquiva a la misma distancia](Capturas_final/53-onda-paso-seguro.png)

Para la parte de OpenGL, la guía incluye el reparto de los **17 VAO**, el cálculo de la luz puntual de la onda y las mediciones de la portada, el batallón y el jefe en la Radeon 840M del portátil. [Guía del equipo](GUIA_EQUIPO.md) · [Informe de la prueba gráfica](Capturas_final/render-report.txt)

## Mostrar la dificultad en clase

Para comparar los modos en menos de un minuto, empieza en **Normal** y mira el contador de hostiles antes de disparar. Espera a la primera salva, pulsa **P** y vuelve al menú con **Esc**. Repite en **Difícil**. La matriz inicial de 4 × 4 puestos pasa a 5 × 5, y pueden disparar hasta dos naves por salva si te tienen a tiro. El nivel de **Amenaza** aparece junto al marcador.

| Primer ciclo | Normal | Difícil |
| --- | ---: | ---: |
| Enemigos al entrar en el sector 1 | 16 (4 × 4) | 25 (5 × 5) |
| Naves que disparan por salva de formación | 1 | Hasta 2 |
| Duración del corredor de asteroides del sector 3 | 10 s | 11,5 s |
| Vida del jefe del sector 4 | 36 | 54 |
| Amenaza antes y después de derrotar al primer jefe | 1 → 2 | 2 → 3 |

La dificultad se elige antes del despegue. Los dos modos siguen el mismo recorrido y comparten las reglas de vida, créditos y equipo. [Ver una partida en difícil](Capturas_final/35-modo-dificil.png)

## Ajustar el sonido

Abre **Ajustes** en la portada o desde la pantalla de pausa. **Música** y **Efectos** tienen volúmenes independientes de 0 a 100 %. Puedes arrastrar el indicador, hacer clic en la barra o usar los botones **−** y **+**. Al cambiar los efectos suena un disparo de prueba. **M** activa el silencio general y vuelve a los volúmenes elegidos al pulsarlo otra vez. Si entraste desde una partida, **Esc** vuelve a la pausa y **P** reanuda el vuelo. [Ver los ajustes de sonido](Capturas_final/00-ajustes-audio.png)

## Las tres ranuras

Al superar un sector cobras los créditos y eliges una mejora. Si instalas el **escudo**, ocupará la primera ranura libre y permanecerá ahí durante esa partida. Al volver a elegirlo subirá un nivel y bloqueará otro 9 % del daño entrante. Un escudo de nivel 5 absorbe el 45 %.

Con las tres ranuras ocupadas solo aparecen módulos que ya llevas y que aún puedes mejorar. Si dos han alcanzado el nivel 5, verás una sola carta. Cuando los tres estén al máximo, cobrarás los créditos y podrás continuar directamente. Puedes pasar de cualquier oferta para guardar las ranuras libres para otro módulo.

![Pantalla de recompensas con las cartas y el equipo ya instalado](Capturas_final/20-upgrade-2.png)

| Módulo | Qué añade cada nivel |
| --- | --- |
| Potencia | 1 punto de daño por proyectil. |
| Cadencia | Un 16 % de la frecuencia de disparo base. |
| Regeneración | 1,1 puntos de vida por segundo. Empieza a curarte tras cinco segundos sin recibir daño. |
| Casco | 25 puntos de vida máxima y 25 de reparación al elegirlo. |
| Escudo | Una reducción de 9 puntos porcentuales sobre el daño del impacto. |
| Motor | Un 8 % de la velocidad de vuelo base. |
| Misiles | 2 puntos de daño por misil y menos tiempo de recarga del misil especial. |

Empiezas con 100 puntos de vida y una regeneración base de 2 puntos por segundo. Si caes, termina la incursión. Las mejoras pertenecen a esa nave durante esa partida. El perfil conserva créditos, récords y pinturas para la próxima.

## Controles

| Pantalla | Acción | Control |
| --- | --- | --- |
| Portada | Elegir Iniciar partida, Hangar, Ajustes o Salir | Clic, o ↑ / ↓ y luego Intro |
| Selector | Cambiar la dificultad | Clic en Normal o Difícil, o Tab |
| Selector y hangar | Cambiar de nave | Clic en la nave o en las flechas del hangar, ← / →, A / D o 1 / 2 / 3 |
| Selector y hangar | Empezar | Botón de despegue o Intro |
| Selector | Abrir el hangar | Clic o H |
| Selector y hangar | Abrir el sorteo de pinturas | Clic o T |
| Hangar | Equipar una pintura desbloqueada | Clic en la pintura o Q / E para recorrerlas |
| Sorteo | Girar | Clic, Intro o Espacio |
| Sorteo | Ir al hangar tras el giro | Clic o H |
| Hangar y sorteo | Volver | Clic o Esc, una vez parado el sorteo |
| Formación | Rodear el bloque horizontal o verticalmente | Arrastre con el botón izquierdo o flechas |
| Formación | Desplazar la nave para alinear el cañón con un enemigo | A / D a los lados, W / S arriba y abajo |
| Formación | Acercarse / alejarse | R / F |
| Corredor de meteoritos | Moverse y cambiar de altura | WASD o flechas |
| Jefe | Orbitar, acercarse y alejarse | Arrastre izquierdo o WASD / flechas para girar, R / F para variar el radio |
| En combate | Disparar / lanzar el misil especial | Espacio / Q |
| En combate | Disparo simple, doble, triple o misil | 1 / 2 / 3 / 4 |
| Mejoras | Elegir una carta visible | Clic o el número de la carta. Intro elige la primera |
| Mejoras | Pasar sin instalar o continuar con el equipo al máximo | Botón de continuar o Espacio. Intro también continúa si se han agotado las mejoras |
| En vuelo | Pausar | P o Esc |
| Portada y pausa | Abrir los ajustes de sonido | Clic en Ajustes u O |
| Ajustes | Elegir música o efectos y cambiar su volumen | ↑ / ↓ o Tab para elegir, ← / → para ajustar en pasos de 10 puntos |
| Ajustes | Regresar a la portada o a la pausa | Volver o Esc |
| En pausa | Reanudar / volver al menú | P / Esc |
| Tras la derrota | Nueva incursión / volver al menú | R o Intro / Esc |
| General | Silenciar o activar el audio | M |
| General | Ver la triangulación de las mallas | F2 |
| General | Cambiar al entorno docente | F10, con OpenGL 4.6 disponible |

### Hangar y pinturas

Las tres naves conservan las mallas de la versión 2D. Comparten las estadísticas de vuelo. Puedes guardar una pintura distinta para cada nave. El sorteo orbital cuesta 60 créditos por giro y el perfil empieza con 120. Una pintura repetida se convierte en créditos. Mientras sigan quedando pinturas por desbloquear, obtendrás una nueva en un máximo de tres giros.

El juego guarda en `%LOCALAPPDATA%\VGI\Galaga3D-Rogue\profile.v1` las pinturas, los créditos, los récords, la dificultad y los ajustes de sonido. Al abrir un perfil de la versión anterior se recupera el progreso y se empieza en modo Normal con ambos volúmenes al 100 %.

## Compilar desde el código fuente

Para jugar basta con el paquete de Windows x64. Para compilar el proyecto necesitas Visual Studio 2022 o 2026, C++ de escritorio, MFC y el SDK de Windows.

Desde la raíz del repositorio, ejecuta [build-demo.cmd](build-demo.cmd). Compila en Release x64, ejecuta las pruebas de simulación y recorre doce sectores en el verificador gráfico. Al terminar encontrarás el juego en `dist/Galaga3D-TrabajoFinal/`. La configuración predeterminada usa el controlador OpenGL 3.3 o superior del equipo. Para preparar el juego con Mesa por software, ejecuta este comando desde el repositorio.

```powershell
.\build-demo.cmd -Verify -Package -SoftwareRenderer
```

El script descarga Mesa la primera vez que lo necesita. Para comprimir la carpeta jugable y crear su archivo SHA256, ejecuta lo siguiente.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\package-final.ps1 -PublishCopy
```

El script crea `dist/Galaga3D-TrabajoFinal-Windows.zip` y su suma SHA-256. Con `-PublishCopy` también guarda ambos en la carpeta local `TrabajoFinal/`.

Para editar el juego, abre la [solución de Visual Studio](Entrega_Amin_VGI/entornsGrafics/Galaga3D.sln) desde la carpeta de código. En la [guía del equipo](GUIA_EQUIPO.md) encontrarás qué función estudiar para cada parte. Puedes empezar por [las curvas de los enemigos](Entrega_Amin_VGI/entornsGrafics/EntornVGI/EnemyFlight.h), [la generación del corredor en Game3D.cpp](Entrega_Amin_VGI/entornsGrafics/EntornVGI/Game3D.cpp) o [la órbita del jefe](Entrega_Amin_VGI/entornsGrafics/EntornVGI/BossOrbit.h).

La nebulosa del fondo se creó con ImageGen para esta demo. Las naves, los asteroides y los proyectiles se dibujan en 3D durante la partida. El juego suaviza sus contornos automáticamente con hasta cuatro muestras por píxel, según lo que admita la GPU. Los rótulos usan una fuente incluida en el paquete, con filtrado al cambiar de tamaño. El proyecto y sus pruebas se han preparado con asistencia de Codex. [Informe de verificación](Capturas_final/render-report.txt)
