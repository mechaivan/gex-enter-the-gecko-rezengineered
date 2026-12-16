# S-31 — Implementación D2/D3: iluminación Q12 por vértice y color por vértice del anfitrión `tuxgex2_`

**Sesión:** S-31 (2026-12-16)
**Tipo:** implementación de renderer acotada a **D2/D3** en la ruta del
anfitrión `tuxgex2_` de MAP7. No se tocan D4 (escala/pose), D5 (orden sin
z-buffer) ni D6 (tonos sin explicación demostrada); no se altera D1
(`GEX_ACTOR_HOST_TINT = 0xFF633942`), las texturas 463/465, la geometría, los
pivotes, la pose ni el orden de dibujo. Farolas `slim____`, antorchas
`tork____` y OVNI `dork____` conservan exactamente la ruta anterior.
**Punto de partida:** `dev/gex` = `origin/dev/gex` =
`3095ce6e66b5db826ded8641cd80e46f77793247` (S-30 publicada).
`origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Fuentes de referencia (solo lectura):** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE`
(MD5 `692B12825003417CC4A5A9D4DB13EEBE`), `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX`
(MD5 `6417B898D14944FF0B874E085798A914`), capturas y trazas de S-27/S-28/S-29/S-30.

**Estado de aceptación visual:** la implementación y las pruebas están
completas y sin fallos; **la fidelidad visual no se declara aceptada** hasta la
revisión del usuario sobre las capturas de esta sesión (§8).

---

## 0. Veredicto y resumen

**D2/D3 quedan implementados en la ruta del anfitrión `tuxgex2_` con aritmética
entera Q12 y datos reconstruidos del `.DFX`, sin constantes universales de
luces ni transformación inventada de normales.**

- Se lee la normal cruda por vértice (byte `+6` del registro de 12 B) y se
  indexa la tabla de **244 normales unitarias Q12** `0x558800` (FNV-1a
  `0x67AED074`).
- Se reconstruyen el registro de luz del nodo (64 B en `imagen+0x748`), la
  rotación de luces por la traspuesta de la matriz de la pose 0, la rama de luz
  adjunta (`node+0xA0 != 0`), el ambiente `(80,80,80)`, la atmósfera del paso de
  actores `(8,6,36)` (`imagen+0x48`) y `fade = 0`.
- La fórmula de `0x46AA14`/`0x46ACD0` se implementa tal cual: un color base por
  triángulo y tres normales → **tres colores finales independientes**.
- La ruta del anfitrión entrega el color final ya iluminado y marca el
  triángulo con `GEX_EMIT_F_VERTEX_LIT 0x20u`; `geometry.c` copia el color y el
  alfa sin aplicar la tabla antigua `min(2c,255)` de `color_to_vertex`. El
  resto de triángulos (nivel y actores no anfitriones) siguen por la ruta
  antigua sin cambios.
- El color base se separa en: **base plana** (`0x00BBGGRR` crudo), **base
  texturada** (tinte S-28 deshecho ×2 → `(198,114,132)`; la base real
  `[UV+0xC] = 0x808080` se valida pero no sustituye al tinte, §5.3), **color
  resultante por vértice** (Q12) y **tinte de camisa S-28** (constante intacta).
- La suite completa `port/build.ps1 test` termina con **31 bloques, 219 150
  comprobaciones y 0 fallos**.

Sin cambios de porcentaje público: MAP7 sigue en 10/15 = 67 % y la barra
principal en 10 % (1/10).

---

## 1. Alcance, principios y justificación de los cambios

La sesión aplica el contrato ya demostrado por S-29 y confirmado al 100 % por
S-30 (506 844/506 844 sombreados de vértice; 89 379/89 379 con color base
distinto de cero en 764 fotogramas de D.log). No se inventan valores:

1. **Solo la ruta del anfitrión.** `emit_mesh` recibe `const gex_actor_light
   *light`; solo el anfitrión recibe `&scene->host_light` (si la luz reconstruida
   es válida). Farolas, antorchas y OVNI reciben `NULL` y su emisión es idéntica
   a la anterior (comprobado por aislamiento, §7.2).
2. **Sin flotantes.** Todo el sombreado es entero: `int16_t` Q12, acumuladores
   `int64_t` y `sar12` aritmético portable (redondeo hacia −infinito).
3. **Sin matrices inventadas ni normales transformadas.** Las normales se usan
   crudas de la tabla `0x558800`; la rotación de luces es la traspuesta de la
   matriz de la pose medida (`gex_actor_gex_host_pose[0].m`), verificada en
   S-31 contra la captura de S-30.
4. **Sin doble iluminación ni doble `min(2c,255)`.** La base que entra en la
   fórmula es el color real del motor (payload crudo en planos; tinte S-28
   deshecho en texturados). La tabla `min(2c,255)` no se aplica al anfitrión.
5. **Reconstrucción dependiente de datos.** `gex_actor_light_load` lee el
   registro `light_index` de la tabla de `imagen+0x744`, valida todo contra
   `image_size` y usa la luz adjunta recibida como parámetro. Si la imagen no
   cubre cabecera/tabla o el índice no existe, devuelve 0 y el anfitrión
   conserva la ruta antigua (no se inventan luces).
6. **Separación clara de conceptos** (§5): base plana, base texturada,
   resultante por vértice y tinte S-28 son cuatro cosas distintas.

---

## 2. Datos originales y direcciones

### 2.1 Tabla de normales y vértices

| Dato | Dirección / ubicación | Formato |
|---|---|---|
| Tabla de normales Q12 | `GEX3D.EXE` VA `0x558800` | 244 entradas × 8 B: `int16 x,y,z` (Q12) + `uint16 0` |
| FNV-1a de la tabla | 244 × 3 `int16` little-endian | `0x67AED074` |
| Norma al cuadrado | cada entrada | en `[16 764 819, 16 777 216]` (unitarias redondeadas a Q12); sin duplicados |
| Registro de vértice del modelo | `vértice = 12 B` | `+0..+5`: `int16 x,y,z`; `+6`: índice de normal (0..243); `+7..+11`: 0 en el anfitrión medido |
| Normal activa | global `0x646820` / `0x646828` / `0x646830` | tres `int16` Q12 crudos, uno por esquina |
| Cobertura del anfitrión | 334 vértices, 615 polígonos | **166 índices distintos**, máximo **241**, ninguno fuera de 0..243 |

