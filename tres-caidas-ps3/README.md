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

El fondo de 960 × 720 se exporta del HTML junto con la cabecera, los
retratos, el nivel, el pase, las monedas y los botones. Estos indicadores
son estáticos. Los nombres se componen desde una capa independiente.
Los seis modelos usan los vértices, normales, colores, índices y matrices
de enlace del HTML. El instalador guarda los recursos en USRDIR bajo
TCPS30001. Para actualizar hay que instalar el paquete completo.

## Compatibilidad gráfica

La compilación predeterminada usa COMPAT=1. La PPU rasteriza los personajes,
la arena y la interfaz dinámica a 640 × 480. Compone el resultado con el
fondo a 960 × 720 y el RSX transfiere el cuadro por DMA al centro de una
salida de 1280 × 720. Se conservan las proporciones 4:3. SELECT muestra
los FPS. El coste de rasterizar todas las mallas en la PPU puede ser alto.

Este modo evita la carga de texturas del RSX. En RPCS3 0.0.44-20798 con
Intel HD 5500 y OpenGL 4.3 esa operación activó un programa interno que
solicita GLSL 4.50. La ruta experimental con shaders sigue disponible
en Linux mediante `make clean` y después `make COMPAT=0 pkg`. Al cambiar
de modo hay que limpiar los objetos, ya que comparten directorio.

Los archivos de assets ya están generados. Para renovarlos desde el HTML,
ejecuta `python extract.py` y `python dress.py` con Playwright, Edge,
Pillow, fontTools y Brotli. La variable EDGE permite indicar el ejecutable.
La extracción se hace en memoria sin sobrescribir el HTML. Para regenerar
los programas experimentales usa `python shaders.py RUTA_A_RSX-CGC`.
