# S-27 — Auditoría de fidelidad visual del anfitrión (`tuxgex2_`) de MAP7

**Sesión:** S-27 (2026-12-13)
**Tipo:** auditoría técnica de solo lectura. **No** se ha modificado código, assets,
`.DFX`, `.VFX`, geometría, iluminación, materiales, cámara, BSP ni cielo. **No** hay
commit de implementación: el único commit de la sesión es documental.
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `327dc4496d2b1bbf99c5843697effaca5c297a1b`
(S-26 publicada). `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`, sin tocar.

---

## 1. Objetivo y criterio de cierre

Determinar, **con capturas reales y medición**, por qué el anfitrión `tuxgex2_` de
MAP7 no se parece al original en color y sombreado, y separar los tres tipos de
causa que se confunden a simple vista:

1. **defecto de iluminación** (el motor calcula color por vértice; el port no),
2. **defecto de material / color base** (tinte, payload, textura),
3. **defecto geométrico o de orden** (pose, escala, subpartes, profundidad).

Criterio de cierre de la sesión: cada defecto que se afirme queda **medido** en la
captura, cada hipótesis queda **etiquetada como tal**, y las afirmaciones que no
se pueden demostrar sin traza dinámica se dejan explícitamente abiertas (§9). La
fidelidad visual **no** se declara aceptada: la aceptación es del usuario (§12).

---

## 2. Material y método

### 2.1 Capturas (reales, ninguna generada)

| Papel | Fichero | Resolución | Origen |
|---|---|---|---|
| Original EU (verdad) | `%TEMP%\s19_orig_02_win.png` | 1024×768 | `GEX3D.EXE` con `glide2x.dll` (nGlide) y `ffmpeg -f gdigrab` (S-19) |
| Port DX11 actual | `%TEMP%\s27\port428.png` | 960×540 | captura de esta sesión, fotograma 428 |

Comando de la captura del port (idéntico a S-24/S-26 salvo la salida):

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path
  --camera-path-freeze 429 --menu --textures-final --frames 6
  --screenshot %TEMP%\s27\port428.ppm --screenshot-frame 2 --actor-frame 428
