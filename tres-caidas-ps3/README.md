# Tres Caídas para PS3

El port usa C++11, PSL1GHT y el compilador PPU. El juego está en
`src/main.cpp`. Los objetos y ejecutables antiguos de la raíz y de
`src` quedan fuera de la compilación. El identificador es `TCPS30001`.

## Generar el instalador

- En Linux con PS3DEV, PSL1GHT, FreeType y zlib para PPU, ejecuta
  `make -j4 pkg`. Se necesitan las utilidades `sprxlinker`, `make_self_npdrm`,
  `sfo`, `pkg` y `package_finalize`. La ruta predeterminada es
  `/usr/local/ps3dev`. Puedes definir PS3DEV y PSL1GHT para cambiarla.
- En este equipo ejecuta `build.bat`. Con Python 3 y el entorno local
  de QEMU en `../../work`, compila sin WSL. PS3VM permite indicar otra
  ruta al entorno preparado. Si falta la imagen, el script usa WSL.
  La imagen Linux, el SDK y las herramientas anfitrionas quedan fuera
  de Git. Para compilar desde un clon limpio usa la opción de Linux.

El paquete queda en `build/tres-caidas-ps3.pkg`. Incluye la fuente y el
audio en el ejecutable, el icono y PARAM.SFO. La salida está destinada a
RPCS3 y a consolas que admitan paquetes homebrew. La prueba en el emulador
no garantiza el funcionamiento en una PS3 física.

## Controles

1. Elige una casilla con la cruceta y pulsa Cruz para unirte. Cambia
   de luchador con la cruceta, de aspecto con Círculo y de festejo con
   Cuadrado o Triángulo. Pulsa Cruz para confirmar.
2. En el lobby, START abre el selector. Arriba y abajo cambian de fila.
   Izquierda y derecha ajustan el objetivo o el rival. Cruz inicia la partida.
   VS AI añade dos CPU. VS OP necesita al menos dos mandos.
3. En combate, usa la cruceta o el stick izquierdo. Cruz salta y otra
   pulsación en el aire ejecuta la plancha. Círculo da un tope.
   L1 y R1 cambian el zoom. SELECT alterna el contador de FPS.
4. START regresa al lobby. En tiempo infinito abre una pausa desde la
   que puedes terminar la lucha con Cruz o continuar con Círculo.

Chile acelera la carrera y los topes. Tamal aumenta el tamaño y la resistencia,
y la plancha también daña las losas vecinas. Silla potencia el siguiente
tope que conecte. En Rondas las losas rotas no vuelven hasta el reinicio.

## Pruebas

Usa `mingw32-make test` en Windows con MinGW o `make test` en Linux.
Las pruebas comprueban impactos, losas, potenciadores, profundidad, color
XRGB y conversión de audio. La física avanza en pasos de 1/60 s.
El ritmo de presentación depende del tiempo que tarda en dibujarse cada cuadro.

## Lobby y presentación

El lobby muestra desde el inicio a Ajolote, Nopalón y Tecolote. La cruceta
destaca al luchador de cada plaza. Los modelos y animaciones se calculan
en C++ sobre una capa fija del escenario. Los seis retratos forman parte
de esa capa. La selección se realiza con el mando en el editor.

`assets/lobby.argb` contiene 640 × 480 píxeles ARGB en orden de bytes de
la PPU. Procede del HTML local a 960 × 720 con los grupos de luchadores,
la cabecera interactiva, el nivel, el pase, las plazas y el botón de inicio
ocultos durante la exportación. Conserva el logo, el público, las luces,
las plataformas y los retratos. Los focos de esta capa son estáticos.

La PPU rasteriza el cuadro. Si GCM permite mapear el búfer de 2 MiB, el
RSX transfiere las filas a la memoria de vídeo mediante DMA antes del
flip. Si el mapeo falla se usa la copia por CPU. SELECT muestra los FPS.
