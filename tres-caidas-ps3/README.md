# Tres Caídas para PS3

El port usa C++11, PSL1GHT y el compilador PPU. La entrada está en
`src/main.cpp`. La simulación está en sim, world, tiles y cemetery. El perfil y
la interfaz de la cuenta están en profile y account. Los objetos y ejecutables antiguos de la raíz y de
`src` quedan fuera de la compilación. El identificador es `TCPS30001`.

## Versión 01.21

FULL independiente o PATCH sobre 01.20 de TCPS30001. Cuadrado solicita
cinco hilos SPU para profundidad, escalado, público y proyección de modelos.
Círculo conserva la referencia PPU. X y Triángulo siguen siendo experimentales.
No hay mediciones de 01.21 en RPCS3 ni en consola.

[Informe de arquitectura, pruebas y límites](validation/0121/README.md).

## Versión 01.20

FULL independiente o PATCH sobre FULL 01.19 del título TCPS30001.
Con Intel HD 5500 y OpenGL, Círculo sirve de referencia y Cuadrado activa SPU.
SELECT abre los tiempos. X y Triángulo conservan riesgo de cierre en ese entorno.
Al terminar un combate, X pide revancha y Cuadrado cambia de modo con el
mando que lo inició. START vuelve al lobby con cualquier mando conectado.

[Investigación, pruebas y límites](validation/0120/README.md).

## Versión 01.19

FULL independiente o PATCH sobre 01.18 del mismo título. Con Intel HD 5500
y OpenGL de RPCS3 20820, empezar por Círculo o Cuadrado. Las rutas X y
Triángulo siguen expuestas al fallo del decodificador de vértices de RPCS3.
Cuadrado pide SPU para reducción de profundidad y escalado. X pide SPU para
visibilidad y animación, con recuperación en PPU. SELECT muestra los contadores.
[Registro, arquitectura y pruebas](validation/0119/README.md).

## Versión 01.18

FULL independiente o PATCH sobre 01.17 para TCPS30001. X solicita RSX con
skinning en GPU y visibilidad SPU. Triángulo usa RSX y skinning en PPU.
Círculo conserva PPU y DMA. Cuadrado solicita SPU para profundidad y escalado.
SELECT activa los contadores. En combate con X, comprobar VRUN después del
primer cuadro. La ejecución en consola y RPCS3 queda pendiente.
[Arquitectura, mediciones y pruebas](validation/0118/README.md).

## Versión 01.15

Instalar FULL o aplicar PATCH sobre FULL 01.14 (0d381dc).
Círculo usa PPU y Cuadrado solicita la SPU con recuperación automática.
SELECT muestra el diagnóstico. Los escenarios estáticos de los mapas
2 a 6 usan índices y posiciones residentes al activar RSX.
[Mediciones y límites de la validación](validation/0115/README.md).

## Versión 01.14

Instalar FULL o aplicar PATCH sobre FULL 01.13 (10fa51e).
El combate por software solapa el primer luchador con el escenario.
SELECT muestra las fases de SALA, el hilo auxiliar y el arranque de la
SPU solicitada con Cuadrado. Círculo mantiene PPU + DMA.
[Pruebas y lectura del panel](validation/0114/README.md).
La ejecución SPU, los FPS de consola y la salida RSX siguen sin validar.

## Versión 01.13

Instalar FULL o aplicar PATCH sobre FULL 01.12 (9e5dc28). El parche añade
wide.argb. El Lobby utiliza 1216 × 684 y conserva 32 columnas y 18 filas
de margen por lado en 720p. El Vestidor guarda las dos cámaras y reutiliza
tarjetas entre categorías.

Círculo mantiene PPU + DMA. Cuadrado solicita una SPU para componer el tercio
inferior de la salida central, también durante el combate. SELECT indica
SPU+DMA o SPU ERR si se volvió a PPU. ESC incluye la espera SPU y la copia.
Las dos rutas RSX siguen en X y Triángulo. El SDK necesita los compiladores
PPU y SPU, incluso para generar el EBOOT normal.
[Validación y límites](validation/0113/README.md) · [Matriz](EQUIVALENCIA.md).

## Versión 01.12

