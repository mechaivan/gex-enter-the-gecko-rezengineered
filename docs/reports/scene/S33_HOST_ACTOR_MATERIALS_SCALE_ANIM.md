# S-33 - Anfitrión `tuxgex2_` de MAP7: materiales texturizados originales, escala 1,0 y animación por subpartes (implementación)

**Fecha:** 2026-12-20
**Rama:** `dev/gex` (base S-32: `3ab9bcd3a53d267f75360d59421ec8facf24dab8`)
**Naturaleza:** implementación en el port (tres fases) con validación en capturas DX11 reales.
**Evidencias locales:** `%TEMP%\s33\` (galería `galeria_s33.html` y ZIP `%TEMP%\s33_evidencias.zip`). No se publican en el repositorio y no contienen datos personales.

---

## 0. Veredicto y resumen

Se implementan en el port las tres correcciones que S-32 dejó demostradas y propuestas para el anfitrión `tuxgex2_` de MAP7, **solo en su ruta** y sin tocar farolas, antorchas, OVNI, nivel, cámara, BSP, cielo ni menú:

1. **Fase 1 — Materiales texturizados originales.** Los 109 polígonos texturados del anfitrión usan desde su campo real `[UV+0xC] = 0x808080` (128,128,128) como base y **conservan** la tabla `min(2c,255)` después de la iluminación Q12; se retira de la ruta visible el tinte S-28 `(198,114,132)`. Los 506 polígonos planos mantienen el `payload` crudo `0x00BBGGRR` como base Q12 final y siguen saltando la tabla mediante `GEX_EMIT_F_VERTEX_LIT`. La captura DX11 real con la pose 17 da camisa brillante (R≥120) `(191,5 113,4 140,1)`, frente a `(193,2 113,5 140,0)` del original y `(191,8 113,5 143,5)` de la reconstrucción offline de S-32. La captura S-32 anterior daba `(148,9 50,6 73,5)`.
2. **Fase 2 — Escala 1,0.** Se elimina la escala 3/4 de `actor_scene.c` (origen S-19) y su ancla `kAnchor`. La posición y orientación no cambian y el resto de actores queda intacto. La caja proyectada del anfitrión pasa de ~329 px de alto (−24 % frente al original, ~433 px) a 446–451 px (+3/+4 %), en línea con la medición homogénea de S-32.
3. **Fase 3 — Animación original por subpartes.** Se implementa un reproductor fiel de los clips reales de `GEX.DFX`/`MAP7.DFX` (`0x46fe16` y helpers) con los 8 clips idle de los slots 0–7, la jerarquía de 40 subpartes, la matemática Q12 real y la planificación medida en el original (BP 0–3224). La emulación reproduce exactamente las 2 841 poses capturadas en S-32 (239–3224) y el port reproduce ya cada fotograma con su pose: 12 capturas DX11 reales cubren los 8 slots idle; 443 (slot 0 frame 17) es idéntica píxel a píxel a la captura estática F2 428 (0 píxeles distintos), 428 y 429 difieren solo en el anfitrión y en las mismas llamas de siempre, y `--actor-frame 1458` reproduce la pose de `orig_ref.png` (slot 1 frame 18).

**La fidelidad visual no se declara aceptada definitivamente hasta revisión del usuario.** Siguen pendientes de valoración visual la entonación fina de la camisa en zonas sombreadas frente a `orig_ref.png`, las diferencias de fondo/encuadre ajenas a S-33 y la lista de incertidumbres de la sección 7. No cambian porcentajes: MAP7 sigue en 10/15 = 67 % y la barra principal en 10 % (1/10).

---

## 1. Alcance, método y fuentes

- **Punto de partida:** informe S-32 (`docs/reports/scene/S32_HOST_ACTOR_POSE_LIGHTING_MATERIALS_AUDIT.md`) y sus evidencias (`%TEMP%\s32_poses_p12.pkl`, `%TEMP%\s32\orig_ref.png` = `%TEMP%\s31\orig_ref.png`, `%TEMP%\s32_probe13.log`). No se repiten las investigaciones ya cerradas por S-27/S-29/S-30/S-31/S-32; se usan como contrato.
- **Fuentes primarias:** `C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE` (original PC, solo lectura y trazas ya existentes), `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX`, y el modelo/texturas reales usados por S-32 (`%TEMP%\s32_poses_p12.pkl`, `MAP7.VFX`).
- **Referencias secundarias:** ports históricos PC/3DFX/Glide y de la desarrolladora como contraste conceptual; ninguna transformación, interpolación ni movimiento se ha inventado: todo sale de los datos reales del `.DFX` o de la traza del original.
- **Línea base de pruebas:** antes de modificar código se ejecutó `cd port; .\build.ps1 test` con todo en verde.
- **Validación visual:** capturas reales DX11 de `gexloop.exe` (960×540, 6 presents, screenshot en el fotograma 2) con la cámara congelada del menú:

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path \
  --camera-path-freeze 429 --menu --textures-final --frames 6 \
  --screenshot <salida.ppm> --screenshot-frame 2 --actor-frame <N>
```

  Las capturas se normalizan a 1024×768 (recorte de la escena útil x=120..840) para compararlas con `orig_ref.png`; las comparativas y zooms se generan con `%TEMP%\s33_visual3.py`. No se sustituye ninguna prueba visual por reconstrucciones offline ni por imágenes conceptuales.

