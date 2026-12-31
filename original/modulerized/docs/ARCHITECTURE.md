# Arquitectura V3 — estado de la fase 1

## Flujo de arranque

```text
index.html
  └─ src/main.js
      ├─ fetch src/data/art-manifest.json
      ├─ fetch src/data/battle-pass.json
      ├─ fetch src/data/catalog.json
      ├─ new AssetManager(manifest, manifestUrl)
      ├─ publica adaptadores temporales en globalThis
      └─ import(src/runtime/legacy.js)
```

Los datos y las URL se instalan antes de evaluar el runtime legacy. Esto evita perder el evento `DOMContentLoaded` y conserva el orden de inicialización del juego.

## Separación realizada

| Área | Estado | Detalle |
|---|---|---|
| HTML | Separado | `index.html` conserva el markup del body y carga módulos/CSS externos. |
| CSS | Separado | Nueve archivos por sección; el orden de cascada se conserva. |
| Fuentes e iconos | Extraídos | WOFF2 y SVG como archivos, con URLs relativas. |
| Gráficos WebP | Extraídos | 89 payloads idénticos, inventariados por SHA-256. |
| Pase | Datos externos | Niveles, recompensas y misiones en JSON. |
| Catálogos | Datos externos | Luchadores, trajes, festejos, rarezas y paquete en JSON. |
| Runtime | Adaptador legacy | Todavía un único scope minificado; no se declara modularizado. |
| Shaders | Pendiente | Todavía inline en el runtime; no se extrajo por riesgo de compilación. |
| Cachés | Parcial | `AssetManager` gestiona el atlas; las cachés legacy siguen existiendo. |

## AssetManager

El registro resuelve las claves `m`, `b`, `c` y `s` del manifiesto. `getAtlasRecord(key)` devuelve el contrato `{im, ok, bad}` que espera `_atlasDraw` en V2.9.3. La decodificación se comparte por identificador `s:<key>` y los errores se registran sin producir promesas sin manejo.

API de ciclo de vida para los futuros dueños modulares:

```js
const record = assets.retain('t:oro');
// usar record.im mientras el sistema propietario esté activo
assets.release('t:oro');
assets.prune(); // solo libera registros sin referencias o con error
```

`prune({force:true})` es una operación explícita de teardown; no debe ejecutarse mientras una vista use imágenes. El adaptador legacy actual no llama todavía a `retain`/`release`, por lo que no se afirma una liberación automática completa.

## Regla de migración

No trocear variables minificadas a ciegas. Cada sistema extraído debe tener:

1. Un punto de dependencia explícito.
2. Un propietario de recursos y un lifecycle claro.
3. Una prueba de regresión antes y después.
4. Un commit local que preserve la etapa anterior.

Los modes y escenarios contienen funciones (`mask`, `unit`, `title`, etc.); no se convierten a JSON. Deben migrarse como código con sus dependencias, no como datos estáticos.
