# S-28 — Corrección del tinte de la camisa del anfitrión `tuxgex2_` (D1)

**Sesión:** S-28 (2026-12-13)
**Tipo:** corrección de renderer acotada a D1 (color de material). No se toca
iluminación por vértice, normales, niebla, matrices, cámara, geometría, BSP,
cielo ni el orden de dibujo.
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `f9b49f5fb69b1bb9c89325d71476512d90f4ba00`
(S-27 publicada). `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.

---

## 1. Objetivo y criterio de cierre

Corregir el color de la camisa del anfitrión con smoking de MAP7, cuyo valor
erróneo se midió en S-27 (`(198,210,132)`, verde claro) frente al medido en la
referencia original (`(213,125,143)`, rosa). El alcance es **solo D1**: el byte
del tinte. D2/D3 (color por vértice, luz Q12, normales `0x558800`, `fade`) quedan
expresamente fuera.

Criterio de cierre: cambio de una constante, regresión que lo fije, capturas
reales antes/después/original con la misma cámara, demostración de que **solo**
cambia la camisa y confirmación de que el resto de materiales, partes y actores
son idénticos. La aceptación visual es del usuario (§8).

---

## 2. Causa exacta del error

La constante se transcribió con el **valor decimal del canal escrito como si
fuera hexadecimal**:

| Paso | Valor |
|---|---|
| Color medido en el original | `(198, 114, 132)` |
| Cada canal dividido entre 2 (porque `geometry.c` aplica `min(2c,255)`) | `99, 57, 66` |
| 99 en hexadecimal | `0x63` |
| 57 en hexadecimal | **`0x39`** |
| 66 en hexadecimal | `0x42` |
| Constante correcta | `0xFF633942` |
| Constante escrita en S-19 | `0xFF636942` |

El literal `0xFF636942` empaqueta los bytes `0x63, 0x69, 0x42`, es decir el canal
verde quedó en `0x69 = 105` en lugar de `0x39 = 57`. Tras la tabla de
`geometry.c`:

```
G   = min(2 * 0x69, 255) = min(210, 255) = 210   (erróneo)
G   = min(2 * 0x39, 255) = min(114, 255) = 114   (correcto)
```

El comentario de la constante ya decía `(0x63,0x39,0x42)`, así que el error fue
solo del literal: **un dígito** (`6` por `3`) en el tercer nibble.

---

## 3. Cambio aplicado

### 3.1 `port/src/scene/actor_scene.c`

```diff
-#define GEX_ACTOR_HOST_TINT 0xFF636942u /* (0x63,0x39,0x42) x2 = (198,114,132) */
+#define GEX_ACTOR_HOST_TINT 0xFF633942u /* (0x63,0x39,0x42) x2 = (198,114,132) */
```

Se amplía el comentario con la causa (S-28) para que no se vuelva a transcribir
mal. **No** cambia la función de decodificación del `payload` (`0xFF...` sigue
siendo `0xFF`), **no** se añade ninguna compensación y **no** se toca ningún otro
material.

### 3.2 Usos de la constante (comprobados)

| Uso | Actor | Efecto |
|---|---|---|
| `builder_add_model(..., GEX_ACTOR_HOST_TINT)` — `actor_scene.c:603` | anfitrión `tuxgex2_` | es el único que recibe tinte |
| `builder_add_model(..., GEX_ACTOR_NO_TINT)` — farolas `slim____` | 4 instancias | sin tinte |
| `builder_add_model(..., GEX_ACTOR_NO_TINT)` — antorchas `tork____` | 2 instancias | sin tinte |
| `builder_add_model(..., GEX_ACTOR_NO_TINT)` — OVNI `dork____` | 1 instancia | sin tinte |

El tinte se aplica además **solo a los polígonos texturados** del anfitrión
(`dst->color = tint` en la rama `textured`), nunca a los 506 planos.

### 3.3 `port/tests/test_actor_scene.c`

Nueva regresión `check_host_tint()` (S-28), 10 comprobaciones:

1. los **109** texturados del anfitrión emiten exactamente `0xFF633942` en los
   tres vértices y **0** emiten otra cosa;
2. tras `gex_geometry_build`, el pipeline produce `0xFFC67284` = `(198,114,132)`
   y el valor erróneo `0xFFC6D284` = `(198,210,132)` aparece **0** veces;
3. los texturados de los demás actores (634) siguen con el centinela
   `0xFFFFFFFF` y ninguno lleva el tinte;
4. en los 3079 triángulos de la escena (nivel incluido) **ningún** vértice fuera
   del bloque del anfitrión lleva el tinte.

---

## 4. Pruebas

| Comprobación | Antes (S-27) | Después (S-28) |
|---|---|---|
| `test_actor_scene` | 1313, 0 fallos | **1323, 0 fallos** |
| Suite `port/build.ps1 test` | 29 bloques, 216 126, 0 fallos | **29 bloques, 216 136, 0 fallos** |

Salida específica de la regresión nueva:

```
S-28 tinte: texturados=109 con_tinte=0xFF633942=109 otros=0
S-28 pipeline: vertices=0xFFC67284=178 vertices=0xFFC6D284=0
S-28 aislamiento: texturados_ajenos=634 con_tinte=0 sin_tinte=634
S-28 aislamiento global: triangulos_con_tinte_fuera=0 de 3079
```

(178 vértices y no 327 por la deduplicación de `gex_geometry_build`; el valor
erróneo no aparece en ninguno.)

---

## 5. Validación visual

### 5.1 Condiciones de captura (idénticas a S-24/S-26/S-27)

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path
  --camera-path-freeze 429 --menu --textures-final --frames 6
  --screenshot %TEMP%\s28\port428_fixed.ppm --screenshot-frame 2 --actor-frame 428
```