---

## 2. Fase 1 — Materiales texturizados originales

### 2.1 Lo que S-32 dejó demostrado

- El original usa en **todos** los polígonos texturados del anfitrión la base real `[UV+0xC] = 0x808080` (109/109).
- El original aplica a los texturados la tabla de brillo `min(2c,255)` después del sombreado Q12; los planos no la usan (ya llevan color Q12 final).
- El port usaba el tinte S-28 `(198,114,132)` y marcaba `GEX_EMIT_F_VERTEX_LIT` también en texturados, saltándose la tabla. Ambos errores se compensaban a medias.
- Grupos: T319 (92 pol., textura casi negra) = traje/solapas/mangas; T463/T465 (5 pol., blancas con banda/V negra) = camisa, cuello y pajarita; T441/T444/T446 (12 pol.) = ojos/cabeza.

### 2.2 Cambios en `port/src/scene/actor_scene.c`

- En `builder_add_model`, bloque `if (host_lit)` (anfitrión iluminado): se lee la base real con `gex_actor_read_uv_base(image, image_size, &poly, dst->base)` y se asigna `dst->color = actor_argb(dst->base)`. Se eliminan `actor_double_clamp` y `actor_host_tint_base`, que solo servían al tinte S-28. La constante `GEX_ACTOR_HOST_TINT` se conserva únicamente como referencia histórica; la llamada del anfitrión pasa `GEX_ACTOR_NO_TINT`.
- En `emit_mesh`: la marca de color final Q12 queda en `if (light != NULL && !p->textured) tri.flags |= GEX_EMIT_F_VERTEX_LIT;`. Así:
  - **Planos del anfitrión (506):** `payload` crudo `0x00BBGGRR` → base Q12 (`gex_actor_light_shade`) → tres colores finales por triángulo → `VERTEX_LIT` → `geometry.c` los copia sin tabla.
  - **Texturados del anfitrión (109):** base real 128/128/128 → Q12 por vértice (resultado ≤128 por canal) → sin `VERTEX_LIT` → `geometry.c` aplica la tabla `min(2c,255)` igual que el original.
  - **Farolas, antorchas, OVNI y nivel:** `light == NULL` y/o no texturados del anfitrión; no reciben flag ni cambian.
- Comentarios de código actualizados con la referencia S-33.

### 2.3 Pruebas de regresión añadidas (`port/tests/test_actor_scene.c`)

- `s31_expected_host_triangle` y `check_host_color_pipeline`: base texturada 128/128/128, Q12 exacto, 0 discrepancias, flag `VERTEX_LIT` presente en los 506 planos y ausente en los 109 texturados, alfa 0xFF, 0 sin coincidencia, `flat_bypass > 0`, `textured_table > 0`, `flat_table_would_change > 0`.
- `check_host_tint`: 109 texturados con base 128, Q12 exacto, 0 con flag iluminado, 0 con tinte legacy; aislamiento de 642 triángulos ajenos (634 texturados blancos y 8 planos raros) sin flag ni tinte, y 0 nodos del nivel con flag. Salida de la suite:

