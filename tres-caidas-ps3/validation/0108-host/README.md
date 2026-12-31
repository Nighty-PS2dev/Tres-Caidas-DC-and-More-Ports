# Evidencia nativa 01.08 — host

Estas imágenes se generaron desde los BGRA de `tests/session.py` y se convirtieron
a PNG sin cambiar su contenido. Son salidas de `compat_safe` en el framebuffer de
host, no capturas de RPCS3 ni de una consola PS3.

| Archivo | Estado |
|---|---|
| `lobby.png` | Lobby con el callback real de capa; tick 3 de la sesión. |
| `tienda.png` | Tienda durante el recorrido scripted de entrada; tick 4. |
| `pase.png` | Pase Libre durante el recorrido scripted; tick 7. |
| `vestidor-categorias.png` | Vestidor abierto explícitamente con Catrina y categorías. |
| `vestidor-trajes.png` | Categoría Trajes, foco en Dona; el retrato es un respaldo del atlas, no una miniatura 3D nueva. |
| `pase-recompensa.png` | Recompensa ya reclamada, nivel 12/Pase Oro de prueba y Catrina como luchador de equipación. |

## Límites

- Las imágenes anteriores `validation/0108-*.png` pertenecen a una pasada anterior;
  no se usan como evidencia final de esta revisión.
- `tests/compare_dom.py` todavía requiere `build/web*.png` regenerados con el mismo
  estado que las capturas nativas. Las referencias de `/tmp/ref-0108` tienen otros
  estados y no se presentan como una comparación equivalente.
- No se afirma igualdad píxel a píxel. La vista native del Vestidor usa retratos del
  atlas donde la referencia web usa modelos 3D y otras capas.
- `L2=0x1000` es una elección local provisional. `tests/input.cpp` comprueba la
  lectura de `BTN_L2` y la máscara con una estructura fake de host; el arnés de
  sesión inyecta botones abstractos y ninguno valida la disposición real de
  `padData` de PSL1GHT.
- El build PS3 sigue sin `/usr/local/ps3dev/ppu/bin/ppu-g++`; no se ejecutó RPCS3,
  no se generó un PKG 01.08 y los scripts de paquete conservan temporalmente 01.07.
