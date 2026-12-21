# S-34 - Auditoría de integridad geométrica y reconstrucción del modelo original del anfitrión `tuxgex2_` de MAP7 (solo investigación)

**Fecha:** 2026-12-21
**Rama:** `dev/gex` (base S-33: `bfd3d1376efad9947770e0e0f7f897446d11a1ab`; `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`, intacta)
**Naturaleza:** auditoría de solo lectura y diagnóstico. No modifica renderer, materiales, iluminación, escala, animación, jerarquía, actores ni escenarios. No implementa correcciones ni cambia porcentajes.
**Evidencias locales:** `%TEMP%\s34\` (galería `galeria_s34.html` y ZIP `%TEMP%\s34_evidencias.zip`). No se publican en el repositorio y no contienen datos personales.

---

## 0. Veredicto y resumen

**Integridad geométrica: A (íntegra y coincidente).** El modelo original del anfitrión `tuxgex2_` en `MAP7.DFX` contiene **334 vértices, 615 polígonos (506 planos `0x05FF` + 109 texturados `0x07FF`), 40 subpartes, 18 registros UV y 6 texturas**, con índices válidos (0 inválidos, 0 polígonos con índice repetido), partición exacta de los 334 vértices entre las subpartes, jerarquía de padres coincidente con el reproductor S-33 y UV/texturas íntegros (0 registros perdidos). El port DX11 carga y emite esa misma geometría (334/334 vértices, 615/615 polígonos, 506/506 planos, 109/109 texturados, 40/40 subpartes) y la pose 1458 coincide 40/40 con el original.

**Causa real de los defectos visuales de S-32/S-33: render, no geometría.** El emisor original del anfitrión (`0x471552` → `0x470f96` → **`0x425010`**) hace dos cosas que el port no hace al emitir actores:

1. **Culling de caras traseras por polígono:** `0x46b6b5` calcula `det2d`; con `[0x551644]→[0x648900] = 0`, `0x425010` emite solo si `det < 0` y descarta `det >= 0` (`0x4251a7..0x4251d1` / `0x4258a8`). En la pose 1458 descarta **299 de 615 (48,6 %)** — 289 traseras + 10 de área proyectada nula — y emite **316 (51,4 %)**.
2. **Orden painter por buckets de profundidad:** `bucket = (depth[v0]+depth[v1]+depth[v2]) / 12 + layer*2` (división entera; `layer = [UV+0xB]` si `flags & 2`), con tabla de **0xC00** buckets en `arg2`, **LIFO dentro del bucket** y comandos de `0x20/0x24/0x2C/0x18` B; se dibuja lejos→cerca.

El port, en cambio, emite los **615 polígonos** del anfitrión en orden de modelo (`actor_scene.c` `emit_mesh` → `gex_emit_project` + `gex_emit_output_push`, sin `emit_gate`/`emit_backfacing`), los añade **después** del `gex_emit_sort` del nivel en `scene_emit_actors` (`scene_level.c:870`) y su pipeline tiene **`CULL_NONE`, `DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS`** (`d3d11_pipeline.c`). Sin culling y sin orden de profundidad ni z-buffer, las caras traseras (traje, etc.) pintadas más tarde **sobrescriben** a las frontales (camisa, pajarita, cadera, manos, pies): agujero negro, fragmentos, articulaciones rotas.

**Simulación cuantitativa (pose 1458, 1024×768):** la variante A (orden de modelo, sin culling, sin orden; equivale al port) reproduce los defectos del port real: **16 000/43 308 px de silueta (36,9 %)** tienen un polígono trasero como ganador visible; la región **HOLE** (1 977 px donde el emisor original pinta camisa) queda en el port real **95,7 % oscura (RGB medio 11,6/5,5/5,1)** frente a **91,5 % rosa** en el original, y la simulación A la pinta con traje (37,5/33,2/57,8); la región **EXTRA** (1 843 px) tiene **32,4 % rosa** en el port real frente a **0,8 %** en el original, y la simulación A la pinta 100 % rosa. La variante **D (culling `det<0` + buckets descendentes = emisor original)** sale limpia y su máscara rosa tiene **IoU 0,605 con el original real**, frente a 0,159 de A y 0,340 del port real con A. La variante B (solo culling, orden de modelo) **sigue sucia** (5 913 px distintos de D): el orden painter es imprescindible además del culling.

**No se declara S-34 cerrada visualmente.** Es un diagnóstico para revisar y autorizar (o no) una corrección futura de la emisión de actores. Sin cambios de código ni de porcentajes.

---

## 1. Alcance, fuentes y método

- **Punto de partida:** S-32 (auditoría de pose, iluminación y materiales) y S-33 (implementación de materiales, escala 1,0 y animación por subpartes). No se reabren las investigaciones ya cerradas; se usan como contrato y se verifica su base geométrica.
- **Fuentes primarias:**
  - `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (imagen desde `0x19800`; modelo, vértices, polígonos, subpartes, UV y texturas).
  - `C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE` (PC original; desensamblado `%TEMP%\s33_gex_disasm.txt`, solo lectura; trazas y desensamblados `%TEMP%\s34_f425010_full.txt`, `s34_f470f96.txt`, `s34_f46b6b5_full.bin`, `s34_f469e70_full.txt`).
  - Port DX11 actual: `port/src/scene/actor_scene.c`, `port/src/scene/scene_level.c`, `port/src/emit/emit.c`, `port/src/render/d3d11_pipeline.c`, `port/src/asset/actor.c`, `port/include/gex/actor.h`, `port/src/geometry/geometry.c`, `port/src/scene/actor_anim_gex.h`, `port/src/scene/actor_pose_gex.h`.
  - Pose 1458: `%TEMP%\s32_poses_p12.pkl` (poses capturadas en S-32) y reproductor S-33.
  - Capturas reales: `%TEMP%\s33\orig_ref.png` (original PC, pose 1458, 1024×768) y `%TEMP%\s33\port_f3_1458_norm1024.png` (captura real DX11 del port, `--actor-frame 1458 --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot-frame 2`, normalizada a 1024×768).