```
S-33 anfitrion: planos=506 texturados=109 con_3_colores_distintos=615 discrepancias_Q12=0 flag_incorrecto=0 alfa_malo=0
S-33 pipeline: vertices=590 sin_coincidencia=0 planos_vertices=412 planos_con_bypass_efectivo=412 texturados_con_tabla_efectiva=178 max_rgb_planos=(225,114,81)
S-33 texturados anfitrion: total=109 base_128_128_128=109 coinciden_Q12=109 discrepancias=0 con_flag_iluminado=0 color_tinte_legacy=0
S-33 aislamiento: ajenos=642 con_flag_iluminado=0 con_tinte_anfitrion=0 texturados_ajenos=634 blancos=634 planos_ajenos=8 planos_raros=0 nivel_con_flag=0
```

### 2.4 Validación visual real (capturas DX11)

- Captura F1 real: `%TEMP%\s33\port_f1_428.ppm/.png/_norm1024.png` (Fase 1 aplicada, aún con escala 3/4 y pose estática). Comparativas regeneradas con la captura real: `s33_cmp_f1_full.png`, `s33_cmp_f1_shirt.png` (original | F1 | S-32 anterior).
- La camisa pasa de apagada a rosa brillante. Medición sobre la máscara de camisa del port (píxeles R≥120):

| Medición | RGB |
|---|---|
| Original (S-32, máscara rosa de `orig_ref.png`) | `(193,2 113,5 140,0)` |
| Reconstrucción offline base real + tabla (S-32 §3.5) | `(191,8 113,5 143,5)` |
| Port anterior S-32 (tinte S-28 sin tabla) | `(148,9 50,6 73,5)` |
| **Port S-33, F2 428 / F3 443 (pose 17, captura DX11 real)** | **`(191,5 113,4 140,1)`** |

- La diferencia frente a la reconstrucción offline es ≤0,5 por canal en R/G y 3,4 en B; frente al original, G coincide (113,4 vs 113,5) y B queda a +0,1, con R a −1,7. Los planos (piel, hocico, manos, pies) no cambian; el traje sigue negro por T319 y la pajarita/cuello son la banda/V negra de T463/T465.
- Comparativa de camisa F1: `s33_cmp_f1_shirt.png`; en la prueba visual se aprecia el brillo recuperado, mientras que la media de la región completa con máscara dependiente de la pose no es comparable directamente entre imágenes desalineadas (ver limitaciones).

### 2.5 Incertidumbre que permanece

El lugar exacto donde el original introduce el ×2 en los texturados (tabla `0x555158` al construir el vértice, rutina `0x46AA14`, epílogo `0x46B6B1` o combinación de textura) sigue sin localizarse a nivel de instrucción. La ley efectiva está demostrada por la reconstrucción de S-32 y ahora reproducida por la captura DX11 real. La traza corta propuesta en `0x467d85..0x467dbf` / `0x46b6b1` para un polígono de camisa (20, 21, 337, 613 o 614) en el segmento 1440–1468 sigue pendiente y no bloquea la corrección.

---

## 3. Fase 2 — Escala 1,0

### 3.1 Origen de la escala 3/4 y decisión

S-19 atribuyó la pose medida a la escultura `gex_____` y supuso que sus pivotes incluían una escala mayor; aplicó 3/4 sobre el ancla `(2850,175,22)` en `actor_scene.c:454-455`. S-32 demostró que la pose REA a escala 1,0 da ~449 px de alto a 1024×768 frente a ~420–433 px del original (+4/+6 %), mientras que 3/4 daba ~329 px (−24 %). La pose estática `actor_pose_gex.h` es el fotograma 17 del clip idle 0 (BP 410 y 443), no una escultura distinta. Por tanto, la escala 3/4 se retira.

### 3.2 Cambio en `port/src/scene/actor_scene.c`

- Se elimina el bloque que transformaba `world[k] = kAnchor[k] + (world[k]-kAnchor[k])*3/4` y la constante `kAnchor`, ya sin uso. Se conserva el comentario de anclaje `(2850,175,22)` como origen de la pose medida.
- No se toca la posición, la orientación ni la ruta de ningún otro actor.

### 3.3 Mediciones y validación real

