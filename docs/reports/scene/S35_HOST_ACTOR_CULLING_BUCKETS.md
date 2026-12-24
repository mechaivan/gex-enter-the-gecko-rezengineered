# S-35 - Descarte de caras traseras y orden por buckets de profundidad del anfitrión `tuxgex2_` en DX11

> **Nota de S-36 (2026-12-23):** la auditoría de fidelidad facial
> [`S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md`](S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md)
> rectifica la pose de referencia: `orig_ref.png` es el fotograma real n=307 y
> corresponde a la pose **1456**, no a 1458. Las métricas de este informe se
> tomaron en 1458 (pose posterior del giro); la emisión D aquí implementada
> sigue siendo correcta y no se modifica.

**Fecha:** 2026-12-22
**Rama:** `dev/gex`
**Naturaleza:** implementación en el port DX11 de la corrección de render del anfitrión `tuxgex2_` de MAP7 deducida en S-34, con validación en capturas DX11 reales y pruebas automáticas.
**Alcance:** solo la emisión del anfitrión `tuxgex2_` (descarte de caras traseras y orden por buckets de profundidad). No se reconstruye ni modifica geometría, UV, texturas, materiales, iluminación, escala, animación, jerarquía, ni el resto de actores, ni el nivel, ni el menú. No se activa z-buffer global ni el culling del pipeline. No se cambian porcentajes. La fidelidad visual **no se declara aceptada** hasta revisión del usuario.

---

## 1. Punto de partida: hallazgos recuperados de S-34

No se ha reinvestigado desde cero; se parte del informe
[`S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md`](S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md):

- **Geometría íntegra:** 334 vértices, 615 polígonos (506 planos `0x05FF` + 109 texturados `0x07FF`), 40 subpartes con partición exacta de los vértices y padres coincidentes, 18 registros UV, 6 texturas (T319 92 pol., T441/T444/T446 4 cada una, T463 3, T465 2), 0 índices inválidos. Anomalías propias del original: pol. 554/556 de área 3D nula, cara duplicada `(205,206,208)` en 347/567 y 8 grupos de posiciones duplicadas.
- **Causa 1 — descarte de caras traseras.** El emisor original del anfitrión (`0x471552` → `0x470f96` → `0x425010`) llama a `0x46b6b5` (`det2d`); con `[0x648900] = 0`, emite si `det2d < 0` (`0x4251d1`) y descarta si `det2d >= 0` (`0x4258a8`). El determinante se calcula sobre las coordenadas de pantalla empaquetadas (int16) de los tres vértices.
- **Causa 2 — orden por buckets.** `bucket = (z0 + z1 + z2) / 12 + layer * 2` (`idiv` de la suma de profundidades `+4` de cada vértice transformado; `movsbl [UV+0xB]` solo si `flags & 0x200`). Si el bucket es `< 0` o `>= 0xC00` se descarta. La tabla de `0xC00` entradas guarda pares `(cmd, next)` y cada comando se inserta al frente de la lista de su bucket (LIFO); el recorrido es de `0xBFF` hacia `0` (lejos → cerca). El anfitrión no usa z-buffer: usa culling + painter por buckets.
- **Causa en el port.** `actor_scene.c` `emit_mesh` emitía los 615 polígonos en orden de modelo con `gex_emit_project` + `gex_emit_output_push`, sin gate de cara trasera ni clave de profundidad; `scene_level.c` añadía los actores después del `gex_emit_sort` del nivel; `d3d11_pipeline.c` tiene `CULL_NONE`, `DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS`. El comentario S-19 “se conserva el orden del modelo” era incorrecto para el anfitrión.
- **Simulación S-34 (pose 1458, 1024×768, cámara S-32, floor ×2):** A (orden de modelo, sin culling) reproduce los defectos; B (solo culling) sigue sucia; C (solo buckets descendentes) limpia; D (culling + buckets descendentes) limpia = emisor original; E (buckets ascendentes) falla; F (sin culling, profundidad descendente) limpia. En A, 16 000/43 308 px de silueta (36,9 %) tenían ganador trasero; región HOLE 1 977 px con 91,5 % rosa en el original real frente a 2,4 % rosa / 95,7 % oscuro en el port.
- **Limitaciones heredadas:** consumidor estático de la tabla `0xC00` no localizado en `GEX3D.EXE`; dirección descendente y LIFO intra-bucket inferidas de `0x425010` y confirmadas por simulación D frente a E; registros de 44 B, campos `b8..b10`, `b15`, `f2`, `fp` volcados sin interpretar.

