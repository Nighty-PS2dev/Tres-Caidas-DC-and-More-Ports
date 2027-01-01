# Tres Caídas para PS3 · 01.14

Base 10fa51e. FULL autónomo o PATCH sobre 01.13. TCPS30001.
El parche incluye el icono idéntico, PARAM.SFO y USRDIR/EBOOT.BIN.
Los trece recursos del juego se conservan. Sin ejecución de RPCS3 ni
pruebas en PS3 física. La meta de 16,67 ms sigue abierta.

## Cómo interpretar SELECT

Círculo omite la SPU. Cuadrado solicita un grupo de un hilo. Se inicializa
LV2 con el par 6,0 de los ejemplos de PSL1GHT. Solo se crea un trabajador.
El ELF integrado tiene alineación de 128 bytes. Los cuatro argumentos son
direcciones efectivas de imagen, fondo, salida privada y confirmación.
Los nombres incluyen el NUL del SDK. INIT, ELF, GROUP, THREAD, CONFIG,
START y PING identifican la llamada LV2. El hexadecimal corresponde a
la llamada, incluido SIGNAL durante un cuadro. EA indica alineación inválida.

- BOOT espera hasta dos segundos la escritura inicial del identificador 1.
  Si falta, todavía no se ha probado la señal. Inicio de ejecución y primer
  DMA no pueden aislarse más con este canal.
- PONG espera un segundo el identificador 2 después de la señal. DATA indica
  que no coinciden las 32 palabras transformadas por el programa SPU.
  READY confirma la prueba, RUN confirma un trabajo de composición.
- J muestra terminados/enviados, A el último identificador confirmado,
  T las esperas vencidas y R los trabajos recuperados en PPU. La prueba
  de arranque queda fuera de J. WAIT limita la espera residual a 500 ms
  en el primer trabajo y 50 ms después. En caso de error se inhabilita
  el servicio durante la sesión. La salida tardía queda en memoria privada.
- DMA en bytes y ticks corresponden al último trabajo confirmado. Se leen
  los ticks del decrementador alrededor de scaleBand, incluidos los DMA
  y sus esperas. No incluye la notificación de 128 bytes, la espera PPU
  ni la copia final. El modelo de PC transfiere 1.284.864 bytes en juego
  y 2.405.888 en Lobby. Dos bloques ocupan 89.088 bytes de memoria local.
  Cada transferencia individual cabe en 16 KiB.
- En la línea de tiempos SPU mide espera PPU residual en µs, ESC también
  incluye la composición y la copia. DMA en µs mide envío al RSX. H2
  mide el trabajo del primer luchador en el hilo auxiliar. Si no se crea
  el hilo, la misma tarea se ejecuta en línea. No sumar tiempos solapados.
- E abarca cielo, ring, losas y decorado. P mide público y O objetos y
  sillas. SALA añade preparación, sombras, efectos y otros costes.
  X, C y R estiman transformación, descarte de mallas y raster ordinario
  de partes muestreando una de cada 31. Excluyen recorte y descarte por
  cara. El reloj introduce ruido, especialmente en triángulos pequeños.
  SKIN y LUZ excluyen el actor solapado. RAST incluye espera y fusión
  de ese actor. Las fases cambian de alcance frente a 01.13.

En 01.13 el usuario observó 4–5 FPS de combate. SALA ocupó 72,407 y
100,328 ms en capturas distintas. No permiten atribuir el cambio a SPU.
Para medir 01.14 repetir mapa, cámara, plantel y acciones por ruta.
Guardar el panel tras el arranque y en combate. Repetir sin SELECT para
estimar su coste. Publicar por separado hardware, controlador y backend.

## Ejecución por software

El hilo auxiliar proyecta el primer luchador visible y dibuja su cuerpo y
su silueta en planos privados mientras la PPU principal prepara la escena.
La fusión aplica profundidad estricta en el orden original antes de los
demás luchadores. Si una cara necesita recorte se descarta el resultado
parcial y se repite en la ruta normal. No hay una segunda tarea anidada.
Se conservan las manchas, la iluminación y los datos de malla.

El público guarda matriz base y colores con niebla por asiento. Las partes
proyectan cada índice como máximo una vez después del descarte. Se probó
y descartó una variante de profundidad mínima en bloques de 8 × 8 y
proyección anticipada que empeoró varios mapas. Las páginas 2D sin modelo
conservan filas por búfer de presentación y comparan las tres filas que
pueden afectar al borde. Se reservan 2.457.600 bytes adicionales. Las
pruebas de filas cubren límites de imagen y la separación PPU/SPU.
El envío central sigue completo. No hay medición aislada del Pase en PS3.

### Mediciones de PC en microsegundos

Las columnas E y P usan tests/bench114.py con 16 pasos por mapa, cuatro
series, cámara fija y sin luchadores. Las columnas de cuadro proceden de
otra prueba, tests/parallel114.py, con tres luchadores, 20 pasos por mapa
y orden serie, paralelo, paralelo, serie. Incluyen simulación, escena,
HUD y escalado. Excluyen audio real, presentación, RSX y SPU. Son medianas
del host. Las pruebas de paralelismo iniciales se hicieron antes de
ajustar el reloj entre rondas y añadir H2.