- Capturas F2 reales: `port_f2_428` y `port_f2_429` (.ppm/.png/_norm1024.png). Caja proyectada de F2 428 (pose 17) en norm1024: `x=[537..740] y=[164..614]` = **204×451 px**.
- Cota de proyección del test en BP 428 (pose clip 0 frame 2, tras Fase 3): `x=[268..372] y=[84..307]` en 512×384 = `x=[536..744] y=[168..614]` en 1024×768 = **208×446 px** (+3 % de alto frente a ~433 px del original).
- F2 428 vs F2 429: 1 287 píxeles distintos, todos llamas/antorchas (412 dentro de la caja del anfitrión son la llama del fondo); el anfitrión y el nivel no cambian.
- Comparativas F2: `s33_cmp_f2_same_scale.png` (original | F2 | F1 3/4 | S-32 3/4), `s33_cmp_f2_parts_grid.png` (regiones: cabeza, chaqueta, camisa, brazos, piernas; filas original/F2/F1), `s33_cmp_f2_shirt.png`, `_suit.png`, `_head.png`, `_legs.png`.

---

## 4. Fase 3 — Animación original por subpartes

### 4.1 Datos reales recuperados (estructuras REA)

- **Objeto anfitrión en el original:** `a0=0x6466C0` (estático en `.data`), dibujado por `0x471552` con la pose en `[a0+0x2c]` (40 registros × 32 B). `[a0+0x18]=obj_data` (`0x195c6020`); `[a0+0x4e]` = byte `clip_idx`; `[a0+0x5e]` = `frame` (palabra alta del dword `0x64671c`); `[a0+0x60..0x6c]` = euler `(0,0,-173)` y escala `(4096,4096,4096)`.
- **`obj_data`:** `obj_data+0x0a` = 53 clips; `obj_data+0x10` → array de 53 punteros a clip en `obj_data+0x50`. GEX.DFX: bloque de animación en offset de fichero `0x800` (base runtime `0x195c6020`); cadena `gex_____` en offset `0x834`.
- **Clip:**
  - `+0x00` int16 stride/subpartes (40);
  - `+0x02` int16 nº de fotogramas;
  - `+0x04` puntero a máscaras `uint16` (40 por clip);
  - `+0x08` puntero a defaults de 12 B por subparte (6 int16: 3 de traslación + 3 de Euler);
  - `+0x0c` puntero al stream `[canal][frame]` de int16;
  - `+0x10` puntero auxiliar;
  - `+0x14` 4 bytes ASCII de nombre.
- **Instancia `inst`:** `inst+0x1c` contiene 40 int16 con el padre de cada subparte:

```
[-1,0,1,2,3,4,1,6,7,8,1,10,11,12,13,14,14,16,17,18,13,20,11,22,23,24,24,11,27,28,29,29,1,32,33,34,35,36,37,38]
```

- **Formato de pose (40 × 32 B):** 9 int16 `m` Q12 por filas, 2 B de relleno, 3 int32 `p` en offset 20. `actor_pose_gex.h` = clip 0 frame 17 (pose 410/443).
- **Clips embebidos:** se verificaron byte a byte contra `s33_objdata.bin` los 8 clips idle de los slots 0–7, con 32, 28, 28, 27, 37, 28, 22 y 51 fotogramas. Los slots 8–52 (walk/run/jump/etc.) no aparecen en BP 0–3224 y no se han embebido ni reproducido.

### 4.2 Reproductor original y fórmulas

- **Bucle principal `0x46fe16(obj, obj_data, dest, inst)`:** lee máscaras y defaults del clip, y recorre el stream `[canal][frame]` con un cursor secuencial: primero rotación+escala de las 40 subpartes y después traslaciones de las 40.
- **Máscaras y bits:**
  - rotación: bits `0x1/0x2/0x4` (si el bit está activo lee del stream; si no, usa `defs[3..5]`); si los tres bits son 0 y los defaults son 0, matriz identidad;
  - traslación: bits `0x8/0x10/0x20` (si no, `defs[0..2]`);
  - escala: bits `0x40/0x80/0x100` (default `0x1000` por eje; si las tres escalas quedan en `0x1000` no se aplica).
- **Rotación local `0x46d6cc`:** `Rx(e0) * Ry(e1) * Rz(e2)` con la tabla de seno real `0x646c20` (1025 int16, 0..0x400 para 0..90°, extensión por cuadrantes).
- **Producto `0x4698b0`:** producto 3×3 Q12 con `sar 12` (redondeo hacia −∞) y resultado envuelto a int16.
- **Traslación `0x46999c`:** `p = sar12(A * t)`.
- **Escala `0x46d75f`:** multiplica cada columna por `s[c]` y redondea con **floor** (`//4096`, equivalente a `sar 12`), envuelto a int16. Constante `0x54c1a0` = double `4096.0` (`0x40b0000000000000`); `0x541840`/`0x540950` son convertidores x87 cuya ruta de redondeo exacta no se ha verificado formalmente, pero el modelo con floor reproduce el 100 % de las poses capturadas.
- **Jerarquía:** con `L[i]` la matriz local y `t_local[i]` la traslación local,

