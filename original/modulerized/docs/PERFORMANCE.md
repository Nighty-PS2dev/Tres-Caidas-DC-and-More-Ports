# Métricas comparativas — fase 1

## Sonda controlada preliminar

Se alternó el orden V2/V3/V3/V2 con dos ejecuciones por versión, viewport 1200×700, `reduced_motion=reduce`, Chromium headless con SwiftShader y caché de red desactivada mediante CDP. La medición va desde `goto` hasta `window.G`; no mide todavía todos los recursos lazy ni una partida completa.

| Versión | Arranque (ms), 2 Runs | Mediana | Peticiones iniciales | Bytes de respuesta iniciales |
|---|---:|---:|---:|---:|
| V2.9.3 | 5053, 5293 | **5173** | 1 | 2.899.712 |
| V3 fase 1 | 4379, 4225 | **4302** | 25 | 1.219.522 |

Diferencia exploratoria: **−871 ms (−16,8 %)** de mediana de arranque y **−1.680.190 bytes (−57,9 %)** de transferencia inicial. V3 carga los WebP restantes bajo demanda; estos bytes no representan el payload total de todo el juego.

## Interpretación y límites

- Son dos Runs por versión: no hay significancia estadística ni una conclusión de rendimiento definitivo.
- SwiftShader no equivale a PC con GPU ni a Android/PS3.
- Todavía faltan memoria, FPS, carga visual completa, combates consecutivos y mediciones en retrato/landscape con el mismo harness.
- La línea base y las evidencias se conservan en Git y `backups/pase-validation/`; la sonda se guardó en `backups/v3-phase-1/performance.json` (ignorado).

Reproducir con el servidor activo:

```bash
python3 tests/performance_probe.py
```

El resultado se escribe en `/tmp/v3-performance.json`. Para la siguiente fase se registrarán media, mediana, desviación y tamaño de muestra en PC, retrato móvil y landscape corto.