|Mapa|E 13|E 14|P 13|P 14|Cuadro serie|Cuadro paralelo|
|---|---:|---:|---:|---:|---:|---:|
|0|2998,5|2966,5|5193,5|4948,5|21202,5|19304,5|
|1|4297|4174|387,5|351|14945|14533|
|2|3426|3260,5|737,5|666,5|13355,5|13509,5|
|3|4207|3917|1873|1609|16627,5|16424,5|
|4|3671,5|3578|3412,5|3199|21008,5|15848,5|
|5|5198,5|4991,5|1173,5|1124,5|28872,5|18280|
|6|6299|6224|1744|1638,5|26378|17291,5|

La mediana global pasó de 18.858,5 a 16.339 µs. El mapa 2 empeoró.
Las 140 firmas FNV de salida coinciden entre rutas. En el banco de
entorno los 28 fotogramas concatenados de ambas revisiones dieron SHA-256
9ca833f9f74eafd8f0c349603e3b3026ddc1df6b863495dcc1401cdd8e2edc7d.
La comparación RGB de Lobby, Vestidor y Trajes con las capturas de 01.13
dio cero píxeles distintos. El error medio absoluto del Vestidor frente
a la referencia modular sigue en 25,633 niveles por canal.

### Segunda serie del host con el código final

La repetición completa de las cuatro pasadas conservó las 140 firmas
de salida entre rutas. El cuadro mediano bajó de 18.084 a 14.974,5 µs
(17,2 %). Las dos series muestran variación por carga del host. El
comparador serie desactiva solo el solapamiento del primer luchador
en 01.14. No es una medición del juego completo de 01.13.

| Mapa | Serie µs | Paralelo µs |
|---|---:|---:|
| 0 | 24492,5 | 17639 |
| 1 | 15052 | 12504 |
| 2 | 15072 | 11884,5 |
| 3 | 18530 | 14594,5 |
| 4 | 18487,5 | 16331,5 |
| 5 | 16773,5 | 15051 |
| 6 | 18519,5 | 18081 |

## RSX

El lote opaco actual expande vértices homogéneos y color en PPU. El ensayo
tests/rsx114.cpp conserva los 32 bytes completos y reconstruye en orden
con índices de 16 bits. Mide un límite de reutilización sin ejecutar
shaders. En el mapa 0 el flujo baja de 2.088.192 a 1.324.528 bytes y en
el 6 de 1.882.080 a 1.298.622. Con cámara fija, el prefijo anterior al
público coincide íntegro tras 40 ms en seis mapas. En Xochimilco coinciden
345.600 de 742.464 bytes. Mover la cámara invalida la premisa.

Construir un diccionario por cuadro cuesta CPU. El siguiente ensayo útil
es precalcular índices por malla y conservar posiciones locales en RSX,
separando matrices dinámicas y colores por cara. Hay que medir el coste
de llamadas y cambios de constantes frente al lote actual. La prueba
no activa esa ruta. No se modificó Cg ni se repitió el caso mix entero.
La traducción GLSL del host no existe en RSX físico. El tamaño y la
interfaz de los binarios no garantizan que ninguna de las dos rutas dibuje
bien en RPCS3 o consola.

## Integridad y regresión

El FULL 01.13 retenido se reprodujo byte a byte frente al escritorio.
Al aplicar PATCH en memoria coinciden los 16 archivos del FULL 01.14.
Se extrajeron y reempaquetaron ambos PKG con PS3DEV, con 16 bytes de
relleno de EBOOT y hashes idénticos. No se instalaron los paquetes.

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 72629360 | 06be068d3e3ca262dfa72e47d4187be25e4aee6b8f7e55ec0fb2d4b0f19e6584 |
| PATCH | 2230992 | 1e8e1e5926609022d0b3d219563c65bcea5f7db335f67fd8fa485cd5c6bb9396 |

La regresión de host incluyó 444 casos con 8.841 valores, 19 acciones
de misiones, 240 secuencias de caídas, 35 arranques de modo y mapa,
66 retratos y 700 cuadros de ruleta. Se repitieron las pruebas específicas
de geometría, sesión, modos, telemetría y comparación tras las modificaciones
correspondientes. La suite completa inicial precedió al cambio de hilo.
La matriz queda en 41/56. El cierre de ronda, los materiales, el HUD
panorámico de combate y los demás sistemas parciales siguen abiertos.

## Historial

- 47ede55 y c377f68 incorporan la autoprueba, LV2 y las pruebas de fallos.
- 153ca43 reutiliza proyecciones y datos de asientos.
- bce39c9 separa los relojes y conserva las filas de páginas 2D.
- d48a038 solapa el primer actor con la sala.
- fc4250c ajusta el reloj de ronda y la celebración.
- 0f47e64 mide el flujo RSX fuera de línea.

## Reproducción

Conservar build/pkg de 01.13 en build/retained114 antes de compilar.
ORIGINAL apunta a modulerized, SDK al entorno QEMU y FULL13 al PKG previo.

    mingw32-make test "HOST_CXX=g++ -static -pthread" ORIGINAL=ORIGINAL
    node tests/modes114.cjs ORIGINAL
    python tests/dispatch113.py
    python tests/session.py
    python tests/parallel114.py
    python tests/bench114.py
    python tests/compare114.py
    python tests/rsx108.py
    python build_vm.py SDK --no-publish
    python tests/overlay114.py build/retained114 SDK FULL13
    python tests/release.py LOG_UTF8 --sdk SDK

Para rsx114.cpp usar la línea de geometry.cpp del Makefile y cambiar
la entrada y el ejecutable. LOG_UTF8 contiene el listado de build_vm.py.