---

## 2. Descarte de caras traseras implementado

En `port/src/scene/actor_scene.c`:

- `actor_host_det2d(const int16_t x[3], const int16_t y[3])` calcula
  `(x1-x0)*(y2-y0) - (x2-x0)*(y1-y0)` con aritmética `uint32_t` (wrap de 32 bits) y devuelve el resultado como `int32_t`.
- Se aplica **solo** en la nueva ruta `emit_host` del anfitrión, después de proyectar el triángulo con la ruta existente del port (`gex_emit_project`, proyección truncante de la división entera, `near_z` incluido):
  - `det < 0`: se emite.
  - `det > 0`: se cuenta en `host_culled_back` y se descarta.
  - `det == 0`: se cuenta en `host_culled_degenerate` y se descarta (cara degenerada, también descartada por el original).
- Convención de orientación y coordenadas verificada: `det2d` se evalúa sobre las mismas `x[3]`/`y[3]` int16 que se envían a la GPU, que ya están empaquetadas en pantalla por `gex_emit_project`; la convención coincide con la del nivel (`emit_backfacing` en `emit.c` descarta `det2d >= 0`), pero la fórmula del bucket del anfitrión no reutiliza la del nivel (`(maxz >> 2) + 4*layer`), sino la de `0x425010`.
- El descarte se controla con el modo (`use_cull` en D/B). En A y C no se descarta nada y se conservan los 615 polígonos para diagnóstico.
- No se toca el pipeline D3D11: sigue sin z-buffer y con `CULL_NONE`; el descarte es por polígono en la emisión, como en el original.

---

## 3. Buckets de profundidad implementados

En `port/src/scene/actor_scene.c`:

- `actor_host_bucket(const gex_emit_triangle *tri, uint16_t poly_flags)`:
  - suma `z[0] + z[1] + z[2]` con wrap de 32 bits (`uint32_t` reinterpretado como `int32_t`);
  - divide entre 12 con la división C (truncante hacia cero), que corresponde al `idiv` del original;
  - si `poly_flags & 0x200`, suma `layer * 2` (con `layer` = `tri->layer`, tomado de `[UV+0xB]`);
  - devuelve el bucket como `int32_t`.
- **Límites:** si el bucket es `< 0` o `>= 0xC00` (`GEX_EMIT_BUCKET_COUNT`), el polígono se descarta en C/D y se cuenta en `host_bucket_dropped`; el mínimo/máximo de buckets emitidos se registra en `host_bucket_min`/`host_bucket_max`.
- **Ordenación:** en C/D los triángulos frontales se ordenan con `qsort` por `(bucket descendente, orden de emisión descendente)`. Esto equivale a recorrer los buckets de `0xBFF` a `0` y, dentro de cada bucket, sacar la lista LIFO: el último polígono insertado (mayor índice en orden de modelo) se dibuja primero y el primero se dibuja al final (encima). En A/B se conserva el orden de modelo.
- **Integración:** el anfitrión se sigue emitiendo primero, antes de las 4 lámparas (380 triángulos), 2 antorchas (76) y el OVNI (186 cuando procede). No se altera el orden del nivel ni del menú: `scene_level.c` sigue añadiendo los actores después de `gex_emit_sort` del nivel, y el prefijo de nivel+menú queda intacto (verificado por pruebas y por capturas).
- **Unidades y correspondencia:** `z` es la profundidad proyectada del vértice en el espacio de cámara (el mismo `c2` que usa `gex_emit_project` para el `near_z` y la división de pantalla). El rango real medido en las 12 poses capturadas es `[136..213]`, muy por debajo de `0xC00`; no hubo ningún descarte por bucket fuera de rango ni recorte por `near_z` en las poses reales. El campo `flags` se copió al triángulo emitido (`actor_poly.flags` → `gex_emit_triangle.flags`) para aplicar `flags & 0x200`; en el anfitrión de MAP7 todos los UV tienen `layer = 0`, por lo que el término `layer*2` es 0 en la práctica, pero la fórmula queda implementada tal como está en el original.