- **Método:** volcado completo de `MAP7.DFX` (`s34_tables.py` → `tables_raw.txt`), auditoría de vértices/índices/polígonos/subpartes/UV, lectura de disasm y trazas del emisor original, comparación código original vs port, reconstrucción offline de la pose 1458 con la cámara de S-32 (`M=[-2264,-6148,0,-272,100,-6545,3838,-1414,-182]`, `T3=[1970,450,-1925]`, clip `c2<160`, proyección `x=(c0*320)//c2+256`, `y=(c1*320)//c2+192`, ×2 a 1024×768), seis variantes A–F de emisión, simulación de máscaras/regiones y generación de paneles y zooms con `System.Drawing` (sin PIL).

---

## 2. Geometría original: estructuras y auditoría

### 2.1 Ubicaciones y estructuras (imagen del `.DFX` desde `0x19800`)

| Dato | Offset imagen | Registro | Contenido |
|---|---:|---:|---|
| Vértices | `0xCD540` | 12 B × 334 | `x,y,z` int16 LE; `+6` índice u16 de normal; `+8..+11` reservados (0 en los 334) |
| Polígonos | `0xCE4E8` | 12 B × 615 | `+0..+5` 3 índices u16; `+6` flags u16 (`0x05FF` plano / `0x07FF` texturado); `+8` dword payload (color plano) o puntero a registro UV (texturado) |
| Subpartes | `0xCD0FC` | 24 B × 40 | `+0,+2,+4` ceros; `+6` último polígono (`int16`); `+8/+0A` primer/último vértice (`int16`); `+0C..+10` pivote local; `+12` padre; `+14` puntero a registro de 44 B |
| Registros UV | `0xD01BC..0xD044C` | 16 B × 18 | `u0,v0,u1,v1,u2,v2` (u8); `+6` `texmode` u16 (`&0x3FFF` textura, bits 14-15 modo); `+8` b8; `+9` b9; `+10` b10; `+11` layer; `+12..+14` base RGB; `+15` `0x34` |
| Normales | `0x558800` (EXE) | 244 × Q12 | Tabla de normales ya verificada en S-29/S-31; el anfitrión usa índices 0..241 |

### 2.2 Conteos y anomalías del original

- **Vértices:** 334, todos con `owner` por rango de subparte (0 sin asignar). Normales usadas 0..241; reservados `+8..+11` todos cero (0 no nulos).
- **Polígonos:** 615 = **506 planos** (`0x05FF`) + **109 texturados** (`0x07FF`). **0 índices inválidos**, **0 polígonos con índice repetido**.
- **Anomalías presentes en el original** (fidelidad, no defecto del port):
  - **2 polígonos de área 3D cero:** pol. 554 `(154,155,153)` y pol. 556 `(152,155,154)`, por posiciones duplicadas de v154/v155 = `(0,0,-2)` (subpartes 17/18). Son datos originales; el emisor decide por `det2d` proyectado, no por área 3D.
  - **1 cara duplicada:** conjunto `(205,206,208)` en pol. 347 y pol. 567.
  - **8 grupos de posiciones duplicadas (16 vértices):** `(32,-1,-1)`[14,207] sub 1/20; `(0,-16,-61)`[22,58] sub 2/6; `(0,0,-2)`[154,155] sub 17/18; `(15,-38,10)`[176,194] sub 20; `(21,-27,3)`[197,202] sub 20; `(14,-40,1)`[198,203] sub 20; `(6,1,-18)`[239,244] sub 24; `(-4,1,-14)`[274,279] sub 29.
- **Payloads planos:** 7 valores únicos: `0x301FBAE1` ×255, `0x301F9000` ×146, `0x309B6800` ×54, `0x300000AC` ×20, `0x3088004F` ×14, `0x303636BE` ×9, `0x305F5FBB` ×8.

### 2.3 Los 40 nodos (subpartes)

Rangos `+8/+0A` **particionan exactamente 0..333 sin huecos ni solapes**; `fv/lv` se muestran como enteros con signo (`sub0` vacía, `lv=-1`). Padres `+0x12` coinciden con `PARENT` de S-33 en 1..39; `sub0` es raíz (`-1`). `f6` es el último polígono (`+6`, no usado por el emisor del anfitrión; suma de `f6+1` en las 37 subpartes no vacías = 617, no 615). `same/mixed` = polígonos cuyos 3 vértices pertenecen a una sola subparte o cruzan rangos; `first/touch` = polígonos por primer dueño / que tocan la subparte. **388/615 polígonos (63,3 %) cruzan rangos de subparte**, lo cual NO es un error: el original transforma **por vértice** (ver §5.1).

