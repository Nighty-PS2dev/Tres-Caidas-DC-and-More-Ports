# Tres Caídas PS3 01.13

Base 9e5dc28. Código de los paquetes en bea5ac7. El inventario pasa de
40 a 41 de 56 unidades (73,2 %). La única alta es el controlador de poses
en juego, fila 32. Siguen abiertas 15 unidades. No se ejecutó RPCS3.

## Cómo comparar las rutas

En el selector, Círculo conserva PPU + DMA. Cuadrado solicita una SPU
gestionada por LV2. X y Triángulo conservan los programas RSX anteriores.
Tras calentar ambas cámaras, comparar 30 segundos por ruta, alternar los
tres focos y abrir y cerrar las tres categorías del Vestidor. Repetir en
combate con el mismo mapa y número de jugadores. SELECT muestra promedios
por segundo. Conviene registrar también la cadencia con el panel cerrado.

- SPU+DMA indica que se despachó trabajo y el servicio continúa habilitado.
  SPU ERR identifica el regreso a PPU hasta reiniciar. ESC incluye envío,
  trabajo PPU, espera y copia. SPU mide solo la espera residual completada,
  en microsegundos. B incluye espera del hilo PPU y resolución de tinta.
- DMA mide envío y preparación de comandos. La espera de flip puede incluir
  sincronización vertical. No se deben sumar las fases que se solapan.
- En 01.12 el usuario observó 10 FPS en Lobby, 9,5 al cambiar de luchador,
  14–15 en Vestidor y 9 al cambiar de vista. No hay medición de 01.13 en
  consola o emulador. El presupuesto de 60 FPS es 16,67 ms por cuadro.

## Trabajo en Cell y RSX

El camino crítico de compatibilidad pasa por simulación y rig, escenario,
cuerpos y contornos, HUD, composición, transferencia y flip. El segundo hilo
PPU de 01.12 conserva el trabajo de tinta y de actores secundarios. La SPU
interviene tras el HUD, mientras la PPU compone las primeras 456 filas.
Se evitó introducir una barrera adicional por luchador. El anterior ensayo
de tinta completa movía 4.915.200 bytes por actor. El nuevo trabajo tiene
otra finalidad y se envía una sola vez por cuadro de la ruta de Cuadrado.

El ELF de scale.cpp queda incrustado en el ejecutable PPU por incbin.
PS3DEV informó 4.200 bytes de texto, 816 de datos y 93.072 de BSS.
Dos bloques ocupan 89.088 bytes locales. Hay 57 bandas de cuatro filas,
dos etiquetas MFC y transferencias individuales de hasta 15.360 bytes.
Se obtiene la banda siguiente mientras se trabaja en la anterior. Los
menús leen también el fondo y las filas vecinas para el contorno. El combate
opaco omite ambas lecturas. Cada banda reutiliza las filas que se repiten
al pasar de 640 × 480 a 912 × 684. El núcleo emplea índices escalares.

| Tráfico por cuadro | Combate opaco | Menú |
|---|---:|---:|
| DMA SPU de entrada y salida | 1.284.864 B | 2.405.888 B |
| Confirmación adicional | 128 B | 128 B |
| Copia PPU desde salida privada | 831.744 B | 831.744 B |
| Transferencia central a RSX | 2.495.232 B | 2.495.232 B |

Un único trabajo puede estar pendiente. La señal lleva secuencia y modo.
La SPU espera las dos etiquetas antes de confirmar. El destino privado
evita que una escritura tardía corrompa el búfer de presentación. El fallo
de inicialización o señal deshabilita el servicio. Tras 12 ms de espera
residual se repite el cuadro en PPU y se aísla el resultado pendiente.
La salida normal señaliza y reúne el grupo. Tras fallo solicita terminación.
La prueba de PC inyectó fallos de señal, confirmación anterior y terminación
tardía, y comparó ambas superficies completas. No reproduce el planificador
LV2 ni mide el bus, el coste del primer arranque o el rendimiento SPU.

En RSX el fondo central de cada flip todavía se transfiere completo porque
los modelos del cuadro previo han escrito en él. Durante la animación del
nombre, la copia PPU al origen central baja a 264 × 152 × 4 bytes por
búfer válido. El envío lateral se limita a 92.416 bytes del lado derecho.
Cambiar perfiles, categorías o modo invalida las regiones pertinentes.
No se tocaron Cg ni el emulador. El selector mix entero de GLSL documentado
en 01.10–01.12 depende del recompilador y controlador del host. El chequeo
de programas RSX solo valida formato, atributos y límites.

