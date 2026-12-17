# S-32 - Anfitrión `tuxgex2_` de MAP7: causas reales de las diferencias de pose, iluminación y materiales (auditoría, solo investigación)

**Fecha:** 2026-12-17
**Rama:** `dev/gex` (base S-31: `0a2396570485379371a024ca1f2610c25eae26c6`)
**Naturaleza:** investigación y diagnóstico **sin cambios en el renderer**.
**Evidencias locales:** `%TEMP%\s32\` (galería `galeria_s32.html`, ZIP `%TEMP%\s32_evidencias.zip`, capturas, comparativas y scripts). No se publican en el repositorio.

---

## 0. Veredicto y resumen

La auditoría separa tres problemas que S-19 a S-31 tenían mezclados:

1. **Pose y tamaño (Investigación A) — causa demostrada.** El port dibuja el anfitrión con una **pose estática** (el array `actor_pose_gex.h`) y **no reproduce la animación** del original. Esa pose estática coincide exactamente (40/40 registros) con los fotogramas **410 y 443** del original, no con el 428 ni con la pose de la referencia `orig_ref.png`. La referencia original `orig_ref.png` corresponde al segmento **1440–1468**, con mejor ajuste en el fotograma **1458**. Además la **escala 3/4** de `actor_scene.c:454-455` no está justificada: con la misma cámara y comparación homogénea, el original mide ~200×420–433 px y el port a escala 1,0 proyecta ~209×449 px (+4/+6 %), mientras que con 3/4 mide ~153×329 px (−24 %). La matriz raíz es constante en las 2 841 poses capturadas; la animación es **por subpartes** (40 registros de 32 B). La hipótesis de una matriz traspuesta queda descartada.

2. **Iluminación (Investigación B) — la ruta de S-31 es correcta; la luz no es la causa de la diferencia de brillo.** En todos los fotogramas muestreados del anfitrión (241…3846, salvo las excepciones puntuales 239 y 240) la luz es constante: `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, ambiente `(80,80,80)`, atmósfera `(8,6,36)`, `fade=0`. La fórmula Q12 de S-30/S-31 reproduce los colores planos del original y, aplicada con la base real y la tabla `min(2c,255)`, también los texturados (sección 3.5).

3. **Materiales y color de los texturados (Investigación C) — causa demostrada: dos errores independientes que se compensaban en parte.**
   - El original usa como base de **todos** los polígonos texturados del anfitrión el gris neutro real `[UV+0xC] = 0x808080`; el port usa el **tinte S-28** `(198,114,132)` (`GEX_ACTOR_HOST_TINT = 0xFF633942` deshecho ×2 en `actor_scene.c:85,138-145,544-550`).
   - El original aplica a los polígonos texturados la tabla de brillo `min(2c,255)` (`0x555158`) sobre el resultado del sombreado Q12; el port la **salta** con `GEX_EMIT_F_VERTEX_LIT` (`actor_scene.c:899`, `geometry.c:113-121`).
   - Con base `0x808080` el resultado Q12 por canal es como máximo 128; la tabla lo lleva a 0…255. La camisa original brilla a ~193–240 en R porque **la tabla ×2 existe**; sin ella, con base real no hay ningún píxel que pase de R=128. El tinte S-28 subía la base a 198 para compensar a medias la falta del ×2, pero dejaba la camisa oscura y con tono equivocado.
   - **Prueba controlada (sección 3.5):** reconstrucción offline del modelo real con pose 1458, luz capturada en ejecución y texturas reales. Con `base real + tabla` la camisa brillante sale `(191,8 113,5 143,5)` frente al original `(193,2 113,5 140,0)` (error L1 de medias 11,6 sobre la región completa y casi nulo en el subconjunto brillante); con `tinte S-28 sin tabla` (ruta visible actual del port) sale `(152,0 51,2 72,5)`, que es exactamente lo que mide la captura DX11 real del port `(148,9 50,6 73,5)`; con `base real sin tabla` sale `(84,6 45,2 27,3)`; con `tinte + tabla` se pasa de rojo `(234,5 102,6 144,1)`. Solo `base real + tabla` coincide con el original.
   - Los planos (piel, hocico, manos, pies) **ya son correctos** en el port: usan el payload crudo `0x00BBGGRR` como base Q12 sin tabla, y coinciden con el original en las capturas (naranja 92,4 vs 88,9; verde 8,5 vs 11,6). La tabla ×2 no debe aplicarse a los planos del anfitrión.
   - El traje es negro en todas las variantes porque la textura T319 es casi negra (mediana `(0,0,0)`, máximo `(17,0,0)`): su negro no depende del sombreado. La pajarita y el cuello son la banda negra de las texturas blancas T463/T465; no hay material aparte.