### 2.2 Registro de luz y luces del nivel

| Dato | Dirección / ubicación | Formato |
|---|---|---|
| Cabecera de luces en la imagen DFX | `imagen+0x73C` | 4 bytes de ambiente (`0A 0A 0A 00` en MAP7) |
| Número de registros | `imagen+0x740` | `uint32` = 8 en MAP7 |
| Offset de la tabla | `imagen+0x744` | `uint32` = `0x748` en MAP7 |
| Tabla de registros de luz | `imagen+0x748` | 8 × 64 B |
| Registro de 64 B | `+0x00` / `+0x20` | `+0x00`: 9 `int16` L0,L1,L2 (x,y,z); `+0x20`: 9 `int16` M por filas `M[3c+k]`, c=R,G,B, k=0..2 |
| Registro 0 usado por el anfitrión | `imagen+0x748` | índice `nodo+0x4F = 0` capturado en S-30 para el fotograma 428 |
| Luces rotadas (globales) | `0x646860` / `0x646866` / `0x64686C` | 9 `int16` Q12 |
| Matriz de color (globales) | `0x646880..0x646890` | 9 `int16` Q12 |
| Ambiente (globales) | `0x646BC0` / `0x647568` / `0x64755C` | R,G,B Q12; `FUN_00460678` (`0x460678`) aplica `(byte>>1)<<4` a `*(arg0+4)` (MAP7: `0A 0A 0A` → 80,80,80) |
| Atmósfera del paso de actores | `imagen+0x48` → globales `0x6468A0` / `0x647574` / `0x647560` | 3 bytes (`08 06 24` en MAP7 → 8,6,36); `0x43DE0C` la copia antes de `0x471E5F` |
| Atmósfera de nivel (no usada por el actor) | `imagen+0x40` | `(20,20,90)`; restaurada en `0x43DE4A` para el paso de nivel |
| `fade` del sombreado | `0x646854` | 0 en el fotograma 428 |

### 2.3 Valores capturados en el fotograma 428 (validación S-30)

```
L = (-2263, 3029, 1570, -1567, -3449, -1555, 1472, -2718, 2913)
M = ( 4096, 1381, 4080,  2377,  1108,  1968,  1525,  2746,   688)
amb = (80,80,80)   atm = (8,6,36)   fade = 0
```

Estado de la luz adjunta del nodo (`node+0xA0 != 0`, rama `0x45FEBA`)
capturado para el anfitrión en el fotograma 428 y encapsulado en
`gex_actor_light_host_attached`:

```
present = 1
direction = (-3042, 549, 2913)   escala = 4096
color = (255, 123, 43)            (bytes del registro de luz +8/+9/+0xA)
```

### 2.4 Funciones y puntos de la ruta original

| Punto | Papel |
|---|---|
| `0x45FAE0` | nodo del anfitrión: copia/rota luces y matriz del registro |
| `0x45FEBA` | rama con luz adjunta (`node+0xA0 != 0`): forma L2 y tercera columna de M |
| `0x460223` / `0x4604ED` | rama sin luz adjunta (`node+0xA0 == 0`): L2 y M3 quedan del registro |
| `0x46056C` | copia el registro de 64 B a globales (`L` y `M`) |
| `0x460678` | escribe el ambiente (`*(arg0+4)` → `(b>>1)<<4`) |
| `0x4600B6` / `0x460124` | rotación de luces a espacio de objeto |
| `0x4614FC` / `0x461833` | escritores de la luz adjunta (localizados, no reimplementados) |
| `0x46AA14` | evaluador de sombreado por vértice |
| `0x46ACD0` | sombreado por triángulo: un color base y tres normales → tres colores |
| `0x46B1C0` / `0x46B1D3` / `0x46B1E7` | lectura de R/G/B de salida en `0x6474C4/5/6` |
| `0x46AC3C`–`0x46AC67` | lectura de atmósfera |
| `0x46D75F` | transformación de M si `node+0x10 & 0x200000` (no activa en el nodo medido; no aplicada, §11) |
| `0x555158` | tabla antigua `min(2c,255)` de `geometry.c`; **no** se aplica al actor (§10) |
| `0x6474C0` / `0x6474C4` / `0x6474C8` | salidas de los tres colores del triángulo |

### 2.5 Registro UV texturado (16 B)

Los polígonos texturados del anfitrión usan un registro UV de **16 B**:

```
+0x00 .. +0x0B  registro UV clásico (u, v, textura, capa ...); gex_actor_read_uv conserva 12 B
+0x0C .. +0x0E  color base RGB real del material (0x80 0x80 0x80 en los 109 del anfitrión)
+0x0F           relleno (0x34 en los 109 del anfitrión)
```

`gex_actor_read_uv_base` valida los 16 B contra `image_size` aunque solo
devuelva los 3 bytes RGB; si el polígono no es texturado o el registro no
cabe, devuelve `GEX_ACTOR_ERR_RANGE`.

---

## 3. La normal y la matriz

### 3.1 Normal cruda por vértice

- Cada vértice de 12 B lleva el índice de normal en el byte `+6`. No se
  transforma por la matriz de la pose ni por la matriz del nodo: la tabla
  `0x558800` ya contiene las normales unitarias Q12 del espacio que espera la
  fórmula.
- `gex_actor_vertex_normal(image, image_size, model, index, &ni)` valida
  `index < vertex_count` y que el registro completo de 12 B cae en la imagen; si
  no, devuelve `GEX_ACTOR_ERR_RANGE` (o `GEX_ACTOR_ERR_ARG` con argumentos
  nulos).
- `gex_actor_light_normal(index)` devuelve `NULL` para `index >= 244`
  (`GEX_ACTOR_LIGHT_NORMAL_COUNT`); el constructor de malla rechaza el polígono
  si algún índice de normal no es válido.
- `gex_actor_light_normal_fnv1a()` recalcula el hash de las 244×3 entradas
  `int16` little-endian y la prueba lo fija en `0x67AED074`.

