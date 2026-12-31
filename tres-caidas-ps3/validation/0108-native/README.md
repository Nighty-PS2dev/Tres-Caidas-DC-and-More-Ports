# PS3 01.08 · Evidencia de continuidad

La base es 618a8f8. Los tres commits de Arena terminan en 2ed107a. La
referencia principal fue original/modulerized. El SHA-256 de presentation.js
coincidió con el registrado por Arena en docs/continuidad-0108.

## Comparación visual

Cada par conserva los 640 × 480 de referencia de Arena a la izquierda.
A la derecha se ve la salida del host CPU de tests/session.py, reescalada
de 912 × 684 a 640 × 480 con Lanczos. Se excluyen los diez píxeles del
separador. El error absoluto medio por canal RGB va de 0 a 255. Cero
indicaría identidad. Los estados, poses y tiempos de animación no están
sincronizados cuadro a cuadro.

| Vista | Estado | Error |
| --- | --- | ---: |
| [Misiones](misiones.png) | Segunda diaria disponible | 38,86 |
| [Pase](pase-recompensas.png) | Gratis, nivel 3, 75 fichas | 33,78 |
| [Vestidor](vestidor-categorias.png) | Ajolote, categorías | 45,10 |
| [Trajes](vestidor-trajes.png) | Ajolote, Talavera | 52,86 |

Capturas adicionales del host sin par web para [Oro bloqueado](locked.png),
[oferta Oro](gold.png), [Trompo con Oro activo](pase-recompensa.png) y
[último desafío](last.png).

La navegación de Luchador sigue las tres columnas de responsive.css. Las
ocho misiones se recorren con dos tarjetas visibles por columna. El Pase
usa columnas de 94 px, una final de 120 px y separación de 8 px. Se
distinguen cobro, bloqueo y selección. El modal usa el orden de battlePass.js.

## Escenario y rutas gráficas

La cámara sigue Yv.fit con FOV 30°, inclinación 0,075 rad y altura de
referencia 2,62. El muro se sitúa en z = −3,4 y el piso en y = −0,5.
La malla incluye taquillas, banco, tocador, trofeo, espejo, papel picado,
alfombra y podio de 56 segmentos con las seis paletas main/soft/deep.
El Vestidor deja de transferir el fondo de tienda de 912 × 684 por DMA.
Su lote opaco se envía en una llamada de dibujo antes del luchador.

El programa de vértices transforma la malla y calcula las coordenadas del
halo. El de fragmentos aplica la trama, la luz del muro y la atenuación
del suelo y del podio. La versión CPU representa el halo con un disco.
Los shaders se generan localmente mediante rsx-cgc y se incrustan en el
ejecutable. tests/rsx108.py comprueba cabeceras y entradas de los programas.

## Límites de la validación

La geometría decorativa y los materiales siguen siendo parciales. Faltan
la rotulación y los retratos del decorado, recortes del papel picado,
la transición completa de luz, sombras y detalles de espejo y plataforma.
Quedan diferencias en poses, contornos, encuadre de arte, gradientes,
tipografías, temporizador diario y transiciones del Pase y Misiones.
El host no ejecuta los shaders RSX. No se ejecutó RPCS3 ni se midieron
FPS en consola. Faltan pruebas de instalación, arranque, mando físico,
persistencia del perfil y las tres rutas de vídeo en el destino.

## Pruebas repetibles

Con mingw32-make test ORIGINAL=../original/modulerized, la comparación
determinista superó 444 casos y 8841 valores, 19 acciones de misión,
960 casos de navegación e insignias y 420 de selección de mapa. También
pasaron las pruebas de cuenta, entrada, combate, cuerda, caída, presentación,
12 gestos de detalle en 3600 cuadros, geometría y atlas de 47 regiones.
La sesión de host cubrió los 12 artículos, 35 inicios de mapa y modo,
66 retratos y 700 cuadros de ruleta.

La prueba de seis paletas y dos encuadres registró 10 206 vértices
(326 592 bytes) sin desbordamiento. El primer lote de desarrollo de esta
escena usaba 19 812 vértices (633 984 bytes). La reducción del 48,5 %
corresponde al tamaño del lote del Vestidor. No mide FPS ni el tiempo de GPU.

## Compilación y paquetes

Código ea046d48b6497ab17bb776ce9a6e2001bd67f0ce. Se cotejaron 64 entradas
de la imagen de QEMU con las fuentes, el Makefile y los programas RSX.
PS3DEV y PSL1GHT generaron el EBOOT en la máquina Linux emulada. El shader
de vértices ocupa 8 posiciones y el de fragmentos 122 en el contenedor RSXS.

| Archivo | Bytes | SHA-256 |
| --- | ---: | --- |
| FULL 01.07 de referencia | 48 372 880 | `bb230e88a2b8b85ffa7cd13072391540b4a146d1e4b7a6c7463c29f521b57df5` |
| FULL 01.08 | 48 542 672 | `3ffce7427f8a15115230f1d3b58ed5a78aa08db5cf0bf757aa6ec9eb3a5a7929` |
| PATCH 01.08 | 13 680 720 | `9591c1308b7fbcbc10bf997ac1c49215f1b00fa4d86f08a47a884b39fedea408` |
| EBOOT.BIN | 2 134 960 | `480eec775f5794312aff89a30ba48267ecb5c74dc2452fed38731e89ff8b33a6` |

El FULL anterior conservado en el entorno de compilación y la copia
publicada en el escritorio dieron el mismo SHA-256. tests/overlay108.py
verificó el identificador TCPS30001, categoría HG, arranque habilitado,
APP_VER, Content ID e integridad. Al superponer por ruta los archivos de
preparación del PATCH a los conservados del FULL 01.07, los 14 archivos
resultantes coincidieron por SHA-256 con los del FULL 01.08. Cambiaron
PARAM.SFO, USRDIR/EBOOT.BIN y USRDIR/shop.bin. El parche incluye también
el icono y las dos imágenes de tienda idénticas a la base. La comprobación
es estática y no acredita instalación ni ejecución en PS3.