```

Salida relevante: `camera path: frozen at sample 428, pos=(2243, 487, 196)
euler=(-29, 0, 2842)`, `actors: frame 428 (ovni visible)`, `capture: wrote …
(960x540)`, `exit: clean, frame errors=0, clock warnings=0`.

Normalización para comparar con el original (la misma de S-19): la escena útil
del port es `x ∈ [120, 840]` (4:3), y se reescala 720×540 → 1024×768.

### 2.2 Ventanas y recortes

| Recorte | Port (960×540) | Original (1024×768) |
|---|---|---|
| Escena completa | 960×540 → 1024×576 | original sin tocar |
| Actor | `(470,155)-(700,495)` | `(500,175)-(790,625)` |
| Cabeza / hocico / cresta | `(500,180)-(645,275)` | `(595,185)-(775,325)` |
| Smoking / camisa / corbata | `(485,240)-(665,405)` | `(535,295)-(785,505)` |
| Cola / piernas / pies | `(515,325)-(665,470)` | `(515,375)-(725,605)` |
| Extremidades y manos | `(470,325)-(690,470)` | `(515,415)-(805,620)` |

Ficheros: `s27_side_full.png`, `s27_actor_side.png`, `s27_head_cmp.png`,
`s27_smoking_cmp.png`, `s27_tail_cmp.png`, `s27_extremities_cmp.png`,
`s27_regions_zoom.png`, `s27_textures.png`, `gallery.html`, `s27_evidence.zip`.

### 2.3 Sondas (todas en `%TEMP%\s27\`, sin tocar el proyecto)

| Sonda | Qué mide |
|---|---|
| `s27_model.c` | cabecera del modelo, 334 vértices de 12 B, 615 polígonos, 40 subpartes, tabla `+0x20`, uso del byte `+6` |
| `s27_regions.c` | mapa subparte → región de pantalla (color por subparte), 428 pasos de trayectoria |
| `normaltest2.py` / `normals2.py` | tabla de normales del ejecutable, correlación con la normal de área |
| `gradient.py` | gradiente y dispersión de color por material en cada captura |
| `colors2.py`, `colors3.py`, `comps.py` | histogramas, componentes conexas, medias por región |
| `compose.py`, `gallery.py` | comparativas, galería y ZIP |

---

## 3. Estado de partida del port (leído, no modificado)

| Hecho | Evidencia |
|---|---|
| El emisor del actor usa **un color plano por polígono**, repetido a los tres vértices | `port/src/scene/actor_scene.c:761` → `uint32_t flat_color[3] = {p->color, p->color, p->color};` |
| El contrato del vértice **no expone la normal**: `gex_actor_vertex()` devuelve solo `xyz` | `port/src/asset/actor.c`, `gex_actor_vertex()` |
| El cargador guarda la tabla `+0x20` como `normal_table`, pero **no la usa** | `actor.c:187`, `actor.h:101` |
| El tinte de los texturados del anfitrión es una constante única | `actor_scene.c:73` → `GEX_ACTOR_HOST_TINT 0xFF636942u` |
| Los planos usan el `payload` reordenado (`byte0 = R`) y dividido entre 2; `geometry.c` aplica `min(2c,255)` | S-25/S-26 |
| La niebla/atmósfera **no** se aplica a los triángulos del actor | medido: los colores del actor son exactamente `min(2·base,255)` (§5.2) |
| La pose es la de la escultura `gex_____` con escala 3/4 y ancla `(2850,175,22)` | S-19 §9.2, tabla de defectos |
| No hay z-buffer de actores: el orden es la profundidad (`maxz>>2 + 4*layer`) | S-19 §3.5 |

Conclusión de partida, ya establecida en S-21/S-22 y **confirmada aquí en píxel**:
el port no reproduce el sombreado porque no calcula color por vértice.

---

## 4. Lo que hace el motor (recapitulación verificada)

### 4.1 Fórmula Q12 (`FUN_0046AA14` / `FUN_0046ACD0`, S-22 §4.1)

```
d_k  = (L_k · n) >> 12                 k = 0,1,2      (clamp a 0 si negativo)
i_c  = (M_c0*d0 + M_c1*d1 + M_c2*d2) >> 12            c = r,g,b
i_c  = min(0x1000, amb_c + i_c)
c_c  = (base_c * i_c) >> 12
c_c += ((atm_c - c_c) * fade) >> 12
```

Propiedades que la aritmética impone y que explican lo observado:

- **La luz solo oscurece** (`c ≤ base` por canal).
- **La atmósfera sí puede aclarar y teñir**, es el único término que sube un canal.
- No existe `color × shade / 255`: el byte `+6` del vértice es un **índice de
  normal** (S-21 §5, S-22) y la tabla está en `.data` del ejecutable (`0x558800`,
  244 normales unitarias Q12). `tuxgex2_` usa **166 índices distintos**, máximo
  241, y **0 fuera de rango** (medido en esta sesión: `normals2.py`).
- Correlación con la normal geométrica de cada polígono (sonda `normaltest2.py`,
  331 polígonos con área no degenerada): `dot` media **0,239** con el winding tal
  cual, `|dot|` media **0,643** (139/331 por encima de 0,8, 71/331 por encima de
  0,95), reparto por octantes equilibrado. Es decir: **el índice es una dirección
  coherente**, aunque el winding del `.DFX` esté mezclado; por eso la
  implementación debe usar **la normal de la tabla, no la del triángulo**.

### 4.2 Parámetros: qué es recuperable sin traza y qué no

| Parámetro | Global | Escritor | ¿Disponible sin traza? |
|---|---|---|---|
| `L0,L1,L2` (Q12) | `0x646860…`, `0x646866…`, `0x64686C…` | `0x434D86/DA6/DC6` | **No** tal cual; sí su **origen**: luz del nivel **rotada por la matriz del objeto**, que el port ya construye (`gex_emit_matrix`) |
| Matriz de color 3×3 | `0x646880..0x646890` | `0x434DE2`, `FUN_0046056C` | **Sí**, del registro de luz del nivel (`imagen+0x18..0x30`) |
| Ambiente por canal | `0x646BC0`(B), `0x647568`(G), `0x64755C`(R) | `FUN_00460678` | **Sí**: `imagen+0x00 = e8 dd 00` → `B=(0xE8>>1)<<4=1856`, `G=(0xDD>>1)<<4=1760`, `R=0` (S-24 §5.2) |
| Atmósfera del actor | `0x6468A0`(B), `0x647574`(G), `0x647560`(R) | `FUN_0043DC3A` mientras dibuja el actor | **Sí**: `imagen+0x48 = 08 06 24` → `(R,G,B)=(36,6,8)` |
| Atmósfera por defecto | ídem | — | **Sí**: `imagen+0x40 = 14 14 5a` → `(90,20,20)` |
| `fade` (atmósfera/niebla) | `0x646854` | `0x46A1D0` | **No**: `0x647570 + 0x647564/z`, acotado; depende de la profundidad del fotograma |
| Estado real del fotograma 428 | — | — | **No**: exige traza (bloqueo de §9) |
| Respaldo sin registro de luz | — | `FUN_004338D7` / `0x434B96` | **Sí**: `L0=(2364,−2364,2364)`, `L1=L2=0`, matriz `(4095,2048,4095)` repetida |

El port **ya tiene** el generador de niebla y la atmósfera del nivel
(`scene_level.c`, `gex_emit_fog_generate` con `fog_rgb = (R,G,B) = (0x5A,0x14,0x14)`),
y **ya tiene** la matriz de objeto por fotograma. Es decir, la mayor parte de la
cadena de color es reutilizable; lo que falta es la **rama por vértice del actor**.

---

## 5. Defectos demostrados

### 5.1 D1 — El tinte de la camisa está mal escrito (defecto de material, un byte)

`actor_scene.c:69-73` documenta un tinte medido `(198,114,132)` (rosa) y declara
`GEX_ACTOR_HOST_TINT 0xFF636942u` con el comentario `(0x63,0x39,0x42) x2`. Los
bytes del literal, en cambio, son **`0x63 0x69 0x42`** → `min(2c,255)` =
`(198,210,132)`, un **verde-amarillo**. El valor pretendido era `0xFF633942`.

Medición sobre la captura (sin ambigüedad, es un color plano exacto):

| | Valor |
|---|---|
| Constante aplicada `0xFF636942` → tras `min(2c,255)` | **(198,210,132)** |
| Constante pretendida `0xFF633942` → tras `min(2c,255)` | **(198,114,132)** |
| Píxeles exactos `(198,210,132)` en la captura del port | 336, en la camisa |
| Camisa del original (componente rosa única, 2.857 px) | media **(213,125,143)**, mediana de luminancia 153 |

El canal G está **96 unidades por encima** del valor medido en el original; R y B
coinciden dentro de la modulación de textura y luz. Esto explica por sí solo que
la camisa salga verde claro en el port y rosa en el original. **Es un defecto de
una sola letra en una constante, no de iluminación ni de geometría**, y es el
único defecto de color que se puede cerrar sin traza.

### 5.2 D2 — No hay color por vértice: cada material es un color plano (defecto de iluminación)

Medición sobre las dos capturas, restringida a los materiales del actor:

| Material | Original (1024×768) | Port (960×540) |
|---|---|---|
| Piel naranja (hocico, manos, pies) | 18.279 px, **11.761 colores distintos**, sd de luminancia **21,9**, p10 69 / p50 92 / p90 126 | `(224,186,30)` exacto, 2.924 px, **sd = 0** |
| Camisa rosa | 2.857 px, **2.225 colores distintos**, sd **9,8**, p10 141 / p50 153 / p90 166 | un solo color exacto, 336 px, **sd = 0** |
| Verde (cresta, patas, cola) | 10.458 px, **4.391 colores distintos**, sd **27,4**, p10 47 / p50 102 / p90 125 | `(0,144,30)` exacto, 2.960 px, **sd = 0** |

El original tiene un **degradado continuo dentro de cada material** (la luz se
interpola entre vértices y cada polígono del mismo color recibe una dirección
distinta); el port tiene **un único valor por material**, exactamente
`min(2·base,255)`. La dispersión nula en el port es la firma de que el emisor no
consume normal ni luz: `flat_color[3] = {p->color, p->color, p->color}`.

### 5.3 D3 — El brillo no está modulado: el actor sale ~2× más luminoso y más saturado

Media de la piel en el original `(151,81,22)` frente a `(224,186,30)` del port.
Los factores por canal necesarios para reproducir esa media desde la base son:

```
i ≈ (151/224, 81/186, 22/30) = (0,67, 0,44, 0,73)
```

Los tres están en `[0,1]`, así que **la fórmula demostrada los alcanza sin salir
de su dominio** (luz que solo oscurece + mezcla a la atmósfera oscura `(36,6,8)`).
No hace falta ninguna «paleta aproximada»: el mismo dato que hoy se ve amarillo
saturado es el que el motor convierte en naranja. La diferencia de brillo entre
capturas (luminancia 179 vs 96, razón 0,54) es del mismo orden que el factor que
falta.

### 5.4 D4 — Escala 3/4 y pose de la escultura (defecto geométrico, documentado)

El port dibuja `tuxgex2_` con la **pose de la escultura `gex_____`** (40 registros
de 32 B) y **escala 3/4** sobre el ancla `(2850,175,22)` (S-19 §9.2 y tabla de
defectos). Consecuencias visibles en las capturas de esta sesión:

- el actor del port está **de frente** y el del original en **perfil de 3/4**;
- el actor del port mide **105×232 px** en 960×540 (bbox de sus colores planos,
  pies a y = 428) — con la normalización de S-19 equivale a 330 px de alto, donde
  la escala 1/1 daría 440 px.

**Límite honesto:** la captura original no tiene registrado el fotograma ni el
estado de la trayectoria en que se tomó, así que la diferencia de orientación
**no se puede atribuir** a la pose sin ese dato; lo que sí está demostrado es que
la escala aplicada es 3/4 (S-19) y que eso encoge al actor un 25 %.

### 5.5 D5 — Orden por profundidad sin z-buffer (defecto de orden, documentado)

El port ordena los triángulos del actor por `maxz>>2 + 4·layer` y no tiene
z-buffer por píxel (S-19 §3.5). En esta captura no se ve penetración clara, pero
sigue siendo una diferencia estructural frente al original y **no** se arregla
con iluminación: es un ítem aparte.

### 5.6 D6 — Tonos sin explicación demostrada (hipótesis, no defecto)

En el port aparecen grupos **azul `(0,104,154)`** (pecho, piernas) y **púrpura
`(78,0,136)`** (cabeza, cola) que en el original caen en zonas oscuras o verdes.
La luz **no puede** convertir azul en verde oscuro por sí sola; solo la matriz de
color (que puede atenuar canales de forma independiente) o la resolución
`payload → color base` podrían. Como no se ha medido ni `M` ni el estado del
fotograma, esto queda **abierto**: no se afirma defecto de material.

---

## 6. Auditoría por región (mapa de subpartes medido)

Mapa obtenido con `s27_regions.c` sobre la **misma** cámara (`pos=(2243,487,196)`)
y los mismos 428 pasos: 615 triángulos del anfitrión, 40 subpartes; colores
mostrados ya decodificados y divididos entre 2 (el valor final es `min(2c,255)`).

| Región | Subpartes | Tris | Materiales (payload / textura) | Port | Original |
|---|---|---|---|---|---|
| Cabeza y cresta | 20, 21, 13, 14, 15, 10, 11, 12 | 94 + 25 + 20 + 13 + 19 + 11 + 25 + 21 | verde 46 + amarillo 11 + azul 9 + púrpura 8 + rojo 5 + salmón 3 + **texturas 441/444/446** (12) | cresta verde plana, bandas amarilla/roja/azul en la cara | verde con sombra, hocico naranja con gradiente |
| Ojos | 16, 17, 18 | 19 | `0x300000AC` → `(172,0,0)` ×7+8+4 | dos puntos rojo oscuro | ojos oscuros con brillo |
| Cuello / corbata | 11, 12, 13, 14, 15 | 98 | amarillo, azul, púrpura, salmón, **319** y **463** | banda azul y crema | pajarita negra + camisa rosa |
| Chaqueta / mangas | 10, 11, 22, 27 | 61 | **textura 319** (32×32, casi negra: 768/1.024 px a `(0,0,0)`) | negro plano correcto | negro con matices |
| Camisa | 11 (y 10) | 5 | **463 / 465** (blancas: `(246,247,248)` / `(255,255,255)`) + tinte | `(198,210,132)` verde claro (**D1**) | rosa `(213,125,143)` con gradiente |
| Manos | 23, 24, 25, 26, 28, 29, 30, 31 | 85 | amarillo `(224,186,30)` + algo de 319 | amarillo plano | naranja con gradiente |
| Piernas y pies | 1–9 | 178 | verde 43 + amarillo 30 + 319 (31) | verde y amarillo planos | verde oscuro y naranja |
| Cola | 32–38 | 74 | verde, azul, púrpura, amarillo | verde/azul/púrpura planos | verde oscuro con sombra |

Reparto de polígonos por payload (medido en el mapa): verde `0x00480F` 46 en la
cabeza, amarillo `0x705D0F` dominante en hocico/manos/pies, azul `0x00344D` en
pecho/piernas/cola, púrpura `0x270044` en cabeza/cola, rojo `0x5F1B1B` en el
hocico, salmón `0x5D2F2F` en el cuello. La suma de las 40 subpartes es **615**
exactos (la clasificación anterior por `last_polygon` solo cubría 227).

**Lectura:** la geometría y el reparto de materiales son coherentes con el
original (cresta verde, chaqueta negra 319, camisa texturada 463/465, piel
amarilla base, pies y manos del mismo grupo). Los defectos visuales de cada
región se explican por **D1** (camisa) y **D2/D3** (falta de luz), no por
subpartes mal asignadas. Las excepciones azul/púrpura quedan en **D6**.

---

## 7. Qué partes del motor hay que reproducir (y en qué orden)

| # | Pieza | Dónde está hoy | Qué falta |
|---|---|---|---|
| 1 | **Acceso a la normal por vértice** | `actor.c` expone solo `xyz` | añadir el byte `+6` al contrato (o un `gex_actor_vertex_normal_index()`) |
| 2 | **Tabla estática `0x558800`** (244 normales Q12) | no existe en el port | volcarla desde el ejecutable (dato estático, no es código del juego ni asset) o derivarla de la tabla del `.DFX` si se confirma |
| 3 | **Color por vértice en el emisor** | `actor_scene.c:761`, color plano | calcular `c_c` por vértice con la fórmula de §4.1 y pasarlo a `gex_emit_project` |
| 4 | **Ambiente del nivel** | no usado por actores | `(R,G,B) = (0,1760,1856)` desde `imagen+0x00` |
| 5 | **Matriz de color** | no usada por actores | 9 `int16` de `imagen+0x18..0x30` (o el respaldo `(4095,2048,4095)`) |
| 6 | **Luces rotadas por objeto** | `gex_emit_matrix` ya existe | multiplicar la luz del nivel por la rotación del objeto (`0x434D86/DA6/DC6`) |
| 7 | **Atmósfera y `fade`** | `gex_emit_fog_generate` ya existe para el nivel | aplicar el mismo factor por vértice con `atm = (36,6,8)`; `fade` sale de la profundidad que el emisor ya calcula |
| 8 | **Tinte de los texturados** | `GEX_ACTOR_HOST_TINT` | corregir la constante a `0xFF633942` y no duplicar la compensación |
| 9 | **Escala y pose** | 3/4 + pose de `gex_____` | trazar la pose de `tuxgex2_` (sigue bloqueado, §9) |

Orden de corrección recomendado, por relación efecto/riesgo:

1. **D1** (una constante, efecto máximo y verificable al píxel);
2. **D2+D3** con las piezas 1–7, que ya tienen fórmula y parámetros estáticos;
3. **D4** (pose y escala) cuando se pueda trazar la pose del propio `tuxgex2_`;
4. **D5** (z-buffer) y **D6** (materiales azul/púrpura) al final, con traza.

---

## 8. Pruebas y línea base

- `port/build.ps1 test` ejecutado en esta sesión: **214.195 comprobaciones en 24
  bloques, 0 fallos**; `test_actor_scene` **1.313 comprobaciones, 0 fallos**
  (idéntico a S-26). Como no se ha tocado el código, la línea base es la misma
  que la publicada en `327dc449`.
- `git status --porcelain` antes del commit documental: vacío salvo este informe
  y los cinco documentos de estado (nada en `port/`).
- Verificación de que no se ha tocado ni código ni assets: `git diff --stat`
  limitado a `*.md`; `port/`, `assets/`, `.DFX` y `.VFX` sin cambios.
- MD5 del ejecutable original comprobado en S-19 (`692b1282…`) y no modificado.

---

## 9. Límites de la auditoría (bloqueos, no opiniones)

1. **No hay traza dinámica.** `rea execute-rizin-command` devuelve
   `ERR_REA_WINDOWS_NATIVE`; `rea debug-with-rizin` exige Linux; la máquina no
   tiene Hopper, Ghidra ni IDA (`rea doctor`). Por tanto **no se puede leer en
   ejecución** `L0..L2`, `M`, `amb`, `atm`, `0x646854` ni el estado del fotograma
   428. Todo lo que depende de esos valores queda como **hipótesis**.
2. **El `fade` por vértice no es un valor libre**: es
   `0x647570 + 0x647564/profundidad`, acotado, con escala y sesgo de
   `ctx[+4]+0x4C/+0x4E`. Sin traza no se conoce su valor en el fotograma.
3. **La captura original no documenta su fotograma.** La comparación de pose y
   de encuadre es indicativa; la de color por material es válida porque se hace
   sobre componentes conexas del propio actor.
4. **La captura original viene de Glide con dithering de 16 bits** (S-19): todas
   las medidas son **medias de región**, nunca píxeles sueltos. La excepción son
   los colores planos del port, que sí son exactos.
5. **El winding del `.DFX` está mezclado** (`dot` media 0,239 con la normal de
   área). No es un fallo del índice de normal —la tabla es una esfera de 244
   direcciones válidas— sino un límite del `.DFX` que hay que tener en cuenta si
   alguna vez se quiere derivar la normal del triángulo.

---

## 10. Qué mirar en las capturas (para la revisión del usuario)

1. `s27_side_full.png` — encuadre general: el port conserva composición y cámara;
   el actor es más pequeño y mucho más saturado.
2. `s27_actor_side.png` — el port está de frente, el original en perfil 3/4.
3. `s27_smoking_cmp.png` — la camisa verde claro del port frente a la rosa del
   original: **este es D1**, y debe pasar a rosa al corregir la constante.
4. `s27_head_cmp.png` — la piel amarilla plana del port frente al naranja con
   gradiente del original: **este es D2/D3**.
5. `s27_tail_cmp.png` y `s27_extremities_cmp.png` — ausencia de sombra en patas,
   pies, manos y cola.
6. `s27_regions_zoom.png` — el reparto de subpartes y materiales que sostiene la
   atribución de §6.
7. `s27_textures.png` — por qué la chaqueta es negra (319) y la camisa blanca
   (463/465) antes del tinte.

---

## 11. Publicación

- Commit **solo documental** en `dev/gex` (nunca `main`):
  este informe + `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`,
  `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`.
- `origin/main` permanece en `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
- Las capturas, la galería y el ZIP **no** se publican: son material local en
  `%TEMP%\s27\` (la captura original es material del juego).

---

## 12. Veredicto

- **Defectos demostrados:** D1 (tinte de la camisa, con píxel exacto), D2
  (ausencia de color por vértice, con dispersión 0 frente a 11.761 colores), D3
  (sin modulación de luz: ~2× de luminancia, factores necesarios dentro de
  `[0,1]`), D4 (escala 3/4; pose sin confirmar), D5 (orden sin z-buffer).
- **Hipótesis abiertas:** D6 (azul/púrpura), el valor real de `fade`/`atm` del
  fotograma 428 y la orientación exacta del actor en el original.
- **Corrección prioritaria:** D1 primero (una constante), después D2/D3 con las
  piezas 1–7 de §7, que ya tienen fórmula y parámetros estáticos.
- **La fidelidad visual del anfitrión no se declara aceptada.** Queda a la
  revisión del usuario sobre las capturas locales de §10.