`camera path: frozen at sample 428, pos=(2243, 487, 196) euler=(-29, 0, 2842)`,
`capture: wrote … (960x540)`, `exit: clean, frame errors=0`.

**Referencia original:** el PNG de S-19 (`%TEMP%\s19_orig_02_win.png`) ya no
existía (limpieza de la carpeta temporal de Windows). Se recuperó la mitad
izquierda (1024×768) de `%TEMP%\s19_cmp_full1024.png`, la comparativa de S-19, y
se verificó que es **idéntica**: la componente rosa de la camisa mide exactamente
`n=2730`, `x[627..666]`, `y[320..402]`, media `(213,125,143)`, los mismos valores
que S-27 midió sobre el PNG perdido.

### 5.2 Diferencia píxel a píxel entre la captura anterior y la corregida

| Medición | Resultado |
|---|---|
| Píxeles que cambian en toda la imagen | **759** |
| De ellos, con R y B **intactos** | **759 / 759** |
| De ellos, con `G = G_antes × 114/210` (±1 por redondeo) | **759 / 759** |
| Caja de los cambios | `x[547..587] y[203..327]` (camisa y tira del pecho) |
| Píxeles exactos `(198,210,132)` antes → después | 336 → **0** |
| Píxeles exactos `(198,114,132)` antes → después | 0 → **336** |

Los **siete colores planos** del anfitrión conservan recuento **y** caja exactos
(no cambia ni un píxel de ellos):

| Color plano | Píxeles antes = después | Caja |
|---|---|---|
| `(224,186,30)` piel | 2924 | `x[516..620] y[210..428]` |
| `(0,144,30)` verde | 2960 | `x[529..606] y[197..417]` |
| `(0,104,154)` azul | 1631 | `x[553..601] y[204..376]` |
| `(190,54,54)` rojo | 549 | `x[543..594] y[218..231]` |
| `(78,0,136)` púrpura | 174 | `x[547..587] y[198..362]` |
| `(172,0,0)` rojo oscuro (ojos) | 22 | `x[565..570] y[226..231]` |
| `(186,94,94)` salmón | 73 | `x[543..593] y[226..231]` |

Es decir: cabeza, ojos, hocico, manos, piernas, pies, cola, chaqueta, farolas,
antorchas y OVNI son **byte a byte** iguales; lo único que cambia es la camisa.

### 5.3 Color resultante frente al original

| Muestra | Color | Luminancia | G/B | R/G |
|---|---|---|---|---|
| Port antes (S-27) | `(198,210,132)` | 197,5 | 1,591 | 0,943 |
| Port después (S-28) | `(198,114,132)` | **141,2** | **0,864** | **1,737** |
| Original (camisa) | `(213,125,143)` | 153,4 | 0,874 | 1,704 |
| Error de tono antes | — | +29 % | +82 % | −45 % |
| Error de tono después | — | −8 % | **−1,2 %** | **+1,9 %** |