**Lo que queda sin explicar a nivel de instrucción:** el lugar exacto donde el original introduce el ×2 en los texturados (la tabla `0x555158` al construir el vértice, la rutina `0x46AA14`, el epílogo `0x46B6B1` o la combinación de textura). El comportamiento efectivo está demostrado por reconstrucción y medición; la instrucción concreta requiere una traza corta (sección 5, P4). Los residuos de medias de pocas unidades por canal se atribuyen a alineación/pose/bordes y no se cuantifican por píxel.

**No se declara resuelta ninguna corrección visual.** S-32 no modifica código; propone correcciones priorizadas en la sección 5 para revisión y confirmación del usuario.

---

## 1. Alcance, método y fuentes

- **Sin cambios en el renderer, cámara, BSP, cielo, menú ni otros actores**; no se tocan `slim____`, `tork____` ni `dork____`. No se cambia el tinte S-28 en el código: se demuestra el error independiente (base y tabla) y se propone.
- **Fuentes primarias:** `C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE` (original PC), `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` y `MAP7.VFX`, y el port en `port/src/`.
- **Fuentes documentales:** S-18, S-19, S-21, S-22, S-23, S-25, S-26, S-27, S-28, S-29, S-30 y S-31. Se corrigen las afirmaciones que la nueva evidencia desmiente (sección 4.2).
- **Trazas:** `s32_probe13.log` (breakpoints de hardware con `tracer.exe` sobre el original: `hw:43e1ba,471552` y `hw:46acd0`, claves `1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D`), 3 463 impactos del anfitrión en fotogramas 239…3846, 2 841 poses capturadas (239…3224) en `%TEMP%\s32_poses_p12.pkl`, 245 poses distintas. El presupuesto `dumplimit:16000` agotó ABS/RAW en 239…242, suficiente para el estado de luz/objeto.
- **Reconstrucción offline:** scripts `%TEMP%\s32_parse_p12.py`, `s32_match_orig.py`, `s32_shade.py`, `s32_diag_render.py`, `s32_variants.py`, `s32_cmp.py`, `s32_parts.py`, `s32_masks.py`, `s32_visual.py`; utilidades PNG en `%TEMP%\s26\pngutil.py`. La reconstrucción usa el modelo real (334 vértices, 615 polígonos, 40 subpartes), las normales reales (`actor_light_gex.h`, 244 entradas de `0x558800`), la luz real capturada, y las texturas reales extraídas de `MAP7.VFX` (`%TEMP%\s27\tex_*.png`). Es una rasterización analítica, no una captura del original ni una imagen generada.
- **Capturas reales del port DX11:** `gexloop.exe` 960×540, 6 presents, screenshot en el fotograma 2, cámara congelada en la muestra 428 (`pos=(2243,487,196) euler=(-29,0,2842)`), normalizadas al encuadre 1024×768 del original (escena útil x=120..840).

---

## 2. Investigación A: transformación, pose, animación y escala

### 2.1 Qué hace el port

- `actor_scene.c:437-439` aplica cada registro de subparte como `world[k] = sar12(Σ m[k*3+j]·local[j]) + p[k]`, con la matriz por filas. Coincide exactamente con la aritmética del original en `0x4698b0` (`out0 = (m0*x+m1*y+m2*z)>>12`, `out1 = (m3..m5)`, `out2 = (m6..m8)` leyendo `0x646be0..0x646bf0`). **La hipótesis de matriz traspuesta queda descartada.**
- `actor_scene.c:454-455` escala el resultado ×3/4 respecto de `kAnchor = (2850,175,22)`.
- `gex_actor_scene_create` carga siempre la pose estática `actor_pose_gex_host_pose` (`actor_pose_gex.h`, 40 registros); no hay reproductor de animación ni selección de fotograma.
- `--actor-frame` no anima: la captura con `--actor-frame 1458` es **idéntica píxel a píxel** (0 píxeles distintos) a la del 428; la variante 429 solo cambia las llamas (1 287 píxeles, ninguno del anfitrión).

### 2.2 Qué hace el original

