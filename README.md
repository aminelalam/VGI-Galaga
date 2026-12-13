# Galaga 3D · Prototipo del trabajo final

Elige una nave, sobrevive a las formaciones y decide qué tres módulos te acompañarán hasta el final de la incursión. Este prototipo amplía el Control 2 en C++ con MFC y OpenGL para Windows x64.

**[Guía de estudio por integrante](GUIA_EQUIPO.md)** · [Capturas del juego](Capturas_final/README.md) · [Versión presentada en el Control 2](https://github.com/aminelalam/VGI-Galaga/tree/demo/control-2)

[Guías de la defensa y enlaces al código](docs/defensa/README.md) · [ZIP del equipo](docs/defensa/Galaga3D-guias-del-equipo.zip?raw=true) · [Guion de cinco minutos](docs/defensa/01-Guion-ensayo.pdf) · [Cómo leer el código](docs/defensa/05-Leer-el-codigo.pdf)

![Portada con Iniciar partida, Hangar, Ajustes y Salir](Capturas_final/00-portada.png)

## Jugar

[Descargar la demo para Windows x64](TrabajoFinal/Galaga3D-TrabajoFinal-Windows.zip?raw=true)

1. Abre **INICIAR.cmd** o haz doble clic en **Galaga3D.exe** dentro de la carpeta **Galaga3D-TrabajoFinal**. Si usas el ZIP, extrae primero la carpeta completa.
2. En la portada pulsa **Iniciar partida**. Elige **Normal** o **Difícil**, selecciona **Flecha**, **Delta** o **Doble Motor** y pulsa **Despegar**. Con el teclado, usa **Tab** para alternar la dificultad, **1–3** para elegir nave e **Intro** para despegar.
3. Apunta a una nave con el **ratón** y dispara con **clic izquierdo**. Mantén el botón pulsado para seguir disparando. En formación, **WASD** desplaza tu nave. Mantén **Mayús** mientras usas **WASD** para rodear el grupo sin quitar la mano del ratón. También puedes girar con las **flechas**. **Q** lanza el misil especial.

El cuadrado tiene cinco filas de cinco naves en Normal. El prisma y la pirámide ocupan tres alturas: puedes pasar por encima, invertir la nave y atacar desde abajo. Un enemigo situado delante de otro intercepta el disparo. Para abrir una columna, apunta a su primera nave y deja la mira ahí mientras disparas. [Prisma](Capturas_final/60-prisma.png) · [Pirámide](Capturas_final/61-piramide.png) · [Mira sobre un blindado de la retaguardia](Capturas_final/59-mira-raton.png)

Pulsa **C** durante el combate para alternar la vista exterior y la cabina. El radar rodea con un círculo amarillo al enemigo bajo la mira. Los contactos de la formación se ven en azul y las amenazas en naranja. El círculo desaparece al apuntar al vacío. Los contactos de delante aparecen arriba y los de detrás, abajo. Los trazos indican su altura. La luz de la cabina indica qué propulsor empuja. La barra de deriva y las partículas que pasan cerca te permiten apreciar el movimiento incluso al soltar la tecla. [Ver la cabina](Capturas_final/65-cabina-radar.png)

Al acelerar hacia la derecha con **D**, se ilumina el panel izquierdo de la cabina. Al soltar la tecla, la luz se apaga y la nave sigue deslizándose. Pulsa **A** para frenar y verás encenderse el panel derecho aunque aún te muevas a la derecha. [Ver la frenada](Capturas_final/67-cabina-frenada.png)

La cámara exterior de combate abarca 55° verticales. En el borde, una flecha naranja señala a un atacante fuera de vista y un doble ángulo indica que está detrás de la cámara. Las marcas claras señalan otros contactos. La pausa reúne los controles de vuelo.

Espera al aviso para ver cómo una fila sale por el borde de su capa. Las naves comparten la curva del picado y giran hacia el punto donde estabas cuando se encendió el aviso. Solo pueden disparar si te encaran y tienen libre la trayectoria. En el sector 3 empieza el corredor de meteoritos. Con **D** aceleras hacia la derecha. Al soltar, sigues a la misma velocidad hasta el límite del corredor. Mantén **A** para frenar y suéltala al pararte. Tienes 0,14 s de margen para soltar el contramando una vez parado. Si lo mantienes más tiempo, saldrás hacia la izquierda. En el radar de cabina, el rombo indica el siguiente paso. [Salida por el flanco](Capturas_final/48-flanco-derecho.png)

En el sector 4, **WASD** mueve tu nave por la órbita del jefe con aceleración y frenado. Con las **flechas** o **Mayús + WASD** puedes dar vueltas completas. Prueba a mantener **↑** hasta volar boca abajo y sigue en el mismo sentido hasta recuperar la orientación inicial. También puedes hacerlo alrededor de una formación. En ambos combates, **R** te acerca y **F** te aleja. [Vuelo invertido](Capturas_final/58-vuelo-invertido.png)

Para girar, pulsa una flecha o usa **Mayús + WASD**. Al soltar, sigues girando. Si has pulsado **→**, frena con **←**. A velocidad máxima necesitas 0,125 s para parar. Tienes 0,14 s para soltar la tecla antes de empezar a girar en sentido contrario. En diagonal puedes frenar cada eje por separado. En vuelo orbital, el casco vibra ligeramente al empujar y los chorros laterales se apagan durante la deriva. La mira y la cámara siguen la órbita del piloto.

El jefe [levanta las alas](Capturas_final/69-alas-carga.png) durante los 1,55 s de aviso. El **pulso ecuatorial** naranja se esquiva subiendo o bajando. La **descarga polar** violeta deja paso cerca del ecuador. La barra de arriba a la derecha representa la latitud, de un polo al otro. La raya blanca marca tu posición. El rojo rayado señala dónde pasará la onda y el verde indica por dónde se puede esquivar. El frente luminoso muestra cuándo llega. Entre ondas, el jefe lanza una salva que puedes esquivar girando a un lado. Desde la amenaza 2 también dispara mientras se expande la onda. [Impacto en el ecuador](Capturas_final/52-onda-contacto.png) · [Esquiva a la misma distancia](Capturas_final/53-onda-paso-seguro.png)

Para la parte de OpenGL, la guía incluye el reparto de los **18 VAO**, el cálculo de la luz puntual de la onda y las mediciones de la portada, el batallón y el jefe en la Radeon 840M del portátil. [Guía del equipo](GUIA_EQUIPO.md) · [Informe de la prueba gráfica](Capturas_final/render-report.txt)

## Mostrar la dificultad en clase

Cada cuatro sectores completas una vuelta y sube la **amenaza**. Ya en la segunda formación de la primera vuelta los picados son más rápidos y se acorta la pausa entre salvas. Desde el sector 2, al entrar en cada formación verás el aumento de velocidad respecto al inicio de Normal y el intervalo entre salvas. [Inicio de la segunda vuelta](Capturas_final/70-ritmo-segunda-vuelta.png)

| Primer ciclo | Normal | Difícil |
| --- | ---: | ---: |
| Cuadrado completo | 25 | 36 |
| Flecha o escalera | 25 | 36 |
| Prisma de tres alturas | 36 | 44 |
| Pirámide escalonada | 34 | 52 |
| Naves que disparan por salva de formación | 1 | Hasta 2 |
| Duración del corredor de asteroides del sector 3 | 10 s | 11,5 s |
| Vida del jefe del sector 4 | 64 | 120 |
| Amenaza antes y después de derrotar al primer jefe | 1 → 2 | 2 → 3 |

La dificultad se elige antes del despegue. Los dos modos siguen el mismo recorrido y comparten las reglas de vida, créditos y equipo. [Ver una partida en difícil](Capturas_final/35-modo-dificil.png)

En Normal, los sectores 1, 5 y 9 empiezan con una, dos y cuatro unidades de vida por abeja. Las salvas pasan de una cada 2,30 s a una cada 1,87 s y luego a una cada 1,58 s. En la cuarta vuelta pueden disparar hasta tres naves a la vez si tienen el tiro libre. El jefe sube de 64 a 120 y 176 puntos en sus tres primeras apariciones. Sus ondas viajan más deprisa y tarda menos en preparar la siguiente, pero mantiene los 1,55 s de aviso.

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
| Formación | Desplazar la nave con inercia | WASD. En lateral, pulsa la tecla contraria para frenar |
| Jefe | Recorrer la órbita con inercia | WASD |
| Formación y jefe | Girar 360° en horizontal o en vertical | Flechas o Mayús + WASD |
| Formación y jefe | Acercarse / alejarse | R / F |
| Corredor de meteoritos | Moverse y cambiar de altura | WASD o flechas |
| En combate | Apuntar y disparar | Ratón y clic izquierdo. Espacio también dispara |
| En combate | Lanzar el misil especial | Q |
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
