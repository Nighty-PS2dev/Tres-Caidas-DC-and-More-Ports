# Informe gráfico — V3 fase 1

## Inventario reconciliado

La línea base contiene 89 URI WebP en `bp-art-data`: 13 `m`, 6 `b`, 54 `c` y 16 `s`. Además hay 4 fuentes WOFF2 y 4 occurrences de SVG en CSS; los dos papel picado son el mismo payload, por eso se guardan 3 iconos únicos. Las 17 apariciones de `data:` dentro del JavaScript del vendor son cadenas de código (`getDataURL`, `isDataTexture`, etc.), no recursos embebidos adicionales.

## Hallazgos

- Los 89 WebP se extrajeron sin recomprimir y sus bytes coinciden con la línea base.
- En V3, las 89 imágenes decodifican y las 16 claves del atlas cargan sin `bad`, sin peticiones fallidas y sin errores de página.
- El Vestidor usa canvas/WebGL y el roster usa `<img>`. Las lecturas a 450 ms pueden mostrar canvas todavía vacíos porque la cola de fotos es asíncrona bajo SwiftShader.
- En la comparación V2/V3 con espera por píxeles reales, ambos alcanzaron los fondos del Vestidor y las seis imágenes del roster. No se identificó una regresión provocada por la extracción.
- La observación previa de retratos (`1 → 1` en Pase y `2` al volver al lobby) sigue siendo un dato de diagnóstico, no una prueba de que el problema esté resuelto.

## Pendiente antes de declarar resuelto el problema

- Auditar cada luchador, traje, festejo, escenario, artículo de tienda y recompensa en pantalla, no solo decodificar los archivos.
- Repetir cambios de traje, navegación, retorno de partidos y partidas consecutivas con memoria y tiempos registrados.
- Instrumentar carga/error de cada URL, reintentos, cancelaciones de trabajos y liberación de caches.
- Comparar capturas con una espera de readiness común; no usar tiempos fijos de 450 ms como criterio de fallo.

Este informe describe la fase 1; no certifica una solución definitiva a las imágenes desaparecidas.