- **Objeto y dibujo:** el anfitrión es el objeto estático `a0 = 0x006466C0` (una sola referencia en datos, `0x5555DC`), dibujado por `0x471552` con un array de 40 registros de 32 B en `[a0+0x2c]`; posición base `(2850,175,22)`. En la traza, `+0x2c` (puntero a la pose), `+0x30`, `+0x5E` y `+0xA0` (luz adjunta) cambian o se refrescan por fotograma: **el reproductor actualiza la pose en cada fotograma**. El anfitrión no está en la tabla de objetos de 151 registros; `tuxgex2_` está en la tabla de clases (`imagen+0x9E20`), modelo `0xCD0CC`, 334 vértices, 615 polígonos, 40 subpartes, radio 298. No hay cadena `gex_____` en `MAP7.DFX`; la atribución de S-19 a esa escultura queda corregida (S-32).
- **Matriz raíz constante:** en las 2 841 poses muestreadas (239…3224) la matriz raíz es siempre `m=(-2559,3197,-3197,-2559,0,0,4096)`, `p=(2850,175,22)`. La animación se hace **por subpartes**.
- **Bucle idle:** periodo **33 fotogramas** con **32 poses distintas**; una pose se repite dos fotogramas seguidos (424 == 425). Comprobado `pose[f] == pose[f+33]` en 410…415, 410 == 443, 445 == 412.
- **Pose estática del port:** `%TEMP%\s32_poses_p12.pkl[410]` y `[443]` coinciden 40/40 registros con `actor_pose_gex.h`. El fotograma 428 es **otra** pose del ciclo (solo 1 registro coincide): el rótulo de S-18 «pose del anfitrión en el fotograma 428» es incorrecto de fase.
- **Repertorio observado (239…3224):** 245 poses distintas; 16 segmentos no-idle distintos, entre ellos:
  - T-pose de 52 fotogramas en 459…510 y 1597…1648;
  - segmento de 117 fotogramas en 837…953;
  - segmento de 29 fotogramas en **1440…1468**, idéntico a 2927…2955 (es el que contiene la pose de `orig_ref.png`);
  - otros segmentos de 29 fotogramas en 709..737, 1535..1563, 2209..2237, 2500..2528, 2562..2590, 2624..2652, 2686..2714, 3055..3083, 3117..3145, y el resto hasta 3224 (la traza BP llega a 3846; la captura de poses se agotó en 3224).
- **Pose de `orig_ref.png`:** comparación geométrica de la silueta/máscara de la referencia original contra las 245 poses distintas. Mejores ajustes: **1458** (error 118,2), 1457 (121,1), 1459 (121,5), 1456 (123,8), 1455 (124,5), 1454 (125,1), 1460 (125,4). El overlay con la pose 1458 alinea la silueta y los materiales del original (figuras `s32_cmp_full_same_scale.png`, `s32_parts_grid.png`).

### 2.3 Escala y encuadre

Medición homogénea a 1024×768 (caja de todos los píxeles del anfitrión; el original con pose 1458):

| Elemento | Caja (px) | Alto relativo |
|---|---|---:|
| Original (`orig_ref.png`, pose 1458) | ~200–251 × 420–433 (incluye brazo extendido en la máscara) | referencia |
| Port real captura 428 (3/4) | 153 × 329 | −24 % |
| Reconstrucción pose 410/1458 a escala 1,0 | 209 × 449 | +4/+6 % |

La cámara congelada del port en la muestra 428 coincide con el encuadre de `orig_ref.png`: la reconstrucción con pose 1458 y la cámara del port alinea con el original (centro X ~640, pies y ~610–614). Por tanto la diferencia de tamaño es de **escala del actor**, no de cámara.

La escala 3/4 de S-19 nace de comparar una pose/tamaño no homogéneos (148×333 frente a 206×450); con la referencia real de la misma cámara, **la escala 1,0 es la correcta** (el +4/+6 % residual es compatible con la diferencia de pose entre 410 y 1458 y con el contorno de la silueta).

### 2.4 Consecuencia

El port **no puede reproducir** la pose de `orig_ref.png` (ni el bucle idle real, ni los segmentos no-idle) sin implementar la reproducción de la animación por subpartes del anfitrión. Eso es D4 y queda fuera de S-32. La escala 3/4 sí es corregible de forma aislada (sección 5, P2).

---

## 3. Investigación B/C: materiales, texturas, color y luz

### 3.1 Subpartes, polígonos y materiales (`s32_subparts2.py`)

El modelo tiene **615 polígonos: 506 planos + 109 texturados** (flags `0x05FF` y `0x07FF`); 334/334 vértices con subparte; subpartes 0 y 39 vacías.