**Qué es RE directa y qué es inferencia respaldada:**

| Elemento | Origen |
|---|---|
| `det2d` sobre coordenadas empaquetadas; `det < 0` emite, `det >= 0` descarta | RE directa de S-34 (`0x46b6b5`, `0x425148`, `0x4251d1`, `0x4258a8`, `[0x648900] = 0`) |
| `bucket = (z0+z1+z2) / 12 + layer*2` con `flags & 0x200`, límites `[0, 0xC00)` | RE directa de S-34 (`0x4250af..0x4250f1`) |
| Inserción LIFO por bucket y tabla de `0xC00` pares `(cmd, next)` | RE directa de S-34 (`0x425010`) |
| Recorrido de `0xBFF` hacia `0` (bucket descendente) | Inferencia de S-34 a partir de `0x425010`, confirmada por simulación (D limpia frente a E sucia) y por las capturas reales S-35 |
| Desempate intra-bucket por índice descendente (LIFO) | Inferencia de S-34, confirmada por simulación y por las capturas S-35 (C/D limpios; A/B con parches) |
| Consumidor estático de la tabla en `GEX3D.EXE` | No localizado (limitación heredada) |
| Proyección truncante del port (`gex_emit_project`) frente a `floor ×2` de la simulación S-34 | RE directa del `idiv` x86 en el original; corrige el recuento 316/299 → 315/300 (ver §6) |

---

## 4. Variantes comparables A–D

Se añadió el enum `gex_actor_host_mode` en `actor_scene.h` y la API
`gex_actor_scene_set_host_mode`, `gex_actor_scene_host_mode`,
`gex_actor_host_mode_name`; en `scene_level.h/.c`,
`gex_scene_level_set_actor_host_mode` y `gex_scene_level_actor_host_mode`; y en
`i4_main_win32.c` la opción de línea de órdenes `--actor-host-mode A|B|C|D`
(por defecto **D**, comportamiento normal). El modo por defecto en
`gex_actor_scene_create` es D; A/B/C son modos de diagnóstico separados y no se
activan solos.

| Variante | Descarte `det2d` | Orden por buckets | Descripción |
|---|---|---|---|
| **A** | No | No | Orden de modelo con los 615 polígonos = comportamiento anterior a S-35 |
| **B** | Sí | No | Solo descarte de caras traseras/degeneradas, orden de modelo |
| **C** | No | Sí | Sin descarte, orden por buckets descendentes LIFO |
| **D** | Sí | Sí | Descarte + buckets = simulación corregida de S-34 y comportamiento normal |

Todas las variantes comparten pose, cámara, escala, materiales, iluminación y
texturas; solo cambia la emisión del anfitrión. `gexloop.exe` imprime la
variante activa y las estadísticas del anfitrión:

```
actores: variante del anfitrion D (--actor-host-mode)
actors: host mode=D emitidos=315 descartados=300 (traseras=290 degenerados=10) recorte=0 bucket_fuera=0 buckets=[153..207] actor_triangles=771
```

También se corrigió la detección del OVNI en `i4_main_win32.c`: antes usaba
`actor_triangles > 1071u`, que deja de ser válido al reducir D el número de
triángulos del anfitrión; ahora usa `gex_actor_scene_get_stats(...).ufo_visible`.
El OVNI, las lámparas, las antorchas, el nivel y el menú no cambian de emisión.

---

## 5. Validación visual en capturas DX11 reales

**Comando usado** (960×540, 6 presents, captura en el fotograma 2, cámara
congelada en la muestra 429, pose del anfitrión por `--actor-frame`):

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path \
  --camera-path-freeze 429 --menu --textures-final --frames 6 \
  --screenshot <salida.ppm> --screenshot-frame 2 \
  --actor-frame <N> --actor-host-mode <A|B|C|D>