### 3.2 Rotación de las luces

La matriz de la pose 0 del anfitrión es:

```
pose_m = [ -2559,  3197,     0 ]
         [ -3197, -2559,     0 ]
         [     0,     0,  4096 ]
```

`gex_actor_light_rotation_from_pose` construye la traspuesta
`R[c][j] = pose_m[j*3+c]` (la pose aplica `world[k] = Σ_j m[k][j]·local[j]`).
La reconstrucción rota cada luz cruda del registro:

```
L'[r][c] = sar12(Σ_j R[c][j] · raw_L[r][j])
```

y conserva `M` por filas `M[3c+k]`. La prueba `test_actor_light` comprueba que
con la pose 0, el registro 0 de MAP7 y la luz adjunta capturada se obtienen
exactamente los valores `L` y `M` de §2.3.

### 3.3 Rama de luz adjunta

`gex_actor_light_load` abre dos ramas según `attached != NULL && present`:

- **Con luz adjunta (fotograma 428):** para cada canal `c = 0..2`:
  - `L2[c] = sar12(direction[c] * scale)` → `(-3042, 549, 2913)`
  - `M[2 + 3c] = color[c] << 4` → tercera columna `(4080, 1968, 688)`
- **Sin luz adjunta (`node+0xA0 == 0`):** `L2` y la tercera columna de `M`
  quedan tomadas del registro tal cual (`L2 = (1991,3339,1281)`,
  `M3 = (3148,1349,2586)` en el registro 0), sin inventar valores.

El estado capturado no es una constante universal: `gex_actor_light_load`
acepta cualquier estructura `gex_actor_attached_light`; `gex_actor_light_host_attached`
solo describe el estado medido del fotograma 428 que la capa de escena pasa a
la reconstrucción para MAP7.

### 3.4 Matriz de color

- `M` se copia del registro en `out->M` por filas `M[3c+k]`.
- No se aplica `0x46D75F` (transformación cuando `node+0x10 & 0x200000`): el
  nodo del anfitrión medido no la activa y `M` coincide exactamente con la
  captura S-30. Queda documentada como limitación (§11), no como omisión
  silenciosa.

---

## 4. Fórmula Q12 y formatos

Implementada en `gex_actor_light_shade_vertex` (un vértice) y
`gex_actor_light_shade` (contrato `0x46ACD0`: un color base y tres normales →
tres colores independientes; cada salida usa solo su normal).

```
d_k   = max(0, sar12(L_k · n))                         k = 0..2
i_c   = min(0x1000, amb_c + sar12(Σ_k M[c][k] · d_k))   c = R,G,B
lit_c = sar12(base_c · i_c)
out_c = lit_c + sar12((atm_c - lit_c) · fade)          recorte final 0..255
```

- `sar12(v)` = desplazamiento aritmético a la derecha de 12 bits con redondeo
  hacia −infinito, implementado de forma portable sobre `int64_t` sin
  depender del comportamiento del compilador con negativos
  (`~((~v) >> 12)` para `v < 0`).
- Los acumuladores de los productos son `int64_t`; `d_k`, `i_c`, `M`, `L`,
  `amb` y `atm` son enteros Q12 o 0..255 según su campo.
- `i_c` se recorta por arriba a `0x1000`; `out_c` se recorta a `0..255`.
- Con `fade = 0` el término de atmósfera es nulo, pero la fórmula general y el
  campo `atm` se conservan y se alimentan de `imagen+0x48` (`(8,6,36)`), nunca
  de la atmósfera de nivel.
- Formatos: `base_c` y `out_c` son bytes 0..255 por canal; en la emisión el
  color del vértice se guarda como `AARRGGBB` (`0xFF000000 | R<<16 | G<<8 | B`).
  Las salidas del motor `0x6474C4/5/6` se leen con el mismo orden R/G/B.

---

## 5. Ruta del color base: conceptos separados y decisión del anfitrión

### 5.1 Base plana (`0x00BBGGRR` crudo)

Los 506 polígonos planos del anfitrión llevan el color base en `payload`
(`poly.uv_ptr`) con formato `0x00BBGGRR` (byte 0 = R, byte 1 = G, byte 2 = B).
`actor_host_flat_base` extrae los tres bytes **sin dividir entre 2** y **sin
pasar por la tabla antigua**. Ejemplo: piel `0x301FBAE1` → `(225,186,31)`.

### 5.2 Base texturada: tinte S-28 deshecho

`GEX_ACTOR_HOST_TINT` sigue siendo `0xFF633942` (bytes `0x63,0x39,0x42` =
`(99,57,66)`), predividido entre 2 para la tabla antigua. En la ruta iluminada
se **deshace** esa predisión con saturación a 255:

```
(99·2, 57·2, 66·2) = (198,114,132) = 0xFFC67284
```

`actor_host_tint_base` hace exactamente esa operación. No se aplica después
`min(2c,255)` ni se vuelve a iluminar.

### 5.3 Base real del original y limitación residual declarada

En el registro UV de 16 B de los 109 polígonos texturados del anfitrión, la
base real del original en `[UV+0xC..+0xE]` es **`0x80 0x80 0x80`**
(`(128,128,128)`, con `+0xF = 0x34`). El port la **lee y valida** con
`gex_actor_read_uv_base`, y la prueba comprueba que está presente en los 109,
pero la ruta visible del anfitrión conserva el tinte S-28 deshecho
`(198,114,132)` en lugar de sustituirlo por `(128,128,128)`. Motivo: no se
cambia D1 en esta sesión ni se introduce una base nueva sin revisión visual; la
camisa original mide `(213,125,143)` y la limitación queda explícita (§11).
El color resultante de vértice medio de los texturados es `(131.8,44.3,46.5)`
(§9.2), coherente con la base `(198,114,132)` modulada por la textura y la luz.

### 5.4 Resultante por vértice y tinte S-28

- **Base plana** → bytes crudos del payload.
- **Base texturada** → tinte S-28 deshecho `(198,114,132)`.
- **Color resultante por vértice** → salida Q12 de cada esquina (tres por
  triángulo, independientes).
- **Tinte de camisa S-28** → constante `GEX_ACTOR_HOST_TINT = 0xFF633942`
  intacta; solo se interpreta de forma coherente en cada ruta.

