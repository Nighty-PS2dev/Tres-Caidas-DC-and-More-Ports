# Aceptación del detalle nativo — equivalencia determinista

**Estado:** aceptación numérica superada dentro de la tolerancia indicada. La igualdad visual píxel a píxel y la validación en PS3/hardware **no están certificadas**.

## Alcance y condiciones

- Se comparó el detalle nativo con la referencia web para seis idle, doce gestos, propagación de `air`, entrada y continuidad de paleta.
- No se editó `/home/user/TRESCAIDASACTUALIZADO13` como parte de esta aceptación.
- El port evaluado está en `/home/user/Tres-Caidas-DC-and-More-Ports/tres-caidas-ps3`.
- La comparación controlada usa ticks manuales y `G.render()` antes de procesar la cola asíncrona de retratos. Las capturas posteriores a `G.develop()` no se usan como aceptación de la pose.
- Los valores numéricos se compararon con tolerancia `1e-5`; las diferencias observadas son de redondeo `float` y no superan ese umbral.

## Resultados numéricos

### Seis idle y doce gestos

- Idle base: máximo `|Δtgt| = 4.1756680302373894e-7`; máximo `|Δcur| = 8.907482146325307e-8`; facial dentro de `1e-5`.
- Gestos: máximo global `|Δcur| = 4.77e-7`; máximo `|Δtgt| = 9.52e-7`; cadera `|Δhy| ≈ 8.78e-8`; `air` hasta `2.59e-8`; facial no aleatorio hasta `1.8612e-6`; `sq/sqv` dentro de `1.55e-6`.
- El parpadeo aleatorio no se trata como idéntico bit a bit. Por ejemplo, `(0,1)` tick `59`: `tb` de referencia `4.909783788480603` frente a un valor nativo próximo a `2.8e-7`.

### Entrada controlada: ticks 132 y 139

Ambos estados de referencia tienen `traje=alebrije`, clip `[1.8, None]` y `gx=gy=0`.

| Tick | Referencia `time` | Nativo `clock` | Referencia `hy` | Nativo `hy` | `clipT` nativo | `wait` nativo | `air` / `fly` |
|---|---:|---:|---:|---:|---:|---:|---:|
| 132 | 3.4999999999999925 | 3.5 | 0.5939758282795836 | 0.593975782 | 0.233333333 | -0.0156324214 | 0 / 0 |
| 139 | 3.6166666666666587 | 3.61666667 | 0.5924088533749176 | 0.592408895 | 0.35 | -0.0156324214 | 0 / 0 |

- Tick `132`: máximo `|Δcur| = 2.389041747763443e-07` (índice `11`); máximo `|Δtgt| = 4.4844474800243006e-08` (índice `21`).
- Tick `139`: máximo `|Δcur| = 2.389041747763443e-07`; máximo `|Δtgt| = 1.6392248458618752e-07` (índice `17`).
- Ningún valor de `cur/tgt` supera `1e-5`. Las diferencias de `hy`, `clipT` y `clipPreviousT` son compatibles con el redondeo `float`.
- La escritura final `CLEAN` también comprobó reloj, clip, `wait`, `air`, `fly`, `active` y `gesture`; el diagnóstico terminó con código `0`.

### Pruebas de regresión

Ejecutadas desde la raíz del port:

```text
make test
OK 420 cases, 8649 values compared against original HTML

python3 tests/session.py
OK settings, shop (12), quests, editor, draw, round, 35 map/mode starts, 66 portraits, 700 roulette frames, local pads and takeover
```

Ambos comandos terminaron con código `0`.

## Aceptación visual cualificada

- La hoja `validation/detail-acceptance.png` contiene comparaciones de referencia y nativo `safe640` para los ticks `132` y `139`.
- Los MAE recortados registrados son `18.93867301940918` (tick `132`) y `19.567136764526367` (tick `139`). Son medidas descriptivas de render/resampling, **no** una prueba de igualdad píxel a píxel.
- La inspección visual todavía muestra diferencias de contorno, detalle de textura y muestreo entre el render web y el frame nativo `safe640`. Por ello no se afirma equivalencia visual completa.
- Las capturas `reference-acceptance-settled-*` no son válidas para esta aceptación: después de `G.develop()`, la cola DOM deja los huesos en la pose de retrato aunque `cur/tgt/v/traje` y el reloj permanezcan iguales.
- Una sonda de diagnóstico adicional restauró las matrices y arrays del rig después de procesar la cola; terminó con código `0`, `settled state unchanged True` y `errors=[]`. Su captura es sólo diagnóstico adicional, no una certificación de render nativo ni de hardware.

## Límites de validación

- El build PS3 sigue bloqueado porque falta `/usr/local/ps3dev/ppu/bin/ppu-g++`.
- No se ejecutó RPCS3 ni una validación en hardware PS3.
- La evidencia cierra la equivalencia determinista de los estados y arrays de animación dentro de los casos y tolerancias descritos; no certifica igualdad visual píxel a píxel ni ejecución en consola.

## Evidencia incluida en este commit

- `validation/detail-acceptance.png` — hoja visual cualificada para los ticks `132` y `139`.
- `VALIDATION_01.07.md` — este informe con resultados, tolerancias y límites.
- `tests/` — pruebas versionadas de equivalencia, recursos, cuenta y sesión.

Los scripts de sondeo, logs y capturas temporales de `/tmp`, así como los artefactos de `build/`, no se incluyen en el commit.

## Integración local sobre ff2ad24

La compilación bloqueada en el entorno de Arena se completó en QEMU con
PS3DEV/PSL1GHT al incluir src/store.inc. El título TCPS30001 usa 01.07.
La base corregida es 7ac7d1d. El parche incluye EBOOT, PARAM.SFO, ICON0
y los tres recursos de tienda. tests/release.py --sdk verificó la igualdad
de la superposición sobre los recursos Git de esa base con el FULL,
la extracción de los reempaquetados y la identidad de los PKG finalizados.

Con TRESCAIDASACTUALIZADO13 (huella de src según tests/inventory.py
fccc8e010040966b95772a283d47891b33b94daa6861ecef97cdd196fa8bf749)
pasaron 444/444 casos de equivalence.cjs (8841 valores) y 19 acciones de
misiones. Pasaron además cuerdas (308040 valores), caídas (12891),
presentación (281122), navegación e insignias (960) y sorteo (420).
Las tolerancias corresponden a cada prueba. El 100 % se limita a los
444 casos de esa batería y no mide la cobertura ni la fidelidad global.

La prueba de sesión, la reconstrucción de 39 imágenes del atlas, la compra
y el equipamiento del paquete y 3600 fotogramas de 12 gestos pasaron en host.
tests/detail.cpp comprueba valores finitos y la terminación de cada gesto.
No se reprodujeron las sondas temporales de Arena de los ticks 132 y 139.
Quedan pendientes la comparación visual completa y las pruebas de instalación,
rendimiento, guardado y ejecución en PS3. No se ejecutó RPCS3.
