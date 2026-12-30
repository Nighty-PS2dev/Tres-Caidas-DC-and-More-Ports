# Tres Caídas PS3 · Inventario 01.03

La referencia es [tres-caidas.html](../original/tres-caidas.html), SHA-256
`251284424b7c3959d0310e75380ef88d2863ac11283628b49fad093fb297129f`.
Se compara el port de `ed0d4a7` con esta revisión. El bundle de analysis
es anterior al Panteón y al pase. Las anclas de esta tabla remiten al HTML.

**Resultado de 01.03** · 33 completas de 56 (58,9 %), 18 parciales,
3 simplificadas y 2 ausentes. El recuento se obtiene agrupando la cuarta
columna de las filas 01 a 56.

Cada fila delimita una unidad funcional de igual peso. C indica que se
transcribió el alcance anotado. P indica cobertura parcial, S una adaptación
simplificada y A ausencia. El porcentaje estricto cuenta solo C. No asigna
crédito fraccionario a las otras filas. Es una medida de cobertura del
inventario y no una probabilidad de fidelidad o compatibilidad. D indica
comparación diferencial de muestras, H prueba de host e I revisión de código.
La marca C no acredita todos los casos límite ni ejecución en consola.

| ID | Alcance y referencia web | 01.02 | 01.03 | Evidencia y diferencias en src/ |
|---|---|---|---|---|
| 01 | Generador Si y semillas DT | A | C | D sim.cpp, secuencias en em, yv, zT y skStep |
| 02 | Paso uv y orden tm | S | P | I main.cpp, 1/120, rotación y pares. Quedan diferencias en el orden de eventos |
| 03 | Inicio gu, mv, OT y pv | S | C | I world.cpp y main.cpp, dos o tres luchadores, altura y ajuste al suelo |
| 04 | Carrera, giro, aceleración y fricción BT | P | C | D sim.cpp con escenarios. I multiplicador del portador |
| 05 | Salto, margen y búfer de BT | C | C | D sim.cpp, 0,1 y 0,12 s |
| 06 | Tope aéreo, recarga y amortiguación BT | P | C | H sim.cpp, aire, chile y hielo |
| 07 | Contacto pasivo Yp | S | C | D sim.cpp, reparto por masas y velocidad de cierre |
| 08 | Ángulo, protección y máscara de impacto Yp | S | C | D sim.cpp, dirección, inv y dashHit |
| 09 | Choque doble y prioridad de silla Yp | A | C | D sim.cpp con semillas fijas |
| 10 | Golpe cv, aturdimiento y retroceso | S | C | D sim.cpp, fuerza, recarga y consumo |
| 11 | Impulso io y crédito de cinco segundos | P | C | D sim.cpp, atribución sin autorrobo |
| 12 | Plancha kT, aplastamiento y onda | P | C | H sim.cpp y main.cpp, daño en losas y empuje de piñata |
| 13 | Caída HT y reentrada em | S | P | D world.cpp, nueve candidatos y altura 12. Falta probar el cierre simultáneo |
| 14 | Puntería, recarga y tiro GT | A | C | D world.cpp, tiro inicial. I retícula con mando y seis proyectiles |
| 15 | Arco e impacto de Ir en tm | A | C | D world.cpp, vuelo de 0,72 s y radio 1,75 |
| 16 | Suelo no, Rr, Jp y UT | S | C | D tiles.cpp, coordenadas cúbicas y seis sondas |
| 17 | Daño _d y transición de losas | P | C | H tiles.cpp, dos daños, caída y retorno |
| 18 | Colapso yv, vd y suelo mínimo | A | C | D world.cpp, cinco oleadas y tres patrones |
| 19 | Cuerdas, ciclo VT y restauración _v | A | C | H world.cpp, 14 restauraciones. I modos sin reaparición |
| 20 | Rebote BT y deformación de cuerdas | P | P | I sim.cpp y arena.cpp, física conectada a Verlet del port |
| 21 | Objetos Cr, Kp, la, caducidad y recogida | S | C | D premios. I world.cpp, cuatro plazas, altura, duración y distribución |
| 22 | Chile, tamal y silla Ds | P | C | D/H sim.cpp, masa, caducidad y multiplicadores |
| 23 | Piñatas gv, patada, bote, fusible y zT | A | C | D world.cpp, explosión, daño y dos premios |
| 24 | Máscaras de los siete mapas Ln y mu | A | C | D tiles.cpp, las 637 decisiones de suelo |
| 25 | Hielo y gravedad lunar en BT e io | A | C | D sim.cpp, salto, fricción y empuje |
| 26 | Viento WT y marcas de rocas Fs | A | C | H ciclos de mapa. I world.cpp, fases, predicción, caída e impulso |
| 27 | Caminos skNext y persecución skStep | A | C | D cemetery.cpp, BFS inversa, esquiva, objetivos y ataque |
| 28 | Pan de muerto PAN y protección io | A | C | D cemetery.cpp, caída y consumo. I sim.cpp, protección |
| 29 | Entornos Ev, público y fondos Ln | S | P | I render.cpp y tiles.cpp, paletas y formas. Faltan decorados y público específicos |
| 30 | Presentación Uv y SKvis | S | P | I props.cpp, 14 mallas originales. Faltan contornos, interpolación y parte de las partículas |
| 31 | Plantel y deformación de seis luchadores | P | P | H roster.h, gpu.cpp y compat.cpp, geometría extraída y LOD del port |
| 32 | Gestos, daño y poses en juego | P | P | I fighter.cpp, faltan estados faciales y transiciones |
| 33 | Seis festejos Or | P | P | I fighter.cpp, no se cotejó la secuencia completa |
| 34 | Rondas Ci, HT, bd y xv | P | P | I main.cpp, última caída y objetivos. Falta igualar la transición de victoria |
| 35 | Contrarreloj Qp y punto de oro | C | C | I main.cpp, 1, 2, 3 o 5 min, empate y desempate |
| 36 | Vidas HT y GT | P | C | I main.cpp, 3, 5 o 7 vidas y eliminados con jitomates |
| 37 | Cinturón Zt, $p y vv | P | C | I main.cpp, posesión, robo, peso y segundos |
| 38 | Infinito, reloj y empate | C | C | I main.cpp, fin voluntario con START |
| 39 | Entrada local Kt y asignación de mandos | P | P | I main.cpp, tres mandos. Faltan reasignación y opciones de control |
| 40 | Lobby, selección de luchador y vista previa | S | P | I main.cpp, la imagen base aún contiene indicadores fijos |
| 41 | Selección y presentación de mapa Ln | A | P | I main.cpp, elección manual L1/R1, sin ruleta original |
| 42 | Seguimiento y encuadres de cámara | S | S | I main.cpp, órbita, centro y zoom heredados |
| 43 | Efectos, público, avisos y HUD Rt | S | P | I fx.cpp y main.cpp, faltan transiciones, eventos y estadísticas |
| 44 | Música, mezcla y sonidos It | S | P | H audio.cpp, prueba de conversión PCM. Faltan eventos y variaciones por mapa |
| 45 | Catálogo Fr, once trajes y aplicación | P | P | H roster.h, dos patrones nuevos. El muestreo sigue por vértice |
| 46 | Propiedad, equipar y compras cr, Cm, Ry, Il | A | C | H profile.cpp, precios, descuento sobre faltantes y equipo por personaje |
| 47 | Tienda visual y vistas de paquete | A | S | I account.cpp, lista con coste y compra. Falta la presentación original |
| 48 | Economía Cy, qd, t3 y coronas | A | C | D profile.cpp, 46 resultados consecutivos |
| 49 | Perfil persistente Ey y zu | A | P | H profile.cpp, dos generaciones en USRDIR. Falta prueba de escritura en PS3 |
| 50 | Pase, XP, nivel y límite bpAddXP | A | C | D profile.cpp, nivel inicial 3 y máximo 12 |
| 51 | Pistas y 24 premios BP_TIERS y bpGrant | A | C | D profile.cpp, monedas, trajes, festejos, títulos y marcos |
| 52 | Misiones BP_QUEST_DEFS y bpBumpQ | A | P | D metas y XP. Falta igualar la interacción de las tarjetas |
| 53 | Compra de nivel y Pase Oro | A | P | H profile.cpp, 120 y 500 fichas. Falta el diálogo de prueba |
| 54 | Navegación, arte, insignias y cobro conjunto bpClaimAll | A | S | I account.cpp, navegación y cobro individual. Faltan lote, avisos y arte |
| 55 | Ajustes de vídeo, sonido y accesibilidad web | A | A | I las tres rutas de vídeo PS3 son propias del port |
| 56 | Fotos de catálogo, atlas y escenas de presentación | A | A | I faltan _startAsyncPhoto, _poseForPhoto y su composición |

El HTML no expone una acción independiente de agarre en BT, Yp, cv o GT.
Las apariciones textuales de grab están en CSS de cursor y cadenas de datos.
No se añadió esa mecánica. Los luchadores comparten las reglas de BT.
El rival CPU de 01.02 sigue disponible como opción del port. No se identificó
una rutina web equivalente a ese rival. La IA de las calacas sí está en skStep.
Ambos asuntos se excluyen del denominador.

## Reproducción

Desde tres-caidas-ps3, ejecutar `mingw32-make test` con Python, Node y MinGW.
El ejecutable de referencia se lanza en una carpeta temporal. El script
`tests/equivalence.cjs` evalúa en memoria las funciones del HTML sin DOM.
Se contrastan 420 filas y 8.649 valores, con error absoluto menor que 0,0001.
Las filas son 256 contactos, 16 reapariciones, 5 oleadas, 1 explosión,
9 muestras de tiro, 7 mapas, 28 muestras de movimiento, 20 de Panteón,
46 resultados, 24 premios y 8 misiones. Se comprueban aparte el rechazo
de compras duplicadas, el perfil truncado y dos ciclos por mapa.
No se simula una sesión completa con mandos reales ni se mide rendimiento.