### 5.5 Bypass de la tabla `min(2c,255)`

- Nuevo flag `GEX_EMIT_F_VERTEX_LIT 0x20u` en `gex/emit.h`.
- `actor_scene.c` lo pone en `tri->flags` solo para los triángulos emitidos por
  la ruta iluminada del anfitrión y guarda en `tri.color[0..2]` los tres
  colores finales `AARRGGBB` con alfa `0xFF`.
- `geometry.c` (`vertex_from_triangle`): si `tri->flags & GEX_EMIT_F_VERTEX_LIT`,
  copia `tri->color[corner]` **tal cual** (alfa incluido) sin llamar a
  `color_to_vertex`; si no, ejecuta la tabla antigua exactamente como antes.
- El shader D3D11 no lee `flags`; el flag solo controla la transformación de
  color en `geometry.c`. El alfa se conserva igual que en la rama con tabla.

### 5.6 Sin doble `min(2c,255)` ni doble iluminación

- La tabla `min(2c,255)` de `color_to_vertex` **no** se aplica a los triángulos
  marcados con `GEX_EMIT_F_VERTEX_LIT`.
- La fórmula Q12 se aplica una sola vez por esquina, con la base real del
  motor (payload crudo o tinte deshecho); no se compensa el color antes de la
  fórmula ni se mezcla color de entrada con resultado.
- `test_geometry::test_vertex_lit_bypass` fija ambos caminos: con flag los
  colores `0xFFC67284`, `0xFFE1BA1F` y `0x80123456` se copian intactos; sin
  flag los mismos colores se saturan por la tabla antigua (`0xFFFFE4FF`,
  `0xFFFFFF3E`, `0x802468AC`).

---

## 6. Cambios en el port

### 6.1 Archivos nuevos

| Archivo | Contenido |
|---|---|
| `port/include/gex/actor_light.h` | API portable: tabla de 244 normales, `gex_actor_light` (L, M, amb, atm, fade), `gex_actor_attached_light`, lectura de normales, FNV-1a, `sar12`, sombreado por vértice y por triángulo, rotación desde la pose, estado capturado del anfitrión, atmósfera y `gex_actor_light_load` |
| `port/src/scene/actor_light_gex.h` | Tabla generada desde `GEX3D.EXE` `0x558800`: 244 × `int16[3]` Q12 |
| `port/src/scene/actor_light.c` | Implementación entera de la fórmula, validaciones de rango, reconstrucción del registro y fallback de atmósfera `(8,6,36)` si la imagen no cubre `+0x48` |
| `port/tests/test_actor_light.c` | 1 577 comprobaciones: normales, sar12, rotación, carga/reconstrucción, casos de fórmula, independencia de las tres salidas y límites |

### 6.2 Archivos modificados

| Archivo | Cambio |
|---|---|
| `port/include/gex/actor.h` | Documentación del vértice (byte `+6` = índice de normal) y del registro UV de 16 B; constantes `GEX_ACTOR_UV_BASE_SIZE = 16`; declaraciones `gex_actor_vertex_normal` y `gex_actor_read_uv_base` |
| `port/src/asset/actor.c` | Implementación de `gex_actor_vertex_normal` (valida registro completo) y `gex_actor_read_uv_base` (valida 16 B, devuelve RGB de `+0xC..+0xE`) |
| `port/include/gex/emit.h` | Flag `GEX_EMIT_F_VERTEX_LIT 0x20u` documentado |
| `port/src/geometry/geometry.c` | Bypass de `color_to_vertex` para triángulos con `GEX_EMIT_F_VERTEX_LIT`; ruta antigua intacta sin flag |
| `port/src/scene/actor_scene.c` | `actor_poly` gana `normal[3]` y `base[3]`; `gex_actor_scene` gana `host_light`/`host_light_valid`; bases `actor_host_flat_base`/`actor_host_tint_base`; lectura de normales y validación de base real en `builder_add_model` (solo `host_lit`); reconstrucción de luz en `gex_actor_scene_create` con pose 0 y luz adjunta; `emit_mesh` recibe `light`, sombrea tres colores Q12 y marca `GEX_EMIT_F_VERTEX_LIT`; `gex_actor_scene_emit` pasa la luz solo al anfitrión |
| `port/build.ps1` | `actor_light.c` añadido a `$sceneSrc`; bloque `test_actor_light.exe` en `test` |
| `port/tests/test_actor.c` | Pruebas de `gex_actor_vertex_normal` y `gex_actor_read_uv_base` |
| `port/tests/test_actor_scene.c` | Pruebas de la ruta iluminada, fórmula, colores por material, tinte S-28, pipeline y aislamiento; cobertura de normales del anfitrión (334 vértices, 166 índices distintos, máximo 241) |
| `port/tests/test_geometry.c` | `test_vertex_lit_bypass`: copia exacta con flag y tabla antigua sin flag |

### 6.3 Comportamiento ante datos inválidos

- Si `gex_actor_light_load` falla (imagen sin cabecera, tabla fuera de rango,
  índice inexistente, argumentos nulos), `host_light_valid` queda 0 y el
  anfitrión se emite por la ruta antigua; no se inventan luces.
- Si un índice de normal de un polígono del anfitrión sale de 0..243 o el
  registro no cabe, `builder_add_model` falla y la escena no se construye a
  medias.
- `gex_actor_light_atmosphere` devuelve la atmósfera leída de `imagen+0x48` y
  el respaldo documentado `(8,6,36)` si la imagen no cubre la cabecera;
  `gex_actor_light_load` no usa el respaldo para saltarse la validación de
  cabecera (`image_size < 0x748` → fallo).

---

## 7. Pruebas

### 7.1 Suite completa

Comando (desde la raíz del repositorio, PowerShell):

```powershell
& .\port\build.ps1 test *> "$env:TEMP\s31\test_run8.txt"
```

Resultado: **exit 0, 31 bloques, 219 150 comprobaciones, 0 fallos**.
Salida local en `%TEMP%\s31\test_run8.txt` (incluida en el ZIP de evidencias;
`test_run7.txt` fue la ejecución previa al último añadido de cobertura de
normales y quedó superada por la 8).