| i | padre | rango v | nv | pivote (x,y,z) | f6 | ptr44 | same | mixed | first | touch |
|---:|---:|---|---:|---|---:|---|---:|---:|---:|---:|
| 0 | -1 | 0..-1 (vacía) | 0 | (0,0,0) | -1 | `0xCD4BC` | 0 | 0 | 0 | 0 |
| 1 | 0 | 0..18 | 19 | (0,1,126) | 51 | `0xCD4E8` | 23 | 20 | 43 | 61 |
| 2 | 1 | 19..26 | 8 | (26,0,-3) | 14 | — | 8 | 10 | 18 | 24 |
| 3 | 2 | 27..32 | 6 | (11,-16,-62) | 13 | — | 1 | 8 | 9 | 22 |
| 4 | 3 | 33..48 | 16 | (-7,8,-51) | 25 | — | 11 | 21 | 32 | 42 |
| 5 | 4 | 49..57 | 9 | (4,-33,-1) | 7 | — | 3 | 4 | 7 | 21 |
| 6 | 1 | 58..66 | 9 | (-26,0,-4) | 17 | — | 9 | 10 | 19 | 27 |
| 7 | 6 | 67..72 | 6 | (-13,-16,-60) | 12 | — | 1 | 9 | 10 | 22 |
| 8 | 7 | 73..88 | 16 | (8,7,-52) | 25 | — | 11 | 15 | 26 | 42 |
| 9 | 8 | 89..97 | 9 | (-4,-32,-1) | 8 | — | 3 | 11 | 14 | 21 |
| 10 | 1 | 98..102 | 5 | (0,-5,30) | 13 | — | 0 | 11 | 11 | 25 |
| 11 | 10 | 103..109 | 7 | (0,1,37) | 20 | — | 2 | 23 | 25 | 39 |
| 12 | 11 | 110..121 | 12 | (0,8,29) | 18 | — | 6 | 15 | 21 | 38 |
| 13 | 12 | 122..131 | 10 | (0,0,28) | 26 | — | 0 | 20 | 20 | 42 |
| 14 | 13 | 132..137 | 6 | (0,-22,-3) | 13 | — | 0 | 13 | 13 | 31 |
| 15 | 14 | 138..148 | 11 | (0,-32,-7) | 15 | — | 15 | 4 | 19 | 26 |
| 16 | 14 | 149..151 | 3 | (0,-24,3) | 8 | — | 0 | 7 | 7 | 11 |
| 17 | 16 | 152..154 | 3 | (0,-8,-1) | 5 | — | 0 | 8 | 8 | 12 |
| 18 | 17 | 155..157 | 3 | (0,-7,-1) | 4 | — | 0 | 4 | 4 | 9 |
| 19 | 18 | 158..158 | 1 | (0,-4,0) | -1 | — | 0 | 1 | 1 | 3 |
| 20 | 13 | 159..209 | 51 | (0,-18,17) | 95 | — | 83 | 11 | 94 | 112 |
| 21 | 20 | 210..221 | 12 | (0,-44,-7) | 19 | — | 17 | 8 | 25 | 31 |
| 22 | 11 | 222..230 | 9 | (20,0,-2) | 20 | — | 9 | 5 | 14 | 28 |
| 23 | 22 | 231..234 | 4 | (26,-1,-44) | 5 | — | 0 | 11 | 11 | 16 |
| 24 | 23 | 235..246 | 12 | (26,0,-27) | 24 | — | 2 | 17 | 19 | 34 |
| 25 | 24 | 247..255 | 9 | (8,3,-17) | 4 | — | 3 | 7 | 10 | 21 |
| 26 | 24 | 256..258 | 3 | (3,-10,-9) | 1 | — | 1 | 2 | 3 | 7 |
| 27 | 11 | 259..267 | 9 | (-20,0,-1) | 17 | — | 9 | 7 | 16 | 28 |
| 28 | 27 | 268..271 | 4 | (-29,-2,-41) | 7 | — | 0 | 9 | 9 | 16 |
| 29 | 28 | 272..283 | 12 | (-26,0,-33) | 19 | — | 2 | 13 | 15 | 34 |
| 30 | 29 | 284..292 | 9 | (-8,4,-15) | 9 | — | 3 | 10 | 13 | 21 |
| 31 | 29 | 293..295 | 3 | (0,-11,-7) | 2 | — | 1 | 4 | 5 | 7 |
| 32 | 1 | 296..301 | 6 | (0,20,-37) | 12 | — | 2 | 8 | 10 | 22 |
| 33 | 32 | 302..307 | 6 | (0,25,-38) | 7 | — | 2 | 9 | 11 | 22 |
| 34 | 33 | 308..312 | 5 | (0,32,-13) | 12 | — | 0 | 15 | 15 | 20 |
| 35 | 34 | 313..317 | 5 | (0,28,-6) | 6 | — | 0 | 5 | 5 | 20 |
| 36 | 35 | 318..322 | 5 | (0,25,-1) | 12 | `0xCD514` | 0 | 15 | 15 | 20 |
| 37 | 36 | 323..327 | 5 | (0,23,1) | 10 | — | 0 | 9 | 9 | 20 |
| 38 | 37 | 328..332 | 5 | (0,25,4) | 5 | — | 0 | 9 | 9 | 15 |
| 39 | 38 | 333..333 | 1 | (0,32,11) | -1 | — | 0 | 0 | 0 | 5 |

- **Reparto funcional:** cabeza/cuello y subpartes faciales en 10–21 (sub20 = cabeza, 51 v / 95 polígonos); brazos/manos en 22–31; cadena de 8 nodos en 32–39 (38 vértices, v296..333); traje/cadera en 1–9.
- **Registros de 44 B** (`ptr44`): solo en subpartes 0 (`0xCD4BC`), 1 (`0xCD4E8`) y 36 (`0xCD514`), contiguos hasta `0xCD540`. Volcados en `tables_raw.txt` (p. ej. sub0: `+08=1,+0C=0xCD4D4,+18=0x3000,+1C=0x508,+20=0xFF120000,+24=0x00170017,+28=0x23E`; sub1: `+24=0x0066003B`; sub36: `+24=0x00700004`). Su significado no se ha interpretado; **no participa en la ruta de dibujo** del anfitrión (`0x425010` / `0x470f96` no los usan).
- **Campos `+4 = 0` en las 40 subpartes:** no son un bug; la ruta del anfitrión no usa `+4/+6` para dibujar (solo otros actores vía `0x4258bd` / billboard `0x470c7b`). El runtime no parchea `+4` (objeto en `0x194A4018`: `+0=334, +4=ptr vértices, +0x10=615, +0x14=ptr polígonos, +0x18=40, +0x1C=ptr subpartes, +0x20=ptr normales, +0x24=0x12A, +0x28=0x15B86`).

---

## 3. Auditoría de UV, texturas y materiales

### 3.1 Registros UV (18 × 16 B)

Los 18 registros son usados por al menos un polígono texturado; no hay UV ausente ni fuera de rango. Todos tienen `mode=0`, `layer=0`, base `(128,128,128) = 0x808080` y byte `+15 = 0x34`.