```
Mw[i] = mul(Mw[padre], L[i])          (raíz: mul(rootM, L[i]))
Pw[i] = Pw[padre] + sar12(Mw[padre] * t_local[i])   (raíz: rootP + sar12(rootM * t_local[i]))
```

  con `rootM = (-2559,3197,0,-3197,-2559,0,0,0,4096)` y `rootP = (2850,175,22)` constantes en las 2 841 poses capturadas.
- **Vértice final:** `world = sar12(Mw[subparte] * local) + Pw[subparte]`.

### 4.3 Validación del reproductor fuera del port

- Con floor, el emulador `%TEMP%\s33_emul3.py` reproduce exactamente las 2 841 poses capturadas en S-32 (239–3224) y el clip 7 da 52/52 poses exactas (con truncamiento solo 3/52, hipótesis descartada).
- Se aclara la discrepancia histórica con la “T-pose” de S-32: `poses[459..510]` es exactamente el clip 7 (variante idle de 51 frames), no una T-pose; coincide con la cronología (459–510 = clip 7 frames 0–50, 50).

### 4.4 Cronología reconstruida (`gex_actor_anim_host_schedule[3225]`)

- **BP 0–617:** de la traza de escrituras `s33_watch_clip.log` (escrituras en `0x64670c` para el clip y `0x64671c` para el frame). Cada clip se reproduce 0..nf−1, el último frame se mantiene un tick extra (clamp) y luego reinicia o cambia.
- **BP 618–3224:** identificados por coincidencia exacta de las 40 subpartes con las poses capturadas por S-32 y los 8 clips idle: **2 607/2 607 coincidencias, 0 sin coincidencia, 73 ambiguas resueltas por continuidad**. El log cerraba 618 en (0,7), pero la pose real es (0,8): bucle de 33 ticks desde 544 (618→8, 619→9, 642/643→31/0, 708→31). 709 = (1,0), 710 = (2,1) y continúa mezclando variantes idle (no es un bucle simple).
- **BP ≥ 3225:** sin captura de poses (la traza S-32 termina en 3224). Se repite el bucle idle del clip 0 de 33 ticks observado en 544–708 (frames 0..31, 31) como **extrapolación documentada**.
- **Fotogramas destacados:** 382 y 1458 = slot 1 frame 18 (pose de `orig_ref.png`); 410 y 443 = slot 0 frame 17 (pose estática de `actor_pose_gex.h`); 428 = slot 0 frame 2; 429 = slot 0 frame 3; 459–510 = slot 7 frames 0–50, 50.

### 4.5 Implementación en el port

- **`port/src/scene/actor_anim_gex.h`** (generado por `%TEMP%\s33_gen_header.py`, no editar a mano): tabla de seno real (1025 int16), `gex_actor_anim_host_parent[40]`, 8 clips idle con máscaras, defaults y streams reales, y `gex_actor_anim_host_schedule[3225]` con `(slot<<8)|frame`.
- **`port/src/scene/actor_scene.c`:**
  - campos nuevos en `gex_actor_scene`: `host_local` (vértices locales), `host_owner` (subparte dueña), `host_rig_vertices`, `host_anim_frame`, `host_anim_valid`;
  - funciones `host_anim_wrap16`, `host_anim_sin`, `host_anim_cos`, `host_anim_mul`, `host_anim_euler`, `host_anim_clip`, `host_anim_schedule`, `host_anim_play`, `host_anim_apply`, `host_load_rig`;
  - `host_load_rig` lee los 334 vértices locales y la subparte de cada vértice del modelo `tuxgex2_` en `gex_actor_scene_create`; liberación en `gex_actor_scene_destroy`;
  - `host_anim_apply(scene, frame)` se llama al inicio de `gex_actor_scene_emit`, antes de `emit_mesh(&scene->host, ...)`, con caché por frame; reescribe los vértices de mundo del anfitrión y devuelve `GEX_EMIT_ERR_ARG` si falta el rig;
  - gancho de pruebas bajo `GEX_ACTOR_SCENE_TEST`: `gex_actor_scene_test_host_anim(frame, slot, clip_frame, m_out, p_out)`.
