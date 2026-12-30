# Tres CaÃ­das para PS3

El port usa C++11, PSL1GHT y el compilador PPU. El juego estÃ¡ en
`src/main.cpp`. Los objetos y ejecutables antiguos de la raÃ­z y de
`src` quedan fuera de la compilaciÃ³n. El identificador es `TCPS30001`.

## Generar el instalador

- En Linux con PS3DEV, PSL1GHT, FreeType y zlib para PPU, ejecuta
  `make -j4 pkg`. Se necesitan las utilidades `sprxlinker`, `make_self_npdrm`,
  `sfo`, `pkg` y `package_finalize`. La ruta predeterminada es
  `/usr/local/ps3dev`. Puedes definir PS3DEV y PSL1GHT para cambiarla.
- En este equipo ejecuta `build.bat`. Con Python 3 y el entorno local
  de QEMU en `../../work`, compila sin WSL. PS3VM permite indicar otra
  ruta al entorno preparado. Si falta la imagen, el script usa WSL.
  La imagen Linux, el SDK y las herramientas anfitrionas quedan fuera
  de Git. Para compilar desde un clon limpio usa la opciÃ³n de Linux.

El paquete queda en `build/tres-caidas-ps3.pkg`. Incluye la fuente y el
audio en el ejecutable, el icono y PARAM.SFO. La salida estÃ¡ destinada a
RPCS3 y a consolas que admitan paquetes homebrew. La prueba en el emulador
no garantiza el funcionamiento en una PS3 fÃ­sica.

## Controles

1. Elige una casilla con la cruceta y pulsa Cruz para unirte. Cambia
   de luchador con la cruceta, de aspecto con CÃ­rculo y de festejo con
   Cuadrado o TriÃ¡ngulo. Pulsa Cruz para confirmar.
2. En el lobby, START abre el selector. Arriba y abajo cambian de fila.
   Izquierda y derecha ajustan el objetivo o el rival. Cruz inicia la partida.
   VS AI aÃ±ade dos CPU. VS OP necesita al menos dos mandos.
3. En combate, usa la cruceta o el stick izquierdo. Cruz salta y otra
   pulsaciÃ³n en el aire ejecuta la plancha. CÃ­rculo da un tope.
   L1 y R1 cambian el zoom. SELECT alterna el contador de FPS.
4. START regresa al lobby. En tiempo infinito abre una pausa desde la
   que puedes terminar la lucha con Cruz o continuar con CÃ­rculo.

Chile acelera la carrera y los topes. Tamal aumenta el tamaÃ±o y la resistencia,
y la plancha tambiÃ©n daÃ±a las losas vecinas. Silla potencia el siguiente
tope que conecte. En Rondas las losas rotas no vuelven hasta el reinicio.

## Pruebas

Usa `mingw32-make test` en Windows con MinGW o `make test` en Linux.
Las pruebas comprueban impactos, losas, potenciadores, profundidad, color
XRGB y conversiÃ³n de audio. La fÃ­sica avanza en pasos de 1/60 s.
El ritmo de presentaciÃ³n depende del tiempo que tarda en dibujarse cada cuadro.

## Lobby y presentaciÃ³n

El lobby muestra desde el inicio a Ajolote, NopalÃ³n y Tecolote. La cruceta
destaca al luchador de cada plaza. Los modelos y animaciones se calculan
en C++ sobre una capa fija del escenario. Los seis retratos forman parte
de esa capa. La selecciÃ³n se realiza con el mando en el editor.

El fondo de 960 Ã— 720 se exporta del HTML junto con la cabecera, los
retratos, el nivel, el pase, las monedas y los botones. Estos indicadores
son estÃ¡ticos. Los nombres se componen desde una capa independiente.
Los seis modelos usan los vÃ©rtices, normales, colores, Ã­ndices y matrices
de enlace del HTML. El instalador guarda los recursos en USRDIR bajo
TCPS30001. Para actualizar hay que instalar el paquete completo.

## Compatibilidad grÃ¡fica

La compilaciÃ³n predeterminada usa COMPAT=1. La PPU rasteriza los personajes,
la arena y la interfaz dinÃ¡mica a 640 Ã— 480. Compone el resultado con el
fondo a 960 Ã— 720 y el RSX transfiere el cuadro por DMA al centro de una
salida de 1280 Ã— 720. Se conservan las proporciones 4:3. SELECT muestra
los FPS. El coste de rasterizar todas las mallas en la PPU puede ser alto.

Este modo evita la carga de texturas del RSX. En RPCS3 0.0.44-20798 con
Intel HD 5500 y OpenGL 4.3 esa operaciÃ³n activÃ³ un programa interno que
solicita GLSL 4.50. La ruta experimental con shaders sigue disponible
en Linux mediante `make clean` y despuÃ©s `make COMPAT=0 pkg`. Al cambiar
de modo hay que limpiar los objetos, ya que comparten directorio.

Los archivos de assets ya estÃ¡n generados. Para renovarlos desde el HTML,
ejecuta `python extract.py` y `python dress.py` con Playwright, Edge,
Pillow, fontTools y Brotli. La variable EDGE permite indicar el ejecutable.
La extracciÃ³n se hace en memoria sin sobrescribir el HTML. Para regenerar
los programas experimentales usa `python shaders.py RUTA_A_RSX-CGC`.
## Renderizado RSX y compatibilidad