| Puntero | u0,v0 | u1,v1 | u2,v2 | Textura | Polígonos |
|---|---|---|---|---|---:|
| `0x0D01BC` | 0,0 | 6,0 | 0,255 | T319 | 92 |
| `0x0D01CC` | 255,0 | 3,0 | 0,0 | T463 | 1 |
| `0x0D01DC` | 255,255 | 3,0 | 0,255 | T463 | 1 |
| `0x0D01EC` | 0,0 | 3,0 | 255,0 | T463 | 1 |
| `0x0D01FC` | 0,255 | 4,0 | 255,255 | T441 | 1 |
| `0x0D022C` | 0,255 | 4,0 | 255,0 | T441 | 1 |
| `0x0D025C` | 0,0 | 4,0 | 0,255 | T444 | 1 |
| `0x0D028C` | 0,0 | 4,0 | 255,255 | T444 | 1 |
| `0x0D02BC` | 255,0 | 4,0 | 0,0 | T446 | 1 |
| `0x0D02EC` | 0,255 | 4,0 | 255,255 | T446 | 1 |
| `0x0D031C` | 255,255 | 4,0 | 0,255 | T444 | 1 |
| `0x0D034C` | 0,0 | 4,0 | 255,0 | T444 | 1 |
| `0x0D037C` | 255,255 | 4,0 | 0,255 | T441 | 1 |
| `0x0D03AC` | 0,0 | 4,0 | 255,0 | T441 | 1 |
| `0x0D03DC` | 255,0 | 4,0 | 255,255 | T446 | 1 |
| `0x0D040C` | 0,255 | 4,0 | 0,0 | T446 | 1 |
| `0x0D043C` | 0,255 | 3,0 | 255,255 | T465 | 1 |
| `0x0D044C` | 0,255 | 3,0 | 255,0 | T465 | 1 |

### 3.2 Texturas y correspondencia polígono-material

| Textura | Polígonos | Subpartes (dueños de vértices) | UV | Función visual |
|---|---:|---|---|---|
| T319 | 92 | 1:87, 6:3, 10:28, 11:24, 22:55, 23:12, 27:55, 28:12 | `0xD01BC` | traje, solapas, mangas |
| T441 | 4 | 20:12 | `0xD01FC/22C/37C/3AC` | ojos/cabeza |
| T444 | 4 | 20:12 | `0xD025C/28C/31C/34C` | ojos/cabeza |
| T446 | 4 | 20:12 | `0xD02BC/2EC/3DC/40C` | ojos/cabeza |
| T463 | 3 | 10:4, 11:5 | `0xD01CC/1DC/1EC` | camisa, cuello, pajarita |
| T465 | 2 | 1:3, 10:3 | `0xD043C/44C` | camisa, cuello, pajarita |

- **Correspondencia completa:** cada uno de los 109 polígonos texturados apunta a un registro UV real con `texmode & 0x3FFF` = una de las 6 texturas; 0 referencias perdidas, 0 texturas ausentes, 0 UV duplicados o mal asignados.
- **Base y tabla:** todos usan base `0x808080` (S-32/S-33) y la tabla `min(2c,255)` después de Q12; los 506 planos conservan el payload crudo `0x00BBGGRR` y `GEX_EMIT_F_VERTEX_LIT`. S-34 **no modifica** esos materiales; la auditoría confirma que el problema de los agujeros/fragmentos no depende de ellos (las regiones HOLE/EXTRA se explican por caras traseras/orden, no por color).
- **No hay pérdida en extracción/conversión:** los 18 registros y las 6 texturas están presentes en el `.DFX` y en el lector del port; las anomalías de color de S-33 (camisa más magenta/azulada) son de iluminación/entonación y siguen pendientes de la revisión visual de S-33, no de geometría/UV.

---

## 4. Comparativa cuantitativa original vs port

| Magnitud | Original (`MAP7.DFX`) | Port DX11 (tras S-33) | Diferencia / veredicto |
|---|---:|---:|---|
| Vértices | 334 | 334 | 0; coincide |
| Polígonos | 615 | 615 | 0; coincide |
| Planos (`0x05FF`) | 506 | 506 | 0; coincide |
| Texturados (`0x07FF`) | 109 | 109 | 0; coincide |
| Subpartes | 40 | 40 | 0; coincide |
| Vértices con nodo | 334/334 | 334/334 | 0; coincide |
| Polígonos con índice inválido/repetido | 0 / 0 | 0 / 0 | coincide |
| Polígonos mixtos (cruzan rangos) | 388 (63,3 %) | 388, transformados por vértice | no es defecto; el original también transforma por vértice |
| Polígonos de área 3D nula | 2 (554, 556) | 2 | dato original conservado |
| Caras duplicadas | 1 conjunto (pol 347/567) | 1 | dato original conservado |
| Grupos de posiciones duplicadas | 8 (16 v) | 8 (16 v) | dato original conservado |
| Normales | tabla 244; índices usados 0..241 | igual | coincide |
| Registros UV | 18 | 18 | 0; coincide |
| Texturas | 6 (T319/441/444/446/463/465) | 6 | 0; coincide |
| Base texturada | `0x808080` | `0x808080` | coincide; tabla `min(2c,255)` aplicada |
| Payloads planos | 7 únicos | 7 (crudos) | coincide |
| Padres de subparte | 1..39 = `PARENT` | `PARENT` de S-33 | coincide 39/39 (+ raíz -1) |
| Partición de vértices | 0..333 sin huecos/solapes | misma | coincide |
| Pose 1458 (40 subpartes) | original | reproductor S-33 | 40/40; coincide (S-33) |
| Polígonos emitidos en pose 1458 | **316** (culling `det<0`; descarta 299) | **615** (sin culling) | **diferencia de render** (causa de defectos) |
| Orden de dibujo | buckets `(z0+z1+z2)/12 + layer*2` (0..0xBFF), LIFO, lejos→cerca | orden de modelo, sin orden de profundidad, sin z-buffer | **diferencia de render** |
| Estado de pipeline | descarte de traseras + orden painter | `CULL_NONE`, `DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS` | **diferencia de render** |