- **`port/include/gex/actor_scene.h`:** limitaciones y comentario de `gex_actor_scene_emit` actualizados (planificación BP 0–3224 y bucle extrapolado; `frame` selecciona la pose original del anfitrión).

### 4.6 Pruebas de Fase 3 (`check_host_animation`)

- 28 casos `(frame, slot, clip_frame, hash FNV-1a 64 de la pose)` con raíz constante esperada: 0, 1, 2, 17, 31, 382, 410, 427, 428, 429, 443, 459, 460, 500, 510, 544, 576, 610, 618, 619, 643, 700, 708, 709, 710, 3224, 3225 y 3250.
- 410 y 443 == `gex_actor_gex_host_pose` (40/40 registros, 0 discrepancias); 382 == pose 1458 capturada en subpartes clave 1, 20 y 39.
- Emisión real con cámara congelada, 1 071 triángulos (615 anfitrión + 380 farolas + 76 antorchas): `host_diff(410,411)=598`, `host_diff(410,443)=0`, `host_diff(410,428)=602`, `host_diff(428,429)=586`, `lamparas_diff(410,411)=0`, `lamparas_diff(428,429)=0`, `antorchas_diff(410,411)=0`, `antorchas_textura(428,429)=8`, `antorchas_geom(428,429)=0`, `cache=0`.

### 4.7 Validación visual real DX11 de Fase 3

Capturas reales (`%TEMP%\s33\port_f3_<N>.ppm/.png/_norm1024.png`), todas con la misma cámara congelada:

| BP | Slot | Frame del clip | Clip | Uso |
|---:|---:|---:|---|---|
| 410 | 0 | 17 | 0 | Prueba de compuerta S-18: no dibuja el anfitrión (<414) |
| 416 | 0 | 23 | 0 | Muestra del clip 0 |
| 428 | 0 | 2 | 0 | Fotograma del menú |
| 429 | 0 | 3 | 0 | Fotograma siguiente (cambio de pose) |
| 443 | 0 | 17 | 0 | Pose estática de S-32 (BP 410/443) |
| 480 | 7 | 21 | 7 | Clip idle 7 (variante de 51 frames) |
| 724 | 2 | 15 | 2 | Clip idle 2 |
| 850 | 3 | 13 | 3 | Clip idle 3 |
| 875 | 6 | 10 | 6 | Clip idle 6 |
| 935 | 4 | 19 | 4 | Clip idle 4 |
| 1030 | 5 | 10 | 5 | Clip idle 5 |
| 1458 | 1 | 18 | 1 | Pose de `orig_ref.png` |

- **Muestras de los 8 slots:** rejilla `s33_cmp_f3_anim_poses.png` (12 celdas, 3×4, con el orden arriba/abajo indicado en la galería). Se ven poses claramente distintas y coherentes con las variantes idle reales: brazos, cabeza, torso, piernas y cola.
- **Coincidencia exacta con la pose estática:** F3 443 vs F2 428 = **0 píxeles distintos en toda la imagen**; la pose 17 animada reproduce píxel a píxel la captura estática anterior, con los mismos materiales y escala.
- **Aislamiento F3 428 vs F2 428:** 39 796 píxeles distintos, todos dentro de la caja del anfitrión (bbox `x[537..743] y[164..614]`); **fuera de la caja: 0 píxeles**. Farolas, antorchas, OVNI y nivel no cambian al activar la animación.
- **Animación real 428 vs 429:** 37 753 píxeles distintos en total; 36 878 en la caja del anfitrión (incluye 412 de la llama del fondo) y 875 fuera de la caja, que son las mismas llamas/antorchas del flipbook (franja superior e izquierda: 732 px en `y<140` y 708 px en `x<470`, con solape); el resto de la imagen no cambia.
- **Comparación con `orig_ref.png` (pose 1458):** comparativas `s33_cmp_f3_1458_4col.png` (original | F3 1458 | F2 428 | S-32), `s33_cmp_f3_1458_full.png`, zooms `s33_cmp_f3_zoom_{camisa,cuello,pajarita,traje,cabeza,brazos,piernas}.png` y mapas `s33_cmp_f3_diff_1458_orig.png`, `s33_cmp_f3_diff_428_f2.png`, `s33_cmp_f3_diff_428_429.png`. La silueta, proporciones y pose del anfitrión se alinean en gran medida con la referencia; la camisa brillante coincide en material. La imagen completa difiere en 772 626 píxeles sobre todo por el **fondo** (otra ruta de renderer) y por diferencias finas de encuadre; en la caja del anfitrión quedan 165 473 píxeles distintos, con residual de entonación en zonas sombreadas que debe valorar el usuario.
- **Limitación BP<414:** `scene_emit_actors` (decisión S-18) no emite ningún actor antes de BP 414; por eso `--actor-frame 410` no dibuja al anfitrión y no sirve para comparar la pose 17. La pose 17 se valida en 443 (≥414), idéntica a F2 428. No se modifica la compuerta S-18 en S-33.