Instalar FULL o aplicar PATCH al FULL 01.11 cab52f2.
En PPU + DMA el Lobby y la Tienda procesan dos luchadores secundarios
en paralelo. El contorno se compone con AltiVec también en combate.
El prototipo SPU se compila por separado y no se activa en el juego.
[Pruebas, comparación visual y límites](validation/0112/README.md).

## Versión 01.11

Instalar el FULL o aplicar el PATCH al FULL 01.10 (727e43d).
El parche incluye EBOOT, PARAM.SFO y el icono sin cambios. Requiere los
datos de 01.10. En PPU + DMA el contorno usa un segundo hilo y el HUD
del Vestidor distribuye los grupos entre los dos bordes seguros.
[Mediciones, capturas y límites de la validación](validation/0111/README.md).

## Versión 01.10

Base FULL 01.09 (60e556d). El PATCH actualiza el ejecutable, el icono,
los metadatos y vest.bin. Las 528 tarjetas se comprimen individualmente.
La [validación de 01.10](validation/0110/README.md) explica el panel SELECT,
las mediciones del PC y la comparación con el Vestidor original.
El escenario del Vestidor ocupa 1216 × 684 en la salida de 720p.
Los controles y el luchador conservan su escala en el centro.

## Versión 01.09

La [comparación del Vestidor](validation/0109/README.md) usa el módulo original
y el framebuffer PPU en PC. La verificación de RSX y de rendimiento requiere
probar el paquete. La base del PATCH es FULL 01.08 a825026.

Desde esta carpeta, con Pillow y el entorno QEMU instalado, ejecutar
`python build_vm.py ../../work --no-publish`. Se generan los programas de
modelo y Vestidor con rsx-cgc y el recurso vest.bin desde assets/vest.
El FULL y el PATCH se generan en build. Usar la opción --package-only
únicamente con un EBOOT de esta misma versión.

Para regenerar los recursos fuente se necesita Playwright y Edge con WebGL 2.
Ejecutar `python vest_assets.py ../original/modulerized` con la carpeta de
caché build/vest-fit vacía al cambiar la referencia. Para reconstruir solo
el flujo de datos de PS3 desde las fuentes ya extraídas basta
`python vest_pack.py`. El juego no ejecuta JavaScript.

## Versión 01.06

La [matriz funcional](EQUIVALENCIA.md) distingue comparaciones modulares,
pruebas de host y lo pendiente de verificar en PS3. El paso lógico es de
120 Hz. No hay mediciones de rendimiento en consola.

- En el lobby, R1 abre los ajustes. Cruz cambia música, efectos
  y público, movimiento reducido o la asignación de salto y tope. También permite cambiar luces y ruta gráfica. La ruta se elige al arrancar y las otras cinco opciones se guardan en ajustes.dat. Círculo
  vuelve. Durante una partida, START en un mando libre puede sustituir
  a un jugador local desconectado.
- En la tienda se ve el traje o festejo antes de comprar. Feria alterna los
  dos trajes con el trompo. L1/R1 seleccionan el modelo de la tienda. En las misiones sin terminar, Cruz reproduce
  la acción de prueba +1 del original. Al completar la meta, otra pulsación
  cobra los XP una sola vez.
- El selector de modos conserva la selección manual. Triángulo sortea
  el mapa. Cruz adelanta el sorteo y Círculo lo cancela. La cámara de
  juego sigue la dispersión de los luchadores y acerca la victoria.
- En el lobby, Cuadrado abre la tienda y Triángulo el pase. Izquierda y derecha cambian
  de sección en la tienda y en misiones. Arriba y abajo recorren los artículos. En el pase usa la cruceta para nivel y pista, L1/R1 para cambiar de sección y Cuadrado para cobrar todo. L1 en el lobby abre misiones. Cruz compra, cobra o equipa el
  título o marco seleccionado. Círculo vuelve al lobby. Las compras descuentan fichas
  al pulsar Cruz, salvo el Pase Oro que pide confirmación. Con menos de 500
  fichas se ofrece la prueba gratuita persistente de V3. En las pistas Libre y
  Oro, Cuadrado cobra todos los premios disponibles en ambas pistas. En el editor puedes probar cualquier traje. START cancela la edición.
- En la selección de modo, L1 y R1 cambian de escenario. En el Panteón, el pan
  reduce los impulsos durante ocho segundos. Un tope puede romper una calaca.