---

## 5. Emisión original: evidencia de desensamblado y trazas

### 5.1 Cadena de dibujo y transformación por vértice

- La rama del anfitrión en `0x471552` llama a **`0x470f96`** (`call 0x4715cd`) y después al emisor **`0x425010`** (NO `0x4258bd`, que es la ruta de otros actores). `0x425010` recorre **todos** los polígonos `0..614` con un buffer de vértices transformados de **16 B/vértice**; los rangos `+4/+6` de subparte no se usan para el anfitrión.
- **`0x470f96`** transforma por vértice: itera subpartes `i=1..39`, salta `last_vertex==-1`, y para cada vértice de su rango `[+0x08..+0x0A]` aplica la matriz Q12 3×3 (`pose[i]+0x00..0x10`) y la traslación int32 (`pose[i]+0x14..0x1c`) vía `0x469e70`: `v' = sar12(M*v) + t`, sin pivot de subparte (el pivot solo se usa en la ruta billboard `0x470c7b`). Coincide exactamente con `host_load_rig` / `host_anim_apply` (`owner[v]` por rango 1..39, `world = sar12(m*local) + p`).
- Consecuencia: los 388 polígonos mixtos se resuelven bien en ambos; la sospecha “polígono asignado al padre equivocado” queda descartada.

### 5.2 Gate de culling (`0x425010` + `0x46b6b5`)

- `0x425148` llama a `0x46b6b5` para calcular `det2d` sobre las coordenadas empaquetadas `0x647550/0x647558/0x647554`; el resultado queda en `0x6468e0` / `-0x24(%ebp)`.
- En `0x4251a7..0x4251d1`: `[0x551644] = 0x648900`; `[0x648900] = 0`. Si `det < 0` → emite (`0x4251d1`); si `det >= 0` → descarta (`0x4258a8`).
- **Pose 1458:** `front (det<0) = 316`, `back (det>0) = 289`, `det==0 = 10`; 0 recortados por `near_z`. El original emite 316 (51,4 %) y descarta 299 (48,6 %). Por textura: T319 front 39 / back 52 / zero 1; T441 2/2/0; T444 2/2/0; T446 2/2/0; T463 3/0/0; T465 2/0/0. Planos: front 266 / back 231 / zero 9; texturados: front 50 / back 58 / zero 1. Los 10 de `det==0` son los pol. 27, 81, 84, 350, 498, 549, 550, 559, 568 y 569.
- El port llama a `gex_emit_project` y `gex_emit_output_push` directamente en `emit_mesh` (`actor_scene.c`); `emit_backfacing`/`emit_gate` (`emit.c`) solo se usan en emisores de nivel, nunca en actores. No hay filtro equivalente.

### 5.3 Buckets de profundidad (`0x4250af..0x4252fd`)

- Cálculo por polígono: `bucket = (depth[v0]+depth[v1]+depth[v2]) / 12` (división entera `idiv 12` de `+4` de cada vértice transformado, `0x4250af..0x4250c9`) `+ layer*2` (`movsbl [UV+0xB]`, sólo si `flags byte +7 & 2`, `0x4250db..0x4250f1`). Se descarta si `bucket >= 0xC00` o `< 0`.
- Inserción en la **tabla de buckets de 0xC00 entradas** en `arg2`: `[arg2]` = nº de comandos; pares de 8 B desde `arg2+4`; `cmd->+4 = [arg2+bucket*8+4]; [arg2+bucket*8+4] = cmd` → **lista LIFO por bucket**. `cmd->+0` = tamaño (`0x24` plano/opaco, `0x18` rama AA, `0x2C` texturado, `0x20` otras ramas); `+4` = siguiente. `arg2` alterna doble buffer `0x1954CA14` / `0x194D4408` en las trazas `s34_emit3.log`.
- **4 ramas de comando según byte `+7` de flags:** `0x07FF` → opcode `0xA` (`+0xB=0x34`, tamaño `0x2C`, coords `0x647550/58/54` en `+0xC/+0x18/+0x24`, color por vértice `+8/+0x14/+0x20` vía `0x46acd0` con tabla `0x558800`, UV 3 dwords de `poly+8` a `+0x10/+0x1C/+0x28`); `0x05FF` → opcode `0x7` (`+0xB=0x30`, tamaño `0x20`, coords `+0xC/+0x14/+0x1C`, color `+8/+0x10/+0x18`); `!bit0 & bit1` → opcode `0x8` (`0x24`) vía `0x46aa14`; `!bit0 & !bit1` → opcode `0x5` (`0x20`). Ningún polígono del anfitrión tiene bit 3 (`0x8`) → color por tabla de normales/luz `0x46acd0`. El emisor descarta además si el OR de flags `+8` de los 3 vértices & `0xEF00` ≠ 0, si todos X o todos Y tienen `0x8000`, o si todos están fuera de `(0x1800200-coord)` con máscara `0x80008000`.
- **Pose 1458:** buckets observados 153..207, 0 fuera de rango (histograma completo en `resumen_datos_s34.txt`).
- **Nota de limitación:** el bucle que **consume** la tabla de 0xC00 no se ha localizado estáticamente en `GEX3D.EXE` (las direcciones de buffer son runtime; las búsquedas de literales `0x1954CA14`/`0x194D4408` y `0xC00/0xBFF` no dan el consumidor). La dirección de recorrido **descendente (lejos→cerca: 0xBFF→0)** y el **LIFO intra-bucket** se infieren de la inserción LIFO de `0x425010` y se confirman por simulación: D (descendente) es limpia y E (ascendente) difiere en 9 688 px.

### 5.4 Port: ruta actual y estado del pipeline

