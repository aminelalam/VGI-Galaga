# Galaga 3D · Demo 2 del Control 2

Elige una nave, sobrevive a las formaciones y decide qué tres módulos te acompañarán hasta el final de la incursión. Esta segunda demo del proyecto VGI está hecha en C++ con MFC y OpenGL para Windows x64.

**[Descargar la Demo 2 para Windows](https://github.com/aminelalam/VGI-Galaga/raw/refs/heads/demo/control-2/Demo2/Galaga3D-Demo2-Windows.zip)** · [Ver capturas](Capturas_final/README.md)

![Selector de Flecha, Delta y Doble Motor](Capturas_final/01-final-menu.png)

## Jugar

1. Extrae la carpeta **Galaga3D-Demo2** del ZIP. Dentro encontrarás **INICIAR.cmd**, **Galaga3D.exe** y los recursos. Abre **INICIAR.cmd** o haz doble clic en el ejecutable.
2. Haz clic en **Flecha**, **Delta** o **Doble Motor** y pulsa el botón de despegue. Con el teclado, elige la nave con las flechas izquierda y derecha o con **1**, **2** y **3**. Pulsa **Intro** para empezar.
3. Vuela con **WASD** o las **flechas** y mantén **Espacio** para disparar. **Q** lanza el misil especial cuando ha terminado de recargarse.

La nave se desplaza a izquierda y derecha y cambia de altura. Los disparos salen a su altura y avanzan hacia la formación. En cada ciclo encontrarás dos sectores de combate, un corredor de asteroides en primera persona y un jefe. Si lo derrotas, comienza otro ciclo más difícil. Las maniobras de aproximación y de órbita alrededor del jefe quedan para las pruebas posteriores al Control 2.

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
| Selector y hangar | Cambiar de nave | Clic en la nave o en las flechas del hangar, ← / →, A / D o 1 / 2 / 3 |
| Selector y hangar | Empezar | Botón de despegue o Intro |
| Selector | Abrir el hangar | Clic o H |
| Selector y hangar | Abrir el sorteo de pinturas | Clic o T |
| Hangar | Equipar una pintura desbloqueada | Clic en la pintura o Q / E para recorrerlas |
| Sorteo | Girar | Clic, Intro o Espacio |
| Sorteo | Ir al hangar tras el giro | Clic o H |
| Hangar y sorteo | Volver | Clic o Esc, una vez parado el sorteo |
| En vuelo | Moverse y cambiar de altura | WASD o flechas |
| En combate | Disparar / lanzar el misil especial | Espacio / Q |
| En combate | Disparo simple, doble, triple o misil | 1 / 2 / 3 / 4 |
| Mejoras | Elegir una carta visible | Clic o el número de la carta. Intro elige la primera |
| Mejoras | Pasar sin instalar o continuar con el equipo al máximo | Botón de continuar o Espacio. Intro también continúa si se han agotado las mejoras |
| En vuelo | Pausar | P o Esc |
| En pausa | Reanudar / volver al menú | P / Esc |
| Tras la derrota | Nueva incursión / volver al menú | R o Intro / Esc |
| General | Silenciar o activar el audio | M |
| General | Ver la triangulación de las mallas | F2 |
| General | Cambiar al entorno docente | F10, con OpenGL 4.6 disponible |

### Hangar y pinturas

Las tres naves conservan las mallas de la versión 2D. Comparten las estadísticas de vuelo. Puedes guardar una pintura distinta para cada nave. El sorteo orbital cuesta 60 créditos por giro y el perfil empieza con 120. Una pintura repetida se convierte en créditos. Mientras sigan quedando pinturas por desbloquear, obtendrás una nueva en un máximo de tres giros.

El juego guarda el perfil en `%LOCALAPPDATA%\VGI\Galaga3D-Rogue\profile.v1`. Así conserva los créditos y las pinturas al actualizar la demo. Una incursión nueva empieza en el primer sector.

## Compilar desde el código fuente

Para jugar basta con el paquete de Windows x64. Para compilar el proyecto necesitas Visual Studio 2022 o 2026, C++ de escritorio, MFC y el SDK de Windows.

Desde la raíz del repositorio, ejecuta `build-demo.cmd`. Compila en Release x64, ejecuta las pruebas de simulación y recorre doce sectores en el verificador gráfico. Al terminar encontrarás el juego listo en `dist/Galaga3D-Demo2/`. La configuración predeterminada usa un controlador OpenGL 3.3 o superior. Para preparar la misma demo con Mesa por software, ejecuta este comando desde el repositorio.

```powershell
.\build-demo.cmd -Verify -Package -SoftwareRenderer
```

El script descarga Mesa la primera vez que lo necesita. Para comprimir la carpeta jugable y crear su archivo SHA256, ejecuta lo siguiente.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\package-final.ps1 -PublishCopy
```

El ZIP y su suma de comprobación se generan en `dist/`. La opción `-PublishCopy` los copia también en `Demo2/` para su distribución en GitHub. La simulación y las reglas de equipo están en `Game3D.cpp`, la entrada en `GameView3D.cpp` y el dibujo en `Renderer2D.cpp` y `Renderer3D.cpp`. La solución de Visual Studio está en `Entrega_Amin_VGI/entornsGrafics/Galaga3D.sln`.

La nebulosa del fondo se creó con ImageGen para esta demo. Las naves, los asteroides y los proyectiles se dibujan en 3D durante la partida. El proyecto y sus pruebas se han preparado con asistencia de Codex. El [informe de verificación](Capturas_final/render-report.txt) identifica el controlador y las escenas que comprobó el ejecutable.