## Fidelidad

[Referencia Lobby](lobby-web.png) · [Lobby C++](lobby.png) ·
[Portada](vestidor.png) · [Trajes](trajes.png) ·
[Comparación del Vestidor](vestidor-web-ppu.png)

El fondo panorámico proviene del módulo local capturado sin luchadores ni
controles a 1216 × 684. La interfaz se distribuye entre centro y laterales.
Se conservan 32 columnas y 18 filas de margen por lado en 720p. El archivo
wide.argb ocupa 3.326.976 bytes y los laterales otros 831.744 en RAM.
La escena de fondo permanece fija, con tres podios y luces de la captura.
El nombre, la selección y los modelos son dinámicos. Las poses de las dos
capturas de Lobby difieren. Quedan diferencias de tamaño, tipografía,
navegación, transición de podio y animación del público. No se extendió
esta composición a todos los menús.

La ruta PPU aproxima la mezcla de luz suave de GE por canal con una tabla
y añade sombra de contacto al Vestidor. Mantiene los colores originales
y las manchas. No reproduce cada punto de semitono, rebote ni sombra
proyectada del shader. A 640 × 480, misma referencia modular de 01.12,
el error medio absoluto RGB sobre 255 pasa de 25,735 a 25,633 en pantalla,
de 18,717 a 18,173 en modelo y fondo y se mantiene en 27,850 en categorías.
La muestra representa una pose del Ajolote.

En combate la inmunidad de un golpe ya no contrae la malla. La visibilidad
por reentrada sigue separada. Se cotejaron 351.970 valores de presentación,
incluidos 144 pares de condiciones por personaje, con gm.update, apply y
face. Véanse [matriz](../../EQUIVALENCIA.md), [regresiones](regresion.txt)
y [huellas del original](modulos.txt).

## Resultados reproducibles en Windows

MinGW -O2, TEST_SIMD y enlace estático. Dos series ABBA × 2 con QEMU
detenido. Mediana de cuatro medias en microsegundos por versión y serie.
[Primera serie](serie1.txt) · [Segunda serie](serie2.txt).

| Prueba | 01.12 → 01.13, serie 1 | 01.12 → 01.13, serie 2 |
|---|---:|---:|
| Alternar cámaras de sala | 24.492 → 1.609 | 24.650 → 1.513 |
| Vestidor estable | 8.417 → 8.721 | 7.394 → 7.471 |
| Lobby, tres modelos | 10.217 → 12.337 | 9.908 → 10.170 |
| Tienda | 11.130 → 13.127 | 10.017 → 9.950 |
| Detalle | 6.849 → 8.904 | 6.834 → 6.858 |
| Tres modelos de combate | 12.056 → 13.191 | 10.113 → 9.945 |

Alternar cámara mide únicamente la sala, 40 cambios tras visitar ambas
vistas, con comparación de color al volver. La segunda entrada conserva
color, profundidad y alas por 3.289.344 bytes adicionales más metadatos.
No elimina el primer fallo de caché. Las 24 tarjetas por clave consumen
734.400 bytes más que las 14 por celda. Tras recorrer el catálogo, dos
pasadas por 23 referencias no necesitaron lecturas. El host usa tarjetas
descomprimidas. En PS3 la primera lectura aún requiere disco y zlib.

En el Lobby, 120 cambios de placa pasaron de 2.519 a 240 µs de media
comparando reconstrucción íntegra con restauración regional en 01.13.
La región es de 416 × 152 y se comprobó igualdad exacta de los tres
planos en 846 combinaciones de nombre y edad. Cambiar de foco también
puede modificar los controles y exigir la reconstrucción completa.

No se observa aceleración general sostenida. El Lobby estable y el
Vestidor dieron tiempos superiores en ambas series. El material adicional
tiene coste y hay variación entre tandas, incluso en combate donde no
cambió el material. Las escenas de 30 cuadros aíslan modelos y salida,
con tres cuadros de calentamiento, poses y cámara de banco comunes.
El Vestidor incluye sala, modelo, HUD y escala durante 60 cuadros tras
uno de calentamiento. No se ejecuta código SPU en esas mediciones.