- Si quedas eliminado y siguen luchando otros dos, mueve la mira y pulsa Cruz
  o Círculo para lanzar un jitomate. Cuando esté gris debes esperar la recarga.
- El perfil local alterna entre `perfil-a.dat` y `perfil-b.dat` en USRDIR. Se comparte
  entre los mandos. Los instaladores no contienen esos archivos.

## Cambios 01.08 en validación

- `L2` abre explícitamente el Vestidor desde el lobby. La vista tiene las
  categorías Luchador, Trajes y Festejos; la cruceta navega por las cuadrículas,
  Cruz abre o equipa y Triángulo cambia de luchador. `Círculo` vuelve primero de
  una categoría a las categorías y sólo después sale al lobby. Los artículos
  todavía bloqueados no se pueden equipar.
- En las pistas del pase, Triángulo cambia el luchador de prueba y la selección
  se conserva al navegar o reabrir el pase. Cruz reclama una recompensa nueva;
  al pulsar de nuevo una recompensa ya reclamada equipa el traje o festejo,
  o activa/desactiva un título o marco. La cruceta sólo cambia nivel y pista.
- Las partidas actualizan por separado jugar, terminar, ganar y luchar en el
  Panteón, y el pase recibe el XP de la referencia modular.
- La barra superior sigue la pestaña activa y muestra el total de recompensas
  y misiones reclamables. Las capturas nativas se guardan para revisión;
  todavía no se afirma igualdad píxel a píxel con la referencia web.

El Vestidor genera la escena en `src/dressing.inc`. Las rutas RSX usan
`shaders/dressing.vp` y `shaders/dressing.fp`. La ruta CPU proyecta las
mismas piezas y resuelve el halo con geometría. La tienda conserva sus
fondos 01.07. Véanse la [validación 01.08](validation/0108-native/README.md)
y la [matriz funcional](EQUIVALENCIA.md).

Para repetir las pruebas desde esta carpeta en Windows con MinGW y Python
con Pillow, usa los siguientes comandos. El último requiere conservar el
árbol de preparación de la versión 01.07 y su PKG junto a la carpeta pkg.

```powershell
mingw32-make test ORIGINAL=../original/modulerized
python tests/session.py
python tests/compare108.py
python build_vm.py ../../work --no-publish
python tests/rsx108.py
python tests/overlay108.py RUTA_0107/build/pkg
```

## Generar el instalador

- En Linux con PS3DEV, PSL1GHT, FreeType y zlib para PPU, ejecuta
  `make -j4 pkg`. Se necesitan las utilidades `sprxlinker`, `make_self_npdrm`,
  `sfo`, `pkg`, `package_finalize` y `rsx-cgc` (variable `RSX_CGC`). La ruta predeterminada es
  `/usr/local/ps3dev`. Puedes definir PS3DEV y PSL1GHT para cambiarla.
- En este equipo ejecuta `build.bat`. Con Python 3 y el entorno local
  de QEMU en `../../work`, compila sin WSL. PS3VM permite indicar otra
  ruta al entorno preparado. Si falta la imagen, el script usa WSL.
  La imagen Linux, el SDK y las herramientas anfitrionas quedan fuera
  de Git. Para compilar desde un clon limpio usa la opción de Linux.

En Windows, build.bat publica en el escritorio real tras verificar PARAM.SFO,
recursos, cabecera e integridad. Los instaladores FULL van a pkgs. QEMU genera
en patches la actualización sobre 01.05 con el mismo EBOOT, PARAM.SFO, icono, lobby.argb, atlas.bin y scenery.bin
que FULL. Conserva el arranque HG de la instalación en disco y depende de
cinco archivos sin cambios de la base. Para instalaciones nuevas usa FULL.
El nombre identifica el commit y distingue
cambios locales. Se compara SHA-256 y se conservan las versiones anteriores.
QEMU escribe `build/tres-caidas-ps3-01.06.pkg` y su variante `-patch.pkg`. Incluye la fuente y el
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
XRGB y conversión de audio. La física avanza en pasos de 1/120 s.
El ritmo de presentación depende del tiempo que tarda en dibujarse cada cuadro.