| Bloque | Comprobaciones | Fallos |
|---|---:|---:|
| `test_sag` | 69 305 | 0 |
| `test_camera` | 995 | 0 |
| `test_camera_path` | 1 437 | 0 |
| `test_camera_path_scene` | 2 907 | 0 |
| `test_camera_path_tsv` | 5 735 | 0 |
| `test_camera_path_render` | 26 | 0 |
| `test_bsp` | 669 | 0 |
| `test_level_emit` | 42 440 | 0 |
| `test_geometry` | 7 057 | 0 |
| `test_geometry_shapes` | 355 | 0 |
| `test_scene_level` | 14 902 | 0 |
| `test_sky` | 564 | 0 |
| `test_vfx` | 3 636 | 0 |
| `test_actor` | 123 | 0 |
| `test_actor_light` | 1 577 | 0 |
| `test_flame` | 144 | 0 |
| `test_actor_scene` | 2 676 | 0 |
| `test_menu` | 223 | 0 |
| `comp2d` | 148 | 0 |
| `test_adpcm` | 60 052 | 0 |
| `test_audio` | 215 | 0 |
| `test_frame` | 410 | 0 |
| `test_input` | 826 | 0 |
| `test_i4_app` | 117 | 0 |
| `test_win32_time` | 1 009 | 0 |
| `test_device` | 50 | 0 |
| `test_d3d11_device` | 332 | 0 (0 skipped) |
| `test_d3d11_mesh` | 129 | 0 |
| `test_d3d11_pipeline` | 504 | 0 |
| `test_d3d11_swapchain` | 572 | 0 (0 skipped) |
| `test_d3d11_renderer` | 15 | 0 |

Nota de honestidad: `test_d3d11_renderer` imprime varias líneas `SKIP` de sus
pruebas de integración porque el entorno unitario no habilita
`GEX_D3D11_INTEGRATION_TESTS` o no hay ventana/swapchain; su resumen es
`15 checks, 0 failures` y las pruebas de dispositivo/swapchain reales
(`test_d3d11_device`, `test_d3d11_swapchain`) sí se ejecutaron sin omisiones.

### 7.2 Cobertura obligatoria de S-31

| Requisito | Dónde se prueba | Evidencia observada |
|---|---|---|
| 244 normales | `test_actor_light::test_normals` | 244 entradas con norma al cuadrado en `[16 764 819, 16 777 216]`; valores conocidos (`0` = `(0,0,4096)`, etc.); `NULL` para índice ≥ 244; FNV-1a `0x67AED074` |
| Índices de normal del anfitrión | `test_actor_scene` | salida `S-31 normales anfitrion: vertices=334 indices_distintos=166 max=241 fuera_rango=0` |
| Fórmula con vectores conocidos | `test_actor_light::test_formula_cases` | 8 casos con entradas/salidas exactas; cada salida coincide además con el sombreado individual de su normal |
| Límites | `test_actor_light::test_limits` | `sar12` positivos/negativos, `d_k` a 0, `i_c` a `0x1000`, `out_c` a 0/255, argumentos nulos y rangos de imagen/índice |
| Tres colores independientes | `test_actor_light::test_formula_cases` + contrato `gex_actor_light_shade` | cambiar una normal no altera las otras dos salidas; los tres colores son distintos entre sí en los casos previstos |
| Base plana / texturada / tinte | `test_actor_scene` | `S-31 anfitrion: planos=506 texturados=109 con_3_colores_distintos=615 discrepancias=0 sin_flag=0`; `S-31 tinte S-28: texturados=109 base_198_114_132=109 coinciden_Q12=109 discrepancias=0` |
| Ausencia de doble `min(2c,255)` / doble iluminación | `test_geometry::test_vertex_lit_bypass`, `test_actor_scene` | flag copia exacta con alfa; sin flag la tabla antigua satura; `S-31 pipeline: vertices=590 sin_coincidencia=0 con_bypass_efectivo=590 max_rgb=(225,114,97)` |
| Aislamiento de farolas/antorchas/OVNI/nivel | `test_actor_scene` | `S-31 aislamiento: ajenos=642 con_flag_iluminado=0 con_tinte_anfitrion=0 texturados_ajenos=634 blancos=634 planos_ajenos=8 planos_raros=0 nivel_con_flag=0` |
| Comparación con S-30 | `test_actor_light::test_load_and_reconstruct` | con registro 0, pose 0 y luz adjunta capturada: `L` y `M` exactos de §2.3; con `present = 0`: `L2=(1991,3339,1281)`, `M3=(3148,1349,2586)` |
| Desglose por payload del anfitrión | `test_actor_scene` | `0x301FBAE1=255`, `0x301F9000=146`, `0x309B6800=54`, `0x300000AC=20`, `0x3088004F=14`, `0x303636BE=9`, `0x305F5FBB=8` (suma 506 planos) |
| Lecturas de actor | `test_actor` | índice de normal (`tvmenu__` 168/227; `tvbutn__` 93) y base UV `(128,128,128)`; errores de rango/argumentos |

---

## 8. Validación visual DX11 real

### 8.1 Capturas y comandos

Capturas reales del port en Direct3D 11 (`gexloop.exe`, 960×540, 6 presents,
screenshot en el fotograma 2; ejecutado desde `port\build`):

```powershell
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot $env:TEMP\s31\port428.ppm --screenshot-frame 2 --actor-frame 428
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot $env:TEMP\s31\port429_frozen.ppm --screenshot-frame 2 --actor-frame 429
```

- Cámara congelada (logs `capture428.log` y `capture429.log`):
  `camera path: frozen at sample 428, pos=(2243, 487, 196) euler=(-29, 0, 2842)`.
- Estadísticas de pose congelada:
  `leaves=249 triangles=2999 vertices=4063 indices=9237 sky=80`.
- Salida de ambos procesos: `exit: clean, frame errors=0, clock warnings=0`.
- Capturas: `port428.ppm`/`port428.png` y `port429_frozen.ppm`/`port429_frozen.png`
  (960×540). La captura 429 muestra `actors: frame 429 (ovni visible)` en el
  log y sirve para comprobar que la cámara queda fija y que el único cambio
  entre fotogramas es la animación de llamas/antorchas.