### Sesión de combate con tres jugadores

[140 registros y tiempos de placa](combate.txt). Cada escenario se inicia
una vez y se simulan 20 cuadros con paso de entrada de 100 ms. Se separa
el primero, que incluye iniciar partida. Medianas independientes de los
19 restantes en µs. Las columnas del registro tras mapa e índice son
lógica, entorno, público, efectos, modelos, interfaz, escala y total.

| Mapa | Entorno y objetos | Público | Modelos | Total | Primer cuadro |
|---|---:|---:|---:|---:|---:|
| Arena | 3.601 | 6.679 | 8.852 | 18.577 | 29.619 |
| Trajinera | 4.025 | 710 | 6.052 | 11.826 | 18.223 |
| Volcán | 3.054 | 1.180 | 7.861 | 13.317 | 16.935 |
| Nevado | 3.701 | 1.486 | 6.116 | 12.392 | 25.216 |
| Luna | 2.475 | 2.801 | 6.637 | 12.828 | 19.898 |
| Azotea | 4.520 | 1.040 | 8.982 | 15.877 | 19.020 |
| Panteón | 5.801 | 1.523 | 5.999 | 14.286 | 21.941 |

Se ejecutan lógica, cámara, escenario, objetos de season.bin, público,
efectos, rig, modelos, HUD y composición central en PC. Están sustituidos
audio, mandos físicos y fuente de diagnóstico. Se excluyen DMA real,
flip, RSX y SPU. El ensayo no caracteriza partidas largas con todos los
efectos simultáneos. La Arena tiene 1.717 espectadores en el ensayo de
geometría. La siguiente comparación útil sería separar transformación y
descarte de espectadores por sectores, manteniendo sus datos residentes,
frente a la ruta de lotes RSX. El escalado solo ocupó 456–666 µs de
mediana según el mapa. Una SPU
dedicada a esa fase puede perder frente a la PPU por copia y espera.
Para cuerpos completos se necesita partición por huesos o regiones y
una regla de orden para tinta, empates y transparencias. Solo la tinta
se reparte actualmente entre hilos PPU en combate.

## Compilación y paquetes

QEMU Linux y PS3DEV compilaron el ELF SPU y enlazaron dispatch.o en
el ELF PPU antes de generar el EBOOT NPDRM de TCPS30001. Sin cambios
en shaders. [Integridad y huellas SHA-256](paquetes.txt).

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 72.621.104 | 589130e4effdc638cae7e77651c8fb1f990af2df4c6d55e8a49123393f2c8a1b |
| PATCH | 5.549.760 | ac72ee64d31d1d40bf4081ca8f8a673289722f4b5fdc66ad209ad601402f0607 |

El árbol retenido reprodujo el FULL 01.12 del escritorio byte por byte.
Superponer el PATCH da los 16 archivos del FULL 01.13. Cambian PARAM.SFO,
USRDIR/EBOOT.BIN y USRDIR/wide.argb. ICON0.PNG se conserva. Falta
comprobar el instalador, arranque, memoria libre y tiempos en destino.

### Reproducción

Desde tres-caidas-ps3 con MinGW, Node, Python, SDK local y ORIGINAL
apuntando a modulerized. Antes de compilar, copiar build/pkg de 01.12
a build/retained113 y conservar su FULL en build y en el escritorio.
El recurso panorámico está versionado. Para volver a capturarlo usar
cards.py ORIGINAL EDGE --wide, teniendo en cuenta la animación de luces.

    python tests/fixtures.py
    mingw32-make test "HOST_CXX=g++ -static -pthread" ORIGINAL=ORIGINAL
    python tests/dispatch113.py
    python tests/session.py
    python tests/compare113.py
    python tests/bench113.py
    python tests/bench113.py --run
    python build_vm.py SDK --no-publish > build/q113.log
    python tests/rsx108.py
    python tests/release.py build/q113.log --sdk SDK
    python tests/overlay113.py build/retained113 SDK FULL_0112

### Historial de implementación

- e5f8d6f corrige inmunidad y contrasta transiciones.
- 5027589 enlaza el trabajo SPU y añade el selector.
- f562838 conserva ambas vistas y verifica los laterales.
- b3573c0 comparte tarjetas entre categorías.
- 3fc3716 registra la espera y simula fallos.
- bea5ac7 integra el Lobby panorámico, la iluminación y las mediciones.