| Textura | Pol. | Subpartes | Material | Base `[UV+0xC]` |
|---|---:|---|---|---|
| T319 | 92 | 1 (29), 6 (2), 10 (10), 11 (12), 22 (14), 23 (5), 27 (16), 28 (4) | Traje, solapas, mangas | `0x808080` |
| T463 / T465 | 5 | pol. 20, 21, 337 en 10/11 (z 169..220); pol. 613, 614 en 1 (z 139..169) | Camisa, cuello y pajarita (banda negra de la textura) | `0x808080` |
| T441 / T444 / T446 | 12 | solo 20 (cabeza) | Ojos / texturas de cabeza | `0x808080` |
| Planos | 506 | 1…39 | Piel, hocico, manos, pies, cola | payload `0x00BBGGRR` |

Reparto por subpartes: 1–9 piernas/pies/cola baja y torso bajo (z 21..176); 10–11 torso/camisa (z 139..263); 12–21 cabeza/cuello/cresta (z 215..301); 22–31 brazos/mangas (z 80..216); 32–38 cola (x 2828..2996, z 48..140).

**Pajarita y cuello:** no son un polígono ni un material aparte. La pajarita es la banda negra superior de T463 (256×256, mediana `(246,247,248)`, banda negra en la parte alta) y el cuello/pecho la V blanca sobre negro de T465 (256×256, mediana `(255,255,255)`). Por eso la pajarita y la camisa heredan exactamente el mismo comportamiento de color (base neutra + tabla + modulación por vértice). El aspecto negro de la pajarita se debe a la textura, no al sombreado.