La compilación normal usa `COMPAT=0`. La PPU anima los huesos y dibuja la
arena, los efectos y los controles 2D. El RSX dibuja a los luchadores en
3D sobre el fondo transferido por DMA. Se reservan 18 píxeles arriba y
abajo de la salida 1280 × 720. Escenario, personajes e interfaz comparten
el rectángulo 4:3 de 912 × 684. La cámara del lobby usa los 34 grados del
HTML y la posición muestreada durante la extracción. Los tres puntos de
apoyo corresponden a los podios de la captura fija. El destacado usa una
pose de reposo en lugar del salto de victoria.

En la HD 5500, RPCS3 0.0.44-20798 con OpenGL 4.3 solicitó GLSL 4.50 al
cargar texturas. Esta ruta evita las llamadas a rsxLoadTexture y los
samplers. El código Cg se compila para RSX. RPCS3 decide el GLSL emitido
y sus programas internos. La compatibilidad en ese controlador y los FPS
siguen pendientes de prueba. Para recuperar la rasterización PPU en Linux
usa `make clean && make COMPAT=1 pkg`. Limpia también antes de volver al
modo normal. La ruta PPU conserva el encuadre antiguo de 960 × 720.

### Costes y decisiones

- El lobby anterior proyectaba y sombreaba cada vértice en PPU, recorría
  143 596 triángulos de los tres primeros personajes y buscaba bordes
  vecinos al componer 691 200 píxeles por cuadro. El coste se deduce del
  código y los recursos. No se ha perfilado el controlador.
- Se ordenan los vértices por hueso una vez, se resta el pivote y se
  cargan posiciones, normales e índices de 16 bits en memoria local RSX.
  El peso único de cada vértice permite usar tres filas por hueso. Cada
  luchador recibe 912 bytes de matrices por cuadro. El programa de vértices
  selecciona las filas mediante ATTR1. Los colores de cada traje se
  calculan al primer uso y quedan residentes. El patrón se interpola
  entre vértices, con menos detalle que una textura por fragmento.
- El cuerpo usa una llamada indexada por personaje. Antes, la variante
  experimental enviaba hasta 19 por pasada. El contorno usa una segunda
  llamada con caras delanteras descartadas e índices reducidos. Se omite
  en las figuras atenuadas y a partir de 20 unidades. El lobby inicial
  envía cuatro llamadas de personajes. La interfaz dinámica se agrupa en
  una llamada de quads por tramos de color. El límite es 54 613 tramos.
- La luz, el brillo, el rebote de color y el borde siguen aproximaciones
  por vértice de las fórmulas del HTML. Las sombras del podio son elipses
  de contacto. La arena conserva su propia profundidad por software, así
  que puede haber diferencias de oclusión con objetos de primer plano.
  Las miradas y guiños reproducen parte de las expresiones del lobby.
- Dos áreas de memoria mapeada permiten preparar el cuadro siguiente
  mientras se presenta el anterior. Solo se espera el flip previo antes
  de encolar otro. El fondo del lobby se recompone al cambiar la selección.
  Sigue habiendo una copia DMA de 2 495 232 bytes por cuadro. En combate
  también hay rasterización y escalado de la arena en PPU.
- No se añadió trabajo SPU. Con el skinning en RSX, trasladar 19 matrices
  por personaje a una tarea SPU añadiría comunicación y sincronización.
  Si el tiempo PPU en combate es alto, conviene medir la arena y el
  escalado por separado antes de repartir bloques entre SPU.

### Detalle y reproducción

`python lod.py` genera `assets/lod.bin` a partir de `roster.bin`. Contrae
aristas cortas de color coincidente y normales cercanas, comprueba vecinos
y orientación, y mantiene los índices de la cabeza, ojos, pupilas, cejas,
mandíbula, orejas, capa y cola. El cuerpo usa el nivel reducido a más de
10 unidades, salvo el destacado del lobby. Los conteos excluyen el contorno.

| Luchador | Original | Reducido |
|---|---:|---:|
| Ajolote | 48 396 | 43 142 |
| Nopalón | 48 820 | 43 558 |
| Tecolote | 46 380 | 40 274 |
| Catrina | 56 316 | 48 684 |
| Jaguar | 56 028 | 49 918 |
| Tlacuache | 44 220 | 38 966 |

Los recursos están incluidos. Para renovar las mallas ejecuta
`python extract.py`, `python dress.py` y `python lod.py` con Playwright,
Edge, Pillow, fontTools y Brotli. EDGE indica el ejecutable. El HTML se
instrumenta en memoria. Si cambian los tamaños, actualiza las validaciones
en roster.h y gpu.cpp. Para recompilar los programas usa
`python shaders.py RUTA_A_RSX-CGC`. Comprueba los registros de model.vp
antes de cambiar de compilador. Los huesos usan c0–56, la cámara c57–61,
el estilo c62 y el rebote c63.

### Medición en RPCS3

Instala el PKG completo. Compara con el respaldo usando la misma resolución,
controlador y configuración. Tras calentar la caché, mide 30 segundos en
el lobby inicial, en el editor y en una partida de tres luchadores. SELECT
muestra FPS, triángulos del cuerpo, milisegundos de preparación PPU desde
el inicio del render y espera del flip anterior. Los tiempos se promedian
cada segundo. La espera incluye VSync y no mide exclusivamente GPU.
El panel añade trabajo de interfaz. Contrasta también con el contador de
RPCS3 sin el panel. Para 60 FPS el presupuesto total es 16,67 ms por cuadro.
Verifica pies, botones inferiores, pestañeo, cambios de traje y contornos.

Ejecuta tambiÃ©n `python tests/assets.py` para comprobar los Ã­ndices por
hueso, los atributos y constantes de los shaders y la proyecciÃ³n de las
tres raÃ­ces a menos de cinco pÃ­xeles de los centros de los podios.