- `port/src/scene/actor_scene.c` `emit_mesh`: tras construir la lista de triángulos, llama a `gex_emit_project` y `gex_emit_output_push` directamente; no hay condición de orientación ni clave de profundidad ni z. `host_load_rig`/`host_anim_apply` transforman por vértice con `owner[v]` (correcto, coincide con `0x470f96`).
- `port/src/scene/scene_level.c` `scene_emit_actors`: los actores se añaden **después** de `gex_emit_sort` del nivel (línea 870) y en orden de modelo; el comentario de S-19 (“se conserva el orden del modelo… el anfitrión se dibuja como lista de subpartes, sin reordenar”) y el de `actor_scene.h` (“se dibujan encima en el orden painter”) son **incorrectos** para el anfitrión: el original sí reordena por buckets y descarta traseras.
- `port/src/render/d3d11_pipeline.c`: `CULL_NONE`, `DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS`. Sin z-buffer, el painter orden es la única profundidad; al faltar, decide el orden de índice.

---

## 6. Simulación: variantes A–F y métricas

Reconstrucción offline desde `MAP7.DFX` + pose 1458 (`s32_poses_p12.pkl`) + cámara de S-32 (`M`, `T3`); colores planos por textura (T319 traje `(36,32,58)`, T463/T465 rosa `(232,120,160)`, ojos `(120,70,160)`, planos con el RGB del payload); sin texturas ni iluminación. La silueta de la variante D mide 43 308 px, bbox `x[536..784] y[178..612]` = 249×435 px.

| Variante | Descripción | Polígonos | Resultado visual |
|---|---|---:|---|
| A | orden de modelo, sin culling, sin orden (= port) | 615 | agujero negro en camisa, fragmentos en cadera/manos, pies rotos; reproduce el port real |
| B | culling `det<0`, orden de modelo | 316 | sigue sucio: parche oscuro de traje dentro de la camisa |
| C | sin culling, buckets descendentes | 615 | limpio (casi idéntico a D) |
| D | culling `det<0` + buckets descendentes (= emisor original) | 316 | limpio; coincide estructuralmente con el original real |
| E | culling + buckets ascendentes (descartada) | 316 | sucio; confirma que el orden es descendente |
| F | sin culling, profundidad descendente | 615 | limpio (casi idéntico a D) |

**Diferencias por pares (px distintos de 786 432):** A-B 5 580; A-C 9 886; A-D 9 856; A-E 9 198; A-F 9 853; B-C 5 917; B-D 5 913; B-E 3 985; B-F 5 884; C-D 71; C-E 9 676; C-F 65; D-E 9 688; D-F 136; E-F 9 701.

**Regiones y máscaras contra capturas reales (pose 1458):**

| Métrica | Original real | Port real | Sim A (port) | Sim D (original) |
|---|---:|---:|---:|---:|
| HOLE (1 977 px: D rosa, A no) | 91,5 % rosa; 0 % oscuro | 2,4 % rosa; **95,7 % oscuro** (RGB medio 11,6/5,5/5,1) | 0 % rosa; traje (37,5/33,2/57,8) | 100 % rosa |
| EXTRA (1 843 px: A rosa, D no) | 0,8 % rosa | **32,4 % rosa**; 53,1 % oscuro | 100 % rosa | 0 % rosa |
| IoU máscara rosa vs original real | — | 0,259 | 0,159 | **0,605** |
| IoU máscara rosa vs port real | 0,259 | — | **0,340** | 0,190 |
| Px HOLE con traje en A y camisa en D | — | — | 1 961 px; original 92,2 % rosa; port 2,4 % rosa / 96,5 % oscuro | — |

**Ganador trasero en A:** 16 000 / 43 308 px de silueta = **36,9 %**. Por banda: cabeza/cuello 2 529/10 944 = 23,1 %; torso 4 168/12 042 = 34,6 %; cadera/cola 3 026/5 622 = 53,8 %; piernas 4 594/8 426 = 54,5 %; pies 1 681/6 274 = 26,8 %. Por textura: sin textura 11 446 px; T319 4 215; T444 140; T441 106; T446 93. Subpartes con más porcentaje de ganador trasero: sub20 40,0 %; sub34 64,4 %; sub1 31,1 %; sub10 40,0 %; sub29 98,2 %; sub27 30,7 %; sub32 100 %; sub33 98,3 %; sub22 90,3 %; sub30 69,7 %; sub35 75,5 %; sub28 71,3 %.

**Polígonos traseros más visibles en A:** pol 262 (T319, sub10, 906 px; D muestra T463 frontal 883 px; port real 98,3 % oscuro en esos px); pol 129 (flat, sub20, 766 px); pol 260 (T319, sub27, 544 px); pol 208 (T319, sub11, 480 px); pol 596 (flat, sub34, 470 px); pol 200 (flat, sub32, 384 px). En los píxeles donde A pinta traje y D camisa (1 961 px), el original real es 92,2 % rosa y el port real 96,5 % oscuro.

**Corrección de una conclusión previa errónea:** la afirmación de que “`sim_orig` (solo culling, orden de índice) sale limpio” era **falsa** al inspeccionar las imágenes reales: B (= solo culling) aún muestra un parche oscuro de traje dentro de la camisa. El original necesita **ambas** cosas: culling de traseras y orden por profundidad; C/F (solo orden) salen limpios en esta pose, pero no reproducen la emisión de 316 polígonos del original y B demuestra que el culling solo no basta.

---

## 7. Defectos visuales de S-32/S-33: causa demostrada uno a uno

