# Datos de V3

- `art-manifest.json`: inventario inmutable de los WebP extraídos. Contiene rutas, MIME, bytes y SHA-256; no contiene base64.
- `battle-pass.json`: niveles, recompensas y misiones extraídos de las literales puras del runtime V2.9.3.
- `catalog.json`: luchadores, trajes, festejos, rarezas y paquete de tienda extraídos de literales puras.
- `README.md`: este documento.

Los valores se cargan antes de evaluar `src/runtime/legacy.js`. El adaptador legacy consume estos datos sin duplicar los payloads en HTML. Los modes y escenarios con funciones no se incluyen en JSON: todavía requieren una migración de código.
