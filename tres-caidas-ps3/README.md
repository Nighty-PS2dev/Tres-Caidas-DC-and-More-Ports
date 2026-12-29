# Tres Caídas para PS3

El juego se compila desde src/main.cpp con C++11. El archivo scaffold.cpp
es la prueba inicial del SDK y queda fuera de la compilación.

## Compilar

Con PS3DEV, PSL1GHT, FreeType y zlib para PPU, ejecuta `make -j4` desde esta
carpeta en Linux. Define PS3DEV y PSL1GHT si sus rutas difieren de
/usr/local/ps3dev. En Windows, build.bat usa la distribución predeterminada
de WSL y requiere las mismas herramientas dentro de Linux.

El resultado nuevo se guarda en `build/tres-caidas-ps3.self`.
Los archivos .self, .elf y .o incluidos en el clon son anteriores al port
en C++ y no se usan al compilar.

## Probar en PC

Ejecuta `mingw32-make test` en Windows con MinGW o `make test` en Linux.
La prueba usa g++ y comprueba la plancha normal de kT, las losas y la
conversión de audio. No requiere el SDK ni prueba el dispositivo de sonido
o la salida de vídeo de PS3.

## Mando

- Cruz para confirmar o saltar. Pulsa otra vez en el aire para hacer una plancha.
- Círculo para volver, cambiar de aspecto en el editor o embestir en combate.
- Cuadrado y triángulo para seleccionar el festejo.
- Cruceta o stick izquierdo para moverse. L1 y R1 para acercar o alejar la cámara.
- START para volver al lobby o pausar en tiempo infinito.
