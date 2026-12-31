# Tres Caídas — V3 modular (fase 1)

## Estado honesto

Este repositorio contiene una **revisión jugable de V3, fase 1**: HTML, CSS, recursos gráficos y datos puros ya están separados. El núcleo de juego todavía es un adaptador legacy minificado; engine, física, combate, animación, audio, controles, escenarios, modos e interfaces no se han convertido todavía en módulos independientes. **V3 no está terminada** y no se ha iniciado la migración a TypeScript o C++.

## Entradas

- `index.html` — revisión V3 fase 1.
- `tres-caidas.html` — línea base V2.9.3 intacta, para comparación y rollback local.

SHA-256 de la línea base V2.9.3:

```text
00d626e36389593e8ab1f299dbfa94172ea9c0bb9e4e531298ec9acee92043b9
```

## Ejecutar

La versión modular carga JSON y módulos ES; debe servirse por HTTP, no abrirse como `file://`.

```bash
cd /home/user
python3 -m http.server 8000 --bind 0.0.0.0
```

Abrir:

```text
http://127.0.0.1:8000/index.html
```

Para la API de diagnóstico existente, usar `index.html#dev`. No hay paso de build obligatorio para esta fase. `scripts/extract_v293.py` regenera los archivos extraídos desde la línea base; requiere Python 3 y Node para leer literales JavaScript puras.

## Estructura actual

```text
index.html                        markup y entrada V3
src/main.js                        bootstrap y adaptador de datos
src/core/AssetManager.js           registro, decodificación, caché y lifecycle API
src/runtime/legacy.js              adaptador temporal del runtime V2.9.3
src/styles/                       CSS por sección, en orden de cascada original
src/assets/art/                   89 WebP extraídos sin recomprimir
src/assets/fonts/                 4 WOFF2 extraídos
src/assets/icons/                 3 SVG únicos (4 ocurrencias; papel picado repetido)
src/data/art-manifest.json         rutas, MIME, tamaño y SHA-256 de los WebP
src/data/battle-pass.json          12 niveles y 8 misiones
src/data/catalog.json              11 trajes, 6 festejos, 6 luchadores y paquete
scripts/extract_v293.py            extracción reproducible
tests/validate_assets.py           integridad estática, sin dependencias
tests/browser_smoke.py             prueba opcional con Playwright
```

## Validación realizada

```bash
python3 tests/validate_assets.py
python3 tests/browser_smoke.py
python3 tests/browser_smoke.py --full
```

Resultados de esta fase:

- Integridad static: 89/89 WebP, 4 fuentes, 3 iconos y datos del Pase verificados.
- Playwright: carga, navegación y Vestidor sin errores de página ni peticiones fallidas.
- Prueba completa: 89/89 imágenes decodifican y 16/16 recursos del atlas cargan.
- Pase: secuencias demo/compra en PC, retrato y landscape; sin errores.
- Vestidor: cambios entre trajes propios y regresos repetidos; el roster conserva las imágenes.
- Partido dirigido `modo 0`, `mapa 4`: pasa en V2 y V3.
- Sonda preliminar de arranque (2 Runs/versión, caché desactivada): mediana 5173 ms en V2 y 4302 ms en V3; detalles y límites en `docs/PERFORMANCE.md`.

La matriz secuencial completa de 35 combinaciones no terminó dentro del tiempo del harness; un caso se agotó en esa corrida, pero pasó al repetirlo aislado. **No se reclama 35/35.** Las métricas comparativas finales, la auditoría exhaustiva de todos los recursos en pantalla y el informe gráfico definitivo quedan pendientes para las siguientes fases.

## Límites y siguiente etapa

1. Inventariar y extraer shaders sin cambiar su compilación.
2. Separar datos ejecutables de modes/escenarios y luego aislarlos como módulos.
3. Extraer engine, física, combate, animación, audio, controles y interfaces con pruebas por sistema.
4. Integrar `retain`/`release`/`prune` con los dueños reales de los recursos; el adaptador actual no reemplaza todavía las cachés legacy.
5. Medir V2.9.3 versus V3 con el mismo harness, dispositivos y cachés; documentar memoria, carga y estabilidad.
6. Preparar (TypeScript/native C++ para PS3/Android) solo como diseño futuro, sin iniciar esa migración.

No se hizo push, publish ni remoto. Todos los commits son locales.