---

## 5. Pruebas globales y regresiones

- **Antes de tocar código:** `cd port; .\build.ps1 test` en verde.
- **Después de las tres fases:** `cd port; .\build.ps1 test` → **31 bloques, 219 637 comprobaciones, 0 fallos**. `test_actor_scene`: **3 163 comprobaciones, 0 fallos** (S-31: 2 676; S-33 añade 487 comprobaciones). El resto de suites (actor, actor_light, geometry, scene_level, D3D11, etc.) sin regresiones.
- **Compilación de la herramienta de captura:** `cd port; .\build.ps1 loop` → `gexloop.exe` actualizado con Fases 1–3.
- **Aislamiento comprobado en pruebas y en capturas reales:** 642 triángulos ajenos sin flag ni tinte; 0 nodos de nivel con flag; F3 428 vs F2 428 fuera de la caja del anfitrión = 0 píxeles; F3 443 vs F2 428 = 0 píxeles; en test de emisión `lamparas_diff=0` y `antorchas_geom=0` (solo cambia la textura del flipbook).

---

## 6. Hipótesis descartadas y correcciones históricas

- **Escala 3/4 justificada por la escultura `gex_____`:** descartada. La pose es el clip 0 frame 17 real del anfitrión; 3/4 dejaba al anfitrión un 24 % más bajo. Retirada.
- **Pose estática = fotograma 428:** corregido. La pose estática de `actor_pose_gex.h` es el frame 17 del clip 0 (BP 410 y 443); 428 es frame 2 del mismo clip y 429 frame 3.
- **“T-pose de 52 fotogramas en 459..510”:** descartado; es el clip 7 (idle variante de 51 frames, 52 poses con el último frame repetido), reproducido 52/52 con floor.
- **Truncamiento en la escala (`0x46d75f`):** descartado; con truncamiento el clip 7 solo coincide en 3/52 poses. El redondeo floor (`sar 12`) reproduce 100 %.
- **Base con tinte S-28 y tabla saltada en texturados:** corregido por Fase 1; el original usa base real 128 y tabla ×2 solo en texturados, mientras los planos mantienen payload crudo y saltan la tabla.
- **`orig_ref.png` = pose 410/443:** corregido por S-32 y confirmado aquí: es 1458 = slot 1 frame 18; 382 comparte exactamente esa pose.

---

## 7. Incertidumbres, limitaciones y pendientes

1. **Instrucción exacta del ×2 en el original:** no localizada; ley efectiva demostrada por reconstrucción offline y captura real. Traza corta pendiente en `0x467d85..0x467dbf` / `0x46b6b1`.
2. **Ruta exacta de composición jerárquica y conversión x87:** la emulación con `PARENT` de `inst+0x1c` reproduce exactamente las 2 841 poses; el redondeo exacto de los convertidores x87 (`0x541840`/`0x540950`) no se ha verificado formalmente, aunque floor reproduce el 100 % incluido el clip 7 con escalas.
3. **Cadena de overrides `obj+0xb8=0x195c1a9e`:** no interpretada; la emulación sin overrides coincide con las poses capturadas y no se aplica ningún override.
4. **BP ≥ 3225:** sin captura de poses; se repite el bucle idle del clip 0 de 33 ticks como extrapolación documentada.
5. **Slots 8–52 (walk/run/jump/etc.):** no usados en 0–3224; no embebidos ni reproducidos. Si el menú u otra escena los necesitara, requerirán otra sesión.
6. **Actores no emitidos por el port antes de BP 414:** decisión S-18, no modificada; por eso la captura 410 no dibuja al anfitrión.
7. **Comparación 1458 vs `orig_ref.png`:** `orig_ref.png` no es una captura píxel a píxel de la misma sesión de renderer; el fondo y el encuadre fino difieren y la alineación de pose no es exacta. La diferencia de 165 473 píxeles en la caja del anfitrión incluye bordes, fondo y residual de entonación en camisa/cuello sombreados; no se declara igualdad píxel a píxel ni se cuantifica aún por región fina.
8. **Residual de color en zonas sombreadas:** la camisa brillante coincide casi exactamente con el original, pero en la región completa y sombreada la entonación percibida sigue siendo algo más magenta/rosada que la referencia; debe revisarse visualmente antes de declarar aceptada la corrección.
9. **Fondo, encuadre y otros sistemas:** no forman parte de S-33 y siguen como estaban (encuadre exacto del menú, depth buffer, etc.). No se alteran porcentajes.