**Texturas VFX** (`%TEMP%\s27\`): T319 = 96×96, mediana `(0,0,0)`, máximo `(17,0,0)` (traje casi negro); T463 y T465 blancas; T441/T444/T446 de ojos/cabeza.

### 3.2 Luz adjunta, ambiente, atmósfera y `fade` (probe13)

- Fotogramas **241…3846** (todos los impactos del anfitrión): `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, `amb=(80,80,80)`, `atm=(8,6,36)`, `fade=0`, `L2=(1991,3339,1281)`, `M3=(3148,1349,2586)`.
- Fotograma **239**: rama sin luz adjunta (valores del registro: `L2`/`M3` sin sustituir). Fotograma **240**: `fade=17`. Desde 241 el estado es constante.
- La luz adjunta del objeto (`+0xA0`) se refresca cada fotograma pero el valor muestreado es constante en la ventana. **La luz no cambia entre fotogramas y no explica la diferencia de brillo o de tono.**
- `actor_light.c` implementa la fórmula Q12 de S-30: `d_k=max(0,sar12(L_k·n))`, `i_c=min(0x1000, amb_c+sar12(Σ M[c][k]·d_k))`, `lit=sar12(base·i_c)`, `out=lit+sar12((atm-lit)·fade)`. Es la fórmula correcta (reproduce los planos del original al 100 % en S-30 y en la reconstrucción de S-32).

### 3.3 Ruta de color visible del port

- **Planos del anfitrión:** `actor_host_flat_base` toma el payload crudo `0x00BBGGRR` (`actor_scene.c:120-127`), `gex_actor_light_shade(..., p->base, rgb)` calcula Q12 (`actor_scene.c:868`) y `emit_mesh` marca `GEX_EMIT_F_VERTEX_LIT` (`actor_scene.c:899`) para que `geometry.c:113-121` copie el color final sin la tabla `min(2c,255)`. **Resultado correcto** (coincide con el original).
- **Texturados del anfitrión:** `actor_scene.c:539-550` lee y valida la base real `[UV+0xC]` con `gex_actor_read_uv_base` pero **la descarta** (`(void)real_base`) y usa `actor_host_tint_base(GEX_ACTOR_HOST_TINT)` = `(198,114,132)`; el mismo `GEX_EMIT_F_VERTEX_LIT` de `actor_scene.c:899` hace que **no se aplique** `min(2c,255)`. El shader DX11 (`d3d11_pipeline.c:96-131,148-182`) modula textura × color por vértice, comportamiento correcto del original.
- **Nivel y otros actores:** siguen la rama `else` de `geometry.c:120` con `color_to_vertex` → `min(2c,255)` (tabla `0x555158` de S-21, aplicada tras la niebla en `0x426d41..` y copiada a Glide en `0x467d85..0x467dbf`, `grDrawTriangle` en `0x467e5b`). No se tocan.

### 3.4 El problema de brillo, en números

Con base `0x808080` y sin tabla, el máximo teórico por canal es 128 (`128·4096>>12`). La camisa original tiene mediana de luminancia ~142 y píxeles de hasta R=219–240; la máscara «rosa» de `orig_ref.png` da de media `(115,1 62,2 46,3)` y el subconjunto brillante (R≥120) `(193,2 113,5 140,0)`. Con la tabla `min(2c,255)` el máximo pasa a 255 y, tras modular con la textura blanca (T463/T465, 246–255), la camisa puede alcanzar exactamente esos valores. El cálculo offline con `base real + tabla` da `(119,9 65,4 49,9)` en la región completa y `(191,8 113,5 143,5)` en el subconjunto brillante (633 píxeles frente a 569 del original; la diferencia de recuento es de alineación/pose).

Con el tinte S-28 sin tabla (ruta actual), la base 198 eleva el techo a 198 y el resultado en pantalla es `(148,9 50,6 73,5)` (calculado `(152,0 51,2 72,5)`): más oscuro y mucho menos verde/azul que el original. Ese es el «port más oscuro» que S-31 dejó abierto.

### 3.5 Prueba controlada: base × tabla `min(2c,255)`

Rasterización offline del modelo real (pose 1458, cámara del port, luz capturada, texturas reales), variando solo la base de los polígonos texturados y la aplicación de la tabla. Medias RGB sobre los píxeles interiores de la máscara de `orig_ref.png` (`e` = error L1 de medias):

| Región | n | Original | base 128 + tabla | base 128 sin tabla | tinte (198,114,132) sin tabla (port) | tinte + tabla |
|---|---:|---|---|---|---|---|
| Camisa (máscara rosa) | 2892 | (115,1 62,2 46,3) | **e=11,6** | e=66,5 | e=48,7 | e=21,9 |
| Camisa brillante (R≥120) | 569 | (193,2 113,5 140,0) | **(191,8 113,5 143,5)**, 633 px | 0 px | (152,0 51,2 72,5), 745 px | (234,5 102,6 144,1), 770 px |
| Traje (máscara, incluye fondo) | 6999 | (75,6 44,3 49,6) | **e=14,5** | e=89,4 | e=72,6 | e=15,4 |
| Texturas de cabeza/ojos | 1186 | (81,3 52,7 73,0) | **e=15,1** | e=85,4 | e=66,4 | e=31,5 |
| Texturas de cabeza, lum>40 | 1026 | (93,0 60,2 83,1) | **(101,8 70,2 81,9)** | (60,4 44,8 45,6) | (84,6 41,0 46,0) | (128,0 63,9 83,4) |

- **Captura real DX11 del port** (máscara de la camisa del port, 715 píxeles brillantes): `(148,9 50,6 73,5)`, compatible con `tinte sin tabla` (`(152,0 51,2 72,5)`) y muy lejos de `base real + tabla` (`(191,8 113,5 143,5)`). La reconstrucción reproduce lo que se ve en pantalla en ambos casos, lo que valida el método.
- **Planos:** idénticos en las cuatro variantes (no dependen de la base texturada ni de la tabla). Coinciden con el original en el port actual (naranja 92,4 vs 88,9; verde 8,5 vs 11,6).
- **Traje:** casi negro en todas las variantes por T319 (mediana `(0,0,0)`); las diferencias de la máscara del traje están dominadas por el fondo y por la textura, no por el sombreado.
- **Conclusión:** la ley efectiva del original para los texturados del anfitrión es `color de vértice = T(Q12(base 0x808080))` con `T(c) = min(2c,255)`, seguido de modulación por la textura. Equivale a usar base 255 sin tabla salvo ±1 por truncamiento. Los planos usan `Q12(payload crudo)` **sin** `T`.

### 3.6 Mecanismo exacto del ×2: demostrado y pendiente

- Está demostrado que la rama no-iluminada del port (`geometry.c:92-121`, tabla `0x555158`) duplica el byte final y que S-31 la salta para **todos** los polígonos del anfitrión.
- Está demostrado empíricamente que los **planos** del anfitrión no deben duplicarse (S-30 y la reconstrucción de S-32 coinciden sin tabla) y que los **texturados** sí (esta sección).
- **No está localizada la instrucción** donde el original introduce el ×2 para los texturados del actor: podría ser la propia tabla `0x555158` al construir el vértice (como ya hace `geometry.c` para el nivel y como sugiere el comentario de `geometry.c:76-90`), una duplicación dentro de `0x46AA14`/`0x46ACD0` (p. ej. base `0x80` interpretada como neutro en escala 0..127), o un factor de la combinación de textura en Glide/nGlide. La literatura del port (`d3d11_pipeline.c`) documenta la modulación como la del original; no hay evidencia de que el shader DX11 esté mal.
- **Traza propuesta (P4):** breakpoint en `0x467d85..0x467dbf` (escritura de los tres flotantes de color del vértice Glide) o en `0x46b6b1` (epílogo de `0x46ACD0`), capturando un polígono de camisa (pol. 20, 21, 337, 613 o 614) en el segmento 1440..1468. Si el byte/flotante vale ~95–120 antes de la tabla y ~190–240 en el vértice Glide, el ×2 es la tabla; si ya vale ~190–240 en el epílogo, el ×2 nace en la rutina de sombreado/material.

---

## 4. Causas demostradas, hipótesis descartadas y diferencias sin explicar

### 4.1 Causas demostradas

1. **Pose estática equivocada y sin animación.** `actor_pose_gex.h` = original 410/443 (40/40); el original anima por subpartes (idle 33 fotogramas/32 poses, 245 poses distintas en 239..3224, 16 segmentos no-idle); `orig_ref.png` = segmento 1440–1468, mejor ajuste 1458; `--actor-frame 1458` no cambia la captura (0 píxeles).
2. **Escala 3/4 no justificada.** `actor_scene.c:454-455`; referencia homogénea: original ~433 px de alto, port 3/4 329 px (−24 %), port escala 1,0 449 px (+4/+6 %).
3. **Base texturada incorrecta.** El original usa `[UV+0xC] = 0x808080` en los 109 texturados; el port usa el tinte S-28 `(198,114,132)` en los texturados del anfitrión (`actor_scene.c:85,138-145,539-550`).
4. **Tabla `min(2c,255)` saltada en los texturados.** `GEX_EMIT_F_VERTEX_LIT` (`actor_scene.c:899`, `geometry.c:113-121`) es correcto para planos y **falso para texturados**; el original aplica el ×2 a los texturados. La camisa original no puede alcanzar R≈193–240 sin él.
5. **El tinte S-28 era una compensación parcial** de 3+4. No es un error de la constante (S-28 corrigió bien la errata de S-27), sino que la base entera sobra cuando se usa la base real con la tabla.
6. **La luz no es la causa.** Estado constante en 241..3846 (excepciones 239 y 240), fórmula Q12 correcta; los planos ya coinciden y los texturados coinciden con base real + tabla.

### 4.2 Hipótesis descartadas y rectificaciones

- **Bug de transpuesta de la matriz de subparte:** descartado; `actor_scene.c:437-439` y `0x4698b0` coinciden.
- **Escala 3/4 real del original:** descartada por comparación homogénea y por la cámara común.
- **Cambios de luz entre fotogramas o `fade` distinto de 0 en la captura:** descartados (solo 239 sin luz adjunta y 240 con `fade=17`).
- **Fórmula Q12 incorrecta o shader de modulación incorrecto:** descartados (S-30 y reconstrucción de S-32).
- **«El original no aplica la tabla `min(2c,255)` al actor» (generalización de S-29/S-31):** es cierta para los **planos** (payload crudo), falsa para los **texturados**.
- **«Con base `0x808080` la camisa no puede brillar»:** resuelto con la tabla ×2 (máximo 255).
- **Pajarita o cuello con material/polígono propio:** descartado; son la banda/V negra de T463/T465.
- **Payload plano mal ordenado o mal escalado:** descartado (S-25/S-26; los planos coinciden con el original).
- **Rótulos históricos corregidos:** S-18 llamó «pose del fotograma 428» a la que es de 410/443; S-19 atribuyó la pose a `gex_____` (no existe tal cadena en `MAP7.DFX`) y dedujo 3/4 de una comparación no homogénea; S-27/S-28 midieron el tono de la camisa sobre una referencia de pose distinta (1458) creyendo comparar la misma pose.

### 4.3 Diferencias sin explicar (honestas)

- **Ubicación exacta del ×2 en los texturados del actor** (sección 3.6): ley efectiva demostrada; instrucción pendiente de traza.
- **Residuos de medias** de ~4–11 unidades por canal en camisa/ cabeza entre original y reconstrucción: compatibles con alineación de pose (1458 no es exactamente la pose de la captura original), bordes y filtrado; no se ha hecho una comparación píxel a píxel ni cuantificado por región fina.
- **Reparto temporal de clips** (qué clip se reproduce cuándo y con qué disparadores): observados los segmentos en 239..3224; la traza BP llega a 3846, pero la captura de poses se detuvo en 3224. No se reconstruyó la línea de tiempo completa ni los disparadores.
- **Cámara del original en la captura de `orig_ref.png`:** el encuadre coincide con la cámara del port congelada en la muestra 428 (la reconstrucción con pose 1458 alinea), pero no se trazó el valor de la cámara original en el fotograma 1458; se asume equivalencia por alineación.
- **Diferencia de tono percibida en el traje** entre capturas (máscara del traje incluye fondo y la textura T319 es casi negra): no se ha aislado el traje puro; su negro es independiente del sombreado.

---

## 5. Propuesta de corrección priorizada (no implementada; requiere revisión y confirmación del usuario)

> Ninguna corrección se declara resuelta ni se implementa en S-32. Las propuestas respetan el principio de no introducir multiplicadores, ganancias ni compensaciones arbitrarias: usan la base real del modelo y la tabla del original ya presentes en el código.

**P1 — Color de los texturados del anfitrión (mayor impacto visual, cambio pequeño y reversible).**
- Usar la base real `[UV+0xC]` (`gex_actor_read_uv_base`, ya leída en `actor_scene.c:544`) como `p->base` de los polígonos texturados del anfitrión, y aplicar la tabla `min(2c,255)` al resultado Q12 **solo en los texturados**.
- Implementación mínima posible (a decidir en la fase de código): en `actor_scene.c:899`, marcar `GEX_EMIT_F_VERTEX_LIT` solo si el polígono es plano (`!p->textured`); así `geometry.c:120` aplica `color_to_vertex` (la tabla `0x555158`) a los texturados, exactamente como en el nivel. Alternativa equivalente: duplicar con saturación el RGB sombreado de los texturados dentro de `emit_mesh`. Mantener el bypass para los planos (ya validado).
- Retirar el uso visible de `GEX_ACTOR_HOST_TINT`/`actor_host_tint_base` en los texturados (la constante puede conservarse documentada como histórica; no se toca D1 de otros actores). La justificación es independiente: la base real + tabla reproduce el original; el tinte + tabla se pasa de rojo y el tinte sin tabla es demasiado oscuro.
- Efecto esperado (reconstrucción): camisa brillante `(191,8 113,5 143,5)` frente a `(193,2 113,5 140,0)`; camisa completa e=11,6 frente a e=48,7 actual; cabeza/ojos e=15,1 frente a e=66,4; planos sin cambio; traje sin cambio apreciable.
- Pruebas a añadir: comprobaciones unitarias de que los texturados del anfitrión usan `real_base` y la tabla, de que los planos siguen sin tabla, de que el resto de actores y el nivel no cambian, y captura DX11 real 428/429 con las mediciones de la sección 3.5 como referencia.

**P2 — Escala del anfitrión (aislado).**
- Sustituir el factor 3/4 de `actor_scene.c:454-455` por 1,0 (eliminar el bloque o convertirlo en identidad). Resultado esperado: 209×449 px frente a ~200–433 del original (hoy 153×329). Confirmar con captura y con la referencia; el ancla `(2850,175,22)` no cambia.

**P3 — Animación del anfitrión (D4, mayor esfuerzo).**
- Reproducir el reproductor de pose por subpartes: bucle idle de 33 fotogramas (32 poses) y segmentos/clips observados, con la matriz raíz constante y el anfitrión recibiendo la pose de `[obj+0x2c]` en cada fotograma. Requiere capturar/derivar el catálogo completo de poses (la captura actual cubre 239..3224) o reproducir la lógica del reproductor (fuera de S-32). Mientras tanto, documentar que la pose estática actual es la de los fotogramas 410/443 y no la de 428 ni 1458.

**P4 — Cerrar el mecanismo del ×2 (traza corta, investigación).**
- Traza con breakpoints en `0x467d85..0x467dbf` y/o `0x46b6b1` para un polígono de camisa (20/21/337/613/614) en 1440..1468 y comparar el byte/flotante antes y después de la tabla. Si el ×2 no estuviera en la tabla sino en la rutina de material o en la combinación, ajustar P1 en consecuencia (sin cambiar el shader global salvo evidencia para todos los texturados).

**P5 — Documentación.**
- Corregir en los informes históricos (S-18, S-19, S-27, S-28, S-29, S-31) las atribuciones de pose (410/443, 428, 1458), la escala 3/4 y la generalización de la tabla; esta corrección se hace en S-32 y en las notas de estado, sin reescribir el registro histórico.

---

## 6. Pruebas y procedimientos reproducibles

### 6.1 Capturas DX11 reales del port

```powershell
cd <repositorio>\port\build
.\gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot "$env:TEMP\s32\port428_new.ppm" --screenshot-frame 2 --actor-frame 428
.\gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot "$env:TEMP\s32\port429_new.ppm" --screenshot-frame 2 --actor-frame 429
.\gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot "$env:TEMP\s32\port1458_new.ppm" --screenshot-frame 2 --actor-frame 1458
```

Resultados (`s32_visual.py`): `port428_new_norm1024.png` == `port428_norm1024.png` de S-31 (0 píxeles); 428 vs 429: 1 287 píxeles distintos, solo llamas (bbox x[69..554] y[73..176]); 428 vs 1458: 0 píxeles distintos.

### 6.2 Traza del original (probe13)

`tracer.exe` sobre `GEX3D.EXE` (carpeta `C:\GEX_REZ\SMOKE_H4A`) con `hw:43e1ba,471552` y `hw:46acd0`, claves `1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D`, `dumpindraw:0:2c:500`, `dumpabs`/`dumpraw` para luz/objeto, `dumplimit:16000`. Salida `%TEMP%\s32_probe13.log` (6 576 986 B, 3 463 impactos del anfitrión en 239..3846). `s32_parse_p12.py` produce `%TEMP%\s32_poses_p12.pkl` (2 841 poses, 245 distintas).

### 6.3 Análisis offline

```text
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_match_orig.py   # ajuste de pose: 1458 (118,2), 1457 (121,1), ...
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_shade.py        # sombreado Q12 por material
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_variants.py     # 2x2 base x tabla + mediciones
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_diag_render.py  # reconstruccion diag/portlike
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_cmp.py          # comparativas lado a lado
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_parts.py        # rejilla por regiones
wsl python3 /mnt/c/Users/<usuario>/AppData/Local/Temp/s32_visual.py       # PPM -> PNG, normalizacion y diferencias
```

### 6.4 Evidencias locales (`%TEMP%\s32\` y ZIP `%TEMP%\s32_evidencias.zip`)

- Capturas reales: `port428_new.png`, `port428_new_norm1024.png`, `port429_new_norm1024.png`, `port1458_new_norm1024.png`.
- Referencia original: `orig_ref_s31.png` (copia de `%TEMP%\s31\orig_ref.png`).
- Comparativas: `s32_cmp_full_same_scale.png`, `s32_cmp_full_norm.png`, `s32_parts_grid.png`, `s32_colors_4col.png`, `s32_shirt_4col.png`, `s32_diag_1458_triptych.png`, `zoom_orig_actor.png`, `zoom_port_actor.png`, `zoom_orig_collar.png`.
- Variantes: `var_base128_lut.png`, `var_base128_nolut.png`, `var_tint198_nolut.png`, `var_tint198_lut.png`, `diag_pose1458_diag.png`, `diag_pose1458_portlike.png`.
- Pose: `s32_pose_sheet.png`, `s32_allposes_00..06.png` (245 poses), `orig_mask_overlay_zoom.png`.
- Texturas extraídas del `.VFX` del usuario: `tex_463.png`, `tex_465.png`, `tex_319_3x.png`, `tex_441.png`, `tex_444.png`, `tex_446.png`.
- Galería HTML: `galeria_s32.html`; paquete: `%TEMP%\s32_evidencias.zip` (7,2 MB). Todo local; no se publica en el repositorio y no contiene datos personales.

---

## 7. Estado del repositorio y sincronización

- Rama `dev/gex`; base y `origin/dev/gex` = `0a2396570485379371a024ca1f2610c25eae26c6` (S-31); `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
- S-32 **no modifica código, pruebas ni assets**; el árbol de trabajo solo añade este informe y actualiza la documentación de estado (`PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`, `README.md`, `README_ES.md`; `docs/PROJECT_STATUS.svg` no cambia porque no cambian porcentajes ni el hito de producto).
- Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10), fundamentos 100 % (7/7), audio 75 % (3/4), entrada 33 % (1/3), jugabilidad 0/6, modernización 0/26.
- La fidelidad visual del anfitrión **no se declara aceptada**; las correcciones P1/P2 quedan propuestas para la siguiente fase con confirmación del usuario.