- Referencia original: `orig_ref.png`, 1024×768 (mitad izquierda de la
  comparativa de S-19, verificada idéntica a la usada en S-27/S-28: camisa rosa
  n=2 730 en `x[627..666] y[320..402]`, media `(213,125,143)`).
- Captura previa a S-31 (ruta plana S-28, misma cámara): `%TEMP%\s28\port428_fixed.png`,
  960×540; copia local `port428_before_s28.png`.
- Port normalizado a 1024×768 para alinear con la referencia:
  `port428_norm1024.png` (escena útil `x[120..840] y[0..540]` → 1024×768).

### 8.2 Galería y paquete de evidencias

Material local accesible (no se publica en el repositorio):

- `%TEMP%\s31\gallery.html` (galería HTML con las 17 figuras y las mediciones).
- `%TEMP%\s31\s31_evidence.zip` (8 672 652 B; 28 entradas: 17 imágenes/figuras,
  galería, mediciones, logs de captura, estadísticas y `test_run8.txt`).
- Imágenes individuales en `%TEMP%\s31\`:

| Archivo | Contenido |
|---|---|
| `s31_side_full.png` | Escena completa lado a lado (alto 640): port S-31 normalizado vs original |
| `s31_actor_cmp.png` | Anfitrión completo a la misma altura (720 px): port S-31 vs original |
| `port_actor_4x.png` / `orig_actor_2x.png` | Ampliaciones del anfitrión del port (4×) y del original (2×) |
| `s31_diff_marked_full.png` | Mapa de diferencias S-31 vs S-28 (rojo: 10 745 px cambiados; 0 fuera del bbox) |
| `s31_diff_port_zoom.png` | Zoom ×3 antes (S-28) / después (S-31) / píxeles cambiados |
| `s31_vs_orig_diff.png` | Mapa de diferencias absolutas port normalizado vs original |
| `s31_parts_skin.png` | Recortes por pares port｜original: rostro, manos, piernas, pies |
| `s31_parts_suit.png` | Recortes por pares port｜original: smoking, camisa/corbata, brazos |
| `s31_swatches.png` | Muestras RGB de bases y medias Q12 por material + referencias |
| `port428.png`, `port428_norm1024.png`, `port428_before_s28.png`, `port429_frozen.png`, `orig_ref.png` | Capturas y referencias |
| `port428.ppm`, `port429_frozen.ppm` | Capturas sin comprimir (P6, 960×540) |
| `capture428.log`, `capture429.log` | Logs de captura |
| `material_stats.txt`, `region_stats.txt`, `s31_mediciones.txt` | Mediciones |

### 8.3 Qué debe revisar el usuario

1. **Anfitrión iluminado:** que la piel, el rostro, las manos, las piernas y
   los pies muestren sombreado Q12 coherente, el smoking negro y la
   camisa/corbata rosa; contrastar con `s31_actor_cmp.png`,
   `s31_parts_skin.png` y `s31_parts_suit.png`.
2. **Aislamiento del cambio:** que solo el anfitrión cambia entre S-28 y S-31
   (`s31_diff_marked_full.png`, `s31_diff_port_zoom.png`: 10 745 px, bbox
   `x[516..620] y[197..428]`, 0 fuera) y que el resto de la escena, actores y
   nivel no cambia.
3. **Estabilidad entre fotogramas:** que 428 y 429 solo difieren en llamas y
   antorchas (642 px en `x[168..509] y[51..123]`) y que el anfitrión es idéntico.
4. **Diferencias pendientes frente al original:** las capturas muestran que el
   port queda **más oscuro** que el original en el anfitrión y que la pose,
   animación, encuadre y menú difieren (D4 y trabajo de menú, fuera de S-31).
   La camisa sigue usando la base S-28 `(198,114,132)` frente a la base real
   `(128,128,128)` y la camisa original `(213,125,143)`.
5. **Aceptación:** la fidelidad visual de S-31 no se declara aceptada hasta
   esta revisión.

### 8.4 Diferencias pendientes (fuera de S-31)

- **D4:** escala 3/4 y pose/animación de la escultura (el original en la
  captura está girado hacia la flor y el port no reproduce esa pose).
- **D5:** orden por profundidad sin z-buffer.
- **D6:** tonos sin explicación demostrada.
- **Camisa:** base texturada S-28 `(198,114,132)` frente a `[UV+0xC] = (128,128,128)`
  y camisa original `(213,125,143)`; no se corrige en S-31 para no alterar D1
  sin revisión.
- **Brillo general del anfitrión:** el sombreado Q12 lo oscurece de forma
  marcada frente a la captura original; se documenta y se deja a revisión, sin
  ajustar constantes para forzar una coincidencia.
- **Menú y encuadre:** trabajo pendiente de otras sesiones; el diff global
  port vs original (§9.1) incluye estas diferencias y no mide solo la luz.
- **Luz adjunta:** los escritores `0x4614FC`/`0x461833` no se reimplementan;
  el valor de la luz adjunta es el estado capturado para el fotograma 428
  (§3.3, §11).

---

## 9. Comparaciones y mediciones

### 9.1 Diferencias de imagen

| Comparación | Píxeles distintos | BBox / detalle | Medias |
|---|---:|---|---|
| S-31 vs S-28 (misma cámara y fotograma, aísla la luz) | **10 745** | `x[516..620] y[197..428]`; 0 fuera con margen +2 px | antes `(85.5,115.7,53.1)` → después `(49.7,42.7,17.7)` |
| 429 vs 428 (cámara congelada) | 642 | `x[168..509] y[51..123]` (solo llamas/antorchas) | — |
| Port normalizado vs original | — | media de `|dR|+|dG|+|dB|` por píxel = **67.94** de 765 | incluye D4, animación, menú, encuadre y camisa; no es solo luz |

### 9.2 Estadísticas de vértice por material (615 triángulos, 1 845 esquinas)

Con la tabla Q12 y la luz capturada (L/M/amb/atm/fade de §2.3), base texturada
S-28 deshecha `(198,114,132)` y base real `(128,128,128)` validada:

| Material | Triángulos | Vértices | Colores distintos | Media RGB | Lum p10/p50/p90 | Mín–máx |
|---|---:|---:|---:|---|---|---|
| plano `0x1FBAE1` (piel) | 255 | 765 | 104 | `(120.7, 59.9, 10.3)` | 8 / 77 / 127 | `(4,3,0)`–`(225,114,16)` |
| plano `0x1F9000` | 146 | 438 | 73 | `(0.0, 55.4, 9.8)` | 15 / 36 / 48 | `(0,2,0)`–`(0,88,19)` |
| plano `0x9B6800` | 54 | 162 | 33 | `(0.0, 47.6, 40.5)` | 13 / 35 / 41 | `(0,5,4)`–`(0,62,54)` |
| plano `0x0000AC` | 20 | 60 | 7 | `(119.8, 0.0, 0.0)` | 17 / 41 / 51 | `(3,0,0)`–`(172,0,0)` |
| plano `0x88004F` | 14 | 42 | 20 | `(56.7, 0.0, 41.9)` | 13 / 23 / 27 | `(22,0,16)`–`(79,0,47)` |
| plano `0x3636BE` | 9 | 27 | 9 | `(125.5, 19.7, 15.9)` | 16 / 58 / 76 | `(28,6,15)`–`(190,30,19)` |
| plano `0x5F5FBB` | 8 | 24 | 12 | `(125.9, 34.5, 26.0)` | 17 / 82 / 87 | `(27,11,26)`–`(187,52,27)` |
| texturado `0xFFC67284` | 109 | 327 | 55 | `(131.8, 44.3, 46.5)` | 21 / 82 / 98 | `(3,2,2)`–`(198,69,82)` |
| **TOTAL** | **615** | **1 845** | **313** | `(82.1, 50.8, 19.9)` | 13 / 46 / 115 | — |

**Comparación con S-30 §6 (D.log).** S-30 contó 2 077 llamadas/sombreados de
triángulo de piel (6 231 vértices) a lo largo de 764 fotogramas, con 98 colores
distintos, media `(127,62,10)`, luminancia p10/p50/p90 `9/84/132`, mínimo
`(4,3,0)`, máximo `(225,114,16)` y 73,0 % con R < 202. El modelo único del
anfitrión tiene 255 triángulos de piel y 765 esquinas (la malla se repite en
cada fotograma de la captura). Las dos poblaciones no son contradictorias: una
cuenta sombreados por fotograma en ejecución y la otra cuenta polígonos/esquinas
únicas del modelo. El rango del port `(4,3,0)`–`(225,114,16)` coincide con el
del motor y la media de piel del port `(120.7,59.9,10.3)` es próxima a la media
capturada `(127,62,10)` (la diferencia restante es de ponderación de
poblaciones y de pose, no de fórmula: la fórmula coincide al 100 % con D.log).

### 9.3 Muestras de piel y regiones

Piel filtrada por color (`R > G+15, G > B+5, R > 60`) dentro de la caja del
anfitrión:

| Fuente | n | Media RGB | Lum p10/p50/p90 |
|---|---:|---|---|
| Port S-31 | 5 658 | `(123.8, 59.2, 19.8)` | 45 / 70 / 113 |
| Original | 27 797 | `(114.4, 62.4, 21.3)` | 45 / 65 / 112 |

Regiones de píxel (rectángulos leídos de `region_stats.txt`; incluyen fondo y
bordes, son muestras comparativas):

| Región | Port (rect) | Port media | Original (rect) | Original media |
|---|---|---|---|---|
| Rostro | `(538,195)-(594,268)` | `(83.2,48.0,20.9)` lum 22/47/92 | `(615,190)-(790,300)` | `(84.2,48.5,27.6)` lum 20/46/106 |
| Manos | `(506,316)-(536,374)` | `(42.2,51.4,24.7)` lum 5/47/74 | `(610,380)-(715,475)` | `(81.8,46.9,29.1)` lum 0/48/111 |
| Brazos | `(518,264)-(626,340)` | `(35.8,23.6,24.4)` lum 0/21/73 | `(575,290)-(725,470)` | `(72.2,44.9,36.2)` lum 0/41/143 |
| Piernas | `(524,330)-(610,406)` | `(18.7,51.8,14.7)` lum 13/37/56 | `(558,450)-(720,585)` | `(40.3,53.0,9.7)` lum 2/44/68 |
| Pies | `(512,396)-(626,434)` | `(58.9,86.8,13.5)` lum 39/69/100 | `(543,550)-(722,612)` | `(80.0,76.6,7.8)` lum 40/67/107 |
| Smoking | `(535,264)-(612,345)` | `(31.1,20.4,17.3)` lum 0/2/77 | `(570,285)-(710,470)` | `(72.6,45.9,35.1)` lum 0/42/144 |
| Camisa/corbata | `(551,276)-(592,336)` | `(33.0,11.5,15.7)` lum 0/0/83 | `(608,290)-(695,435)` | `(97.9,59.1,51.2)` lum 0/55/155 |

Mapeo port→original usado para alinear: `Ox = (Px-120)*1024/720`,
`Oy = Py*768/540`. Las medias de región mezclan píxeles de materiales
distintos, por lo que deben leerse junto a las estadísticas por material de
§9.2 y las capturas de §8.

### 9.4 Muestras RGB de referencia (`s31_swatches.png`)

- Base de cada material plano (fila 1) y media Q12 de sus vértices (fila 2):
  piel `(225,186,31)` → media `(120.7,59.9,10.3)`; texturado base S-28
  `(198,114,132)` → media `(131.8,44.3,46.5)`.
- Referencias (fila 3): piel original `(151,81,22)`, camisa original
  `(213,125,143)`, smoking `(8,8,10)`, tono `(85,60,30)`, gris `(128,128,128)`,
  azul `(69,92,126)`.

---

## 10. Hipótesis descartadas y rectificaciones

### 10.1 Correcciones S-30 → S-29 (aplicadas y documentadas)

| Dato de S-29 | Valor real (S-30/S-31) | Motivo |
|---|---|---|
| Ambiente `(1856,1760,0)` / `(0,1760,1856)` | **`(80,80,80)`** | `FUN_00460678` lee `*(arg0+4)` y en ejecución la estructura contiene `0A 0A 0A` (no `E8 DD 00`); `(b>>1)<<4` da 80 |
| Atmósfera del actor `(20,20,90)` / `(36,6,8)` | **`(8,6,36)`** | El paso de actores lee `imagen+0x48` (`08 06 24`, copiado en `0x43DE0C` antes de `0x471E5F`); `imagen+0x40 = 14 14 5A` = `(20,20,90)` es la atmósfera de nivel que restaura `0x43DE4A` |
| `fade` supuesto/no nulo | **`0`** | Medido en `0x646854` en el sombreado del fotograma 428 |

S-29 conserva su registro histórico con notas de rectificación al inicio y en
§6, §8, §9, §12 y §13, sin borrar el texto original.

### 10.2 Hipótesis descartadas en S-31

| Hipótesis | Por qué se descarta |
|---|---|
| «La tabla `min(2c,255)` de `geometry.c` también sombrea al actor» | El original **no** aplica `0x555158` al actor: con el ambiente real `(80,80,80)` los vértices de piel llegan a `(4,3,0)`; la ruta iluminada marca `GEX_EMIT_F_VERTEX_LIT` y salta `color_to_vertex` |
| «Hay que compensar el color antes de la fórmula o aplicar la tabla dos veces» | La base que entra en Q12 es el color real del motor (payload crudo `0x00BBGGRR` o tinte S-28 deshecho ×2); se ilumina una sola vez y no se vuelve a saturar |
| «Las luces y la matriz son constantes universales» | Se reconstruyen del registro de `imagen+0x748`, la rotación de la pose 0 y el estado de luz adjunta; el valor de S-30 es solo el estado capturado del fotograma 428 |
| «La tercera columna de `M` y `L2` salen siempre del registro» | Depende de `node+0xA0`: con luz adjunta (`0x45FEBA`) se forman con `direction*scale` y `color<<4`; sin ella (`0x460223`/`0x4604ED`) quedan del registro |
| «`0x46D75F` transforma `M` en el anfitrión» | El nodo medido no tiene `node+0x10 & 0x200000`; no se aplica transformación inventada (limitación declarada) |
| «La normal se transforma a mundo antes de iluminar» | Se usa la normal cruda de la tabla `0x558800` indexada por el byte `+6`; `0x46999C` solo elige la luz del objeto |
| «El ambiente estático de S-29 basta» | Refutado por los píxeles de S-27 (p10 de luminancia 69 < 76,6 mínimo estático) y por la captura S-30 |
| «El modelo del port debe repetir los 2 077 triángulos/6 231 vértices de S-30» | S-30 cuenta sombreados por fotograma en 764 fotogramas; el port cuenta 615 triángulos/1 845 esquinas únicas del modelo. Mismo rango de color (`(4,3,0)`–`(225,114,16)`), poblaciones distintas |
| «Aceptar la fidelidad visual por el hecho de compilar y pasar tests» | No: la aceptación es del usuario sobre las capturas DX11 de §8; quedan D4/D5/D6 y la limitación de base texturada |

---

## 11. Limitaciones y pendientes

1. **Luz adjunta del fotograma 428:** el estado `(-3042,549,2913)`, escala 4096,
   color `(255,123,43)` se toma del valor capturado en S-30; los escritores
   dinámicos `0x4614FC`/`0x461833` se localizaron pero no se reimplementan. El
   módulo acepta cualquier estado; la capa de escena usa el estado medido.
2. **Transformación `0x46D75F`:** no se aplica la transformación de `M` por
   `node+0x10 & 0x200000`; el nodo del anfitrión medido no la activa y `M`
   coincide con la captura. Si un nodo la activara, esta implementación no lo
   cubre.
3. **Base texturada:** la base real del original `[UV+0xC] = 0x808080` se lee y
   valida, pero la ruta visible conserva el tinte S-28 deshecho
   `(198,114,132)`; la camisa original mide `(213,125,143)`. No se corrige en
   S-31 para no cambiar D1 sin revisión.
4. **Brillo percibido:** el anfitrión del port resultado del sombreado Q12 es
   notablemente más oscuro que la captura original en el fotograma 428; se deja
   como diferencia observada para revisión del usuario, sin forzar constantes.
5. **D4/D5/D6:** pose/escala del original girado hacia la flor, orden sin
   z-buffer y tonos sin explicación demostrada no se tocan.
6. **Render multihilo / shaders:** el flag `GEX_EMIT_F_VERTEX_LIT` solo controla
   `geometry.c`; no se modifica el shader D3D11 ni su contrato.
7. **Aceptación visual:** pendiente de revisión del usuario (§8.3).

---

## 12. Reproducibilidad y estado del repositorio

```powershell
# desde la raíz del repositorio
& .\port\build.ps1 test *> "$env:TEMP\s31\test_run8.txt"