---

## 8. Archivos modificados y documentación

- `port/src/scene/actor_scene.c`: Fases 1, 2 y 3; reproductor `host_anim_*`, rig, caché, gancho de pruebas, comentarios.
- `port/src/scene/actor_anim_gex.h`: nuevo; datos reales generados de `MAP7.DFX` (seno, padres, 8 clips idle, planificación de 3225 entradas).
- `port/tests/test_actor_scene.c`: pruebas S-33 de materiales, proyección, reproductor, emisión y aislamiento.
- `port/include/gex/actor_scene.h`: limitaciones y comentario de API actualizados.
- `docs/reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md`: este informe.
- `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`, `README.md`, `README_ES.md`: estado y documentación sincronizados. `docs/PROJECT_STATUS.svg` no cambia porque no cambian porcentajes ni el hito de producto (S-32 tampoco lo modificó).

---

## 9. Reproducibilidad y evidencias

- **Scripts locales (`%TEMP%`):** `s33_gen_header.py` (genera `actor_anim_gex.h`), `s33_emul3.py` (emulador con floor), `s33_check_sched.py`, `s33_extend.py`, `s33_hashes.py`, `s33_visual3.py` (normalización, diffs, comparativas y zooms), `s33_visual.py`, `s33_makezip.py`.
- **Datos locales:** `%TEMP%\s32_poses_p12.pkl` (2 841 poses), `%TEMP%\s33\s33_watch_clip.log` (traza de escrituras), `s33_objdata.bin` (verificación byte a byte de clips).
- **Capturas reales:** `%TEMP%\s33\port_f1_428_norm1024.png`, `port_f2_428_norm1024.png`, `port_f2_429_norm1024.png`, y las 12 `port_f3_*_norm1024.png` (410, 416, 428, 429, 443, 480, 724, 850, 875, 935, 1030, 1458), además de los `.ppm` originales.
- **Comparativas y zooms:** `s33_cmp_f1_full.png`, `s33_cmp_f1_shirt.png`, `s33_cmp_f2_*.png`, `s33_cmp_f3_1458_4col.png`, `s33_cmp_f3_1458_full.png`, `s33_cmp_f3_anim_poses.png`, `s33_cmp_f3_zoom_*.png`, `s33_cmp_f3_diff_*.png`.
- **Galería HTML navegable:** `%TEMP%\s33\galeria_s33.html`.
- **Paquete ZIP:** `%TEMP%\s33_evidencias.zip` (45 archivos, ~20 MB; incluye galería, `orig_ref.png`, capturas, comparativas, `resumen_datos_s33.txt` y `test_suite_s33.txt`). Todo es local, no se publica en el repositorio y no contiene datos personales.

---

## 10. Estado del repositorio, porcentajes y conclusión

- Rama `dev/gex`; base y `origin/dev/gex` anterior = `3ab9bcd3a53d267f75360d59421ec8facf24dab8` (S-32); `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25` (intacta). Los cambios de S-33 se publican en `dev/gex`; `main` no se toca.
- Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10), fundamentos 100 % (7/7), audio 75 % (3/4), entrada 33 % (1/3), jugabilidad 0/6, modernización 0/26.
- **Conclusión:** las tres fases están implementadas y probadas (31 bloques, 219 637 comprobaciones, 0 fallos) y validadas en capturas DX11 reales. La corrección visual se considera **candidata hasta revisión del usuario**: conviene revisar en la galería la camisa/cuello/pajarita en `1458` frente al original, la entonación en zonas sombreadas, las proporciones y articulaciones en las poses 416/428/429/480/724/850/875/935/1030/1458, y confirmar que farolas, antorchas y nivel siguen sin cambios.