| Defecto visual | Evidencia | Causa demostrada | Datos originales / prueba |
|---|---|---|---|
| Gran agujero negro bajo la pajarita | Port real: 1 892/1 977 px HOLE oscuros (95,7 %), RGB (9,9/4,7/5,0); original 91,5 % rosa | Caras traseras del traje/otras subpartes ganan sobre la camisa T463/T465 frontal (pol 262 trasero T319 sub10, 906 px; pol 208 trasero T319 sub11, 480 px) al no haber culling ni orden | Sim A reproduce el hueco; sim D muestra T463 frontal y 100 % rosa; `det2d > 0` + buckets |
| Fragmentos y triángulos rosas/verdes separados | Región EXTRA: port 32,4 % rosa, 53,1 % oscuro; original 0,8 % rosa | Solapes de caras traseras/frontales entre subpartes sin orden de profundidad (sub22 90,3 %, sub29 98,2 %, sub30 69,7 %, sub32 100 %, sub33 98,3 %, sub34 64,4 %, sub35 75,5 % de px con ganador trasero) | Sim A 100 % rosa en EXTRA; sim D 0 %; 16 000/43 308 px (36,9 %) con ganador trasero en A |
| Brazos y manos fragmentados/mal conectados | Zoom brazo/mano del port: astillas azules, verdes, moradas y rosas; original continuo | Subpartes 22–31 (brazos/manos): 9–100 % de px con ganador trasero; el orden de modelo pinta caras internas sobre la piel | Sim A reproduce las astillas; sim D limpio; v222..295 y 9 subpartes presentes |
| Piernas y pies deformados | Port: grietas y solapes en piernas/pies; original continuo | Ganador trasero 54,5 % en piernas y 26,8 % en pies (sub32–38; sub34 64,4 %, sub35 75,5 %) | Sim A reproduce; sim D limpio; 38 v en la cadena 32–39 |
| Cola sin continuidad visual | Port: silueta/cola rota en cadera; original continua | Cadena de 8 subpartes (32–39) con 100 % (sub32) y 98,3 % (sub33) de px con ganador trasero en A; caras traseras sobre frontales | Sim A rota; sim D continua; geometría y jerarquía presentes y coincidentes |
| Problemas de geometría en cabeza/cara | 23,1 % de px con ganador trasero en la banda cabeza/cuello; ojos T441/T444/T446 con 140/106/93 px de ganador trasero | Caras traseras de cabeza (sub20: 40,0 %) y ojos sobre las frontales; no falta geometría (sub20: 51 v, 95 pol.; 12 pol. de ojos con UV propios) | Sim A vs D en recorte de cabeza; geometría/UV completos |
| Solapas y superficies del smoking que no encajan | Traje T319: 92 pol., 52 traseros en 1458; 4 215 px de ganador trasero en A | Los 92 pol. T319 incluyen caras traseras que el original descarta; el port las pinta encima de frontales y camisa | UV único `0x0D01BC` para los 92; sin pérdida de UV; sim D limpio |
| Partes del cuerpo ausentes o desplazadas | El port emite los 615 pol. y 334 v.; pose 1458 40/40 con S-33 | No aplica: es sobreescritura de caras, no ausencia ni desplazamiento | Comparativa de vértices/rangos/pivotes/padres y pose |

---

## 8. Hipótesis investigadas y descartadas

1. **Geometría incompleta o reconstruida:** descartada. 334/334 vértices, 615/615 polígonos, 506/506 planos, 109/109 texturados, 0 índices inválidos; anomalías originales (2 áreas nulas, 1 cara duplicada, 8 posiciones duplicadas) presentes en ambos.
2. **UV/texturas perdidas o mal extraídas:** descartada. 18/18 registros UV, 6/6 texturas, 109/109 polígonos texturados con puntero real; base `0x808080` en todos; 0 faltantes.
3. **Materiales/iluminación S-33 como causa de agujeros/fragmentos:** descartada. Las regiones HOLE/EXTRA se reproducen por pura geometría/orden (simulación A con colores planos); los cambios de color de S-33 no eliminan ni causan esos huecos. La entonación de camisa de S-33 sigue siendo un asunto distinto, pendiente de revisión visual.
4. **Jerarquía/pivotes incorrectos o polígonos mixtos mal asignados:** descartada. `PARENT` coincide 39/39 + raíz; 388 polígonos mixtos son normales porque el original transforma por vértice (`0x470f96`/`0x469e70`), igual que `host_load_rig`/`host_anim_apply`.
5. **Animación/pose incorrecta:** descartada. S-33 reproduce 2 841 poses de S-32 y 40/40 subpartes en 410/443 y 1458; la pose 1458 usada por el original y el port coincide. Los defectos aparecen también en poses estáticas.
6. **Campos `+4 = 0` de subparte o `last_poly` `+6` (suma 617 ≠ 615) como bug:** descartados. No los usa la ruta del anfitrión; `+4/+6` son de otras rutas de actores/billboard.
7. **“Con solo culling basta” (`sim_orig` limpio):** **refutada**; B (solo culling, orden de modelo) sigue con parche oscuro en la camisa (5 913 px distintos de D).
8. **“Con solo orden de profundidad basta”:** C/F salen limpios en esta pose, pero no reproducen el emisor original (que emite 316, no 615); el original hace culling **y** orden por buckets. El culling es además necesario para el conteo de emisión y para casos de solape coplanar.
9. **Z-buffer ausente como única causa:** el pipeline no tiene z-buffer, pero el original tampoco usa z-buffer en esta ruta: usa culling + painter por buckets. La corrección fiel es reproducir esos dos mecanismos (o equivalente validado), no limitarse a activar z-buffer sin validar el orden/cobertura del original.

---

## 9. Limitaciones y pendientes