# capturas DX11 del port (desde port\build)
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot $env:TEMP\s31\port428.ppm --screenshot-frame 2 --actor-frame 428
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot $env:TEMP\s31\port429_frozen.ppm --screenshot-frame 2 --actor-frame 429
```

- Material local de evidencias: `%TEMP%\s31\` (galería, ZIP, capturas, logs,
  estadísticas, scripts).
- Rama de trabajo y publicación: `dev/gex`; nunca `main`. Base:
  `3095ce6e66b5db826ded8641cd80e46f77793247` (S-30). `origin/main` =
  `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
- Esta sesión añade el módulo `actor_light` (3 archivos), su prueba (1), amplía
  9 archivos existentes de código/tests/build y sincroniza este informe con
  `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`, `docs/PROJECT_STATUS.md`,
  `docs/TECHNICAL_DOCUMENTATION_INDEX.md` y `README.md`/`README_ES.md` (estado
  público de la frase de iluminación). No cambian los porcentajes: MAP7
  10/15 = 67 %, barra principal 10 % (1/10), fundamentos 100 % (7/7), audio
  75 % (3/4), entrada 33 % (1/3), jugabilidad 0/6, modernización 0/26.
- Las evidencias visuales y los logs locales no se publican en el repositorio;
  se citan como rutas de `%TEMP%`.