La prueba diferencial usa Node y el HTML histórico. Tras compilar las pruebas,
ejecuta también `node tests/equivalence.cjs RUTA_V3` para la referencia principal
modular y `python tests/inventory.py RUTA_V3` para el inventario. Para regenerar
`assets/season.bin` ejecuta `python props.py` con Edge, Playwright y Pillow. El archivo
contiene dos texturas y catorce mallas que se incorporan al EBOOT.

Para repetir las verificaciones en Windows desde esta carpeta, ejecuta en PowerShell

```powershell
python build_vm.py ../../work --no-publish *> build/release106.log
python tests/release.py build/release106.log
```

La segunda orden compara el listado anterior a la finalización con los árboles
de distribución, valida el SFO y los recursos de 01.05 y revisa la cabecera
y suma interna de cada PKG final. Añade `--publish` para copiar ambos al escritorio.

## Lobby y presentación

El lobby muestra desde el inicio a Ajolote, Nopalón y Tecolote. La cruceta
destaca al luchador de cada plaza. Los modelos y animaciones se calculan
en C++. La placa de fondo de 960 × 720 conserva el escenario y el logotipo.
El compositor calcula el nivel, las fichas, los avisos, las coronas y las
plazas en cada cuadro. Los retratos dependen del luchador y del traje.
El atlas incluye las fotografías de G3, los emblemas de bpEmblemSVG y las
fuentes Barlow Semi Condensed, Titan One y League Gothic.

Los recursos convertidos están versionados. Para regenerarlos, con Python,
Playwright, Pillow, fontTools y Brotli, ejecuta desde esta carpeta en PowerShell.
El navegador temporal trabaja con respuestas locales y sin salida de audio.
Las fotos, partículas y la placa pueden variar por el estado de la animación.

```powershell
$src = "$HOME/Downloads/TRESCAIDASACTUALIZADO13"
$edge = "C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"
python cards.py "$src" "$edge"
python cards.py "$src" "$edge" --scenery
python emblems.py "$src" "$edge"
python atlas.py "$src"
python scenery.py
mingw32-make test ORIGINAL="$src"
python tests/session.py
```

Los seis modelos usan los vértices, normales, colores, índices y matrices
de enlace del HTML. El instalador guarda los recursos en USRDIR bajo
TCPS30001. Los datos de 01.01 siguen siendo válidos.

## Vídeo desde 01.02

El selector de arranque se presenta por DMA antes del primer shader.

| Botón | Ruta | Trabajo |
|---|---|---|
| Cruz | PPU+RSX | La PPU transforma posiciones y normales. RSX proyecta, ilumina y rasteriza. |
| Triángulo | GPU+RSX | RSX también aplica las matrices de los 19 huesos. |
| Círculo | PPU+DMA | Respaldo sin programas de vértices. |

En el lobby, L1 + R1 + SELECT recorre las tres rutas en ese orden. SELECT
muestra el diagnóstico. Si falla la reserva inicial para RSX se usa el
respaldo. En Linux, `make clean && make COMPAT=1 pkg` excluye la ruta RSX.
Vuelve a limpiar antes de cambiar de configuración.

En la Intel HD 5500 con OpenGL 4.4.0 Build 20.19.15.5171 y RPCS3
0.0.44-20798, elige **Círculo** si tienes el fallo de compilación de
`sext`. Ambas rutas RSX pueden congelarse en el primer dibujo en ese
controlador. El menú permite volver a elegir al reiniciar. El juego usa
PSL1GHT y programas Cg nativos. Ningún PKG instala o requiere cambios
en el emulador.

### Diagnóstico de GLSL 4.30

En 01.05, `python tests/gl430.py --probe` consulta GL_COMPILE_STATUS
con tres shaders mínimos sin ejecutar el emulador. El controlador Intel
indicado rechazó mix entero y aceptó operandos flotantes y selecciones
por componente. Cambiar el programa Cg del juego no controla el GLSL
del lector de atributos del emulador.