La corrección arregla el **tono** (los cocientes entre canales quedan a menos del
2 % del original) y reduce el error de luminancia del +29 % al −8 %. El 8 %
restante es exactamente lo que aporta el término de luz/atmósfera que todavía no
se reproduce (D2/D3), no un defecto del tinte.

### 5.4 Lectura de las comparativas

- `s28_smoking_zoom.png` (antes | después | original): la camisa pasa de verde
  claro a rosa; el smoking negro y la tira central siguen en su sitio.
- `s28_diff_zoom.png` / `s28_diff_marked.png`: los 759 px que cambian se marcan
  en rojo y **solo** cubren la camisa y la tira del pecho.
- `s28_actor_cmp.png` y `s28_side_full.png`: el anfitrión corregido frente al
  original en el mismo encuadre.

---

## 6. Limitaciones que siguen pendientes (no las aborda S-28)

1. **D2/D3 — color por vértice.** El emisor sigue repitiendo un color plano en
   los tres vértices; el original interpola luz (la piel del original tiene
   11 761 colores distintos y el port uno solo, S-27). Por eso la camisa queda un
   8 % más oscura que la media original y sin gradiente.
2. **D4 — escala 3/4 y pose de la escultura** (S-19): el actor es un 25 % más
   pequeño y mira de frente.
3. **D5 — orden por profundidad sin z-buffer de actores** (S-19 §3.5).
4. **D6 — grupos azul/púrpura** sin explicación demostrada; exige traza.
5. **Pajarita.** En la captura del port la tira central del pecho (texturas
   463/465) se tiñe entera; en el original el cuello lleva una pajarita negra.
   Es una diferencia de reparto textura/geometría que **no** causa D1 y que no se
   toca aquí; queda anotada como observación para una sesión de materiales.
6. La referencia original de S-19 ya no está en `%TEMP%`; la copia recuperada se
   guarda en `%TEMP%\s28\orig_ref.png` y va en el ZIP local.

---

## 7. Próximo paso recomendado para D2/D3

Con D1 aislado y medido, D2/D3 puede atacarse sin interferencias:

1. exponer el byte `+6` del vértice (índice de normal) en el contrato de
   `port/src/asset/actor.c`;
2. incorporar la tabla estática `0x558800` (244 normales unitarias Q12);
3. conectar en `emit_mesh` la fórmula Q12 de S-22 §4.1 con los parámetros
   estáticos ya derivados (ambiente `(R,G,B)=(0,1760,1856)`, matriz de color de
   `imagen+0x18..0x30`, atmósfera del actor `(36,6,8)`), reutilizando la matriz
   de objeto y el generador de niebla que ya existen;
4. dejar el `fade` real (`0x646854`) para cuando haya traza dinámica.

Se recomienda **una sola sesión** para ese bloque y volver a medir la camisa con
la misma captura: el color plano debe bajar del `(198,114,132)` actual al rango
`(213,125,143)` medido, con gradiente.

---

## 8. Estado de aceptación

D1 queda **técnicamente cerrado**: el color de la camisa coincide en tono con el
original (Δ < 2 % en los cocientes de canal) y el cambio está aislado y cubierto
por pruebas. **La fidelidad visual del anfitrión no se declara aceptada**: queda
a la revisión del usuario sobre las capturas locales (`%TEMP%\s28\`), y D2/D3 no
se inician hasta esa revisión.

## 9. Publicación

- Código (`actor_scene.c`, `test_actor_scene.c`) y documentación publicados en
  `dev/gex`; `main` sin tocar.
- Documentos sincronizados: `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`,
  `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`,
  `README.md`, `README_ES.md` y `docs/PROJECT_STATUS.svg`. En el README se
  añade una cláusula con el cambio visible (la camisa ya sale rosa) y en el SVG
  se actualiza el bloque «latest technical milestone» y la fecha, sin tocar
  ningún porcentaje (10 % = 1/10 hitos).
- Evidencias locales (no publicadas, contienen material del juego):
  `%TEMP%\s28\` — `gallery.html`, `s28_evidence.zip`, capturas y mediciones.
