# Tres Caídas PS3 01.12

Base cab52f2. Equivalencia 40/56. No se midieron FPS en consola o emulador.

## Trabajo concurrente

En PPU + DMA el hilo auxiliar alterna dos tareas. Cuando el principal
dibuja al luchador destacado, el auxiliar proyecta y rasteriza la carcasa
de tinta. Cuando el principal dibuja al primer luchador secundario, el
auxiliar procesa al segundo, incluidos vestido, matrices, iluminación y
rasterización. Cada modelo posee su caché. Si se repite un modelo se
conserva la secuencia anterior. Si no se puede crear el hilo se ejecuta
la tarea en el llamador.

El segundo luchador secundario se guarda en dos planos privados de
640 × 480, 2.457.600 bytes más 3.840 para límites por fila. Solo se
fusionan los tramos afectados. La comparación Z estricta preserva los
empates y el orden de la tinta cuando el destacado ocupa el centro.
Si hay recorte de profundidad, se descarta el plano parcial y se repite
ese modelo con el recortador normal. No se cambian mallas, LOD, manchas,
luces ni animaciones. En combate y menús se vectoriza la resolución de
tinta en grupos de cuatro con extremos escalares.

## Pruebas reproducibles

Desde esta carpeta, con MinGW, Python y el SDK en ../../work

    python tests/fixtures.py
    python tests/bench112.py
    mingw32-make test "HOST_CXX=g++ -static -pthread" ORIGINAL=RUTA_MODULERIZED
    python tests/compare109.py RUTA_MODULERIZED validation/0112 build/view110.bgra
    python tests/gl430.py --probe
    python tests/rsx108.py
    g++ -static -O2 -Isrc -std=gnu++11 tests/spu112.cpp -o build/spu112.exe
    build/spu112.exe
    python build_vm.py ../../work --spu-test
    python build_vm.py ../../work --no-publish > build/q112.log
    python tests/release.py build/q112.log --sdk ../../work
    python tests/overlay112.py build/retained112 ../../work RUTA_FULL_0111

Guardar build/pkg de 01.11 en build/retained112 antes de compilar 01.12.
El último ensayo reproduce el paquete base y compara su contenido más
PATCH con FULL. No prueba el instalador ni el arranque en hardware.

El ejecutable de geometría enlazado dinámicamente falló al cargar en
Windows. Con enlace estático pasaron geometría, sala y Vestidor panorámico.
Las regresiones se ejecutaron por grupos. Se compararon 444 casos y 8841
valores con módulos V3, además de las pruebas de cuerdas, caídas, poses,
interfaz y 19 acciones del pase. La suite histórica comparó 420 casos.
El prototipo de DMA simulado aplaza cada transferencia hasta esperar la
etiqueta y comprueba las 307200 muestras contra Z escalar, incluidos empates.

## Límites

El prototipo SPU usa dos bloques de 24 KiB y dos etiquetas. Lee tres planos
y devuelve un plano de color, 4.915.200 bytes por contorno completo.
La CPU debe limpiar la profundidad auxiliar antes de reutilizarla.
Faltan el despachador en LV2, la sincronización con los productores y la
medición en destino. El ELF experimental queda fuera del EBOOT.

La [prueba OpenGL independiente](intel.txt) en HD 5500 reproduce el fallo
de selección entera incluso con GLSL 440. Funcionan operandos flotantes,
selección por componente y extensión explícita. El fallo también ocurre
con una función sin usar. Cambiar solo los índices de hueso no garantiza
que compile el decodificador generado por el emulador. La prueba de
programas RSX valida estructura y atributos, sin confirmar ejecución.
Se conservan las rutas RSX opcionales. Siguen pendientes la aceleración
verificada en Intel, el paralelismo de cuerpos en combate, los materiales
por fragmento, sombras, efectos y la extensión panorámica a otras pantallas.

## Comparación del Vestidor

[Original a la izquierda y PPU a la derecha](vestidor-web-ppu.png).
Captura del módulo local con la cámara verificada a 640 × 480, Ajolote
original, brazos arriba, primera categoría. Error absoluto medio RGB
sobre 255 de 25,73 en pantalla, 18,72 en modelo con fondo y 27,85 en
categorías. Se ven diferencias en los reflejos de la cara, el sombreado
del torso, el dibujo del podio y la tipografía. [Diferencia](diferencia.png).
No se ha validado visualmente cada pantalla contra el navegador.

## Medición en Windows

[Primera serie](mediciones.txt) y [repetición](repeticion.txt). MinGW -O2
TEST_SIMD, ejecutables estáticos, orden ABBA dos veces. Medianas de
cuatro promedios por versión en microsegundos. Se descartan tres cuadros
de las escenas de 30 y uno del Vestidor de 60. El foco rota entre los
tres puestos. En el calentamiento se compara el framebuffer con el dibujo
secuencial de cada foco. Al final se compara cada escena con cab52f2.
Los cuatro buffers finales de 640 × 480 coincidieron byte por byte.

El perfil suma tiempos de pared del hilo principal. Ink incluye esperas
del auxiliar y Raster incluye mezcla. El trabajo solapado no se suma dos
veces. Solo Vestidor incluye su HUD de referencia. Combate son tres poses
de menú con cámara fija, LOD y material de juego. Se excluyen simulación,
público, escenario de combate, DMA físico y flip. En PC se usa std::async
y en PPU un hilo persistente. También varían las fases sin cambios, por lo
que los porcentajes no se pueden atribuir íntegramente al motor.

El ELF experimental enlazado en QEMU registró 2848 bytes de texto, 816 de
datos y 49296 de BSS. [Comprobación de paquetes](paquetes.txt).

| Escena | Triángulos | Serie 1 base → nueva (µs) | Serie 2 base → nueva (µs) |
|---|---:|---:|---:|
| Lobby | 132228 | 16646,5 → 10051 | 14525 → 10220 |
| Tienda | 132228 | 15256 → 10146,5 | 14239 → 10051 |
| Vestidor | 48396 | 8050 → 7275,5 | 8700,5 → 7586,5 |
| Detalle | 48396 | 9370,5 → 6944 | 7079,5 → 6948 |
| Combate parcial | 126974 | 11347 → 10281 | 10404,5 → 10741 |

En combate baja Ink en ambas series, pero el tiempo total sube un 3,2 %
en la segunda. No hay mejora concluyente en esa carga.