`python tests/gl430.py RUTA_AL_LOG` compila en Windows el programa
8CAA542CC7EE9955.vp de un registro anterior. El lector de atributos
de [RPCS3](https://github.com/RPCS3/rpcs3/blob/468c065c/rpcs3/Emu/RSX/GL/GLVertexProgram.cpp)
se inserta también con índices de hueso fijos. El shader capturado falló
al fijar el descriptor a FLOAT32, FLOAT16, UNORM8, SINT16 y COMP32.
Incluso dejar el lector sin usar falló. Convertir ambos operandos de
`_select` a vec4 en `sext` permitió compilar el shader en esa Intel.
El diagnóstico solo cambia copias en memoria. Estos resultados no miden
el rendimiento ni prueban el juego en ejecución.

### Motor nativo

- Dos bloques mapeados de 13 MiB alternan por flip. Cada uno reserva
  8 MiB para el escenario o el fondo DMA, tres áreas de 1 MiB para los
  luchadores y 2 MiB para la textura de interfaz. La ruta híbrida compara
  las matrices por hueso, modelo, jugador y bloque antes de escribir.
  Los índices de 16 bits, las mallas de reposo y los colores por traje
  permanecen en memoria local del RSX. El programa híbrido usa ATTR0,
  ATTR2, ATTR3, ATTR4 y ATTR5 en F32 y constantes dinámicas c0 a c6. La ruta de skinning RSX usa esos mismos
  atributos y constantes c0 a c9. El coste adicional es un dibujo por
  hueso no vacío en cada pasada, con índices absolutos alineados a 128 bytes.
  La UI escribe 640 × 480 píxeles ARGB en memoria Cell mapeada.
  El shader canvas muestrea esa región con un cuadrilátero por cuadro.
  gpu_ui_lost señala una superficie inválida en el último envío de UI.
- La PPU calcula visibilidad y luz plana de la arena. En modo acelerado
  envía cielo, arena, cuerdas, losas y cinturón en un lote de triángulos.
  RSX recorta las mallas en coordenadas homogéneas y comparte Z24S8 con
  los personajes. Un segundo lote mezcla efectos y sombras elípticas tras
  los opacos con prueba de profundidad y sin escritura de Z. El contorno
  también evita escribir Z. Se atenúan los reflejos y el borde claro.
- El lobby conserva la captura original y transfiere su fondo por DMA.
  Todas las rutas usan 912 × 684 centrados en 1280 × 720, con 18 píxeles
  libres arriba y abajo. La interfaz dinámica conserva el alfa al combinar
  paneles y texto. Los patrones de los trajes se interpolan por vértice.
- La simulación avanza a 120 Hz. No se repartió trabajo entre SPU sin
  mediciones que justifiquen las transferencias y la sincronización.
  Quedan pendientes las pruebas en consola y en RPCS3.

### Detalle y reproducción

`python lod.py` genera `assets/lod.bin` a partir de `roster.bin`. Contrae
aristas cortas de color coincidente y normales cercanas, comprueba vecinos
y orientación, y mantiene los índices de la cabeza, ojos, pupilas, cejas,
mandíbula, orejas, capa y cola. El cuerpo usa el nivel reducido a más de
10 unidades, salvo el destacado del lobby. La tabla excluye el contorno.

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
antes de cambiar de compilador. Cada dibujo de model.vp usa un hueso en c0–2, la matriz de cámara en c3–6,
el ojo en c7, el estilo en c8 y el rebote en c9. Los literales ocupan c10–11.
En world.vpo se omite el hueso y todos los demás índices bajan tres posiciones.
La máscara de entrada de ambos programas es 0x3D. ATTR4 lleva UV y ATTR5 las máscaras.

### Medición en RPCS3

Instala el PKG completo. Compara con el respaldo usando la misma resolución,
controlador y configuración. Tras calentar la caché, mide 30 segundos en
el lobby inicial, en el editor y en una partida de tres luchadores. SELECT
muestra ruta, FPS, tiempo medio de cuadro, triángulos de luchadores
incluido el contorno RSX, llamadas de dibujo RSX incluida la interfaz, milisegundos de preparación PPU desde
el inicio del render y espera del flip anterior. Los tiempos se promedian
cada segundo. La espera incluye VSync y no mide exclusivamente GPU.
El panel añade trabajo de interfaz. Contrasta también con el contador de
RPCS3 sin el panel. Para 60 FPS el presupuesto total es 16,67 ms por cuadro.
Verifica pies, botones inferiores, pestañeo, cambios de traje y contornos.

Ejecuta también `python tests/assets.py` para comprobar los índices por
hueso, los atributos y constantes de los shaders y la proyección de las
tres raíces a menos de cinco píxeles de los centros de los podios.