```

Las capturas se normalizan a 1024×768 (recorte 720×540 + escalado ×2, igual que
S-33) para compararlas con `orig_ref.png` (original real, pose 1458). Se
capturaron A–D en 10 poses que cubren los 8 slots idle (`428, 429, 443, 480,
724, 850, 875, 935, 1030, 1458`) y la variante por defecto sin
`--actor-host-mode` en 1458.

### 5.1 Comprobaciones de identidad

| Comprobación | Resultado |
|---|---|
| D 1458 frente a la variante por defecto (sin opción) | **0 px distintos** |
| A 1458 frente a la captura S-33 `port_f3_1458_norm1024.png` | **0 px distintos** (A reproduce exactamente el comportamiento anterior) |

### 5.2 Pose 1458 frente a `orig_ref.png` (1024×768)

| Imagen | Diff imagen completa | Diff caja anfitrión `(470,140,800,650)` | Píxeles rosa en caja | IoU máscara rosa vs original |
|---|---:|---:|---:|---:|
| Original real (`orig_ref.png`) | 0 | 0 | 3 790 | 1,000 |
| Port S-33 (= A) | 772 626 | 165 473 | 1 909 | 0,222 |
| B (solo descarte) | 771 659 | 164 506 | 2 790 | 0,407 |
| C (solo orden) | 770 577 | 163 424 | 3 152 | 0,699 |
| **D (descarte + orden)** | **770 497** | **163 344** | **3 150** | **0,699** |

La diferencia de imagen completa está dominada por el fondo, el encuadre y la
iluminación del nivel/menú (heredados de S-33 y fuera del alcance de S-35). En
la caja del anfitrión, D es la variante más cercana al original.

**Región HOLE** (1 866 px donde D es rosa y A no lo es; caja del anfitrión):

| Imagen | Rosa | Oscuro | RGB medio |
|---|---:|---:|---|
| Original real | 1 833 (98,2 %) | 12 (0,6 %) | (212,4; 126,3; 147,0) |
| S-33 / A | 0 (0,0 %) | 1 842 (98,7 %) | (3,8; 0,0; 0,0) |
| B | 894 (47,9 %) | 970 (52,0 %) | (102,6; 60,0; 72,8) |
| C | 1 864 (99,9 %) | 0 (0,0 %) | (213,0; 126,0; 147,7) |
| **D** | **1 866 (100,0 %)** | **0 (0,0 %)** | **(213,0; 126,0; 147,7)** |

**Región EXTRA** (625 px donde A es rosa y D no lo es):

| Imagen | Rosa | Oscuro |
|---|---:|---:|
| Original real | 12 (1,9 %) | 271 (43,4 %) |
| S-33 / A | 625 (100,0 %) | 0 (0,0 %) |
| B | 608 (97,3 %) | 0 (0,0 %) |
| C | 0 (0,0 %) | 227 (36,3 %) |
| **D** | **0 (0,0 %)** | **233 (37,3 %)** |

**Caja pecho/pajarita `(570,285,170,145)`:** original 3 165 px rosa de 24 650
(12,8 %); A 1 524 (6,2 %); B 2 396 (9,7 %); C y D 2 817 (11,4 %).

### 5.3 Comparativa visual A–D frente al original (pose 1458)

Paneles lado a lado (original real | A | B | C | D) en `%TEMP%\s35\`:

- `s35_full.png` — silueta completa; `s35_fullframe_orig_vs_D.png` — fotograma completo original vs D.
- `s35_head.png` — cabeza/ojos/cara.
- `s35_chest.png` — pecho/pajarita/camisa y solapas del smoking.
- `s35_armhand.png` — brazos/manos.
- `s35_hip.png` — cadera/cola.
- `s35_legs.png` — piernas.
- `s35_feet.png` — pies.
- `s35_multipose_ABCD.png` — A|B|C|D en 7 poses más (`428, 480, 724, 850, 875, 935, 1030`).
- `s35_D_poses.png` — variante D en las 7 poses.

**Lectura de los paneles:**

- **A (anterior):** reproduce los defectos de S-33: parche oscuro y fragmentos
  en el pecho, astillas verdes/moradas en brazos, piernas y cadera, parches
  naranjas en la cabeza y el ojo.
- **B (solo descarte):** elimina parte de las astillas, pero deja un agujero
  oscuro en la camisa (en 1458, 970 px oscuros donde D es rosa; 972 px de la
  máscara rosa de D que B no cubre) y restos oscuros en brazos/piernas: el
  descarte solo no basta.
- **C (solo orden):** sale limpio en el cuerpo y la camisa (99,9 % rosa en
  HOLE), pero conserva caras traseras en bordes/silueta que D elimina (C−D =
  1 019 px en la caja del anfitrión en 1458).
- **D (normal):** elimina el agujero de la camisa (100 % rosa en HOLE), las
  astillas de brazos/piernas/cadera y los parches de cabeza/ojo; reproduce la
  silueta y el pecho del original. D coincide con C en la zona interior y
  recorta las caras traseras del contorno.

### 5.4 Diferencias entre variantes por pose (caja del anfitrión, px distintos)

| Pose | A−D | B−D | C−D | Rosa A | Rosa B | Rosa C | Rosa D | D rosa y A no | D rosa y B no (B oscuro) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 428 | 19 612 | 5 370 | 631 | 1 421 | 3 522 | 3 388 | 3 388 | 2 151 | 135 (135) |
| 429 | 19 948 | 5 911 | 835 | 1 554 | 3 525 | 3 438 | 3 438 | 2 147 | 248 (248) |
| 443 | 19 351 | 4 922 | 581 | 1 458 | 3 830 | 3 520 | 3 522 | 2 158 | 0 (0) |
| 480 | 19 607 | 5 220 | 1 195 | 2 054 | 3 971 | 3 831 | 3 835 | 2 040 | 0 (0) |
| 724 | 26 790 | 5 500 | 875 | 2 401 | 2 564 | 1 947 | 1 947 | 834 | 458 (406) |
| 850 | 19 885 | 6 752 | 1 822 | 1 755 | 3 852 | 3 497 | 3 502 | 2 075 | 17 (17) |
| 875 | 16 328 | 4 055 | 260 | 1 865 | 194 | 22 | 22 | 13 | 0 (0) |
| 935 | 21 694 | 6 860 | 1 093 | 2 380 | 4 045 | 3 881 | 3 927 | 1 731 | 63 (63) |
| 1030 | 21 547 | 5 881 | 884 | 1 504 | 3 568 | 3 431 | 3 436 | 2 034 | 100 (100) |
| 1458 | 18 706 | 6 207 | 1 019 | 1 909 | 2 790 | 3 152 | 3 150 | 1 866 | 972 (970) |

(En la pose 875 el anfitrión queda parcialmente fuera del encuadre por la pose
del clip 6; aun así D es limpio y coherente con C.)

### 5.5 Recuentos por pose con la cámara real de la captura (matriz S-32, proyección del port)

Recuentos de emisión del anfitrión en modo D (idénticos en B) para las poses
medidas; la tabla de 12 fotogramas/clips se comprueba en `test_actor_scene.c`
con la matriz S-32 y, en las 10 poses capturadas, coincide con la emisión real
de `gexloop`:

| Pose (slot, fotograma de clip) | Emitidos | Traseras | Degenerados | Buckets | `actor_triangles` en captura / emisión real |
|---|---:|---:|---:|---|---:|
| 410 (slot 0, cf 17) | 330 | 269 | 16 | 145..209 | — (prueba directa; compuerta BP<414) |
| 411 (slot 0, cf 18) | 333 | 270 | 12 | 145..209 | — (prueba directa; compuerta BP<414) |
| 428 (slot 0, cf 2) | 327 | 279 | 9 | 146..210 | 969 = 327 + 456 + 186 (OVNI visible) |
| 429 (slot 0, cf 3) | 333 | 273 | 9 | 146..209 | 975 = 333 + 456 + 186 (OVNI visible) |
| 443 (slot 0, cf 17) | 330 | 269 | 16 | 145..209 | 972 = 330 + 456 + 186 (OVNI visible) |
| 480 (slot 7, cf 21) | 279 | 325 | 11 | 148..201 | 921 = 279 + 456 + 186 (OVNI visible) |
| 704 (slot 0, cf 28) | 334 | 268 | 13 | 144..208 | 790 = 334 + 456 (prueba; OVNI oculto) |
| 724 (slot 2, cf 15) | 274 | 325 | 16 | 155..194 | 730 = 274 + 456 (OVNI oculto) |
| 850 (slot 3, cf 13) | 305 | 302 | 8 | 145..213 | 761 = 305 + 456 (OVNI oculto) |
| 875 (slot 6, cf 10) | 277 | 321 | 17 | 136..205 | 733 = 277 + 456 (OVNI oculto) |
| 935 (slot 4, cf 19) | 285 | 318 | 12 | 155..209 | 741 = 285 + 456 (OVNI oculto) |
| 1030 (slot 5, cf 10) | 303 | 306 | 6 | 149..200 | 759 = 303 + 456 (OVNI oculto) |
| **1458 (slot 1, cf 18)** | **315** | **290** | **10** | **153..207** | **771 = 315 + 456 (OVNI oculto)** |

`456` = 380 triángulos de las 4 lámparas + 76 de las 2 antorchas; el OVNI
aporta 186 cuando `ufo_visible`. Las poses 410/411/704 no se capturaron con
`gexloop` en esta etapa: sus recuentos del anfitrión salen de la tabla de
pruebas con la misma matriz y proyección; 704 se emite además en la prueba de
escena (790 con OVNI oculto) y 410/411 quedan por debajo de la compuerta S-18
`frame < 414` (no modificada). En todas las poses medidas: 0 recortes por
`near_z`, 0 descartes por bucket fuera de rango. `zero_ids` de 1458:
`[27, 81, 84, 350, 498, 549, 550, 559, 568, 569]`.

### 5.6 Defectos residuales en D (cuantificados, sin ocultar)

- **Fondo, encuadre y nivel/menú:** la diferencia de imagen completa frente a
  `orig_ref.png` es 770 497 px de 786 432; incluye el fondo del nivel, el
  encuadre, el menú y la iluminación del escenario, que S-35 no toca (heredado
  de S-33/S-19).
- **Pose y encuadre del anfitrión:** 1458 es el mejor ajuste, no una
  correspondencia píxel a píxel; persisten el error de la instrucción exacta
  del ×2, la ruta formal de redondeo x87, los overrides `obj+0xb8`, la
  extrapolación BP≥3225 y los slots 8–52 no embebidos (limitaciones de S-33).
- **Entonación de materiales/iluminación:** la camisa de D conserva el tono
  algo más magenta/brillante en zonas sombreadas respecto al original (S-33);
  el ojo sale más claro/lavanda que en `orig_ref.png` y el verde del cogote
  ocupa algo más. No se corrige en S-35 (materiales/UV/pose fuera de alcance).
- **Caja de pecho/pajarita:** D cubre 2 817 px rosa frente a 3 165 del
  original en la caja (11,4 % frente a 12,8 %), coherente con el residual de
  pose/encuadre y de la máscara de color.
- **Otras poses:** no hay capturas del original para 428/480/724/850/875/935/
  1030 en este entorno; la comparación con el original se limita a 1458 y en
  el resto se comparan A–D entre sí. La pose 875 queda parcialmente fuera de
  cuadro por el propio clip.
- **Sin z-buffer:** el pipeline sigue sin z-buffer; la oclusión entre el
  anfitrión y el nivel/OVNI no se resuelve globalmente (fuera del alcance:
  el original usa esta ruta de buckets para el anfitrión).

---

## 6. Pruebas automáticas y discrepancias

### 6.1 Suite completa

`cd port; .\build.ps1 test` (salida guardada en `%TEMP%\s35\test_suite_s35.txt`):

- **31 bloques, 231 727 comprobaciones, 0 fallos** (S-34: 219 637; +12 090 de S-35).
- `test_actor_scene`: **15 253 comprobaciones, 0 fallos** (S-34: 3 163).

Cobertura S-35 en `test_actor_scene.c`:

- **Descarte:** caras frontales, traseras y degeneradas (`det == 0`) con la
  convención `det < 0` emite; recuento exacto de 615 polígonos por variante
  (A/C 615 emitidos; B/D 315 emitidos y 300 descartados = 290 traseras + 10
  degeneradas en 1458); comprobación de que cada emitido en D es frontal
  (`det < 0`) y conserva exactamente los atributos del polígono de origen
  (`source_poly`, coordenadas, profundidad, color, UV, flags, layer).
- **Buckets:** fórmula `(z0+z1+z2)/12 + layer*2` con `flags & 0x200`; orden
  descendente estricto de buckets; dentro de cada bucket, LIFO (índice de
  polígono descendente); comprobación de orden en todas las poses de la tabla
  de clips; profundidades fuera de rango (`bucket >= 0xC00` y `< 0`) se
  descartan sin desbordes; recorte por `near_z` contabilizado sin corrupción.
- **Recuentos:** pose 1458 con la matriz S-32/cámara real (315/290/10, buckets
  153..207) y con una matriz alternativa de prueba (269/254/92, buckets
  810..868); tabla de 12 fotogramas/clips con emitidos, traseras, degenerados y
  rango de buckets; emisión real en los fotogramas 414 (296/247/72, buckets
  428..488, `actor_triangles=938`), 428 (327/279/9, 146..210, 969) y 704
  (334/268/13, 144..208, 790).
- **Aislamiento y no regresión:** el prefijo de nivel+menú no cambia entre
  variantes; lámparas (380), antorchas (76) y OVNI (186) conservan recuentos y
  atributos; materiales (base `0x808080` + tabla `min(2c,255)` en texturados,
  payload crudo + bypass en planos), iluminación Q12 y animación por subpartes
  no cambian (pruebas S-31/S-33 adaptadas a modo A para conservar los recuentos
  históricos de 615 y comprobar que al volver a D los recuentos son los de D).
- **API y CLI:** `gex_actor_scene_set_host_mode` rechaza modos inválidos, el
  modo por defecto es D, nombres A/B/C/D; la opción `--actor-host-mode` se
  aplica tras habilitar actores y la detección de OVNI usa `ufo_visible`.

### 6.2 Discrepancia 316/299 (simulación S-34) frente a 315/300 (port/captura real)

La simulación de S-34 usó proyección `floor(c*320/c2)+offset` y luego ×2; el
port (y el original, cuyo compilador emite `idiv` truncante hacia cero) usa
división truncante. La diferencia de redondeo cambia el signo del determinante
de **un solo polígono, el 360**: `det = -44` con `floor`, `det = +3` con
truncante. Por eso el port y la captura real dan **315 emitidos / 300
descartados (290 traseras + 10 degeneradas)** y la simulación S-34 daba
316/299 (289 traseras + 10 degeneradas). No es un fallo de la implementación:
es una corrección documentada del modelo de simulación de S-34; el polígono
360 es frontal con la aritmética real del port. La lista de `det == 0` no
cambia: `[27, 81, 84, 350, 498, 549, 550, 559, 568, 569]`. No se ha vuelto a
ejecutar el ejecutable original en S-35 (no se añadieron trazas nuevas); la
conclusión se apoya en el desensamblado de S-34 y en la aritmética de la
proyección del port.

### 6.3 Otras observaciones y resultados negativos

- **B sigue sucio** (agujero oscuro en la camisa: 970 px oscuros donde D es
  rosa en 1458; 406 px en 724): confirma que el descarte solo no basta.
- **C es limpio pero no fiel al recuento del original**: conserva caras
  traseras en el contorno (C−D = 581–1 822 px en la caja del anfitrión según la
  pose) y emite 615 polígonos, no 315; no reproduce la emisión del original.
- **La matriz `emit matrix` que imprime `gexloop` al arrancar** (`[-2636 -5998
  0] [-3430 1508 -5374] [3074 -1352 -2343]`, T `(7467,4494,1345)`) es la del
  fotograma inicial, antes de la trayectoria; la cámara congelada en la
  muestra 429 usa la matriz S-32 `[-2264 -6148 0] [-272 100 -6545] [3838 -1414
  -182]`, T `(1970,450,-1925)`. La primera se conserva en las pruebas como
  matriz alternativa (269/346, buckets 810..868) para cubrir otra orientación;
  no debe citarse como la cámara de la captura real.
- **La opción por defecto no cambia el resultado**: D sin `--actor-host-mode`
  es idéntico píxel a píxel a D explícito.
- **A es idéntico a S-33** (0 px): la variante de diagnóstico reproduce
  exactamente el comportamiento anterior y sirve de referencia.

---

## 7. Correspondencia con el original y orden por buckets

El orden por buckets implementado reproduce lo esperado: D y C salen limpios y
coinciden con el original en las zonas medidas (HOLE 100 % rosa en D frente a
98,2 % del original; EXTRA 0 % rosa en D frente a 1,9 % del original), mientras
que A reproduce los defectos y B/E no bastan. No se ha encontrado discrepancia
entre el orden implementado y el comportamiento esperado que obligue a plantear
otra solución; las únicas diferencias cuantificadas son el redondeo de la
proyección (polígono 360, §6.2) y los residuales de pose/materiales/fondo
(§5.6), ajenos a la ruta de culling/buckets.

---

## 8. Archivos, reproducción y evidencias

**Archivos modificados (solo en `dev/gex`):**

- `port/include/gex/actor_scene.h` — enum `gex_actor_host_mode`, campos de
  estadísticas S-35 (`host_emitted`, `host_culled_back`,
  `host_culled_degenerate`, `host_culled`, `host_depth_clipped`,
  `host_bucket_dropped`, `host_bucket_min`, `host_bucket_max`, `host_mode`),
  API de modo; comentario obsoleto corregido.
- `port/src/scene/actor_scene.c` — `actor_poly.flags`; refactor de
  `actor_prepare_triangle` + `emit_mesh` (misma ruta para lámparas/antorchas/
  OVNI); nueva ruta `emit_host` con `actor_host_det2d`, `actor_host_bucket`,
  ordenación por buckets LIFO y variantes A–D; contadores y API de modo.
- `port/include/gex/scene_level.h` y `port/src/scene/scene_level.c` — setters/
  getter de modo y comentario S-19 actualizado (el orden de modelo solo se
  conserva en A/B).
- `port/src/app/i4_main_win32.c` — `--actor-host-mode A|B|C|D`, ayuda, print de
  variante y estadísticas del anfitrión, detección de OVNI por `ufo_visible`.
- `port/tests/test_actor_scene.c` — pruebas S-35 y adaptación de las pruebas
  heredadas S-19/S-26/S-31/S-33 a modo A con vuelta a D.

**Reproducción:**

```
cd port
.\build.ps1 test
.\build.ps1 loop
build\gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path ^
  --camera-path-freeze 429 --menu --textures-final --frames 6 ^
  --screenshot %TEMP%\s35\cap_D_1458.ppm --screenshot-frame 2 ^
  --actor-frame 1458 --actor-host-mode D
