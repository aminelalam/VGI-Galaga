# Galaga 3D — Rogue Sectors

Versión final para Windows del proyecto VGI. Conserva las naves del 2D y el juego nativo en C++/MFC/OpenGL, con incursiones de dificultad creciente, mejoras entre sectores, skins y partículas.

![Menú con nuestras tres naves](Capturas_final/01-final-menu.png)

## Descargar y jugar

Descarga el [paquete Windows](https://github.com/aminelalam/VGI-Galaga/raw/refs/heads/codex/galaga3d-final-roguelike/Version_final/Galaga3D-Final-Windows.zip), extrae la carpeta completa y abre **INICIAR.cmd** o **Galaga3D.exe**. Incluye los recursos y las bibliotecas de ejecución; no necesitas Visual Studio para jugar. Requiere Windows x64 y un controlador con OpenGL 3.3 o superior.

En la copia de código, ejecuta primero **build-demo.cmd**. Después puedes abrir **INICIAR.cmd**; el juego compilado queda en `dist/Galaga3D-Final`.

## La partida

Cada incursión empieza en el sector 1 sin módulos. Se alternan dos sectores de combate, un tramo de esquiva en primera persona y un jefe cada cuatro sectores. El ciclo continúa con mayor resistencia y presión enemiga, manteniendo límites en las velocidades y las cadencias.

Al superar un sector ganas créditos y eliges una de tres mejoras. Tienes **tres ranuras de equipo**: un módulo repetido aumenta de nivel, hasta cinco; uno nuevo ocupa una ranura libre o sustituye la que hayas seleccionado. Puedes continuar conservando tu equipo si ninguna oferta te interesa. Hay módulos de daño, cadencia, regeneración, casco, armadura, motor y misiles.

La **barra de vida empieza en 100**. Tras cinco segundos sin recibir daño, recuperas **2 puntos por segundo**. El módulo de regeneración añade 1,1 puntos por segundo por nivel; el casco aumenta la vida máxima y la armadura reduce el daño. Un impacto interrumpe la regeneración y activa una protección breve. Con la vida a cero termina la incursión.

Al perder, los módulos se reinician. Conservas los créditos, las skins desbloqueadas, la apariencia elegida para cada nave y tus récords. La partida activa no se guarda para continuarla después de cerrar.

## Hangar y Orbital Slots

Las tres naves tienen **nueve apariencias**, incluida la original. Las skins cambian la pintura, las franjas y el brillo de contorno; conservan las estadísticas y la geometría.

**Orbital Slots** cuesta 60 créditos del juego por giro. Muestra tres rodillos y puede entregar una skin o créditos; una skin repetida se compensa con créditos. Mientras queden apariencias por conseguir, se garantiza una nueva en un máximo de tres giros. El perfil nuevo empieza con 120 créditos. Los créditos se consiguen jugando y no hay compras con dinero real.

El progreso se guarda automáticamente en `%LOCALAPPDATA%/VGI/Galaga3D-Rogue/profile.v1`. El archivo lleva comprobación de integridad y se escribe mediante sustitución atómica. Si está dañado, el juego vuelve a los valores iniciales.

![Hangar y apariencia equipada](Capturas_final/11-hangar-equipped.png)

## Controles

| Pantalla | Acción | Tecla |
| --- | --- | --- |
| Menú o hangar | Elegir Flecha, Delta o Doble Motor | 1 / 2 / 3 |
| Menú o hangar | Empezar una incursión | Enter |
| Menú | Abrir el hangar | H |
| Menú o hangar | Abrir Orbital Slots | T |
| Hangar | Recorrer skins desbloqueadas | Q / E |
| Slots | Girar | Enter / Espacio |
| Slots | Ir al hangar tras el giro | H |
| Hangar o slots | Volver | Esc, al terminar la animación |
| Partida | Moverse en horizontal y subir o bajar | WASD / flechas |
| Partida | Disparar | Espacio |
| Partida | Elegir arma simple, doble, triple o misil | 1 / 2 / 3 / 4 |
| Partida | Misil especial | Q |
| Partida | Pausar | P / Esc |
| Pausa | Continuar / abandonar al menú | P / Esc |
| Mejoras | Elegir una oferta | 1 / 2 / 3; Enter elige la primera |
| Mejoras | Seleccionar ranura que se sustituirá | Z / X / C |
| Mejoras | Continuar conservando el equipo | Espacio |
| Resultados | Nueva incursión | R / Enter |
| General | Silenciar / activar audio | M |
| General | Ver la triangulación | F2 |
| General | Acceder al entorno docente | F10 |

## Las naves del 2D en el 3D

La base es nuestra adaptación del [Galaga3D anterior de Releases](https://github.com/aminelalam/VGI-Galaga/releases/tag/comparativa-2026-11-12), cuyo commit de origen es `cc3ced65878d21a25af445dcc3eb670e831aa792`. Conserva las mallas exactas utilizadas para generar las naves del 2D: proa hacia +Y, grosor en Z y escala uniforme 0,75 para encajarlas en el corredor 3D.

| Nave | Geometría | Forma original conservada |
| --- | --- | --- |
| Flecha | 92 triángulos, 6 piezas | Cuerpo azul y alas blancas |
| Delta | 94 triángulos, 7 piezas | Silueta triangular roja |
| Doble Motor | 114 triángulos, 7 piezas | Cuerpo verde y dos barquillas |

La fuente editable está en `Recursos_Galaga3D/blender/Naves_2D_fuente.blend`; el exportador es `Recursos_Galaga3D/scripts/exportar_naves_2d.py`. El manifiesto `Recursos_Galaga3D/modelos/procedencia_naves_2d.json` recoge hashes y comprobaciones de piezas cerradas, normales y vértices.

Se mantienen los OBJ/MTL, VAO/VBO/EBO, materiales, perspectiva y prueba de profundidad. Las trayectorias de entrada, picado y retorno usan Bézier; las colisiones recorren los segmentos de movimiento en XYZ. Las partículas añaden estelas, impactos, explosiones, anillos y regeneración, con un límite de 768 puntos y una pasada adicional. Las mallas estáticas se suben una vez a la GPU.

## Capturas y comprobaciones

La [galería final](Capturas_final/README.md) muestra menú, skins, rodillos, vida, mejoras, esquiva y jefes. Distingue las partidas recorridas con entradas normales de los estados preparados para revisar un efecto visual. Las capturas de la adaptación anterior siguen en `Capturas/`.

`build-demo.cmd` compila, ejecuta las pruebas de lógica y verifica el render OpenGL real. La comprobación gráfica recorre doce sectores con movimiento, disparos y elección de mejoras, prueba los controles MFC, contrasta las nueve skins sobre los píxeles de la nave y comprueba guardado, daño, regeneración, pausa y reinicio. El informe acompaña a las capturas. Es una verificación automática; no sustituye las pruebas con personas ni permite asegurar el mismo rendimiento en otros equipos.

## Compilar y estructura

Necesitas Windows x64 y Visual Studio 2022 o 2026 con C++ de escritorio, MFC y Windows SDK. Ejecuta `build-demo.cmd`. El script detecta el toolset instalado y usa la GPU del equipo. Para preparar la alternativa por software en un equipo sin controlador compatible:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-demo.ps1 -Verify -Package -SoftwareRenderer
```

La primera descarga de Mesa necesita conexión. La solución es `Entrega_Amin_VGI/entornsGrafics/Galaga3D.sln`.

Después de compilar, `powershell -ExecutionPolicy Bypass -File scripts/package-final.ps1` genera el ZIP en `dist/` y su SHA256, excluyendo registros y archivos de prueba.

- `Game3D`: simulación, sectores, vida, mejoras y premios.
- `GameView3D`: entrada, pausa, audio y guardado del perfil.
- `Renderer3D`, `Mesh3D` y shaders: mallas, iluminación y skins.
- `ParticleRenderer`: partículas con pool limitado.
- `Renderer2D`: menús y HUD adaptados a 16:9 y 4:3.
- `RogueProfileStorage`: persistencia; `DemoVerification` y `tests/Game3DTests.cpp`: comprobaciones.

El entorno docente sigue disponible mediante F10. Los documentos anteriores de `Actes/` describen la discusión de aquella fase. La implementación y su verificación se han preparado con asistencia de Codex.