- **Consumidor de buckets no localizado:** falta identificar el bucle de `GEX3D.EXE` que recorre la tabla de 0xC00 y emite los comandos. La evidencia actual (inserción LIFO de `0x425010`, doble buffer, y simulación D vs E) sostiene el recorrido descendente y LIFO intra-bucket, pero no está verificado a nivel de instrucción del consumidor.
- **Comparación visual no pixel-exacta:** las capturas reales original/port corresponden a la pose 1458 (mejor ajuste S-32/S-33, no alineación exacta); la simulación usa colores planos por textura y sin iluminación. Las métricas de HOLE/EXTRA/IoU comparan máscaras y estructura, no igualdad RGB.
- **Colores de la simulación:** T319 se aproxima con `(36,32,58)`, camisa con `(232,120,160)`, ojos con `(120,70,160)` y planos con el payload; no se usan texturas reales ni Q12. Las diferencias de “oscuro” en la simulación A incluyen el color plano del traje, mientras que el port real es casi negro por su iluminación/textura; la correspondencia es estructural.
- **Registros de 44 B y campos `b8..b10`, `b15`, `f2`, `fp`:** volcados pero no interpretados; fuera de la ruta de dibujo del anfitrión.
- **Pendiente de autorización:** corregir en una tarea posterior `actor_scene.c` / `scene_level.c` (gate de backface `det<0` y orden por buckets/profundidad o z-buffer validado contra el original, más el comentario S-19 incorrecto) y revalidar capturas. S-34 **no** implementa esa corrección.
- **S-33 sigue pendiente de revisión visual del usuario:** la entonación de camisa/cuello en zonas sombreadas y la alineación de 1458 como mejor ajuste no se declaran aceptadas. S-34 no cierra visualmente ni S-33 ni S-34.
- **Incertidumbres heredadas de S-33** (instrucción exacta del ×2, ruta formal de redondeo x87, cadena de overrides `obj+0xb8=0x195c1a9e`, BP≥3225 extrapolado, slots 8–52 no embebidos, compuerta S-18 BP<414) no cambian con esta auditoría.

---

## 10. Evidencias, galería y reproducibilidad

- **Scripts locales (`%TEMP%\s34\`):**
  - `s34_tables.py` → `tables_raw.txt` (569 líneas: geometría, vértices, polígonos, UV, texturas, 40 subpartes, lista de 388 polígonos mixtos, registros 44 B y conteo de caras en pose 1458).
  - `s34_sim_final.py` → variantes `A_port_modelorder_nocull`, `B_cull_modelorder`, `C_nocull_bucketdesc`, `D_cull_bucketdesc`, `E_cull_bucketasc`, `F_nocull_depthdesc` (`.rgb` crudos) y `sim_{A..F}.png`.
  - `s34_compare.py` → `compare_out.txt` (silueta, máscaras rosa, IoU, regiones HOLE/EXTRA).
  - `s34_defects.py` → `defects_out.txt` (16 000 px con ganador trasero; desglose por banda, subparte, textura; top de polígonos traseros).
  - `s34_summary.py` → `resumen_datos_s34.txt` (108 líneas: auditoría, 40 subpartes, texturas, conteos, buckets, diffs, limitaciones).
  - `labeled.ps1` → paneles etiquetados `s34_{full,head,chest,armhand,hip,legs,feet}.png` y `s34_panel_orders.png`.
  - `s34_makezip.py` → empaqueta y verifica el ZIP.
- **Imágenes de evidencia (`%TEMP%\s34\`):**
  - Capturas reales copiadas: `captura_original_1458_orig_ref.png` (original, pose 1458) y `captura_port_1458_norm1024.png` (port DX11, `--actor-frame 1458`).
  - Comparativas de 4 columnas (original real · port real · sim A · sim D): `s34_full.png`, `s34_head.png`, `s34_chest.png`, `s34_armhand.png`, `s34_hip.png`, `s34_legs.png`, `s34_feet.png`.
  - Rejilla de variantes: `s34_panel_orders.png`; variantes individuales `sim_A_port_modelorder_nocull.png` … `sim_F_nocull_depthdesc.png`; mapas `sim_facing.png` y `sim_wire.png`.
  - Capturas y comparativas previas de S-33/S-32 en `%TEMP%\s33\` y `%TEMP%\s32\` (no modificadas).
- **Galería HTML navegable:** `%TEMP%\s34\galeria_s34.html`.
- **Paquete ZIP:** `%TEMP%\s34_evidencias.zip` (galería, capturas reales, paneles, variantes, mapas, `resumen_datos_s34.txt`, `tables_raw.txt`, logs y scripts; verificado con `zipfile.testzip()` y referencias `src` de la galería). Todo es local, no se publica en el repositorio y no contiene datos personales.
- **Reproducción paso a paso:**
  1. `python3 %TEMP%\s34\s34_tables.py > tables_raw.txt` (en WSL, `%TEMP%` es el directorio temporal de Windows montado en `/mnt/c`)
  2. `python3 %TEMP%\s34\s34_sim_final.py` (genera A–F en `%TEMP%\s34\`)
  3. `python3 %TEMP%\s34\s34_compare.py > compare_out.txt` y `python3 %TEMP%\s34\s34_defects.py > defects_out.txt`
  4. `powershell -File %TEMP%\s34\labeled.ps1` (paneles)
  5. `python3 %TEMP%\s34\s34_summary.py` y `python3 %TEMP%\s34\s34_makezip.py`.
- **Pruebas:** S-34 no modifica código; el árbol de `port/` es idéntico al commit S-33 (`bfd3d13`), que pasó `port/build.ps1 test` con 31 bloques, 219 637 comprobaciones y 0 fallos (`test_actor_scene`: 3 163). Se conserva `test_suite_s34.txt` con la salida de la comprobación repetida si aplica.

---

## 11. Archivos modificados, estado del repositorio y porcentajes

- **Código:** ninguno (0 archivos de `port/` ni `tools/` modificados; S-34 es solo investigación).
- **Documentación:**
  - `docs/reports/scene/S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md`: este informe.
  - `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`, `README.md`, `README_ES.md`: estado y referencias S-34 sincronizados.
  - `docs/PROJECT_STATUS.svg`: **no cambia** (sin cambio de porcentajes ni de hito; MAP7 10/15 = 67 %, barra principal 10 % = 1/10, fundamentos 100 % 7/7, audio 75 % 3/4, entrada 33 % 1/3, jugabilidad 0/6, modernización 0/26).
- **Rama y publicación:** `dev/gex`; base `bfd3d1376efad9947770e0e0f7f897446d11a1ab`; `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25` (no se toca).
- **Conclusión:** geometría original íntegra y coincidente con el port; defectos visuales causados por la emisión/render de actores (falta culling de traseras y falta orden painter por buckets/profundidad; pipeline sin z-buffer). Queda **pendiente de revisión del usuario** antes de autorizar una reconstrucción/corrección; S-34 no se declara cerrada visualmente.