```

**Evidencias locales (`%TEMP%\s35\` y `%TEMP%\s35_evidencias.zip`):**

- Capturas DX11 reales normalizadas (`cap_{A,B,C,D}_<pose>_norm1024.png`,
  `cap_default_1458_norm1024.png`), PPM originales y logs
  `run_{A,B,C,D}_<pose>.txt`, `run_default_1458.txt`.
- Paneles: `s35_full.png`, `s35_head.png`, `s35_chest.png`, `s35_armhand.png`,
  `s35_hip.png`, `s35_legs.png`, `s35_feet.png`, `s35_fullframe_orig_vs_D.png`,
  `s35_multipose_ABCD.png`, `s35_D_poses.png`.
- Métricas y datos: `visual_out.txt`, `metrics_out.txt`, `test_suite_s35.txt`.
- Scripts: `s35_visual.py`, `s35_metrics.py`, `s35_panels.ps1`, `pngutil.py`,
  `s35_counts.py`, `s35_expected.py`, `s35_diffpoly.py`, `s35_divcheck.py`.
- Galería navegable: `galeria_s35.html`; ZIP de evidencias:
  `%TEMP%\s35_evidencias.zip` (verificado con `zipfile.testzip()` y
  comprobación de todas las referencias `src`).

Sin datos personales ni archivos originales protegidos del juego en las
evidencias; las capturas del original se limitan a `orig_ref.png` ya usada en
S-31/S-33.

---

## 9. Estado y pendientes

- **S-35 implementada, probada y capturada**; queda **pendiente de revisión
  visual del usuario**. No se inicia otra etapa ni se amplía a otros actores
  hasta esa revisión.
- S-33 sigue pendiente de revisión visual.
- Limitaciones abiertas: consumidor estático de la tabla de buckets no
  localizado; residuales de pose/encuadre/redondeo x87/overrides/slots 8–52;
  entonación de materiales/iluminación en zonas sombreadas; sin capturas del
  original en poses distintas de 1458.
- Porcentajes sin cambios: MAP7 10/15 = 67 %, barra principal 10 % = 1/10,
  fundamentos 100 % 7/7, audio 75 % 3/4, entrada 33 % 1/3, jugabilidad 0/6,
  modernización 0/26. `docs/PROJECT_STATUS.svg` no cambia.
