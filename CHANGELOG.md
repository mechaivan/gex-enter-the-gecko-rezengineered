## 2026-12-23 - 0.0.0 - S-36: auditoría de fidelidad facial del anfitrión `tuxgex2_` (boca y hocico) en DX11 (solo investigación)

**Objeto.** Auditar la fidelidad facial del anfitrión `tuxgex2_` de MAP7 en
DX11 frente al original, en concreto la boca (línea oscura fina con un pequeño
punto rojo en el original) y el contorno del hocico, identificar la causa real
de la «cuña roja grande» observada en la comparación de S-35 y documentar la
corrección mínima si se demuestra. Sin cambios de código, geometría, texturas,
UV, materiales, iluminación, animación, culling/buckets ni porcentajes. Informe
completo en
`docs/reports/scene/S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md`.

**Hallazgo principal.** Se recapturó el original real (`GEX3D.EXE`, MD5
`3198350EB398DB9A64771842D7781B4B`) con nGlide 2.10 y `ffmpeg -f gdigrab` a
15 fps, 1024×768; la sesión `menu2.mkv` (FFV1 sin pérdida, 45 s, 675
fotogramas) contiene el ciclo completo del gesto de oler la flor. `orig_ref.png`
es **píxel a píxel el fotograma real n=307** en la cara (caja
`660..760 × 200..290`: 0 px distintos, MAE 0,00; rojo brillante 10 px en ambos,
caja `703..709 × 243..245`; el resto de diferencias de la cabeza son la llama de
antorcha y una esquina). El mapeo de la secuencia real n303..n311 contra las
poses trazadas 1440..1468 da un paso consistente de ≈+3 fotogramas del juego
por fotograma capturado y asigna **n307 → pose 1456**, no 1458. El barrido de
las 245 poses distintas frente a `orig_ref.png` a 512×384 da mejor resultado en
**1456** (`acc 0,882`, `MAE 5,9`, IoU naranja `0,663`), seguido de 1450
(`0,862`), 1452 (`0,846`), 1454/1453 (`0,842`) y 1457 (`0,828`), mientras
**1458 baja a `acc 0,766`, `MAE 10,7` e IoU `0,594`**. La «cuña roja grande» era
en gran parte artefacto de comparar el port en la pose 1458 (dos pasos trazados
después del instante real, ya en pleno giro de mandíbula) contra un fotograma
que corresponde a 1456.

**Boca y hocico.** La boca son 37 polígonos planos `0x05FF` **sin textura ni
UV**: 20 rojos `(172,0,0)` (351–354, 548–559, 573–576; el tramo visible son
575, 573 y 552), 9 rojo oscuro `(190,54,54)` (347, 561, 564–568, 571, 572) y 8
rosa `(187,95,95)` (110, 111, 348–350, 560, 569, 570). La línea oscura fina es
la superposición de darkred/pink sombreados (561, 349, 347, 560, 348) sobre los
rojos; el pequeño punto rojo es la parte de 575/573/552 que queda descubierta.
La mandíbula (subpartes 14–19) es un grupo rígido con ángulo relativo 16,3°
constante en 1452–1462; en 1456 los ganadores rojos/rosados en la boca son
561:19, 349:17, 575:11, 347:9, 560:6 y 348:4, y 575 solapa con 561 6,12 px² a
512. Las 6 texturas del anfitrión (T441/T444/T446 ojos, T463 camisa, T465
cuello/pajarita, T319 92 polígonos de cuerpo/cabeza) no se usan en boca ni
hocico; todas las UV tienen `layer=0` y base `0x808080`. No hay pérdida de
geometría, UV, color ni animación.

**Capturas DX11 reales del port (D, cámara congelada 429, 960×540 normalizado a
1024×768).** A 512×384 y en la caja de boca `330..370 × 108..132`: original
n307 `R=5, r=6, d=118, o=322, other=509`; port 1456 IoU naranja `0,608`,
`acc 0,884`, `R=8, r=19, d=107, o=305, other=521`; port 1458 IoU `0,565`,
`acc 0,791`, `R=23, r=35, d=102, o=276, other=524`. La secuencia completa
n303..n311 frente a D 1444..1468 reproduce el giro, el perfil y el acercamiento
a la flor. Variantes a 1456: D/C/FIFO `acc 0,882`; orden ascendente `0,743`; B
`0,734`; A `0,531`; en capturas reales 1456 la máscara rosa da IoU A `0,195`, B
`0,366`, C `0,700`, D `0,710` y rojo brillante 157/115/15/14 px. Cerrar la
mandíbula en 1458 no mejora la pose (0,634 con 0°; 0,812 con ángulo completo). D
(S-35) es correcta y no se toca. La emulación aproximada del degradado del
original (512→bilineal ×2→RGB565→512) acerca `d` 107→115 (original 118) y
`other` 521→514 (original 509); el residuo queda en 3 px de rojo brillante y
~12 px de transición en el borde de 575, atribuible a filtrado/cuantización,
fase exacta del gesto (entorno 1454–1456) y rasterizado.

**Corrección mínima propuesta (sin implementar).** Ninguna en renderer,
geometría, texturas, UV, materiales, iluminación, animación o buckets. La
corrección es de referencia y método: usar la pose **1456** (entorno
1454–1456) como referencia facial en lugar de 1458 y comparar a 512×384 o con
el mismo degradado en ambas imágenes. Queda pendiente de revisión y aprobación
del usuario antes de cualquier cambio documental, de pruebas o de captura.
Evidencias en `%TEMP%\s36\` (galería `galeria_s36.html`, 184 archivos) y
`%TEMP%\s36_evidencias.zip`. Sin cambios de porcentajes ni de
`docs/PROJECT_STATUS.svg`; el usuario ya había aprobado el avance visual del
anfitrión mostrado en las capturas revisadas de S-35, y S-36 queda pendiente de
revisión y aprobación.

## 2026-12-22 - 0.0.0 - S-35: descarte de caras traseras y orden por buckets de profundidad del anfitrión `tuxgex2_` en DX11

**Objeto.** Implementar en el port DX11 la corrección de render del anfitrión
`tuxgex2_` deducida en S-34: descarte de caras traseras (`det2d < 0` emite,
`det2d >= 0` descarta) y orden por buckets de profundidad
`(z0+z1+z2)/12 + layer*2` (tabla de `0xC00`, LIFO, lejos→cerca), solo en la
emisión del anfitrión. Sin z-buffer global, sin tocar geometría, UV, texturas,
materiales, iluminación, escala, animación, jerarquía, nivel, menú ni el resto
de actores. Informe completo en
`docs/reports/scene/S35_HOST_ACTOR_CULLING_BUCKETS.md`.

**Implementación.** `actor_scene.c` añade `actor_host_det2d`,
`actor_host_bucket`, la ruta `emit_host` y las variantes A–D
(`--actor-host-mode A|B|C|D`; por defecto D): A sin descarte/sin orden
(comportamiento anterior, idéntico píxel a píxel a S-33), B solo descarte,
C solo orden y D descarte + orden. `actor_poly` copia `flags` para aplicar
`flags & 0x200`; `scene_level.h/.c` exponen el modo y actualizan el comentario
S-19; `i4_main_win32.c` añade la opción, imprime las estadísticas del
anfitrión y detecta el OVNI por `ufo_visible` en lugar de por
`actor_triangles > 1071`. El pipeline D3D11 no cambia (`CULL_NONE`, sin
depth buffer).

**Validación DX11 real (pose 1458, cámara congelada en 429, 960×540
normalizado a 1024×768).** D frente a la variante por defecto: 0 px distintos;
A frente a la captura S-33: 0 px distintos. Frente a `orig_ref.png`: máscara
rosa en la caja del anfitrión, original 3 790 px; A 1 909 (IoU 0,222);
B 2 790 (0,407); C 3 152 (0,699); D 3 150 (0,699). Región HOLE (1 866 px,
D rosa y A no): original 98,2 % rosa / 0,6 % oscuro; A 0 % / 98,7 %; B 47,9 %
/ 52,0 %; C 99,9 %; D 100 % rosa con RGB (213,0; 126,0; 147,7) frente a
(212,4; 126,3; 147,0) del original. Región EXTRA (625 px, A rosa y D no):
original 1,9 % rosa; D 0 %. Caja pecho/pajarita: original 3 165 px rosa
(12,8 %), D 2 817 (11,4 %). En A–D sobre 10 poses que cubren los 8 slots idle,
D es siempre limpio; B deja agujero oscuro en la camisa (970 px oscuros donde
D es rosa en 1458; 406 en 724); C conserva caras traseras de contorno
(C−D = 581–1 822 px en la caja del anfitrión). Capturas y paneles en
`%TEMP%\s35\` (galería `galeria_s35.html`) y `%TEMP%\s35_evidencias.zip`.

**Recuentos y discrepancia corregida.** Con la cámara real de la captura
(matriz S-32) y la proyección truncante del port/original, la pose 1458 en D
emite 315 polígonos y descarta 300 (290 traseras + 10 degeneradas), buckets
`[153..207]`, 0 recortes y 0 descartes por bucket fuera de rango,
`actor_triangles=771` (315 + 380 lámparas + 76 antorchas; OVNI oculto). La
simulación S-34 con `floor ×2` daba 316/299: el único polígono que cambia de
signo es el 360 (`det = -44` con floor, `+3` con truncante). `zero_ids` de
1458: `[27, 81, 84, 350, 498, 549, 550, 559, 568, 569]`. Tabla de 12
fotogramas/clips en pruebas (410: 330/269/16; 428: 327/279/9; 704: 334/268/13;
724: 274/325/16; 850: 305/302/8; 875: 277/321/17; 935: 285/318/12;
1030: 303/306/6; 1458: 315/290/10; buckets 136..213, 0 fuera de rango).

**Pruebas.** `cd port; .\build.ps1 test`: 31 bloques, 231 727 comprobaciones,
0 fallos (`test_actor_scene`: 15 253, 0 fallos; +12 090 de S-35). Cubren
descarte de frontales/traseras/degeneradas, orden descendente de buckets, LIFO
intra-bucket, profundidades fuera de rango y recorte, recuentos por pose y por
fotograma, aislamiento del nivel/menú y de lámparas/antorchas/OVNI, y no
regresión de materiales/iluminación/animación.

**Residuales y pendientes.** Fondo/encuadre/nivel (diferencia de imagen
completa 770 497 px, heredada de S-33/S-19), tono de camisa en zonas sombreadas
y ojo más claro (S-33), ajuste de pose 1458 no píxel a píxel (×2, redondeo
x87, overrides `obj+0xb8`, BP≥3225, slots 8–52), sin capturas del original en
otras poses y sin z-buffer global. Consumidor estático de la tabla `0xC00` no
localizado (limitación heredada de S-34). El usuario ha aprobado el avance visual del anfitrión mostrado en S-35. La aprobación corresponde a las capturas revisadas; no equivale a validar todos los fotogramas ni cierra las diferencias residuales. La auditoría facial de boca y hocico queda como S-36. Sin cambios de porcentajes.

## 2026-12-21 - 0.0.0 - S-34: auditoría de integridad geométrica y reconstrucción del modelo original del anfitrión `tuxgex2_` (solo investigación)

**Objeto.** Auditoría de solo lectura sobre la integridad geométrica y la
reconstrucción del modelo original del anfitrión `tuxgex2_` de MAP7 en el port
DX11, y sobre la causa real de los defectos visuales de S-32/S-33. No modifica
código, renderer, materiales, iluminación, escala, animación ni jerarquía, no
implementa correcciones y no cambia porcentajes. Informe completo en
`docs/reports/scene/S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md`.

**Veredicto.** La geometría original está íntegra y coincide con la que carga
el port: 334 vértices, 615 polígonos (506 planos `0x05FF` + 109 texturados
`0x07FF`), 40 subpartes con partición exacta de los 334 vértices y padres
coincidentes, 18 registros UV, 6 texturas y 0 índices inválidos. Las anomalías
presentes son las del original (polígonos 554/556 de área 3D nula, cara
duplicada en 347/567, 8 grupos de posiciones duplicadas).

**Causa real (render, no geometría).** El emisor original del anfitrión
(`0x471552` → `0x470f96` → `0x425010`) descarta caras traseras por polígono
(`det2d` de `0x46b6b5`: emite si `det<0`, descarta si `det>=0`; 316 emitidos y
299 descartados de 615 en la pose 1458) y ordena por buckets de profundidad
`(z0+z1+z2)/12 + layer*2` en una tabla de `0xC00` entradas con LIFO por bucket.
El port emite los 615 en orden de modelo (`actor_scene.c` `emit_mesh`, sin
`emit_gate`/`emit_backfacing`), los añade después del `gex_emit_sort` del nivel
(`scene_level.c:870`) y su pipeline no tiene z-buffer (`CULL_NONE`,
`DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS`). El comentario
S-19 de `scene_level.c` sobre conservar el orden del modelo es incorrecto para
el anfitrión.

**Simulación.** Variantes A–F con la pose 1458 y la cámara de S-32: A (port)
reproduce los defectos; D (culling + buckets descendentes = emisor original)
sale limpia y su máscara rosa tiene IoU 0,605 con el original real frente a
0,159 de A y 0,340 del port real con A; B (solo culling, orden de modelo) sigue
sucia (5 913 px distintos de D) y E (buckets ascendentes) falla (9 688 px):
hacen falta culling y orden. En A, 16 000 de 43 308 px de silueta (36,9 %)
tienen ganador trasero; la región HOLE (1 977 px) es 91,5 % rosa en el original
real frente a 2,4 % rosa / 95,7 % oscuro en el port real. Limitación: consumidor
estático de la tabla de buckets no localizado; dirección descendente y LIFO
intra-bucket inferidas por `0x425010` y confirmadas por simulación. Suite sin
cambios en código: 31 bloques, 219 637 comprobaciones, 0 fallos. Evidencias
locales en `%TEMP%\s34\` (galería `galeria_s34.html`) y
`%TEMP%\s34_evidencias.zip`. Diagnóstico pendiente de revisión y aprobación del
usuario antes de autorizar cualquier corrección; S-33 sigue pendiente de
revisión visual.

## 2026-12-20 - 0.0.0 - S-33: anfitrión `tuxgex2_` — materiales texturizados originales, escala 1,0 y animación por subpartes

**Objeto.** Implementar en el port las tres correcciones demostradas por S-32
para el anfitrión `tuxgex2_` de MAP7, solo en su ruta: materiales texturizados
originales, escala 1,0 y animación original por subpartes. Informe completo en
`docs/reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md`.

**Fase 1 — Materiales texturizados.** Los 109 polígonos texturados usan la base
real `[UV+0xC] = 0x808080` (128,128,128) y conservan la tabla `min(2c,255)` tras
la iluminación Q12; se retira el tinte S-28 `(198,114,132)` de la ruta visible
(`actor_scene.c`: `builder_add_model`, `emit_mesh`). Los 506 planos mantienen el
`payload` crudo `0x00BBGGRR` como base Q12 final y siguen saltando la tabla con
`GEX_EMIT_F_VERTEX_LIT`. Captura DX11 real con la pose 17 y camisa brillante
(R≥120): `(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original y
`(191,8 113,5 143,5)` de la reconstrucción offline de S-32; la captura anterior
daba `(148,9 50,6 73,5)`. Queda pendiente localizar la instrucción exacta del ×2
en el original (propuesta de traza en `0x467d85..0x467dbf`/`0x46b6b1`).

**Fase 2 — Escala 1,0.** Se elimina la escala 3/4 de S-19 y su ancla `kAnchor`
(`actor_scene.c`). La caja proyectada pasa de ~329 px de alto (−24 % frente al
original, ~433 px) a 446–451 px (+3/+4 %); posición, orientación y resto de
actores no cambian.

**Fase 3 — Animación por subpartes.** Nuevo `port/src/scene/actor_anim_gex.h`
(generado de `MAP7.DFX`: tabla de seno real `0x646c20`, 40 padres de
`inst+0x1c`, 8 clips idle reales con 32/28/28/27/37/28/22/51 fotogramas y
planificación de 3 225 entradas BP 0–3224) y reproductor en `actor_scene.c`
(`host_anim_*`, `host_load_rig`, caché por frame) con la matemática de
`0x46fe16`/`0x46d6cc`/`0x4698b0`/`0x46999c`/`0x46d75f`: `Rx(e0)*Ry(e1)*Rz(e2)`
con seno real, producto Q12 con `sar 12` y wrap int16, escala de columnas con
redondeo floor, jerarquía `Mw[i]=mul(Mw[padre],L[i])` y
`Pw[i]=Pw[padre]+sar12(Mw[padre]*t)` con raíz constante
`(-2559,3197,0,-3197,-2559,0,0,0,4096)`, `(2850,175,22)`. Cronología: BP 0–617
de traza de escrituras; 618–3224 por coincidencia exacta de las 40 subpartes
con las poses S-32 (2 607/2 607, 73 ambiguas resueltas por continuidad); BP≥3225
repite el bucle idle del clip 0 (33 ticks) como extrapolación documentada. Se
aclara que 459–510 es el clip 7 (idle de 51 frames), no una T-pose. El emulador
con floor reproduce las 2 841 poses capturadas; con truncamiento el clip 7 solo
daba 3/52.

**Pruebas y validación.** `port/build.ps1 test`: 31 bloques, 219 637
comprobaciones, 0 fallos (`test_actor_scene`: 3 163, 0 fallos; +487 sobre
S-31), con regresiones de materiales, proyección, 28 casos de reproductor con
hash FNV-1a 64, 410/443 == pose estática 40/40, 382 == pose 1458, emisión real
y aislamiento (642 triángulos ajenos sin flag ni tinte). Capturas DX11 reales
(960×540 normalizadas a 1024×768): F1/F2 y 12 de F3 que cubren los 8 slots idle
(410, 416, 428, 429, 443, 480, 724, 850, 875, 935, 1030, 1458); F3 443 vs
F2 428 = 0 px distintos; F3 428 vs F2 428 = 39 796 px todos dentro de la caja
del anfitrión y 0 fuera; 428 vs 429 difiere en la pose del anfitrión y en las
mismas llamas/antorchas; 1458 reproduce la pose de `orig_ref.png` con residual
de fondo/encuadre y de entonación sombreada. BP 410 no dibuja el anfitrión por
la compuerta S-18 (<414), no modificada. Galería HTML y ZIP en `%TEMP%\s33\` y
`%TEMP%\s33_evidencias.zip` (locales, sin datos personales). La fidelidad visual
**no se declara aceptada** hasta revisión del usuario. Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

## 2026-12-17 - 0.0.0 - S-32: auditoría de pose, iluminación y materiales del anfitrión `tuxgex2_` (solo investigación)

**Objeto.** Separar las causas reales de las diferencias visuales del anfitrión
`tuxgex2_` de MAP7 en pose/orientación/escala, iluminación y materiales, sin
modificar el renderer. Informe completo en
`docs/reports/scene/S32_HOST_ACTOR_POSE_LIGHTING_MATERIALS_AUDIT.md`.

**Pose y escala (A).** La pose estática del port (`actor_pose_gex.h`) coincide
40/40 con los fotogramas 410 y 443 del original, no con el 428 ni con la
referencia `orig_ref.png`; el original anima por subpartes (matriz raíz
constante `(-2559,3197,-3197,-2559,0,0,4096)`, `p=(2850,175,22)` en 2 841
poses; bucle idle de 33 fotogramas con 32 poses distintas; 245 poses distintas
y 16 segmentos no-idle en 239..3224). `orig_ref.png` es el segmento 1440–1468,
con mejor ajuste en el fotograma 1458. `--actor-frame 1458` no anima el port
(0 píxeles distintos frente al 428). La escala 3/4 de `actor_scene.c:454-455`
no está justificada: original ~433 px de alto, port 3/4 329 px (−24 %), escala
1,0 449 px (+4/+6 %). La hipótesis de matriz traspuesta queda descartada.

**Iluminación (B).** En 241..3846 la luz del anfitrión es constante
(`L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`,
`M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, ambiente `(80,80,80)`,
atmósfera `(8,6,36)`, `fade=0`; solo 239 sin luz adjunta y 240 con `fade=17`).
La fórmula Q12 de S-30/S-31 es correcta y reproduce los planos del original;
la luz no explica la diferencia de brillo.

**Materiales y color (C).** 615 polígonos (506 planos + 109 texturados): T319
(92, casi negra) = traje/solapas/mangas; T463/T465 (5, blancas con banda/V
negra) = camisa, cuello y pajarita; T441/T444/T446 (12) = ojos/cabeza; todos
los texturados llevan base real `[UV+0xC] = 0x808080`. El port usa el tinte
S-28 `(198,114,132)` y salta `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT`
(`actor_scene.c:899`, `geometry.c:113-121`); el original aplica la tabla ×2 a
los texturados (no a los planos). Prueba controlada base × tabla (modelo real,
pose 1458, luz y texturas reales): camisa brillante original
`(193,2 113,5 140,0)`; base real + tabla `(191,8 113,5 143,5)` (mejor caso;
error L1 11,6 en la región completa); base real sin tabla `(84,6 45,2 27,3)`
(0 píxeles con R≥120); tinte sin tabla —ruta actual del port—
`(152,0 51,2 72,5)` frente a la captura DX11 real `(148,9 50,6 73,5)`; tinte +
tabla `(234,5 102,6 144,1)`. El tinte S-28 compensaba a medias la falta del
×2. Queda pendiente localizar la instrucción exacta del ×2 en los texturados
del actor (propuesta de traza en `0x467d85..0x467dbf`/`0x46b6b1`).

**Propuesta (no implementada).** P1: base real `0x808080` + tabla `min(2c,255)`
solo en texturados del anfitrión y retirar el tinte S-28 de la base visible;
P2: escala 1,0; P3: animación por subpartes (D4); P4: traza del mecanismo del
×2; P5: correcciones documentales. Nada se declara resuelto hasta revisión y
confirmación del usuario.

**Evidencias y resultado.** Sin cambios de código, pruebas ni assets; sin
cambios de porcentaje (MAP7 10/15 = 67 %, barra principal 10 % = 1/10).
Capturas DX11 reales nuevas, comparativas lado a lado y por regiones, 2x2 de
color, hojas de poses, galería HTML y ZIP en `%TEMP%\s32\` y
`%TEMP%\s32_evidencias.zip` (locales, sin datos personales).

## 2026-12-16 - 0.0.0 - S-31: implementación D2/D3 — iluminación Q12 y color por vértice del anfitrión

**Objeto.** Implementar en el port la iluminación Q12 por vértice y el color por
vértice del anfitrión `tuxgex2_` de MAP7 (D2/D3), usando el contrato de S-29
confirmado al 100 % por S-30. Solo se modifica la ruta del anfitrión; D1
(`GEX_ACTOR_HOST_TINT = 0xFF633942`), texturas 463/465, geometría, pivotes,
pose y orden de dibujo no cambian; D4/D5/D6 y los actores ajenos quedan
intactos. Informe completo en
`docs/reports/scene/S31_VERTEX_LIGHTING_IMPLEMENTATION.md`.

**Núcleo nuevo.** `gex/actor_light.h`, `actor_light_gex.h` (tabla generada de
`0x558800`, 244 normales Q12, FNV-1a `0x67AED074`) y `actor_light.c`:
`d_k = max(0, sar12(L_k·n))`, `i_c = min(0x1000, amb_c + sar12(Σ M[c][k]·d_k))`,
`lit_c = sar12(base_c·i_c)` y mezcla de atmósfera por `fade`, todo entero.
La normal es el byte `+6` del vértice de 12 B; las luces (`L`) y la matriz (`M`)
se reconstruyen de `imagen+0x748` (registro 0), con la traspuesta de la matriz
de la pose 0 y la rama de luz adjunta (`node+0xA0 != 0`; `L2 = sar12(dir*escala)`,
tercera columna de `M = color<<4`; sin luz adjunta quedan del registro).
Ambiente `(80,80,80)` desde `imagen+0x73C`; atmósfera del paso de actores
`imagen+0x48` = `(8,6,36)`; `fade = 0`. Sin luz válida no se inventan datos: el
anfitrión conserva la ruta antigua.

**Color base y bypass.** Planos: `payload` crudo `0x00BBGGRR` sin dividir
(piel `(225,186,31)`). Texturados: tinte S-28 deshecho ×2 →
`(198,114,132)`, con la base real `[UV+0xC] = 0x808080` leída y validada en
`gex_actor_read_uv_base` pero sin sustituir la base visible (limitación
declarada; camisa original `(213,125,143)`). Tres colores independientes por
triángulo; nuevo flag `GEX_EMIT_F_VERTEX_LIT 0x20u` hace que `geometry.c` copie
`tri->color[corner]` (alfa incluido) sin `color_to_vertex`/`min(2c,255)`.

**Integración.** `actor.h`/`actor.c` (`gex_actor_vertex_normal`,
`gex_actor_read_uv_base`), `emit.h`, `geometry.c`, `actor_scene.c`
(`actor_poly.normal/base`, `host_light`, bases plana/tinte, `emit_mesh` con
`light`, solo el anfitrión recibe `&scene->host_light`), `build.ps1` y pruebas
(`test_actor_light.c` nuevo; `test_actor.c`, `test_actor_scene.c`,
`test_geometry.c` ampliados).

**Pruebas y resultado.** `port/build.ps1 test`: **31 bloques, 219 150
comprobaciones, 0 fallos** (`test_actor_light` 1 577; `test_actor_scene` 2 676;
`test_geometry` 7 057; `test_actor` 123). Evidencia: 244 normales válidas y 166
índices distintos del anfitrión (334 vértices, máximo 241); 8 casos de fórmula
y tres colores independientes; 615 triángulos del anfitrión con 3 colores
distintos y 0 discrepancias; tinte S-28 109/109; bypass efectivo en 590
vértices; aislamiento de 642 triángulos ajenos sin flag ni tinte.

**Validación visual y límites.** Capturas DX11 reales del port en 960×540
(fotograma 428 y 429 con la cámara congelada en la muestra 429) frente a la
referencia original 1024×768; galería HTML, ZIP, lado a lado, recortes por
región, mapa de diferencias y muestras RGB locales en `%TEMP%\s31\` (no
publicados). S-31 vs S-28: 10 745 px cambiados solo en el anfitrión
(`x[516..620] y[197..428]`, 0 fuera); 429 vs 428: 642 px solo en
llamas/antorchas. El anfitrión del port queda más oscuro que el original; la
fidelidad visual **no se declara aceptada** hasta revisión del usuario.
Persisten D4 (pose/escala), D5, D6, encuadre/menú y la base texturada S-28
frente a `0x808080`; la luz adjunta es el estado capturado del fotograma 428
(escritores `0x4614FC`/`0x461833` no reimplementados) y no se aplica `0x46D75F`.

**Porcentajes.** Sin cambios: MAP7 10/15 = 67 %, barra principal 10 % (1/10),
fundamentos 100 % (7/7), audio 75 % (3/4), entrada 33 % (1/3), jugabilidad 0/6,
modernización 0/26. Publicado en `dev/gex`, sin tocar `main`.

## 2026-12-15 - 0.0.0 - S-30: captura dinámica de la iluminación del anfitrión (solo investigación)

**Objeto.** Cerrar el dato que S-29 dejó abierto: el valor **dinámico** de las
luces y la matriz de color con los que el motor original sombrea al anfitrión
`tuxgex2_` de MAP7. Sesión **solo de investigación**: no se modifica el
ejecutable, ni el renderer, ni `actor_scene.c`, ni `actor.c`, ni `geometry.c`,
ni el tinte de S-28; no se implementa el sombreado. Informe completo en
`docs/reports/scene/S30_RUNTIME_LIGHTING_CAPTURE.md`.

**Captura.** Con `tools/frame-trace/tracer.exe` (breakpoints de hardware, solo
lectura) y el ejecutable EU (`692B12825003417CC4A5A9D4DB13EEBE`) en la copia de
trabajo `C:\GEX_REZ\SMOKE_H4A`, se trazaron en la misma sesión el nodo del
anfitrión (`0x45FAE0`, posición `(2850,175,22)`, índice `+0x4F = 0`) y el
sombreado por triángulo (`0x46ACD0`). Valores reales:

```
L = (-2263, 3029, 1570, -1567, -3449, -1555, 1472, -2718, 2913)
M = ( 4096, 1381, 4080,  2377,  1108,  1968,  1525,  2746,   688)
amb = (80,80,80)   atm = (8,6,36)   fade = 0
```

**Verificación.** La fórmula de S-29, alimentada con esos valores, reproduce la
salida del motor en **506 844 de 506 844** sombreados de vértice (**89 379 de
89 379** con color base distinto de cero), en 764 fotogramas de una sesión
independiente. Se confirma además el mapeo de `0x46ACD0`: color base único y tres
salidas (`0x6474C4`←normal `0x646820`, `0x6474C0`←`0x646828`,
`0x6474C8`←`0x646830`).

**Correcciones a S-29.** El ambiente real es `(80,80,80)`: `FUN_00460678` lee
`*(arg0+4)`, no `imagen+0x00`, y en ejecución esa estructura contiene `0A 0A 0A`
(no `E8 DD 00`). La atmósfera que ve el actor es `(8,6,36)` (`imagen+0x48`, que
`0x43DE0C` copia antes del paso de actores), no la del nivel `(20,20,90)`
(`imagen+0x40`, restaurada en `0x43DE4A`). El `fade` es `0` en el sombreado.

**Colores.** Los 6 231 vértices de piel capturados dan media `(127,62,10)`,
73,0 % con R < 202 y un vértice `(163,85,21)`, a 3 unidades de la medida de
S-27 `(162,86,22)`. Con el ambiente estático de S-29 ningún vértice podría bajar
de `(101,79,0)` (luminancia 76,6), pero S-27 mide p10 = 69: el valor estático
queda refutado por los píxeles.

**Veredicto.** A: la captura dinámica es real y reproducible. D2/D3 no se
implementan en esta sesión. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra
principal 10 % (1/10).

## 2026-12-14 - 0.0.0 - S-29: traza completa de la iluminación por vértice del anfitrión (solo investigación)

**Objeto.** Reconstruir, sin tocar código, la ruta exacta de iluminación por
vértice del anfitrión `tuxgex2_` de MAP7 para preparar la implementación fiel de
D2/D3. Sesión **solo de investigación**: no se modifica código, tests, assets,
`.DFX`/`.VFX`, cámara, geometría, BSP, cielo ni orden de dibujo; no se toca D1,
D4, D5 ni D6. Informe completo en
`docs/reports/scene/S29_VERTEX_LIGHTING_TRACE.md`.

**Ruta demostrada.** `FUN_0046AA14` calcula
`d_k = max(0,(L_k·n)>>12)`, `i_c = min(0x1000, amb_c + (Σ M[c][k]*d_k)>>12)`,
`c_c = (base_c*i_c)>>12` y después mezcla la atmósfera con `fade`
(`0x646854`). La normal es la cruda del vértice (`0x646820`, byte `+6` de la
tabla de 12 B), no la de mundo de `0x46999C`, que solo sirve para elegir la luz
del objeto. Las luces del objeto (`0x646860/66/6C`) y la matriz de color
(`0x646880..0x646890`) se copian de un registro de 64 B en `FUN_0046056C`; las
luces se rotan con `0x4698B0` antes de guardarse.

**Hallazgos nuevos.** La tabla de luces del nivel está en `imagen+0x748`
(8 registros de 64 B, luces Q12 unitarias y matriz de color por filas); las
listas `+0x694` y `+0x70C` no son luces (resultado negativo). El ambiente real
es `(1856,1760,0)` (no `(0,1760,1856)`) y la atmósfera `(20,20,90)` (no
`(36,6,8)`). El anfitrión no está en la tabla de objetos del nivel: su índice de
luz (`nodo+0x4F`) nace en 0 en el constructor y solo lo pueden cambiar la carga
de un registro de nivel o el sistema de luces dinámicas por proximidad
(`0x4B87xx`), así que su valor en el fotograma 428 es un **parámetro dinámico no
determinable estáticamente**. El `fade` del actor es 0 (`z≈650`, raíz en
6302,8), por lo que no recibe niebla.

**Consecuencia para D2/D3.** La luz solo oscurece (`i ≤ 0x1000`): no puede
explicar el residuo de la camisa (el original es más claro que el port). Además,
el 86,1 % de los 24 344 píxeles de piel medidos en el original tienen R < 202,
el mínimo que impondría la tabla `min(2c,255)` con el ambiente: **el actor no
pasa por la tabla `0x555158`**, mientras el port la aplica a todos los vértices.
El port pinta `2*(payload//2)` y el original `payload*i/4096` con `i≈0,72`: el
port es ~1,38× más claro en las partes planas. Esa es la diferencia que D2 debe
corregir, no un problema de luz.

**Veredicto.** B: la ruta está demostrada instrucción a instrucción, pero falta
el valor dinámico concreto (índice `nodo+0x4F` y, con él, `L0..L2` y `M` del
fotograma 428). Cómo obtenerlo: lectura de `0x646860`/`0x646880` en el
fotograma 428 con el ejecutable original en marcha. En este host no hay traza
dinámica (`rea` sin Hopper/Ghidra/IDA, `ERR_REA_WINDOWS_NATIVE`), así que D2/D3
no se declaran resueltos y no se implementa nada. Sin cambios de porcentaje:
MAP7 10/15 = 67 %, barra principal 10 % (1/10).

## 2026-12-13 - 0.0.0 - S-28: corrección del tinte de la camisa del anfitrión (D1)

**Objeto.** Cerrar D1, el defecto de material demostrado en S-27: la camisa del
anfitrión `tuxgex2_` salía `(198,210,132)` (verde claro) cuando el original mide
`(213,125,143)` (rosa). Solo D1: no se toca iluminación por vértice, normales,
niebla, matrices, cámara, geometría, BSP, cielo ni el orden de dibujo. Informe
completo en `docs/reports/scene/S28_HOST_ACTOR_SHIRT_TINT_FIX.md`.

**Causa.** El canal verde decimal (`57 = 0x39`) se escribió como hexadecimal
(`0x69`): `GEX_ACTOR_HOST_TINT` valía `0xFF636942` (bytes `0x63,0x69,0x42`) en
lugar de `0xFF633942` (bytes `0x63,0x39,0x42`). Tras la tabla `min(2c,255)` de
`geometry.c`, eso daba `G = 210` en vez de `114`.

**Cambio.** `port/src/scene/actor_scene.c`: la constante pasa a `0xFF633942u` y
el comentario explica la causa. No se modifica la decodificación del `payload`,
no se añade ninguna compensación y no cambia ningún otro material. La constante
solo se aplica al anfitrión (`actor_scene.c:603`) y solo a sus 109 polígonos
texturados; farolas, antorchas y OVNI usan `GEX_ACTOR_NO_TINT`.

**Pruebas.** Nueva regresión `check_host_tint()` en `port/tests/test_actor_scene.c`:
los 109 texturados emiten `0xFF633942` y 0 otra cosa; el pipeline produce
`0xFFC67284` = `(198,114,132)` y el valor erróneo `0xFFC6D284` no aparece; los
634 texturados de los demás actores siguen sin tinte; ningún vértice fuera del
anfitrión lleva el tinte entre los 3079 triángulos de la escena.
`test_actor_scene` 1313 → **1323, 0 fallos**; suite completa **216 136
comprobaciones, 0 fallos**.

**Validación visual.** Captura DX11 a 960×540 con la cámara congelada en la
muestra 429 y el fotograma 428 (mismas condiciones que S-27). Diferencia píxel a
píxel entre la captura anterior y la corregida: **759 píxeles, todos con R y B
intactos y el verde escalado por 114/210 (±1)**, en la caja `x[547..587]
y[203..327]`; los siete colores planos y sus cajas son idénticos, así que cabeza,
ojos, manos, piernas, pies, cola, chaqueta y demás actores no cambian. Frente al
original, el tono queda a menos del 2 % en los cocientes de canal (G/B 0,864 vs
0,874; R/G 1,737 vs 1,704) y la luminancia un 8 % por debajo, que es exactamente
el término de luz que falta. La referencia original se recuperó de la comparativa
de S-19 (el PNG de S-19 ya no estaba en `%TEMP%`) y se verificó idéntica.
Capturas, galería y ZIP locales en `%TEMP%\s28\`; no se publican.

**Estado.** D1 cerrado técnicamente; la fidelidad visual del anfitrión sigue
pendiente de revisión del usuario y D2/D3 no se inician sin esa revisión. Sin
cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

## 2026-12-13 - 0.0.0 - S-27: auditoría de fidelidad visual del anfitrión `tuxgex2_` (solo investigación)

**Objeto.** Determinar, con capturas reales y medición, por qué el anfitrión
`tuxgex2_` de MAP7 no se parece al original en color y sombreado, separando
defecto de iluminación, de material y geométrico. Sesión **solo de
investigación**: no se modifica código, assets, `.DFX`/`.VFX`, geometría,
iluminación, materiales, cámara, BSP ni cielo. Informe completo en
`docs/reports/scene/S27_HOST_ACTOR_VISUAL_FIDELITY_AUDIT.md`.

**Material.** Captura DX11 real del fotograma 428 (960×540, cámara congelada en
la muestra 429) y referencia original EU (1024×768, Glide/nGlide, 16 bits con
dithering). Comparativas de escena completa, actor, cabeza, smoking, cola y
extremidades, más un mapa de las 40 subpartes y 615 triángulos del modelo sobre
la misma cámara. Evidencias locales en `%TEMP%\s27\` (galería HTML y ZIP); no se
publican.

**Defectos demostrados.**

1. **Tinte de la camisa mal escrito.** `GEX_ACTOR_HOST_TINT` vale `0xFF636942`,
   cuyos bytes son `(0x63,0x69,0x42)` y tras `min(2c,255)` dan `(198,210,132)`
   (verde claro). El valor medido era `(198,114,132)` (rosa), que exige
   `0xFF633942`. La captura tiene 336 px exactos `(198,210,132)` en la camisa;
   el original da `(213,125,143)`. Es un defecto de material de un byte.
2. **No hay color por vértice.** El emisor repite un color plano a los tres
   vértices (`actor_scene.c:761`). Medido: la piel del original tiene 11 761
   colores distintos (sd de luminancia 21,9), el verde 4 391 (sd 27,4) y la
   camisa 2 225 (sd 9,8); en el port cada material tiene un solo color exacto,
   **sd 0**.
3. **Brillo sin modular.** Media de la piel: original `(151,81,22)`, port
   `(224,186,30)`. Los factores necesarios `(0,67; 0,44; 0,73)` están en `[0,1]`,
   así que la fórmula Q12 de S-22 los alcanza sin constantes inventadas.
4. **Escala 3/4 y pose de la escultura** (S-19): el actor del port mide
   105×232 px y va de frente; el original está en perfil 3/4. La escala está
   demostrada; la orientación no se puede atribuir sin conocer el fotograma de
   la captura original.
5. **Orden por profundidad sin z-buffer de actores** (S-19 §3.5), sin cambios.

**Hipótesis abiertas.** Los grupos azul `(0,104,154)` y púrpura `(78,0,136)`
caen en zonas oscuras o verdes del original; la luz solo oscurece, así que sin
traza de `M`, `atm`, `fade` y del estado del fotograma 428 no se declara defecto.

**Pruebas.** `port/build.ps1 test`: 214 195 comprobaciones en 24 bloques, **0
fallos**; `test_actor_scene` 1 313, 0 fallos (idéntico a S-26). Sin cambios en
`port/`, `assets/`, `.DFX` ni `.VFX`: el commit de la sesión es solo documental.
Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10). La
fidelidad visual del anfitrión **no** se declara aceptada; queda a la revisión
del usuario sobre las capturas locales.

## 2026-12-13 - 0.0.0 - S-26: corrección del orden de canales del `payload` de los actores

**Objeto.** Aplicar en el port la conclusión de S-25: el color de un polígono
plano del actor es `0x00BBGGRR` (`byte0 = R`, `byte1 = G`, `byte2 = B`) y el
port lo leía como `0x00RRGGBB`. Informe completo en
`docs/reports/scene/S26_ACTOR_PAYLOAD_CHANNEL_ORDER_FIX.md`.

**Cambio.** `port/src/scene/actor_scene.c` decodifica el `payload` en
`actor_payload_color` (byte 0 → R, byte 1 → G, byte 2 → B), conserva la
división entre 2 y deja que `geometry.c` aplique una sola vez la tabla
`min(2c,255)`. Con `0x301FBAE1` = `(225,186,31)`, la emisión entrega
`(112,93,15)` y la tabla devuelve `(224,186,30)`; sin dividir saturaría a 255.
El byte alto `0x30` no es alfa y se fija `0xFF`. No se toca ninguna otra parte
del renderer: luz Q12, normales, niebla, matrices, texturas, geometría,
subpartes, orden de dibujo, cámara, BSP, cielo, menú ni otros actores.

**Pruebas.** 545 comprobaciones nuevas en `port/tests/test_actor_scene.c`
(768 → 1313): los siete `payload` del anfitrión, límites (`0x00000000`,
`0x00FFFFFF`, `0x00123456`), canales iguales (`0x00808080`) y detección
explícita de la inversión R/B (`0x00FF0000` azul, `0x000000FF` rojo). En el
pipeline se comprueban los 506 planos, los colores de emisión por grupo y que
`gex_geometry_build` produce el color del motor sin ningún color permutado.
`port/build.ps1 test`: 0 fallos en toda la suite.

**Validación visual.** Captura DX11 real a 960×540 con la cámara congelada en
la muestra 429 y el fotograma 428 de S-24. Los siete recuentos de píxeles y sus
cajas son idénticos antes y después: solo cambia el orden de canales. Manos y
pies pasan de cian a naranja/amarillo del motor, la cresta a rojo y el
hocico/vientre a azul; el smoking no cambia. Capturas locales en
`%TEMP%\s26\` (galería HTML y ZIP incluidos); no se publican. La corrección
técnica queda cerrada y la **aceptación visual pendiente** de revisión del
usuario. Sigue pendiente el sombreado por vértice (`(161,80,11)` iluminado
frente al `(224,186,30)` plano) y el z-buffer de actores. Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

## 2026-12-12 - 0.0.0 - S-25: cargador y expansor de `tuxgex2_` y origen del color base efectivo (solo investigación)

**Objeto.** Localizar el origen del color base efectivo del grupo `0x301FBAE1`
(255 polígonos cianes en el port y naranjas en el original) auditando el
cargador y el expansor del modelo, sin presuponer que el `payload` cambia.
Sesión **solo de investigación**: no se modifica el renderer, el ejecutable,
los assets ni el `.DFX`/`.VFX`. Informe completo en
`docs/reports/scene/S25_MODEL_LOADER_EFFECTIVE_COLOR_TRACE.md`.

**Cargador.** El contenedor de MAP7 tiene `count = 25 620` y la imagen empieza
en el fichero en `0x19800` (`4*aligned`, `aligned = 26 112`). El cargador
`FUN_00461E0B` usa el relocalizador `FUN_004735C0` con `delta = B` y compacta la
imagen a `B`. De las 25 620 entradas, 109 caen exactamente en `polígono+8`: son
los polígonos texturados (`flags = 0x07`), cuyo `payload` es un puntero UV (92
al registro constante `0x000D01BC` y 17 a otros). **Ninguno de los 506 colores
no texturados se relocaliza**: llegan a memoria byte a byte.

**Expansor.** `FUN_00471552` obtiene el modelo de
`[obj+0x18] → +0xC → [obj+0xC2]` y llama al emisor por polígono; el camino del
anfitrión es `FUN_00425010` (`*0x4C9C`), con `FUN_004258BD` como variante
gemela. El `payload` se copia sin máscara a `0x6474C4` (`0x425833`), se llama a
`FUN_0046ACD0` y los tres resultados van a `cmd+8/+0x10/+0x18` (`0x425851`,
`0x42585D`, `0x425869`), con comando de `0x20` B. La rama `flags & 8` copia el
color sin luz, pero no se ejecuta: los 615 polígonos son `0x05` (506) o `0x07`
(109).

**Orden de canales.** `FUN_0046ACD0` usa `0x6474C4/C5/C6` como R/G/B, con
ambiente `0x646BC0/0x647568/0x64755C` y niebla `0x6468A0/0x647574/0x647560`; el
byte `0x30` no participa. Por tanto el `payload` es `0x00BBGGRR`
(`byte0 = R`), no `0x00RRGGBB`. `0x301FBAE1` es naranja `(225,186,31)` en el
motor y `(31,186,225)` en el port: el cian es el intercambio R/B. La mano
original medida `(161,80,11)` es la base multiplicada por
`(0,716; 0,430; 0,355)`, factores ≤1; el máximo rojo del original (224) queda
por debajo de la base (225), así que **no hace falta ninguna rampa de luz**.

**Comparación de grupos.** `0x301FBAE1` (255), `0x301F9000` (146) y
`0x309B6800` (54) comparten flags `0x05`, comando de `0x20` B y función de luz;
388 de los 615 polígonos tienen vértices en más de una subparte y el grupo no
es una región contigua. Las cuatro extremidades (7 polígonos cada una) son islas
de vértices y todas son `0x301FBAE1`. La única diferencia relevante es el valor
del `payload` y su decodificación.

**Residual.** Los 40 registros de subparte tienen `+4 = 0`; `+6` vale −1 en
tres y la suma de `(+6 + 1)` es 617 en los 37 restantes, dos más que los 615
polígonos; los rangos `+8/+A` particionan exactamente los 334 vértices. El port
asigna por rango de vértices y dibuja los 615; el residual no afecta al color.

**Correcciones.** S-19 §9.1 (rampa) queda refutada: la comparación era entre
`0x309B6800` en el port y `0x301FBAE1` en el original. S-23 §4 corrige
`AARRGGBB` por `0x00BBGGRR`. S-24 §6.6 descarta H1 (reescritura del `payload`)
y H2 (atmósfera cálida no documentada). El comentario de `actor_scene.c` que
llama «hocico/manos naranja» a `0x309B6800` describe el resultado permutado del
port.

**Veredicto.** Origen demostrado; no se toca el renderer. El arreglo (cambiar
la decodificación R/B en `actor_scene.c`) se propone como S-26, con capturas
DX11 y aceptación del usuario. Sin cambios de porcentaje: MAP7 10/15 = 67 %,
barra principal 10 % (1/10). Línea base: 572 + 15 checks, 0 fallos.

## 2026-12-11 - 0.0.0 - S-24: matriz del nodo, descriptor de comandos y medición de la ruta de color (solo investigación)

**Objeto.** Cerrar los dos escritores que S-22 dejó abiertos (`[obj+8]+0xE0` y
`obj+0x24`), buscar una vía alternativa de medición dinámica y revisar las dos
hipótesis de S-23 para el grupo `0x301FBAE1`. Sesión **solo de investigación**:
no se modifica el renderer, el ejecutable, los assets ni el `.DFX`/`.VFX`.
Informe completo en
`docs/reports/scene/S24_ACTOR_NODE_MATRIX_AND_RUNTIME_MEASUREMENT.md`.

**Matriz y descriptor.** `[obj+8]+0xE0` es un puntero a una única matriz `3x3
int16` estática en `0x65CD60` (BSS), instalada por `FUN_004046CC`
(`0x404ADC-0x404AE2`) y rellenada por `FUN_0046DD40`; no es una matriz por nodo
ni un escalar. `obj+0x24` es el descriptor de comandos del slot de doble búfer,
escrito en `0x424B7F` dentro de `FUN_00424A93`. `FUN_0047C599` y `FUN_00480E4C`
usan `+0xE0` como escalar en otras estructuras y quedan descartados.

**Medición dinámica.** No hay vía disponible: `rea doctor` no encuentra Hopper,
Ghidra ni IDA; `rea execute-rizin-command` responde `capability_unavailable`
(`ERR_REA_WINDOWS_NATIVE`) y `rea debug-with-rizin` exige Linux (`/proc`). Sin
traza no se pueden leer `0x6474C4`, `0x646854`, `0x6468A0` ni el estado de mezcla
del fotograma 428. El registro de luz del nivel sí se puede derivar: `[g+4]+0`
ambiente, `+0x40..42` atmósfera por defecto `(90,20,20)` y `+0x48..4A` atmósfera
del actor `(36,6,8)`.

**Color.** La hipótesis (a) de S-23 (mezcla alfa del `0x30`) queda descartada:
el emisor escribe `+0xB = 0x30` como constante y `FUN_0046ACD0`/`FUN_0046AA14`
solo tocan los bytes RGB. El emisor por defecto del actor es `FUN_00425010`
(`[g+0x4C9C]`); los 506 polígonos no texturizados (flags `0x05`) usan tres
colores por vértice con el `payload` como color base y `FUN_0042D6D7` es una
variante (bit `0x100`). Con la atmósfera del nivel la fórmula multiplicativa no
puede subir el rojo por encima de 90, así que el color base efectivo de los 255
polígonos de `0x301FBAE1` no es el del fichero (H1); la niebla cálida (H2)
exigiría un registro no documentado. La cifra `(224,111,47)` de S-19 no aparece
en las capturas archivadas: el naranja real es ~`(161,80,10)` y el cian del port
`(30,186,224)`.

**Pruebas.** `port/build.ps1 test` -> `exit=0`, suites finales `572 checks, 0
failures` y `15 checks, 0 failures`; al no haber cambios de código son línea
base, no validación de una corrección. Sin cambios de porcentaje: MAP7 10/15 =
67 %, barra principal 10 % (1/10).

## 2026-12-10 - 0.0.0 - S-23: constructor de la lista expandida de poligonos del actor (solo investigacion)

**Objeto.** Cerrar el bloqueo de S-22: localizar el constructor de la tabla de
poligonos expandidos del actor (`obj[+8] -> +0xE0`) y resolver `payload -> color
base`. Sesion **solo de investigacion**: no se modifica el renderer, el
ejecutable, los assets ni el `.DFX`/`.VFX`. Informe completo en
`docs/reports/scene/S23_ACTOR_EXPANDED_POLYGON_CONSTRUCTOR.md`.

**Medido sobre el binario.** La lista expandida es una lista de comandos que el
objeto emite por puntero (`+0x4C98 = 0x4258BD`, `+0x4C9C = 0x425010`,
instalados por `FUN_0043DC3A`) en el descriptor de comandos `obj+0x24`
(`{cuenta, cursor, fin}`, comandos desde `+0x0C`) y encadenada por codigo de
profundidad en la tabla `0x64FF00 + obj->0x14 * 0x6000` (`0xC00` entradas de 8 B,
inicializada por `0x465530`). `FUN_00471E5F` carga la matriz de luz del nodo
(`+0x88..+0x98`) y el pivote de `[modelo+4]`, y `FUN_00471552` recorre subpartes
y poligonos de 12 B llamando al emisor. Queda por atribuir el escritor de
`[obj+8]+0xE0`.

**Color base.** Poligono plano: el dword `payload` se copia tal cual a
`0x6474C4`. Poligono texturizado: el color base es `[registro UV+0xC] =
0x34808080`. El emisor no reordena los bytes: el dword llega a `cmd+8` y Glide lo
interpreta como `0xAARRGGBB`, luego el byte alto es alpha (`0x30`/`0x34`) y la
lectura `0x00RRGGBB` del port es correcta. No hay permutacion pendiente.

**Lo que no se cerro.** El grupo `0x301FBAE1` es `(31,186,225)` con el orden ya
demostrado y la formula es multiplicativa, asi que no puede llegar a
`(224,111,47)`; el defecto esta en que color base usa el original para esos 255
poligonos (mezcla alfa del `0x30` o remapa de material), lo que exige traza
dinamica. Por el criterio de la sesion no se toca el renderer.

**Pruebas.** `port/build.ps1 test` -> `exit=0`, suites finales `572 checks, 0
failures` y `15 checks, 0 failures`; al no haber cambios de codigo son linea
base, no validacion de una correccion. Sin cambios de porcentaje: MAP7 10/15 =
67 %, barra principal 10 % (1/10).

## 2026-12-09 - 0.0.0 - Sincronización documental posterior a S-22

**Objeto.** Corregir la presentación pública y las referencias históricas tras la reconstrucción de iluminación de S-22, sin alterar código ni porcentajes.

- Actualizados `README.md` y `README_ES.md` para resumir S-20, S-21 y S-22 y dejar claro que la iluminación Q12 todavía no está implementada porque falta localizar el constructor y resolver el color base.
- Actualizado `docs/PROJECT_STATUS.svg` al hito S-22 y a la fecha 2026-12-09. Se mantienen MAP7 10/15 = 67 % y progreso principal 1/10 = 10 %.
- Corregido `ROADMAP.md`: se retira la interpretación errónea de `shade` como brillo, la paleta aproximada deja de ser el siguiente paso y el foco técnico pasa al constructor de polígonos expandidos. Pose propia y *depth buffer* permanecen como pendientes separados.
- Añadida rectificación explícita a `docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md` y `PROJECT_STATE.md`, preservando el registro histórico de S-21 y señalando qué conclusiones fueron supersedidas por S-22.
- `docs/PROJECT_STATUS.md` y `docs/TECHNICAL_DOCUMENTATION_INDEX.md` ya reflejaban S-22 y no requerían cambios.

Solo documentación; sin cambios de código, assets, ejecutable ni porcentajes. Publicado directamente en `dev/gex`.
## 2026-12-09 - 0.0.0 - S-22: color por vertice y `shade` del actor de MAP7 (solo investigacion)

**Objeto.** Cerrar el bloqueo de color que dejo S-21: localizar el constructor de
los triangulos expandidos (`instancia+8 -> +0xE0`) y reconstruir como calcula el
color final y el `shade` por vertice. Sesion **solo de investigacion**: no se
modifica el renderer, el ejecutable, los assets ni el `.DFX`/`.VFX`. Informe
completo en `docs/reports/scene/S22_VERTEX_COLOR_LIGHTING.md`.

**Medido sobre el binario.** `FUN_004258BD` (emisor instalado por `FUN_0043DC3A`)
carga una normal por vertice y llama a `FUN_0046ACD0`. La formula, en punto fijo
Q12 y por canal, es: `d_k = max(0,(L_k·n)>>12)`;
`i_c = min(0x1000, amb_c + (sum M[c][k]·d_k)>>12)`; `c_c = (base_c·i_c)>>12`;
`c_c += ((atm_c-c_c)·fade)>>12`. La luz solo oscurece; la atmosfera es el unico
termino que puede aclarar o tenir. No existe `color * shade / 255`.

**El `shade` es un indice de normal.** La tabla `0x558800` esta inicializada en
`.data`: 244 normales unitarias Q12 de 8 B por entrada (indices 0..243).
`tuxgex2_` usa 166 indices distintos (maximo 241); el byte `+6` del vertice de
12 B indexa esa tabla. El port lo ignora, y ahi esta la causa de que no reproduzca el sombreado.

**Registros.** Poligono de 12 B: `int16 v0,v1,v2; u8 normal; u8 flags; u32
payload` (banderas `0x05`/`0x07`). El bit `0x02` marca texturizado: el payload es
un offset a un registro UV de 16 B cuyo `+0xC` es el color, constante
`0x34808080`. Sin ese bit el payload es un dword de color que el port lee como
`0x00RRGGBB`; el orden de canales no queda demostrado y S-21 §8 descarta toda
permutacion global.

**Lo que no se cerro.** La ruta del actor (`FUN_00470F96 -> 0x469E70`) transporta
tres colores ya calculados; el constructor `obj[+8][+0xE0]` que los produce no se
localizo (20 escritores de `+0xE0` revisados sin atribucion). Sin el no se puede
resolver el payload a color base ni medir luz/atmosfera del fotograma 428. Por el
criterio de la sesion **no se toca el renderer**: implementarlo con valores no
medidos seria introducir constantes arbitrarias.

**Pruebas.** `port/build.ps1 test` -> `exit=0`, todo en 0 fallos (linea base
S-21). Captura DX11 con la camara/fotograma de S-19 y comparacion con
`s19_port_final.ppm`: medias `(31,90,32,57,37,58)` frente a
`(31,87,32,56,37,56)`, 967 pixeles distintos de 518 400 (0,187 %), todos en el
cielo; cero diferencias en el actor.

Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

## 2026-12-08 - 0.0.0 - S-21: fidelidad de material, color e iluminacion del actor de MAP7 (solo investigacion)

**Objeto.** Seguir la hipotesis de S-19 (una «tabla de color/luz de 256 entradas»
en la ruta de dibujo de actores `0x471552`) para explicar por que el grupo
`0x301FBAE1` sale cian en el port y naranja en el original. Sesion **solo de
investigacion**: no se modifica el renderer, el ejecutable, los assets ni el
`.DFX`/`.VFX`, y no se anade ninguna dependencia. Informe completo en
`docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md`.

**Medido sobre el binario.** La tabla en `0x555158` es un `float` por entrada con
valor `min(2*i,255)` (0,0; 2,0; ... 255,0): una **rampa de brillo x2**, no una
paleta de color/luz. Es exactamente la que `geometry.c` ya implementa en
`color_byte_to_vertex()`. `FUN_00471552` **no resuelve color**: consume un registro
de triangulo ya expandido (tres posiciones absolutas + tres colores por vertice en
`+0x14/+0x18/+0x1C`) construido aguas arriba por `instancia+8 -> +0xE0`; ese
constructor (pose + material/luz) no se localizo. El descriptor de modelo de
`tuxgex2_` no lleva paleta (`+0x08`, `+0x0C`, `+0x2C` = 0; `+0x20` no son normales;
`+0x28 = 0x15B86` apunta a geometria, no a 256 colores). El campo `shade` por
vertice (`vertice+6`) es sombreado real que el port ignora (el grupo `0x301FBAE1`
tiene 227/53/240... variando dentro del poligono).

**Veredicto.** La hipotesis de la tabla de 256 colores en `0x471552` queda
**descartada**: el color se resuelve por vertice aguas arriba y no hay un
discriminador por grupo (los siete comparten `flags = 0x05FF`) ni una permutacion
global que produzca el naranja a la vez para los dos grupos naranjas. No se
implementa una correccion a ojo; se propone una **paleta medida** (media de region
de los siete grupos en la referencia 1024x768, fotograma 428) como aproximacion
para una sesion futura. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra
principal 10 % (1/10). Pendientes de S-19 que siguen abiertos: constructor de
`instancia+8 -> +0xE0` (material/luz por vertice, antes llamado «tabla de color/luz»),
pose propia de `tuxgex2_`, depth buffer.

## 2026-12-08 - 0.0.0 - S-20: auditoria de compatibilidad con pcrecomp (solo investigacion)

**Objeto.** Decidir si `sp00nznet/pcrecomp` (MIT, HEAD `a23ba8b`, 385 ficheros)
puede acelerar o mejorar el port DX11 de Gex. Sesion **solo de investigacion**:
no se integra nada, no se compila nada, no se modifica el renderer, el
ejecutable ni los assets, y no se anade ninguna dependencia. Informe completo en
`docs/reports/S20_PCRECOMP_COMPATIBILITY_AUDIT.md`.

**Medido sobre el binario.** `GEX3D.EXE` (EU, SHA-256 `d0932549...3886`): 132
imports de 7 DLL, con 38 funciones de `glide2x.dll` y **cero** de
`DDRAW`/`D3D*`/`OPENGL32`. Gex renderiza solo con Glide 2.x: pcrecomp no
implementa Glide en ninguna parte (0 coincidencias en 385 ficheros), asi que su
capa `gpu3d`/`d3d6`/`win32hle` (COM de Direct3D/DirectDraw) no tiene punto de
enganche en este ejecutable.

**Evidencia positiva y pequena.** `tools/disasm/callgraph.py` de pcrecomp,
alimentado con nuestras cotas `analysis/EU/functions.tsv`, reproduce
**exactamente** nuestro grafo de llamadas: 5 090 aristas a nivel de funcion,
5 090 comunes, 0 exclusivas de cada lado. Valida reproducibilidad, no anade
cobertura. `tools/pe/debug_symbols.py`: 0 % de atribuciones (release sin
asserts). `lift32.py`/`disasm32.py` no ejecutables aqui (falta Capstone y no se
instalo): la calidad del lifting no se mide ni se afirma.

**Veredicto.** No se integra. La interseccion util es documental: `docs/GPU3D.md`
como lista de comprobacion de estados de z para el pendiente de *depth buffer*
de S-19. La unica carencia real del port que `gpu3d` modela es la cadena de
mipmaps (`d3d11_texture.c` usa `MipLevels = 1`), que se resolveria como trabajo
propio. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 %
(1/10). Los pendientes de S-19 (tabla de color/luz de 256 entradas, pose propia
de `tuxgex2_`, depth buffer) siguen abiertos.

## 2026-12-07/08 - 0.0.0 - S-19: fidelidad visual de los actores de MAP7 (anfitrion, antorchas y farolas)

**Sintoma y metodo.** La referencia real del menu original de PC (1024x768,
`GEX3D.EXE` con nGlide y `gdigrab`) mostraba al anfitrion con moteado oscuro,
zonas negras y el smoking deformado, ademas de antorchas y farolas que no
coincidian. S-19 audita la cadena de dibujo de actores antes de tocar codigo y
compara cajas y medias de color de region (el muestreo de Glide es de 16 bits
con dithering). Ningun color se ajusta a ojo: cada constante sale de una medida
documentada en `docs/reports/scene/S19_MAP7_ACTOR_FIDELITY.md`.

**Siete correcciones.**

1. **Color plano en tres vertices.** `gex_emit_project` copia TRES colores (uno
   por vertice) y `geometry.c` los aplica por esquina; `actor_scene.c` pasaba
   `&p->color`, de modo que los vertices 1 y 2 leian los dos dwords siguientes
   del registro (campos del poligono y poligono vecino) y salian casi negros.
   Ese era el moteado de S-18. Ahora se pasa un array de tres colores iguales.
2. **Centinela de textura.** Los 506 poligonos planos se emitian con **textura
   0** y el atlas del nivel contiene la textura 0 del `.VFX` (un muro gris), que
   el shader multiplicaba sobre la piel. Se introduce
   `GEX_ACTOR_NO_TEXTURE` (`0x3FFF`), que la aplicacion excluye del atlas.
3. **Orden del modelo.** Sin z-buffer el orden decide la oclusion. Se midieron
   las tres variantes: bucket descendente y ascendente tapan el hocico y las
   manos naranjas; el orden del modelo (el del `.DFX`) los deja encima, como el
   original. `scene_level.c` ya no reordena el sufijo de actores.
4. **Ancla.** Vuelve a ser el origen de la pose medida `(2850,175,22)`, que
   proyecta a los pies, `(634,598)` de 1024x768 = `(317,299)` de 512x384. La
   retroproyeccion de S-18, `(2641,99,0)`, caia en la esquina del encuadre.
5. **Escala 3/4.** La pose trazada es la de la **escultura `gex_____`** e
   incluye la escala de su objeto, asi que el esmoquin heredaba el tamano de la
   escultura: **206x450 px** frente a **148x333** de la referencia. La escala se
   aplica sobre el ancla (el pie, que no se mueve) y la caja queda en
   **150x330 px**, dentro de 2 px del original.
6. **Tinte medido de los texturados.** El dword `+0xC` de los 109 registros UV
   es constante (`0x34808080`): no hay color por poligono texturado. La camisa
   `463`/`465` es blanca en el `.VFX` y la referencia la muestra rosa
   `(198,114,132)`; se aplica el factor medido `(0,78/0,45/0,52)` como
   `GEX_ACTOR_HOST_TINT` y solo al anfitrion.
7. **Llama de la antorcha: pivote y billboard.** Los cuatro triangulos de llama
   de `tork____` (los unicos `mode = 1` de MAP7) llevan en el registro de
   subparte un vector local `+0x0C` de `(0,-17,187)` / `(0,-12,187)` que el port
   ignoraba, y en el original son billboards de cara a la camara. Sin el vector
   la llama quedaba a la altura del poste; sin billboard, de canto (una astilla
   palida). Ahora el vector se lee y se aplica en los modelos sin pose, y los
   triangulos `mode = 1` se proyectan sobre el plano de la camara por su
   centroide: la llama se ve entera sobre la boca (area proyectada 534 y 440
   px2).

**Antorchas y farolas.** Colocacion y geometria correctas (dos `tork____` en
`(4098,585,384)` y `(4098,-284,384)`; cuatro `slim____` en `(3640,1270,97)`,
`(4276,-1094,97)`, `(5766,3325,-290)` y `(6272,2599,-290)`; 38 y 95 poligonos
por instancia, 380 triangulos las cuatro farolas). Con el pivote y el billboard
la llama ya esta sobre la boca; el tono sigue mas claro que el original
(`(183,136,66)` frente a `(170,83,56)`), y el poste de la farola es grueso y
oscuro en el original y fino y verde en el port. Ambas diferencias apuntan a la
modulacion de material/luz del motor, no a geometria ni colocacion.

**Pendientes documentados con medidas.** (a) La tabla de color/luz del motor que
resuelve los siete colores planos: `0x301FBAE1` sale cian `(31,186,225)` donde
el original es naranja, y ninguna permutacion de bytes ni bit de flags lo
explica (los siete grupos comparten `flags=0x05FF` y el payload no es puntero).
(b) La pose del propio `tuxgex2_`: la actual es la de la escultura, y por eso el
actor mira al publico en vez de al fondo del local. (c) El tono final de la
llama y del cesto de la antorcha (misma familia que (a)). (d) El depth buffer
sigue sin introducirse: la oclusion se resuelve por orden.

**Pruebas.** `port/build.ps1 test` en verde; `test_actor_scene` con **768
comprobaciones y 0 fallos** (caja del anfitrion, 506 planos + 109 texturados,
color identico en los tres vertices y, por antorcha, llama sobre la boca y area
proyectada > 400 px2) y `test_actor` con **103** (pivote `+0x0C` de
`tork____`, cero en `slim____` y `dork____`). El nivel sigue emitiendo 249
hojas, 2339 triangulos y 80 de cielo.

**Porcentajes sin cambios.** MAP7 10/15 = 67 %; barra principal 10 % = 1/10.

## 2026-12-05 - 0.0.0 - S-18: actores dinamicos de MAP7 en DX11 (Gex de esmoquin y OVNI)

**Sintoma y metodo.** S-17 habia concluido que el OVNI no existia y que todas
las clases de personaje tenian una sola subparte. S-18 reabre el caso con tres
fuentes nuevas: la tabla de objetos de 48 B de `MAP7.DFX` (`+0x0C` yaw,
`+0x10` posicion 3xint16), un volcado en ejecucion del array de 40 subpartes del
anfitrion y una traza de 280 muestras de la orbita del OVNI. La colocacion del
anfitrion se reconstruye por retroproyeccion y se declara como tal. No se toca
la camara, la geometria, el cielo ni las texturas ya validados.

**Anfitrion `tuxgex2_`.** Clase `0xCD068`, modelo `0xCD0CC`: **334 vertices,
615 poligonos, 40 subpartes**, radio 298, texturas `319/441/444/446/463/465` y
506 poligonos con color plano. La escultura central `gex_____` de
`(2850,175,22)` es estatica y no es el anfitrion. La pose idle sale de 40
registros de 32 B (base 3x3 Q12 por columnas + 3 int32 de posicion de mundo) y
se aplica a los vertices locales. El ancla `(2641,99,0)` se obtiene
retroproyectando `(480,364)` de la referencia sobre `z=0` con la camara del
fotograma 428; es una reconstruccion documentada (el anfitrion no esta en la
tabla de objetos).

**OVNI `dork____`.** Clase `0xD0834`, modelo `0xD0884`: 96 vertices, 186
poligonos, 1 subparte, radio 715; registro `0x988C` en `(8692,-11413,-398)` con
yaw `-2048`. La orbita medida tiene 280 muestras (32 848-59 980 ms, 25 Hz):
primer pase de 121 muestras (290 fotogramas), hueco de dibujo de **14,57 s**
(874 fotogramas) y segundo pase de 159 muestras (381 fotogramas). El port usa
`muestra = (frame-414)*5/12`, dibuja en 414-703, oculta en 704-1577 y vuelve en
1578-1958. La primera muestra cae al final del vuelo.

**Farolas y antorchas.** Cuatro `slim____` en `(4276,-1094,97)`,
`(5766,3325,-290)`, `(6272,2599,-290)` y `(3640,1270,97)`: son farolas, no el
Gex (correccion a S-17). Dos `tork____` en `(4098,585,384)` y
`(4098,-284,384)` con el flipbook `565..569`/`570..574`, un fotograma por
actualizacion desde el 414.

**Implementacion.** `gex/actor_scene.h` y `src/scene/actor_scene.c` (mallas,
pose, orbita, flipbook y conversion de color), con `actor_pose_gex.h` y
`actor_orbit_dork.h` generados. La capa se emite al final, despues del nivel y
del menu; el sufijo se retira antes de re-emitir y `actor_triangles` se resetea
al reconstruir la emision. El reloj avanza con la trayectoria; con el menu
detenido solo se re-emite la capa de actores. La aplicacion prioriza las 43
texturas de actor en el atlas y anade `--actor-frame N` para capturas
reproducibles.

**Verificacion.** `test_actor_scene` con **741 comprobaciones**: recuentos
(615+380+76+186), puerta del reloj (0 en el 413, 1257 en el 414), ancla del
anfitrion `x=[414..567] y=[74..381]`, hueco del OVNI en el 704 (1071
triangulos) y flipbook (414: 565/570; 415: 566/571). Suite completa en verde.
Capturas DX11 reales en 414, 428, 600, 704 y 1620.

**Alcance.** MAP7 sigue en **10/15 (67 %)** y la barra principal en **10 %
(1/10)**: los actores entran en el entregable 8 ya contado y el encuadre exacto
del menu sigue abierto. **Pendiente:** ciclo completo del idle, depth buffer
para oclusiones, encuadre del menu, pantalla inferior del televisor y
navegacion funcional.

## 2026-12-01 - 0.0.0 - S-17: comportamiento dinamico de MAP7 (llamas, Gex y el supuesto UFO)

**Sintoma y metodo.** S-16 dejo la escena de MAP7 visualmente cerrada, pero sin
auditar que se mueve de verdad en el menu: llamas, animacion de Gex, objetos
voladores del cielo y el resto de actores. S-17 graba el ejecutable original a
640x480 y 30 fps durante 8.03 s (241 fotogramas) y mide cada region con MAD e
imagenes exactas, aislando al actor para no atribuir a una figura el movimiento
de otra. La estructura se contrasta con `MAP7.DFX`/`MAP7.VFX`, leidos en copia.
No se repite la investigacion de S-14/S-15/S-16 y no se aproxima geometria.

**Llamas: flipbook de 5.** La antorcha del menu tiene **exactamente 5 imagenes**
en 90 fotogramas consecutivos y la secuencia avanza siempre `0 1 2 3 4 0` (las
repeticiones `4,4`, `1,1`, `0,0` son fotogramas duplicados por la captura,
nunca un salto atras): un paso por fotograma dibujado, sin interpolacion ni
temporizador propio. La estructura lo confirma: `tork____` (23 v / 38 p / 3
subpartes) tiene la subparte 0 como soporte (texturas 562/563/564, opacas) y las
subpartes 1 y 2 como **dos quad billboard aditivos** (`mode = 1`) con las
texturas **565** y **570**, separadas exactamente 5. `MAP7.VFX` contiene diez
registros consecutivos `565..574` identicos en formato (ARGB_1555), tamano
(8x16) y ratio: dos ventanas de 5. La llama de nivel `370` es una textura unica
de 32x32 y **no** anima; no se le inventa una secuencia.

**UFO: resultado negativo.** El recorte del cielo (380x130 durante 90
fotogramas) es estatico: MAD consecutiva maxima **0.665**, mediana **0.000**,
solo 3 imagenes exactas (ruido de compresion) y **0 pixeles brillantes**. No
hay platillo, objetos voladores ni particulas; las estrellas son los tiles
`325..365` que S-15 ya emite.

**Gex: dos figuras, una anima.** La figura central de espaldas tras el
televisor es **estatica** (recorte 150x150: 5 imagenes en 241 fotogramas, MAD
maxima **1.03**). El **anfitrion de esmoquin** del borde derecho **anima de
forma continua** (142 imagenes distintas en 241, MAD hasta **52.5**, 190 tramos
de cambio): giros de cabeza y tronco, perfil/frente y boca. El menu reproduce la
pose idle del anfitrion. Todas las clases de personaje tienen **1 subparte**, asi
que lo visible **no** es articulacion de subpartes; el mecanismo exacto
(transformacion rigida del actor o sustitucion de textura/UV) no esta probado.
Queda corregida la atribucion anterior: el recorte `x=568..640` llamado "Gex de
pie" contenia al anfitrion, no a la figura central.

**START.** El rotulo alterna entre la textura 600 (lavanda, media RGB 27,24,45)
y la 604 (roja, 51,8,1) en tramos de 9-10 fotogramas (aprox. 0.32 s): es el
parpadeo del elemento seleccionado, medido pero no implementado para no alterar
el fotograma estatico validado.

**Inventario.** 151 registros de objeto de 48 B: 115 con clase, 16 clases y 36
vacios. Clases: 55 `tvbutn__`, 21 `tork____`, 8 `armsm___`, 6 `tvmenu__`, 5
`treburn_`, 4 `tile____`, 4 `slim____`, 3 `speaker_`, 2 `guard___`, y una de
`loadtv__`, `taxi____`, `start___`, `password`, `dork____`, `ctrlbutn`,
`bobbox__`. El registro solo tiene clase (`+0x00`) y dos offsets a la tabla de
stride 12 (`+0x04`, `+0x20`); no contiene base ni posicion.

**Implementacion y pruebas.** Nuevo modulo portable `gex/flame.h` +
`port/src/asset/flame.c` (ventanas de flipbook), campo `mode` en
`gex_actor_uv` (`port/include/gex/actor.h` y `port/src/asset/actor.c`) y
`port/tests/test_flame.c` con **144 comprobaciones** (ciclo, errores, estructura
de `tork____` y familia `565..574` del `.VFX`), registrado en `build.ps1`.
`build.ps1 test` completo en verde. La captura DX11 final es **byte a byte
identica** a la de S-16 (1 555 200 bytes, 0 diferencias): camara, geometria,
cielo, texturas, chromakey y composicion no cambian.

**Alcance.** Sin correspondencias nuevas de ByteMatch (implementacion portable,
no byte a byte). MAP7 se queda en **10/15 (67 %)** y la barra principal en
**10 % (1/10)**. Bloqueado: la colocacion de actores (base Q12 + posicion) no
esta en el `.DFX` y el trazador aun no la ha devuelto; quedan abiertos la
identidad de clase del anfitrion, el mecanismo de su animacion y el parpadeo de
START.

## 2026-11-30 - 0.0.0 - S-16: chromakey del original, topologia 7x5 y limites visuales de MAP7

**Sintoma y metodo.** S-15 dejo abiertas cinco preguntas sobre la fidelidad
visual de MAP7: estrellas, guirnalda de luces, orden de los 7 paneles
especiales, chromakey y encuadre. S-16 las cierra por evidencia, sin repetir la
investigacion de S-14/S-15 y sin aproximar geometria. No se ha modificado
ningun ejecutable, asset ni fichero de la instalacion original.

**Chromakey: mecanismo.** El arranque del menu (`FUN_004634f8`) fija
`grChromakeyMode(1)` y `grChromakeyValue(0)`. El emisor por poligono
(`FUN_004659da`) consulta el formato del registro de textura y solo apaga el
chromakey para ARGB_4444 (`0x0C`, que trae alfa) y para el formato 0; YIQ_422
(`1`) y ARGB_1555 (`0x0B`) lo mantienen activo. La clave se reduce a la palabra
de 16 bits 0x0000 y el texel se compara ya expandido, con alfa: solo cae el
texel **totalmente transparente** (alfa 0 y RGB 0), no cualquier negro.

**Chromakey: implementacion y resultado.** Nuevo
`gex_vfx_format_uses_chromakey` en `port/include/gex/vfx.h` +
`port/src/asset/vfx.c` (1 para YIQ_422/ARGB_1555, 0 para ARGB_4444 y
desconocidos). El banco (`port/src/asset/vfx_texture.c`) deja el recorte en el
canal alfa: ARGB_1555 con palabra 0x0000 -> 0, el resto -> 255; YIQ_422 ->
255; ARGB_4444 conserva el alfa decodificado. El atlas
(`port/src/render/d3d11_texture.c`) usa el alfa muestreado tambien para esos
formatos. En MAP7 los rotulos `600..607` tienen el bit de alfa a 1 en sus 4 096
texeles y **no** se recortan; solo cinco sprites (`5`, `403`, `417..419`) llevan
fondo de palabra 0. La captura final difiere de la de partida en **3 pixeles de
518 400** (borde de una hoja del decorado que pasa de negro opaco al fondo, el
recorte que hace el original); el resto es identico: el original tambien pinta
opacas la pantalla del televisor y la ventana, y el fondo negro de los rotulos
es original, no un artefacto del port.

**Topologia 7x5.** Cada panel tiene 35 vertices y 48 triangulos = 24 celdas de
una rejilla 7x5. El orden no es uniforme: fila-mayor en los paneles 0, 1, 2 y
4-9; la columna 0 va **primero** en los paneles 10-15 (`v0..v6`) y **al final**
en el panel 3 (`v28..v34`). Se valida con un volcado independiente y con
`test_map7_grid_topology` en `port/tests/test_sky.c` (16 paneles, 24 celdas,
48 triangulos usados una sola vez). La emision de S-15 no cambia: ya era
correcta.

**Estrellas y guirnalda.** La clase `starz___` existe en el banco pero no esta
colocada entre los 151 objetos: las estrellas del menu van pintadas en los
tiles del cielo (`325..365`) que S-15 ya emite. La guirnalda de luces no existe
en MAP7: ninguna de las 19 clases es de luces, `tvmenu__` tiene un unico modelo
de 8 vertices, `tvbutn__` 20 modelos de 4/8 vertices y las capturas original y
del port no la muestran. Se documenta como no reproducible y no se implementa.

**Encuadre.** La camara de S-15 no se toca; la comparacion ampliada de la zona
del televisor mantiene la composicion.

**Pruebas.** `build.ps1 test` completo en verde (exit 0); `test_sky` pasa a
**564 comprobaciones** (+34) y `test_vfx` a **3 636** (+15), con la regla de
formato, los rotulos opacos, el cielo opaco, los cinco sprites recortados y el
alfa intermedio de ARGB_4444. Capturas en GPU real con
`gexloop.exe --level MAP7.DFX --camera-path --menu --frames 900
--screenshot ... --screenshot-frame 880`.

**Alcance.** Sin correspondencias nuevas de ByteMatch (implementacion portable,
no byte a byte). MAP7 se queda en **10/15 (67 %)** y la barra principal en
**10 % (1/10)**: se cierran preguntas con evidencia, pero no se anade un
elemento visual nuevo verificado.

## 2026-11-28 - 0.0.0 - S-15: el cielo original de MAP7 se dibuja en el renderer DX11

**Sintoma y metodo.** S-14 dejo el cielo **localizado** (lista BG de 16 paneles en
la cabecera del `.DFX`) pero fuera del port; el menu seguia con un degradado
aproximado. S-15 lo **integra** en `gex_scene_level` y lo valida con ejecucion
real en GPU. No se ha re-investigado el formato ni la cadena del emisor: se parte
del contrato cerrado en S-14 y solo se resuelven los dos datos que faltaban para
emitir.

**La matriz de emision, confirmada.** `FUN_0040172B` llama a
`FUN_004013A0(*(param_2 + 0x70), ...)`; `param_2` es la camara y `*(param_2+0x70)`
es el byte `0xE0`, la **misma matriz de emision que usa el nivel** (`cam+0xE0`).
`FUN_004013A0` lee sus 9 `int16` y las traslaciones `+0x14/+0x18/+0x1C` con `>>4`,
que equivalen a los `emit_t` del port ya en valor final. El cielo se proyecta con
la matriz del fotograma **tal cual**, sin escalas extra.

**Vertices absolutos.** Los vertices del banco son coordenadas del nivel
(x de -21 903 a 21 344, y de -21 515 a 21 612, z de -4 516 a 7 326); la posicion
del panel (+-16 000) y el radio son datos de **culling**, no un desplazamiento.
Sumarlos duplicaba la distancia y sacaba el cielo de la escena.

**Implementacion.** Nuevo modulo portable `port/include/gex/sky.h` +
`port/src/scene/sky.c`: carga y valida el banco (cuenta <= 64 paneles, tablas
dentro de la imagen, indices y punteros UV acotados; cuenta 0 = nivel sin cielo,
como AZTEC16), emite **un comando por triangulo** en orden del banco con
`gex_emit_project`, color medido `0x25808080`, `opcode 0x24` y mezcla opaca, y
recoge las texturas usadas. Descarta el triangulo si un vertice lleva recorte por
profundidad y aplica el descarte de pantalla del original (solo si los tres
vertices quedan fuera por el mismo lado); los que cruzan el borde se emiten y los
recorta el rasterizador. `gex_scene_level` gana un sistema de **capas**:
`[fondo diagnostico][cielo][nivel ordenado][rotulos]`, con
`gex_scene_level_set_sky`, `scene_layer_prefix`/`scene_strip_layers`/
`scene_apply_layers` y contadores nuevos (`sky_triangles`, `sky_skipped`,
`sky_panels`, `sky_textures`); `triangles` sigue midiendo solo el nivel. El menu
ordena solo el tramo del nivel. CLI: `--no-sky` retira la capa; `--backdrop
gradient` queda como diagnostico **detras** del cielo y ya no puede ocultarlo.
El atlas sube a **512 entradas** (16 392 B de constant buffer) para cubrir 231
del vuelo + 41 del cielo + 8 del menu = 280.

**Datos emitidos (MAP7).** 16 paneles, 48 poligonos por panel (**768
triangulos**), 35 vertices, ningun panel oculto, radios 8 747..8 871 y las **41
texturas** `325..365`, todas usadas. El sol (`350..363`) esta en los paneles 4 y 8
(los que miran a `+X`). No se han inventado quads, celdas ni animaciones: los 7
paneles con topologia distinta se dibujan con sus triangulos verificados.

**Verificacion.** `build.ps1 test` completo en verde; `test_sky` (nuevo) aporta
**530 comprobaciones** (banco sintetico, panel oculto, descartes por profundidad y
pantalla, errores de formato y rango, banco real de MAP7, emision con la matriz de
referencia del fotograma 0 y con una camara sintetica al sol, AZTEC16 sin BG).
`test_scene_level` (14 902) y `test_camera_path_scene` (2 907) se adaptan al
prefijo del cielo; la pose final pasa de 65 a **89** texturas distintas.
`gexloop.exe` dibuja MAP7 con DX11 en GPU: **20** triangulos de cielo en el
fotograma 0, maximo **184** en el 57, **80** en la pose final (428) y el sol
emitido en 2-4 triangulos durante el vuelo (maximo 16 en el 210, 14 en el 428,
tapado por la sala). Capturas revisadas: cielo morado del atardecer con
estrellas, sin huecos, e identico con `--backdrop gradient` detras (no asoma).

**Alcance.** No se toca ningun ejecutable, asset ni fichero de la instalacion
original: todo se lee en copia. ByteMatch **no registra correspondencias**: `sky.c`
es una reimplementacion portable en C11, no una reconstruccion byte a byte; el
informe sigue en 0,00 %. El panel de progreso mantiene la barra principal en
**10% (1/10)**, porque el hito 2 sigue parcial; MAP7 sube de 9/15 a **10/15
(67%)** al cerrar el fondo real. Nuevo informe:
`docs/reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md`. Los dos README (`README.md`
en ingles y `README_ES.md` en espanol) y el panel SVG se sincronizan con este
estado en un commit de documentacion aparte.

**Pendiente.** Orden de celdas de los 7 paneles especiales; origen de las
estrellas (se ven, salen de los propios tiles, pero no se ha aislado la malla);
guirnalda de luces; encuadre exacto del menu; `u16` auxiliares del registro UV y
chromakey del original, ambos sin confirmar.

## 2026-11-23 — Organización de documentación técnica\n\n- Movidos los informes U1, S1–S3 y R4 desde la raíz a `docs/reports/`, agrupados por línea de investigación.\n- Movidas las auditorías documentales y de parches a `docs/audits/`.\n- Añadido un índice técnico y actualizado el README para mantener una entrada clara.\n- Se conservan íntegros los contenidos y el historial Git; no se modifica código, assets ni datos del usuario.\n\n## 2026-11-23 — Barra de progreso hacia la primera build jugable DX11

- Añadida una barra principal al dashboard con hitos verificables hasta la primera build jugable.
- Línea base: 1 de 10 hitos completados (10%); los hitos parciales no suman.
- Documentados los diez criterios de aceptación en `docs/PROJECT_STATUS.md`.
- README y ROADMAP enlazan y explican la nueva métrica.
- Se mantienen intactos los porcentajes independientes por subsistema y el archivo histórico.

## 2026-11-23 — Reestructuración de la presentación pública y del panel de progreso

- README reorganizado como presentación del objetivo, estado real, funcionalidades y mejoras futuras.
- ROADMAP convertido en hoja de ruta pública por etapas; el detalle técnico anterior se conserva íntegro en `docs/archive/ROADMAP_TECHNICAL_2026-11-22.md`.
- Panel SVG renovado con seis áreas, porcentajes trazables y estados legibles. No se publica un porcentaje global engañoso.
- Metodología nueva en `docs/PROJECT_STATUS.md`: inventarios, fórmula, estados y evidencias por subsistema.
- Copias íntegras previas preservadas en `docs/archive/`: README, ROADMAP, metodología v3.6 y SVG v3.6.
- No se han eliminado archivos ni modificado código del port.

# CHANGELOG

## 2026-11-24 - 0.0.0 - S-14: el "fondo 2D" del menu de MAP7 es un anillo de 16 paneles de cielo

**Sintoma y metodo.** S-13 dejo cerrado el fondo del menu con una hipotesis ("textura
estirada del grupo `331..333`/`342`") y una limitacion ("falta el emitter y su
tabla"). Para cerrarlo se habilito por fin el carril nativo que llevaba meses
bloqueado: **WSL2 Ubuntu + JDK 21.0.12.1 + Ghidra 12.1.4 PUBLIC + REA 6.7.0**,
instalacion local al usuario, sin `sudo`, variables solo de sesion. Verificado:
`rea doctor --provider ghidra` da **`healthy:true`** y `rea inspect` acepta
`GEX3D.EXE` como **PE32 x86** (`image_base 0x400000`, 2 725 procedimientos,
2 052 cadenas). La restriccion x86-64 era de las releases de REA en Windows, no
del motor. Todo el trabajo sobre una copia verificada (SHA-256
`7a9b6851...3e8254`); originales intactos. Detalle del entorno en
`docs/REA_WINDOWS_ENABLEMENT.md` seccion 8.

**El hallazgo: no era 2D ni una textura estirada.** La cabecera de nivel del
`.DFX` contiene pares `(cuenta, puntero)`; el par `+0x20`/`+0x24` vale
**(16, 0x45CC)** y apunta a un banco de **16 registros de 24 B**. Cada registro
es un panel de cielo: `{u16 flags(bit0=oculto), u16 = 48 poligonos, u32 ptr
vertices, u32 ptr poligonos, s16 x, s16 y, s16 z, u16 radio, u16 = 35
vertices}`. Cada panel es una rejilla **5x7 = 35 vertices** de 8 B
(`{s16 x,y,z, u16 pad}`, `v = fila*5 + col`) y **24 quads = 48 triangulos** de
12 B (`{u16 v0,v1,v2, u16 flags, u32 uv_ptr}`). Los 16 paneles rodean el centro
del nivel `(-4364, -3239)` con radio ~8 765 y separacion ~18-22 grados: un
cilindro. Se dibujan **todos** cada frame; no hay animacion ni fotograma.

**Emisor localizado y decompilado.** `FUN_0043DD7A` (frame) registra el pase BG
en `+0x4CA4` (`FUN_0040172B`) y lo invoca; el pase recorre los 16 registros,
salta los ocultos, fija la matriz por panel, hace culling con el radio y llama
a `FUN_004013A0`; este proyecta cada triangulo y lo encadena como comando
**`0x24`** de 36 B (3x `(x,y)` + 3x `(uv,textura)`) en el buffer 2D del frame;
`FUN_004659DA` lo rasteriza con `grTexSource` (`0x467563`) + `grDrawTriangle`
(`0x46781B`/`0x46782F`). El registro UV (12 B) lleva `(u8 u, u8 v)` por vertice
y la **textura en `u16 +0x06`**; el rasterizador la lee en `cmd + 0x1A`.

**Texturas.** Las **41** texturas `325..365` se usan **todas**, en ventanas de
**4x6 celdas** por panel; el **sol** esta en el bloque `350..363` de los paneles
8 y 4 (los que miran a `+X`). `hideBG`/`unhideBG` alternan el bit 0 del primer
`u16` de cada registro; `FUN_005357A8` opera sobre la otra lista BG
(`+0x78`/`+0x7C`, objetos de 48 B).

**Verificacion.** 768 triangulos leidos del `.DFX`; 16 registros coherentes con
bloques contiguos de 856 B (`polys - verts = 280`, `polys + 48*12 = verts` del
siguiente; el registro 17 con stride 24 ya cae en la tabla de vertices del panel 0).
Montaje del panorama con las 41 texturas, comparado con la captura del menu
(`%TEMP%\s14_sky_panorama.png` como evidencia local, fuera del repo).
Descartados con codigo: `FUN_0043306A` (quad de pantalla), `FUN_00433A17`
(glifos 3D), `starz___` (malla sin textura y no colocada en `0x7CCC`).

**Alcance.** Investigacion **estatica**: no se modifica el port, ni `gex_comp2d`,
ni assets, ni el ejecutable. El panel de progreso **no cambia** (S-14 no completa
ningun hito ni entrega producto; criterio conservador de
`docs/PROJECT_STATUS.md`). Nuevos documentos:
`docs/reports/scene/S14_MAP7_MENU_BACKGROUND.md` y
`docs/TECHNICAL_DOCUMENTATION_INDEX.md`. Tras la reorganizacion documental del
remoto (commit `6b7c472`), se repararon **62 enlaces relativos** de documentacion
activa hacia los informes movidos a `docs/reports/scene/` (S1/S2/S3),
`docs/reports/u1/`, `docs/reports/r4/` y `docs/audits/`; `docs/archive/` se
conserva intacto como instantanea historica.

**Pendiente.** Orden de celdas de 7 paneles con topologia de vertices distinta;
integrar los 24 quads por panel en `gex_comp2d`; origen de las estrellas
(`starz___` existe pero no esta colocado).

## 2026-11-22 - 0.0.0 - S-13: el compositor 2D del ejecutable, reconstruido y cableado

**Sintoma y metodo.** S-11 dejo el fondo del menu como un color plano medido;
faltaba recuperar las rutinas 2D originales y dar al port una capa 2D
reutilizable para cualquier nivel, sin tocar la geometria 3D que ya funciona.
Metodo: analisis estatico del PE32 x86 con `llvm-objdump` 22.1.8 (volcado
completo en `s13_dis.txt`, 391 745 lineas) mas las mediciones publicadas
(`U1F_RESULTADOS.md`, `U1G_RESULTADOS.md`, `U1H_RESULTADOS.md`). REA 6.7.0 sigue
instalado pero `rea doctor --json` da `healthy:false`
(`missing_analysis_engine`, `GHIDRA_INSTALL_DIR is not set`), asi que no hay
descompilador ni traza en vivo.

**El original no tiene una sola rutina 2D: son cinco caminos.** Reconstruidos
uno a uno: rectangulo solido `0xF0` (constante `0x64FB40`, handler
`0x00469268`), rectangulo de interfaz `0x00432DD1`, quad texturado `0x2C`/`0x24`
(textura en `word[+0x1A] & 0x3FFF`), glifo `0x00432BBD` sobre `FONT.3DF` y linea
`0x40` (`0x004FF06F`). El dispatcher usa `idx = (opcode & ~3) - 0x20` con mapa en
`0x00469765` y doce punteros en `0x00469735`.

**El `0xF0` explica el fondo del vuelo, no el del menu.** Es un clear solido de
512x384 reencadenado como ultimo comando del frame (`0x462240..0x4622AB`), que
coincide con el (8,9,40) medido durante el vuelo; el degradado del menu es otra
capa.

**Los tiles 325..365 no son una rejilla 1:1.** Se volcaron los 41: todas opacas
(`fmt=1`, alfa media 255), **cada tile con un degradado vertical entero**, con
`325`/`365` planos e identicos ((8.3,8.1,41.0)), `358..361` (32x32) brillando
hacia abajo con el disco solar en `361`, y `327`/`362`/`363` verdes. Descartadas
con evidencia: tabla literal en `.data`/`.rdata` (los «aciertos» son palabras
altas de VAs `0x5501xx` o rampas en `0x179Fxx`; no existe ningun inmediato
`$0x145`/`$0x16d`/`$0x16e`), `GEX.DFX` (hits en slots pares `mod 12`, indices de
vertice), la lista de poligonos de MAP7 (ninguno referencia 325..365) y el
emparejamiento vertical (no encadena; el mosaico por indice descendente da
7,39,20,12,22,77,119,5, no monotono). Hipotesis de trabajo: el cielo del menu es
una textura estirada del grupo `331..333`/`342`; falta el emitter.

**Correccion.** Nuevo compositor portable `port/include/gex/comp2d.h` y
`port/src/scene/comp2d.c`: cinco primitivas (`gex_comp2d_rect`,
`gex_comp2d_quad`, `gex_comp2d_glyph`, `gex_comp2d_line`) mas dos conveniencias
(`gex_comp2d_tiles`, `gex_comp2d_vertical_gradient`), todo en pixeles logicos,
`z = 0` y con `GEX_COMP2D_NO_TEXTURE = 0x3FFF`. Nuevo
`gex_emit_output_copy`/`gex_emit_output_prepend` en `gex/emit.h` (copia
profunda y prepend sin reordenar, con `seq` renumerado y `fog_pass_count`
recontado). Nueva `gex_scene_level_set_backdrop` (`gex/scene_level.h`), que
guarda copia propia y prepende en cada re-emision. Nueva opcion
`gexloop.exe --backdrop gradient`, con las tres paradas medidas por S-11
(filas logicas 32/80/176) y la correccion del factor 2 de
`color_byte_to_vertex` (el comando lleva la mitad del valor medido). El fondo se
prepende **una sola vez** (`backdrop_in_emit`, que se limpia al reconstruir la
emision) y `add_menu` ordena solo el tramo del nivel: sin eso el menu salia con
128 triangulos de fondo duplicados (1 998 -> 1 870) y el degradado, con `z = 0`
y clave minima, podia quedar delante de la escena. Al sustituir o retirar el
fondo se quitan del frente los triangulos viejos.

**Verificacion.** `test_comp2d` nuevo: **148** comprobaciones, 0 fallos. Nuevo
`test_backdrop` en `test_scene_level`: copia independiente, prepend en las
primeras posiciones, no duplicacion al anadir el menu, sustitucion, retirada y
geometria regenerada; `test_scene_level` **14 899** comprobaciones, 0 fallos.
Suite completa 0 fallos;
sanitizers O0/O2/ASan/UBSan **TODO OK**. Captura real con GPU hardware
(`s13_menu_bg.ppm`, 960x540): en la fila logica 32 el original mide
(15,10,51) y el port (14,10,50); en la 80, (29,10,74) y (28,10,74) (desviacion
de +-1 por la division entera). Sin regresion: con `--backdrop off`, que es el
valor por defecto, la emision del nivel es identica.

**Pendiente.** El fondo del menu sigue siendo una aproximacion documentada (el
original usa los tiles texturizados con estrellas y sol); la guirnalda de luces
del menu aun no se reproduce; el banding RGB555 del original no se replica (el
port es de 8 bits); el encuadre del menu sigue siendo distinto (27.6). Para
cerrarlo hace falta descompilar el emitter, lo que requiere Ghidra + JDK 21
(`docs/REA_WINDOWS_ENABLEMENT.md`).

## 2026-11-21 - 0.0.0 - S-12: las «superficies blancas» de MAP7 eran texturas fuera del atlas

**Síntoma y método.** En el vuelo congelado aparecían grandes superficies
**lisas y claras** (blanco, lavanda, rosa) que parecían «volúmenes inflados» y
«geometría sin material», sobre todo en las poses 1, 36, 69, 101 y 166. El
método fue separar **datos** de **camino D3D11**: se construyó un rasterizador
software (`s12_raster.c`, 512×384) que replica el *vertex shader* y el *pixel
shader* del port (UV afín, escala por lado mayor, tabla de color `0x555158`,
alfa solo para `ARGB_4444`, modos de mezcla por comando, orden de pintor sin
*depth buffer*). Software y GPU coinciden casi píxel a píxel, así que el defecto
**no está en D3D11** sino en los datos que se le entregan.

**Causa raíz demostrada.** `--textures-final` construía el atlas con las
texturas del **fotograma final** (65 índices en MAP7) mientras el port dibuja
**todo el vuelo**. En la muestra 133 la pose usa **97** índices distintos:
**64 no estaban en el atlas** y afectaban a **1 030 de los 1 834 triángulos**
(56 %). El *pixel shader* no falla cuando el índice no está en la tabla: dibuja
el **color por vértice sin textura** (`color = input.color`), que es exactamente
el bloque liso claro observado. La geometría era correcta; el material no.

**Corrección.** `port/src/app/i4_main_win32.c`: el conjunto del vuelo se calcula
**siempre**; `--textures-final` pasa a ser un recurso que solo se aplica cuando
el vuelo **no cabe** en el atlas (y entonces se avisa por `stderr` de que los
fotogramas intermedios se quedarán sin textura). En MAP7 el vuelo son **231**
índices y con las ocho texturas del menú (600..607) **239 ≤ 256**
(`GEX_D3D11_TEXTURE_MAX_ENTRIES`), así que siempre cabe. No se tocan shader,
atlas, UV, mezcla, orden, cámara, proyección, BSP, niebla ni color.

**Medición de la mejora** (misma pose, mismo binario, antes vs. después, área
lógica 512×384; MAD = diferencia media absoluta por canal 0..255):

| Pose | MAD antes→después | Píxeles que cambian (>12) |
|---|---:|---:|
| 1 | 18,25 → **0,00** | 23,68 % → 0 % |
| 36 | 41,22 → **0,00** | 40,34 % → 0 % |
| 69 | 45,29 → **0,00** | 43,00 % → 0 % |
| 101 | 39,05 → **0,00** | 36,82 % → 0 % |
| 133 | 6,73 → **0,00** | 8,42 % → 0 % |
| 166 | 28,14 → **0,00** | 28,96 % → 0 % |
| 225 | 0,23 → **0,00** | 0,38 % → 0 % |
| 278 | 7,93 → **0,00** | 8,12 % → 0 % |
| menú | 0,00 | 0,01 % |

Atlas: pose 133 **2 986×130 (65 texturas)** → **4 080×326 (231)**; menú
**4 026×130 (73)** → **4 066×326 (239)**.

**Verificación.** Dos invariantes nuevos en `test_texture_usage`
(`port/tests/test_camera_path_scene.c`): el vuelo cabe en el atlas y cabe con
las ocho texturas del menú; `test_camera_path_scene` **2 877→2 879**
comprobaciones. Suite completa **0 fallos**; sanitizers O0/O2/ASan/UBSan
**44/44 TODO OK**. Capturas reales 960×540 con GPU hardware en
`--camera-path-freeze 1/36/69/101/133/166/225/278` y menú, antes y después.
**Sin regresión en la ruta por defecto:** las capturas sin `--textures-final`
de las poses 36, 166 y 278 son **byte-idénticas** a las de S-11 (SHA-256).

**Hipótesis descartadas (con evidencia).**

- **El cian de la papelera no es un defecto.** Los 21 polígonos con vértices
  `0x0E8FFF` son una papelera de mimbre: las texturas **86/87/88** (32×64,
  `ARGB_4444`) son **grises** (mimbre), y el color lo pone el vértice. Con el
  orden del `.DFX` (`AARRGGBB`) `0x0E8FFF` = **RGB(14,143,255)**, un azul de
  bolsa de basura; la tabla `0x555158` satura G a 255 y deja el cian. El objeto
  tiene además marrones (`0x51352F`, `0x281A17`) y negro (`0x000000`) en la
  base. La modulación `texel × color de vértice` es la fórmula del original ya
  validada (§19.11, §25); no se cambia.
- **El borde negro dentado de la colina (pose 101)** aparece igual en el
  original (t≈8,5 s de la grabación). No es un artefacto del port.
- **El sangrado del atlas** no puede ser la causa: `atlas_layout` +
  `blit_with_border` replican un texel de borde alrededor de cada textura.
- **Faltan texturas en la pose del menú**: falso; con 239 entradas la
  cobertura es del 100 % y el `tex=0` restante es el panel sintético del menú
  (`src=0..11`, color `0xFF08080C`), intencional.
- **El renderer no usa *depth buffer*** (orden de pintor, 1 123/1 123
  triángulos en el mismo orden que el original): no se cambia en esta tanda.

**Limitación documentada.** REA **no está instalado en este host**
(`docs/REA_WINDOWS_ENABLEMENT.md`), así que no hay traza en vivo del ejecutable:
la evidencia son el código estático del repo, las mediciones ya publicadas
(`U1F_RESULTADOS.md`, `U1G_RESULTADOS.md`) y la grabación real del original
(`gdigrab`, 640×480, 38 s). Tampoco hay sincronía exacta pose↔fotograma (fps
variable), por lo que la comparación con el original es por hitos visuales.
Detalle en `docs/D3D11_FIRST_SCENE_PLAN.md` §28.

## 2026-11-20 - 0.0.0 - S-11: el fondo de MAP7 era azul de marca; el original limpia a (8,9,40)

**Síntoma y método.** Auditoría visual de MAP7 contra capturas **reales** del
ejecutable original (grabación externa `gdigrab`, 640×480, 38 s: vuelo
≈6,3–15,9 s y menú estático 16,2–30 s; 60 fotogramas a 5 fps, 48 a 30 fps y una
pasada de 10 fps sobre la parada). El port pintaba de azul `(51,51,204)` todas
las zonas donde el original tiene cielo/fondo: esquinas del vuelo y todo el
marco del menú. No era geometría ausente (S-10 ya lo había descartado con
249 hojas y con 1483): era el color de limpieza.

**Medición del original.** En el vuelo el fondo es **plano** y vale
`(8,9,40)`, medido en las cuatro esquinas y en las bandas de cielo de los 60
fotogramas; el valor no cambia con la pose ni con la cámara. En el menú el
original **no** limpia a un color plano: monta un fondo 2D de interfaz con
degradado morado/azul y estrellas, medido de `(15,10,51)` en `y=40` a
`(46,10,118)` en `y=220`.

**Hallazgo en el `.VFX`.** `MAP7.VFX` tiene **652 texturas**; las **325..365**
son ese atlas de fondo (gradiente + estrellas, tiles de 16×16 y 32×32) y sus
medias reproducen el degradado medido (352≈`y=40`, 353≈`y=60`, 333≈`y=100`,
354≈`y=120`, 356≈`y=160`, 357≈`y=180`, 344≈`y=220`). Barrida la tabla de
polígonos del nivel completa (`s11_probe3`: **16 292 polígonos**, 9606
vértices) se comprueba que usa 320..324 y 366..370 y **ningún polígono
referencia 325..365**. Por tanto el fondo 2D de la interfaz **no se puede
emitir con el BSP**: no es geometría del nivel. El tile 325 es además plano y
vale `(8,8,41)`, que coincide con el fondo del vuelo.

**Corrección.** `gex_scene_background_rgba()` y las constantes
`GEX_SCENE_BACKGROUND_R/G/B` (8/9/40) en `port/include/gex/scene_level.h` y
`port/src/scene/scene_level.c`; `port/src/app/i4_main_win32.c` limpia con esa
función en lugar de `{0.2f,0.2f,0.8f}` y lo imprime como `clear color:
RGB(8, 9, 40)`. No se tocan cámara, proyección, BSP, culling, atlas, UV,
mezcla, orden, niebla ni el intercambio R/B.

**Medición de la mejora.** Cobertura del color de fondo sobre el área lógica
720×540: pose 225 pasa de 109 615 px (**28,19 %**) a 239 215 px (**46,14 %**);
menú de 37 285 px (**9,59 %**) a 166 905 px (**32,20 %**). Menú contra el
fotograma real del original: MAE 44,72→**39,79**, MSE 3869,5→**3002,5**,
PSNR 12,25→**13,36 dB**.

**Verificación.** Nueva `test_background_color` (9 comprobaciones: ida y vuelta
a byte 8/9/40, alfa 1, descarte explícito del azul anterior, rango 0..1);
`test_scene_level` 14 848→**14 857** comprobaciones, 0 fallos. Suite completa
**0 fallos**; sanitizers O0/O2/ASan/UBSan **44/44 TODO OK**. Capturas reales
960×540 con GPU hardware en `--camera-path-freeze 1/36/69/101/133/166/225/278`
y menú.

**Limitación documentada.** El encuadre del menú sigue difiriendo del original.
La cámara de reposo **sí** está medida (fila `# estable 69042 2243 487 196 -29
0 2842` del TSV = muestra 427, la que congela el port), pero el original no
expone la cámara del menú renderizado. Se descartó que fuera solo focal
(simulación ×1,405 sobre el centro lógico: el televisor se acerca en tamaño,
pero la composición sigue desplazada y la estatua queda cortada); no se toca
cámara ni proyección sin una medición nueva. Detalle en
`docs/D3D11_FIRST_SCENE_PLAN.md` §27.

## 2026-11-19 - 0.0.0 - S-10: la visibilidad BSP de MAP7 confirmada y cableada sin predicados

**Hallazgo principal.** La premisa de partida («`scene_visible_all` dibuja
todas las hojas») **no describe el estado real**: desde S-3 (commit `86c7e3b`)
los modos con cámara (`gex_scene_level_load_camera` y
`gex_scene_level_load_camera_path`) pasan `cam_ctx` a `gex_bsp_walk`, y el
recorrido aplica la prueba de esfera de los seis semiplanos original además del
predicado. `scene_visible_all` era un predicado redundante que siempre
devolvía 1; el culling ya era real. Lo demuestra el experimento de control:
poniendo `cam=NULL` en esa misma llamada vuelven las **1483** hojas (vista
diagnóstica) y **1818** triángulos en la pose final, frente a **249** hojas y
**1722** triángulos con la cámara.

**Algoritmo original (recapitulación, ya documentado en S-2).** DFS con pila;
por nodo, esfera (centro `+0x00/+0x02/+0x04`, radio `+0x06` sin signo) contra
seis semiplanos: fila 0 de A con corte lejano `cam+0x5C` y tolerancia `-r`,
filas 1-2 de A y 0-1 de B con tolerancia `-r`; la fila 2 de B no se compara.
A/B se construyen desde el marco local y `M = transpose(O)`; `O` sale de la
cadena Euler Z→Y→X (`0x46DD40`→`0x46E643`). Orden de hijos por
`d = ((camPos·N) >> 12) − distance`, con `sar` y wrap de 32 bits. Hoja cuando
`(tipo & 1) == 0`. Todo ello ya está en `port/src/bsp/bsp.c`.

**Correcciones de S-10.**

- `port/src/scene/scene_level.c`: eliminado el predicado `scene_visible_all`.
  Los dos recorridos pasan `visible = NULL`; la visibilidad la decide solo
  `cam_ctx` (el original no tiene predicado adicional). El modo diagnóstico
  sigue recorriendo las 1483 hojas y se documenta como tal.
- `scene_emit_with_camera` reconstruye la cadena de orientación sobre una copia
  local (`gex_cam_update`) antes del recorrido y de la emisión: el original
  ejecuta `0x46DD40`→`0x46E643`→`0x405C41` antes de `0x401C00`, y la escena ya
  no depende de que el llamador haya actualizado A/B, `a_cam` y `b_cam`.
- `port/include/gex/scene_level.h`: corregido el comentario obsoleto que
  afirmaba que la visibilidad era «todas las hojas»; `leaf_count` pasa a
  «hojas visibles del BSP».
- `port/src/app/i4_main_win32.c`: la aplicación imprimía las estadísticas del
  fotograma **inicial** (siempre `leaves=307`, `triangles=1123`), lo que
  alimentó la confusión en las capturas de S-5/S-9. Ahora rotula ese bloque
  como `(initial frame)` e imprime `frozen pose stats` tras
  `--camera-path-freeze N` (y el resumen final incluye `leaves=`).

**Pruebas.**

- Nueva `test_map7_visibility_flight` en `test_scene_level`: reproduce los 18
  fotogramas medidos (conteos y primeras 16 hojas), verifica que el conteo
  cambia con la cámara, que el conjunto visible es estrictamente menor que las
  1483 hojas, que la pose final da 249 hojas / 1722 triángulos, que una cámara
  con A/B/`a_cam`/`b_cam` vacíos da el mismo resultado (cadena reconstruida) y
  que dos escenas independientes producen la misma lista.
- Suite completa de `port`: **0 fallos**. Sanitizers O0/O2/ASan/UBSan: **TODO OK**.
- Capturas reales 960×540 con GPU hardware en `--camera-path-freeze
  1/36/69/101/133/166/225/278` y menú final: 307/1123, 402/1676, 455/1730,
  122/414, 353/1834, 166/787, 127/414, 119/437 y 249/1722 (1742 con menú).
  Control todas-las-hojas vs. cámara: PSNR medio 24,45 dB (36), 26,03 (69),
  29,37 (278) y 37,86 (menú final); la diferencia es exactamente la roca y los
  edificios lejanos que el original no dibuja.
- Sin regresión: las capturas posteriores son byte-idénticas a las de S-9
  (PSNR infinito en las ocho poses); modo diagnóstico intacto (1483 hojas,
  7802 triángulos).

**Pendiente / no demostrado.** La comparación píxel a píxel con el framebuffer
original en poses intermedias sigue sin captura de referencia; el rectángulo 2D
de fondo `0x64FB40` (clear azul en las esquinas) y la pantalla inferior del
televisor (`311` tapa `368`) siguen abiertos y no son de visibilidad BSP.

## 2026-11-19 - 0.0.0 - S-9: oscuridad general de MAP7 corregida (tabla de color de Glide)

El vuelo de MAP7 salía más oscuro que el original, sobre todo en las sombras.
No era la niebla, ni el orden, ni las texturas: el motor original **no entrega a
Glide el byte de color del comando**, sino el flotante de una **tabla de 256
entradas en `0x555158`** con `tabla[i] = min(2·i, 255)`.

**Prueba.** La tabla se leyó del ejecutable (0→0,0; 1→2,0; 20→40,0; 127→254,0;
128→**255,0**; 255→255,0) y se localizaron sus usos: en la ruta de nivel,
`0x467d85`–`0x467dbf` construyen el color del vértice justo antes de
`grDrawTriangle` (`0x467e5b`); la ruta 2D usa la misma tabla con
`grConstantColorValue4`. El orden es **byte crudo → niebla (`0x46B727`) → tabla →
vértice**. Un arnés de 32 bits con el `glide2x.dll` real (nGlide 2.10) midió que
el driver usa el flotante como **0..255 sin normalizar** y lo trunca (0,5→0;
1,0→0; 127,5→127; 255→255; 510→255). Por tanto el color efectivo del original
es `min(2·byte, 255)/255`; el port hacía `byte/255` (mitad de brillo hasta 127 y
más oscuro aún por encima, porque el original satura en blanco desde 128).

**Corrección.**

- `port/src/geometry/geometry.c`: `vertex_from_triangle` aplica la tabla a R/G/B
  (alfa intacto) al construir el vértice, **no en `emit`**: el registro de
  comando y `gex_emit_triangle.color` siguen siendo byte-exactos frente al
  original.
- El panel sintético del menú se entrega como su mitad exacta (`0xFF08080C`)
  para que la pantalla conserve `0xFF101018`; el panel está fuera de encuadre.
- No se tocan niebla, intercambio R/B, escala de texturas, atlas, cámara, orden,
  scissor ni mezcla.

**Pruebas.**

- Nueva `test_color_table` con los valores medidos; actualizados `test_geometry`,
  `test_d3d11_mesh`, `test_d3d11_pipeline`, `test_menu` y `test_scene_level`.
  `test_geometry` añadido a la matriz de sanitizers.
- Suite completa sin fallos; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- Capturas reales 960×540 en poses congeladas (`36/69/101/133/166/225/278`):
  luminancia media 34,3→45,0; 27,0→37,7; 33,9→45,1; 32,3→45,9; 38,5→53,5;
  43,5→57,4; 48,2→65,3. El centro sube entre el +62 % y el +100 %; el blanco
  puro se queda en ≤ 0,38 % (brillos de la llama), sin perder detalle.
- 231 texturas en el vuelo y 239 con el menú (cobertura 100 %); menú, logo y
  llama sin regresión (`test_menu` 223, `test_actor` 80).

## 2026-11-18 - 0.0.0 - S-8: atlas de MAP7 completo y ancho del atlas corregido (superficies lisas del vuelo)

Las zonas que durante el vuelo de cámara salían lisas, grises o sin textura no
eran geometría ausente ni triangulación incorrecta: eran **texturas que no
estaban en el atlas** y un **atlas mal dimensionado**. La emisión, los índices,
los vértices, las UV y el orden de dibujo se conservan intactos.

**Causa 1: el atlas solo admitía 128 entradas.** El vuelo completo de MAP7 usa
**231 índices distintos**; la aplicación pedía las 128 más usadas y el resto
quedaba fuera de `gex_tex_entries`. El pixel shader, cuando no encuentra el
índice, devuelve el color por vértice (ya con niebla) y alfa 1: una superficie
plana. Medido sobre el triángulo ganador en 512×384: hasta el 17,0 % de los
píxeles cubiertos en `samples=101` (28 302 px), 29 771 en `69`, 9 782 en `166`.

**Causa 2: `atlas_layout` devolvía el ancho de la última fila.** Con 128
texturas la fila 0 medía 4 070 px y la última 1 278, así que el atlas se creaba
de 1 278 px y las texturas de la fila ancha se escribían y muestreaban fuera de
rango (envolviendo a otras filas). Corrupción latente desde el Módulo 4C, que
empeoró al pedir 231.

**Correcciones.**

- `GEX_D3D11_TEXTURE_MAX_ENTRIES` 128 → **256**, array HLSL
  `gex_tex_entries[512]` y constant buffer de 8 208 B (< 64 KiB). Se piden las
  **231** texturas del vuelo: cobertura **100 %** (239 con el menú).
- `atlas_layout` devuelve el **ancho máximo** de fila.
- Nueva opción `--camera-path-freeze N`: avanza exactamente N muestras y congela
  la cámara para capturas reproducibles.

**Pruebas.**

- Suite completa de `port` sin fallos; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- `test_d3d11_pipeline` **504 comprobaciones, 0 fallos**, con la nueva
  `test_texture_set_multiatlas` (130 texturas 32×32, dos filas: ancho 4 080,
  alto 68, texeles verificados en la fila 0 y la 1).
- Atlas real: `1278×260` → **`4080×326`**; menú 239 texturas, atlas `4066×326`.
- Capturas reales 960×540 con GPU hardware y pose congelada
  (`samples=36/69/101/133/166/225/278`): cambian entre **36,4 % y 47,0 %** de los
  píxeles; en `101` el muro de los grafitis pasa de bloques lisos a textura
  legible. Menú y llama sin regresión (`test_menu` 223, `test_actor` 80).

**Límites.** No se toca la oscuridad general: sigue abierta la escala RGB 0..2
de Glide frente a 0..1 (§ 19.11). El patrón de bloques de la hierba está en las
propias texturas 64×64 YIQ_422 y no es defecto del port.

## 2026-11-18 - 0.0.0 - S-7: mezcla de renderizado por comando (llama aditiva de MAP7)

La mezcla deja de ser un estado global: se elige **por comando**, como en el
original, y se aplica por tramos contiguos de índices. La cámara, la
profundidad, el orden de dibujo, el scissor, el menú y la niebla no se han
tocado.

**La regla** (`gex_emit_blend_for_command`, medida en `0x46558A`):

- comandos sin el bit `0x04` o sin el `0x02` → `ALPHA (1,5,4,0)`;
- modo de textura 0/1: con textura ARGB_4444 → `ALPHA`; sin alfa →
  `ADDITIVE (1,4,4,0)`;
- modo 2 → `ERASE (0,6,0,0)`; modo 3 → `ADDITIVE_ALPHA_OFF (1,4,0,0)`;
- modo > 3 → `ADDITIVE`.

El menú (flags 0) y la pasada de niebla (`GEX_EMIT_F_FOG_PASS`) conservan
`ALPHA`. El formato no se adivina: la aplicación pasa a
`gex_scene_level_set_alpha_textures` **todos** los registros del `.VFX` con
`format == 12` (ARGB_4444). En MAP7 son **103**, incluidas las texturas 185,
234 y 241 de los otros comandos `0xB6`, que siguen en alfa.

> Corrección de transcripción: la cuádrupla de borrado es **`(0,6,0,0)`**
> (`ZERO`/`INV_DEST_COLOR`), no `(0,0,6,0)` como se escribió en algunas notas
> de las rondas de 2026-11-12. El valor correcto es el que ya estaba en el
> desensamblado de `0x465859`/`0x4659CA`.

**Cómo viaja el estado.**

- `gex_emit_triangle` gana `opcode`, `texture_mode` y `blend`;
  `gex_emit_subdivide` recibe el modo para que los subtriángulos lo hereden y
  `gex_emit_assign_blend` reasigna la mezcla en cada re-emisión (incluidas las
  428 muestras de la trayectoria).
- `gex_geometry_build` construye **tramos contiguos** (`gex_geometry_run`) con
  el mismo modo, saltando los triángulos clipeados sin partir el tramo y sin
  cambiar el orden.
- `gex_d3d11_pipeline_draw` hace `OMSetBlendState` + `DrawIndexed` por tramo.
  Una malla sin tramos recibe un tramo `ALPHA` completo: el comportamiento
  anterior se conserva.
- Cinco estados D3D11: `ALPHA`, `ADDITIVE`, `OPAQUE`, `ERASE` y
  `ADDITIVE_ALPHA_OFF`. `pipeline->blend` sigue siendo el alias de
  `blends[GEX_BLEND_ALPHA]`.

**Resultado en MAP7.** 1 123 comandos → **1 117 `ALPHA` + 6 `ADDITIVE`** (los 6
de la textura 370, opcode `0xB6`, modo 1, `ARGB_1555`), en **11 tramos**. El
negro del fondo de la llama deja de tapar el muro y la planta, y los píxeles
luminosos suman sobre el escenario.

**Pruebas.**

- Suite completa de `port` sin fallos; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- `test_level_emit`: `test_blend_rule` (las siete filas de la regla, menú y
  niebla) y `test_map7_blend` (1117 + 6 sobre el `.DFX` real).
- `test_geometry`: tramos, clipeado que no los parte, fallback y fallo de
  reserva. `test_d3d11_mesh`: copia, validación y rechazo de tramos
  incoherentes. `test_d3d11_pipeline`: `test_blend_runs` mide píxeles (negro
  aditivo ≥253 sobre blanco; el mismo texel en alfa 116..122; rojo aditivo
  250/128; en alfa 193..199/57..63) y cuenta dos `DrawIndexed` para dos tramos.
  `test_camera_path_scene`: 6 aditivos en el fotograma 0, consistencia tras 428
  muestras e idempotencia.
- Capturas reales 960×540 con GPU hardware, mismo comando y fotograma 1000
  contra el baseline `9ecb09d`: sin menú **56 997 px** distintos, todos dentro
  del bbox de la llama (`x 279..839`, `y 38..495`); con menú, de los 8 861 px
  del menú solo cambian **170**, y los 170 caen dentro de ese bbox. Fuera de la
  llama, **0 px** de diferencia.

**Límites.** Regla medida sobre nGlide 2.10, no sobre el SST-1. La escala RGB
0..2 y el intercambio R/B siguen abiertos y no se han tocado. `ERASE`, `OPAQUE`
y `ADDITIVE_ALPHA_OFF` están implementados y probados de forma sintética, pero
MAP7 no los ejercita.

## 2026-11-17 - 0.0.0 - S-6: auditoría visual de MAP7; el panel del menú se ordena con el nivel y el port recorta a la zona lógica

Auditoría del fotograma de referencia de MAP7 comparando original y port en el
**mismo encuadre** (512×384, `samples=428`, `pos=(2243, 487, 196)`,
`euler=(-29, 0, 2842)`), con el texto del menú a ±1 px entre los dos
ejecutables. La cámara y la corrección UV de S-5 **no se han tocado**.

**Dos correcciones (las dos con prueba de regresión):**

1. **El parche plano `(16,16,24)` era el panel del televisor, no el suelo.**
   El port añadía la escena del menú **después** del ordenado del nivel, así que
   el panel `tvmenu__` (`MENU_PANEL_COLOR 0xFF101018`, 12 triángulos sin UV) se
   dibujaba el último y tapaba el tercio inferior derecho de la pantalla. El
   original ordena el actor con la **misma** clave de bucket que el nivel,
   `(maxz >> 2) + 4·layer`, descendente: panel `146..291` (en la zona visible,
   `277..291`), suelo tex 265 `193..242`, rótulos `134..135`. Por eso el
   original muestra suelo donde el
   port mostraba el parche.
   - Corrección: `gex_menu_emit_part` con `GEX_MENU_PART_PANEL` (12 triángulos
     sin textura) emitido **antes** de `gex_emit_sort` y `GEX_MENU_PART_LABELS`
     (8 texturados) **después**, siguiendo las dos rutas medidas en el binario
     (`0x4718CF` panel / `0x470F96` texturada). `gex_menu_emit` sigue emitiendo
     los 20 (compatibilidad).
   - Verificación en captura: los 9 puntos muestreados del panel coinciden
     **exactamente** con la captura sin menú y la región de los rótulos es
     **idéntica** a la de S-5 (0 px distintos de 17 550).
   - Se probó primero a ordenar **todo** el menú con el nivel: los rótulos
     quedaban negros (tapados por `poly#116`, clave 25..39). De ahí la separación en
     dos partes.

2. **Límites laterales: el port dibujaba fuera de la zona lógica.**
   El original dibuja en una superficie de 512×384 y no tiene framebuffer fuera
   de ella. En una ventana 960×540 (factor 1,40625, bandas de 120 px) el port
   tenía geometría en **29 941 px** de la banda izquierda y **35 680 px** de la
   derecha, de 64 800 cada una.
   - Corrección: `ScissorEnable = TRUE` en el rasterizador y
     `RSSetScissorRects` en `gex_d3d11_pipeline_set_target`, con el rectángulo
     de `gex_d3d11_pipeline_logical_rect` — **la misma matemática del vertex
     shader** (`scale = min(vw/rw, vh/rh)`, centrado, bordes hacia fuera con
     floor/ceil y acotados al destino).
   - Verificación en captura 960×540: **0 px** de geometría en las dos bandas y
     **0 px distintos** dentro de la zona lógica respecto a la captura anterior.
     El encuadre de referencia 512×384 no cambia (el rectángulo es todo el
     destino).

**Defectos auditados que quedan medidos y diseñados, sin cambiar:**

- **Esquinas azules `(51,51,204)`:** no es geometría ausente. Ni con las 249
  hojas que ve la cámara (2 820 polígonos) ni con las 1 483 del nivel entero
  (16 292) hay un polígono que cubra `(20,20)`; el azul es el clear de marcador
  `{0.2f, 0.2f, 0.8f}` de `i4_app/i4_main_win32.c:528`. El original pinta un
  rectángulo 2D de fondo (`0x64FB40`, handler `0x00469268`) con degradado
  morado; falta medir su fórmula para sustituirlo.
- **Fuego rectangular con fondo negro:** la llama usa la textura `370` (32×32
  `ARGB_1555`, alfa 255 y fondo negro). El original la mezcla **aditiva**,
  `grAlphaBlendFunction (1,4,4,0)`, en los 6 triángulos del opcode `0xB6`; el
  port usa el estado global `(1,5,4,0)`, así que el negro se vuelve opaco. El
  diseño está en `docs/D3D11_FIRST_SCENE_PLAN.md` § 19.10; no se implementa
  porque la prueba de regresión natural está contaminada por la incógnita R/B.
- **Intercambio R/B del vertex shader:** el suelo (tex 265, gris) pide quitarlo
  —`(341,341)`: original `(55,36,21)`, port `(11,19,38)`, sin intercambio
  `(38,19,11)`— y la pared pide lo contrario. Sin ganador identificado por
  píxel en el original, **no se toca**.
- **Recuento y `depth-clip`:** sin regresión. El `depth-clip` del original
  (`0x46A1D0`, llamador `0x4015e3`, máscara `0x7E07E000`) ya se reproduce (62
  descartes con la cámara) y la diferencia de ~1 517 polígonos/frame que citaba
  la documentación era de AZTEC16, no de MAP7.

**Pruebas:**

- `test_d3d11_pipeline`: **409 comprobaciones** (antes 343), nueva
  `test_logical_rect` (+66): 960×540 → `(120,0,720,540)`; 4:3 exacto → todo el
  destino; más ancho → bandas laterales; más alto → bandas arriba/abajo;
  argumentos nulos → rect a cero; y la propiedad de que el rectángulo cabe en
  el destino y contiene el centro.
- `test_scene_level`: **14 106 comprobaciones** (antes 12 335), nueva
  `test_map7_menu_order` (+1 771): con el fotograma real, la parte ordenada está
  en orden descendente de clave, el panel de mayor clave (`poly#9`, 286) queda
  antes del suelo que lo tapa (`poly#136`, 234) y los rótulos son los últimos
  ocho con las texturas medidas `604,604,603,603,602,602,601,601`.
- `test_menu`: **223 comprobaciones** (antes 193), partes del menú y errores de
  argumento.
- Suite completa: **0 fallos**. Sanitizers: **40/40 OK** (O0/O2/ASan/UBSan).
- Captura real en GPU hardware: `samples=428 finished=1
  pos=(2243, 487, 196) euler=(-29, 0, 2842)`, `triangles=1742` con `--menu` y
  `1722` sin él.

**Documentación:** `PROJECT_STATE.md` (sección S-6 y corrección de la
afirmación falsa del panel), `ROADMAP.md` (S-6),
`docs/D3D11_FIRST_SCENE_PLAN.md` § 23 (23.1 panel, 23.2 esquinas, 23.3 fuego,
23.4 scissor, 23.5 R/B, 23.6 recuento, 23.7 pendientes),
`docs/VFX_TEXTURE_FORMAT.md` § 9.7 (alfa y mezcla por comando),
`S3_MENU_CAMERA_SEQUENCE.md` § 11.2 y § 11.7 (el panel se proyecta **dentro**
del encuadre y queda tras el nivel) y este CHANGELOG.

## 2026-11-16 - 0.0.0 - S-5: la escala UV de MAP7 corregida (256 = lado mayor); mosaicos y pantalla del televisor en cuatro partes eliminados

El port ya muestra las texturas de MAP7 **una sola vez por polígono**, como el
original: se han eliminado los mosaicos de las paredes, el tronco y la columna
del fondo, y la pantalla del televisor ya no sale "en cuatro partes". La cámara
**no se ha tocado**: `428` muestras, `pos=(2243, 487, 196)`,
`euler=(-29, 0, 2842)`. Los rótulos siguen a 1 px del original (sin cambios,
demostrado por equivalencia exacta).

**Causa demostrada (medida en el binario EU, MD5
`692B12825003417CC4A5A9D4DB13EEBE`, solo lectura):**

- La ruta BSP escribe `s = byte`: `0x4661A6..0x4661B8` hace
  `(float)byte * 1.0f / 16.0f` y lo guarda en `sow` (`0x6475a4`), mientras
  `0x4684EF` escribe `0x3D800000 = 1/16` en `base+0x20` (`oow`). El hardware
  de Glide recupera `s = sow/oow = byte`.
- El espacio de coordenadas de Glide es **256 unidades = lado MAYOR de la
  textura, con escala uniforme en ambos ejes**. Confirmado en el SDK
  (`test17.c`/`qatest00.c`: `255.0f * oow` = textura entera; `gsplash.c`:
  "texture coords in [0..255.0f]") y en la ruta de fuentes del juego
  (`0x432BE2`: `*256/16` con `oow = 1.0`, rejilla 16×4 de celdas 8×8 en
  128×32).
- Medición de MAP7 (`uvprobe`, 16 292 polígonos, 288 texturas, 652 registros
  VFX): cada textura usa 0..255 en el lado mayor y 0..(256·menor/mayor) en el
  menor (`64×32 → 0..255/0..127`, `16×32 → 0..127/0..255`,
  `128×32 → 0..255/0..63`, `8×64 → 0..31/0..255`, `4×4 → 0..255/0..255`).
  **Ninguna textura recorre su UV más de una vez**: la repetición no es
  intencionada; el WRAP es solo el valor por defecto de Glide.

**El defecto y la corrección:**

- El shader en modo texel hacía `texels = uv * 256`, que repetía cada textura
  `256/lado` veces (32→8×, 64→4×, 16→16×): origen de los mosaicos y de la
  pantalla del televisor en cuatro partes.
- Ahora `texels = uv * max(size.x, size.y)` (escala uniforme = lado mayor) y se
  retira el `/2` que `menu.c` aplicaba a los rótulos.
- **Equivalencia de los rótulos:** antes `(byte/2)/256*256 = byte/2`; ahora
  `byte/256*128 = byte/2`. Divisiones por potencias de dos sobre enteros, sin
  error de redondeo → los rótulos no cambian.

**Atlas (medido antes de ampliarlo):**

- El fotograma final del vuelo usa **65 índices distintos** y el menú añade los
  ocho `600..607`: hacen falta **73**. Con el límite de 64 se descartaba el
  **2,4 % de los vértices** con `--menu` (cobertura 97,6 %); sin menú, el
  99,87 % (se perdía la textura `99`, 16×8).
- `GEX_D3D11_TEXTURE_MAX_ENTRIES` pasa de **64 a 128** (constant buffer 4 KiB;
  HLSL `float4 gex_tex_entries[256]`, dos `float4` por entrada).
- Ejecución real: **73 texturas decodificadas, 100,0 % de cobertura**, atlas
  **4026×130**.

**Defecto independiente (no UV, pendiente de S-6):**

- La pantalla inferior del televisor tiene dos juegos de quads coplanares: el
  logo GEX (textura `368`, 64×64, opaca) y el "cristal" negro (textura `311`,
  64×64, opaca), con el mismo `z` (574/572/570/540/538/536) y `seq` 137–145
  frente a 115–122. La regla LIFO dibuja el `seq` mayor primero, así que el
  cristal tapa el logo. El original muestra el logo. Es visibilidad/orden de
  emisión y estado de material; no se toca el orden sin demostrar qué
  modelo/actor posee cada quad.

**Hipótesis descartadas:** dividir la UV entre 2 en el pipeline (solo valía
para los rótulos, era una compensación del `uv*256`); "la repetición es
intencionada"; "normalizar por las dimensiones reales de cada eje"; "el atlas
pequeño causa los mosaicos".

**Pruebas:**

- `test_d3d11_pipeline`: **343 comprobaciones**, nueva `test_texture_uv_scale`
  con un `.VFX` sintético de 64×32 (byte `(128,64)` → texel `(32,16)`;
  `(255,127)` → `(63,31)`; `(0,0)` → `(0,0)`).
- **Regresión real:** con la fórmula antigua (`uv*256`) la prueba falla;
  restaurada la corrección, pasa.
- `test_menu`: expectativas UV a los bytes medidos (`255`/`63`).
- Suite completa: **0 fallos**. Sanitizers: **40/40 OK** (O0/O2/ASan/UBSan).
- Aplicación compilada y captura real en ventana Win32 con GPU hardware:
  `textures: 65 distinctas ... se piden 73 ... cubren el 100.0%`,
  `samples=428 finished=1`, `triangles=1742`.

**Documentación:** `PROJECT_STATE.md`, `ROADMAP.md` (S-5c),
`docs/D3D11_FIRST_SCENE_PLAN.md` § 22 (con § 21.4/§ 21.5 marcados como
corregidos), `docs/VFX_TEXTURE_FORMAT.md` § 9.2.1 y este CHANGELOG.

## 2026-11-15 - 0.0.0 - El menú del televisor se dibuja en el port: actores medidos, panel `tvmenu__` y los cuatro rótulos `tvbutn__`

El port ya dibuja el **menú principal de MAP7** tal como lo dibuja el original:
el panel del televisor (`tvmenu__`) y los cuatro rótulos (`tvbutn__`) con su
geometría, su colocación y sus texturas, en el encuadre en el que termina la
trayectoria de cámara. La cámara **no se ha tocado**: sigue en `428` muestras,
`pos=(2243, 487, 196)`, `euler=(-29, 0, 2842)`.

**Medido en el original (binario EU, MD5 `692B12825003417CC4A5A9D4DB13EEBE`,
solo lectura; volcado en ejecución con el trazador):**

- Ruta de dibujo del actor: `0x471552(actor, matriz de cámara, out, modo)`
  transforma las tres columnas del registro con `0x4698B0`, toma la traslación
  de `+0x14/+0x18/+0x1C` y proyecta con `0x469B02` (focal `320`, centro
  `256,192`, near `160`). `arg3 == 0` → rama de **panel** `0x4718CF`;
  `arg3 != 0` → rama **texturizada** `0x470F96` (billboard `0x470C7B`).
- Formato del **registro de animación** (0x20 B): `+0x00` 9 × int16 base
  ortonormal Q12 **por columnas**, `+0x12` relleno, `+0x14/+0x18/+0x1C` int32
  posición de mundo. Confirmado con los cinco registros del menú.
- Posiciones medidas: panel en `(2900, -84, -528)` (se proyecta **fuera** del
  encuadre) y rótulos en `(2758, 412, 198/170/143/115)` =
  START/LOAD/OPTIONS/QUIT, con base común
  `(663,-4041,0)/(4041,663,0)/(0,0,4096)`.
- `.DFX` (offsets de imagen, `fichero = imagen + 0x19800`): `tvmenu__` clase
  `0x0DFE68` (1 modelo, `field_0x10 = 0`, caja de 8 vértices/12 polígonos,
  radio 552, sin textura `uv_ptr = 0x20800080`); `tvbutn__` clase `0x0DC538`
  (20 modelos; los modelos 2 y 3 son el mismo quad de 4 vértices/2 triángulos
  con textura `600` y `604`).
- Texturas `600..607` (128×32, `ARGB_1555`, LOD 1): `600` START, `601` QUIT,
  `602` OPTIONS, `603` LOAD en lavanda; `604..607` las mismas en rojo. El
  resaltado es `+4`, medido en el par START.

**Port:**

- Módulo `gex/actor` (`port/include/gex/actor.h`, `port/src/asset/actor.c`):
  lee del `.DFX` clase, modelo, vértices, polígonos, subpartes y registro UV;
  `gex_actor_polygon_textured` distingue el marcador `0x20800080`.
- Módulo `gex/menu` (`port/include/gex/menu.h`, `port/src/scene/menu.c`):
  escena con el panel (12 triángulos sin textura) y los cuatro rótulos
  (2 triángulos cada uno) con base, posición y UV **medidas**; `selected` elige
  la variante resaltada `+4`.
- `gex_emit_output_push` (en `gex/emit.h`/`emit.c`): añade un triángulo ya
  construido a la salida, con el mismo crecimiento y contabilidad que el
  emisor del nivel.
- `gex_scene_level_add_menu(scene, selected)`: empuja el menú a la emisión y
  reconstruye la geometría para subirla a D3D11.
- `gexloop.exe --menu`: al terminar la trayectoria añade el menú y hace
  `gex_d3d11_mesh_update`; las ocho texturas del menú pasan a ser las primeras
  de la lista de selección del atlas, sin ampliarlo.
- La UV del rótulo se divide por 2: el registro llega a `u=255/v=63` y el
  `.VFX` sirve 128×32 (LOD 1); sin dividir, el modo texel del shader repetía
  la textura 2×2 (observado en la primera captura).

**Pruebas:** `test_actor` (**80 comprobaciones, 0 fallos**) contra MAP7.DFX:
clases por offset y por nombre, modelos, vértices, subpartes, UV, marcador sin
textura, errores y búsqueda; `test_menu` (**193 comprobaciones, 0 fallos**)
fija las constantes medidas de la escena. Suite completa en verde;
`run_sanitizers.ps1` (O0/O2/ASan/UBSan) **40/40** con `menu.c`, `test_actor` y
`test_menu` añadidos. Captura real
con ventana Win32 y GPU hardware (`menu_s4_final.png`, 960×540): los cuatro rótulos
caen a **1 px** de los del original, con las mismas palabras y colores. El
fondo sigue mostrando la limitación conocida de visibilidad del BSP (no es una
regresión de esta tanda). Detalle: `S3_MENU_CAMERA_SEQUENCE.md` § 11.

## 2026-11-14 - 0.0.0 - La aparición del menú: estado medido, captura real del encuadre y las texturas del fotograma final dentro del atlas

El menú principal **no** aparece al terminar el vuelo de cámara: el actor
`tvmenu__` de MAP7 ya está en estado 2 ~150 ms después de cargar el nivel.
La medida dinámica (breakpoints de hardware) y la captura del backbuffer
separan lo que dibuja el BSP (el muro de pantallas) de lo que dibuja el actor
(las opciones).

**Medido (ejecución real, copia de trabajo del EU, MD5
`692B12825003417CC4A5A9D4DB13EEBE`):**

- `0x52754F` (update de `tvmenu__`): **2413** ejecuciones, una por frame.
- `0x527432` (mostrar/ocultar): **1** ejecución, en la carga (`t=28433 ms`),
  rama de ocultar.
- `[entity+0xF4]`: `0` → **`2`** en `t=28586 ms`; se queda en 2. Con
  `count=4`, `idx=1`, `b13=0`.
- El menú de `.rdata` con `MAIN MENU...` es el de **pausa/debug**; el
  principal es el actor `tvmenu__` del nivel (`0x463340` carga `\gex.dfx`,
  `map7.dfx`, `map7.vfx`, `map7.tad`).

**Port:**

- `--screenshot PATH` / `--screenshot-frame N`: captura del backbuffer ya
  dibujado a PPM (P6) antes del `Present`
  (`gex_d3d11_renderer_request_capture`, `renderer_capture_ppm`). La
  ejecución real (GPU hardware) termina en `pos=(2243, 487, 196)`,
  `euler=(-29, 0, 2842)` y escribe la captura.
- `--textures-final`: con `--camera-path`, elige las texturas del fotograma
  final (`gex_scene_camera_path_final_texture_usage`) en vez de las más
  usadas del vuelo. El fotograma final usa **65** índices; se piden los 64
  más usados (se descarta el 99, 3 vértices). El muro de cuatro pantallas
  sale texturizado **sin ampliar el atlas ni tocar el shader**.
- La primera captura (selección del vuelo) mostraba el muro sin textura: no
  era un material roto, era la textura fuera de las 64 elegidas.

**Pruebas:** `test_camera_path_scene` añade la comprobación del fotograma
final (65 índices, subconjunto del vuelo, argumentos inválidos);
`build.ps1 test` completo y `run_sanitizers.ps1` (O0/O2, ASan, UBSan) en
verde.

**Sigue abierto:** qué primitiva dibuja las 4 opciones y de dónde salen sus
cadenas; si las cuatro pantallas son el menú o decorado. El port solo dibuja
BSP, así que ver las opciones exige render de actores (fuera del paso mínimo
de esta tanda).

## 2026-11-13 - 0.0.0 - La orientacion de la camara del menu, integrada en el port: dos nodos, el look-at entero en cada update y las matrices derivadas reconstruidas

La camara del menu deja de moverse **sin girar**. El `euler` fijo
`(-397, 0, 2802)` de `port/src/scene/scene_level.c` desaparece del modo
trayectoria: en cada update se leen los samples de **las dos** trayectorias del
`.DFX`, se calcula el *look-at* con la aritmetica entera del original y se
reconstruyen las matrices derivadas **antes** de re-emitir la escena. La
trayectoria de posicion ya validada **no cambia**: 428/428 sigue igual.

**PREMISA REFUTADA, CON EVIDENCIA.** La investigacion partia de que `0x40A6F2`
era una rutina de matrices y de que `ctrl+0x4C` / `ctrl+0x26C` eran matrices.
No lo son:

- `0x40A6F2` es un **muelle/limitador sobre puntos** (3 x int16) con **cinco
  modos** por tabla de saltos en `0x40AD98`: `0 -> 0x40A740`, `1 -> 0x40A834`,
  `2 -> 0x40AD6A` (no-op), `3 -> 0x40A989`, `4 -> 0x40AA7D`. Firma real:
  `0x40A6F2(mode, pA, pB, prev, dst, limit)`; el modo 0 hace
  `d = pB - pA; dst = (d >> 2) - prev; prev += dst; pA += prev`.
- `ctrl+0x4C` y `ctrl+0x26C` son **puntos**: la mira suavizada del modo
  *attract* y la de la segunda cadena. Solo actuan **fuera** del vuelo.
- En la rama del vuelo (`ctrl+0x484 != 0`, retorno `0x411D0C`) el *look-at* usa
  el **sample crudo** de la spline de mira y `cam+0x00` es el sample crudo de
  posicion: **no hay transformacion**. Por eso la referencia se genera desde el
  `.DFX` y no necesita valores capturados ya transformados.
- `0x4122E4` es una copia plana `cam+0x18..0x1C -> cam+0x30..0x34`, sin
  transformacion.
- El frame 0 se ejecuta por la rama *attract* (retorno `0x411FBB`), donde el
  objetivo ya es `cam+0x4C` convergido al sample de mira; los demas por
  `0x411D07`.

**CONSTANTES LEIDAS DEL EJECUTABLE, NO SUPUESTAS.**

- `0x54C178` es el double `0x1.921fb54524550p+2` = **6.283185308**, que **no**
  es el `2*pi` de la libm; `0x54C180` = **4096.0**.
- `0x540950` fija la palabra de control a **truncamiento** (`orb $0xC,%ah`) y
  usa `fistpll`; el llamador toma `%ax`. Luego
  `atan = trunc(atan2(y,x) / 6.283185308 * 4096.0)` y **`atan2(1,1) = 511`**
  (con `2*pi` daria 512), que es justo el caso que distingue ambas constantes.
- `0x40534F` se transcribe exacto, sin `sqrt()`:
  `len = (isqrt_frac((d0^2+d1^2)<<4, 4) + 8) >> 4`, con
  `isqrt_frac(n,4) = floor(sqrt(n)*4)` y `0x4647EB` completo (bit mas alto,
  `sh >>= 1`, `cl = sh + frac/2`, refinado).
- Casos especiales de `0x464181`: `x == 0 -> y >= 0 ? 0x400 : 0xFC00`;
  `y == 0 -> x > 0 ? 0 : 0x800`.
- Argumentos de `0x40AE51`: `arg1 (0x8) = cam+0x18` (salida),
  `arg2 (0xc) = target`, `arg3 (0x10) = cam`; por tanto `d = cam - target`.
- La Hermite de las dos trayectorias es **Q15** (`S = 15`), no Q12: se
  reutiliza el interpolador que ya existia, sin duplicarlo.

**DONDE NO HAY TRANSCRIPCION BIT A BIT (declarado, no escondido).** La
longitud es **entera de verdad**: `isqrt_frac` transcribe `0x4647EB` y **no
hay `sqrt()`** en el codigo. El `atan2` **no es una aproximacion propia**: el
port usa el `atan2` de la libm en doble precision --la misma funcion que la CRT
ofrece al original a traves de `fpatan` (`0x5416C0`)-- con la constante exacta
`6.283185308`, el multiplicador `4096.0` y el truncamiento hacia cero. La
unica diferencia frente al original es de **implementacion** (x87 `fpatan`
frente a la libm), no de formula, y esta **medida**: 428/428 contra la
referencia y **425/425** contra los estados capturados del ejecutable en
marcha.

**PORT (modificado).**

- `gex/camera.h` / `camera.c`: `sar_u32`, `isqrt_frac` (transcripcion exacta de
  `0x4647EB`), `gex_cam_length_2d` (`0x40534F`), `gex_cam_atan2_q12`
  (`0x464181`) y `gex_cam_look_at` (`0x406515 -> 0x40AE51`).
- `gex/asset/dfx.h` / `dfx.c`: `GEX_DFX_SLOT_CAMERA_LOOKAT 1u` y
  `gex_dfx_load_camera_path_slot(container, slot, out)`;
  `gex_dfx_load_camera_path()` queda como envoltorio del slot 0. La mira sale
  de la **misma imagen compactada** y de su **cadena real de punteros** (actor
  `0x961C` -> `0xC374` -> `0xC394` -> `0xC39C`), no de bytes parecidos: 26
  registros, suma 428, key0 y key25 validos, slot inexistente rechazado.
- `gex/scene_level.h` / `scene_level.c`: campos `dfx_lookat_path`,
  `lookat_loaded`, `lookat_node`, `lookat_finished`, `lookat_last[3]`; carga
  del slot 1; **dos nodos independientes** con avance por update logico;
  `gex_cam_look_at` en cada update; `gex_cam_update`; re-emision con el
  pipeline existente; liberacion del path de mira.
- `gex_scene_reference_camera` **mantiene** el `euler` medido
  `(-397, 0, 2802)` como semilla del modo de camara fija (preserva
  `test_scene_level` y `REF_EMIT_M`), y el modo trayectoria lo sustituye en cada
  update. Queda comentado en el codigo.
- `i4_main_win32.c`: la linea de stats de la camara imprime tambien `euler` y
  la cobertura de texturas.

**VALIDACION (sin tolerancias).**

| Suite | Comprobaciones | Que cubre |
|---|---:|---|
| `test_camera` | 995 | `len(3,4)=5`, casos especiales, `atan2(1,1)=511`, frame 0 y ultimo, `cam == target -> (-0x400, 0, 0x800)`, argumentos nulos |
| `test_camera_path_scene` | 2701 | Extraccion de **las dos** trayectorias (26+26 registros, suma 428, centinela, slot 7 rechazado), 428 evaluaciones de posicion, mira final `(2742, 304, 172)`, primer y ultimo Euler, matriz de emision de la escena **==** `gex_cam_build_emit_matrix`, geometria distinta, Euler intacto tras el centinela |
| `test_camera_path_tsv` | 5735 | **428/428 posiciones + 428/428 miras + 428/428 Euler** contra `analysis/menu_camera_map7.tsv` y `analysis/menu_camera_rotation_map7.tsv` leidos en ejecucion; los dos TSV coinciden entre si en los 428 angulos; sin cambios tras el centinela |
| `test_camera_path_render` | 26 | La **matriz de emision si cambia** (rotacion y traslacion), Euler frame 9 = `(-376, 0, 2607)` y el buffer de vertices de la GPU es distinto antes y despues |

`port/build.ps1 test` -> **exit 0, 0 fallos** (sin regresiones en el resto de
suites); `port/run_sanitizers.ps1` -> **32/32 OK** (O0/O2/asan/ubsan).

**EJECUCION REAL (ventana Win32, GPU hardware).**
`gexloop.exe --level C:\GEX_REZ\GEX2\level\map7.dfx --camera-path --seconds 11`:

```
textures: 231 distinctas en el vuelo, se piden las 64 mas usadas (limite del atlas; cubren el 82.2% de los vertices)
textures: 64 decodificadas de 'map7.vfx' (atlas 2692 x 130), 0 fallidas
camera path: 26 records of 32 B, variant 0, flags 1
camera path: playing (26 records, one step per logical update)
stats: camera path: samples=102 finished=0 error=0 pos=(1471, 482, 580) euler=(19, 0, 1414) triangles=385
stats: camera path: samples=222 finished=0 error=0 pos=(7262, -8803, 620) euler=(-79, 0, -452) triangles=334
stats: camera path: samples=343 finished=0 error=0 pos=(3204, 4638, 1152) euler=(-111, 0, 1184) triangles=1070
stats: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1722
final: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1722
exit: clean, frame errors=0, clock warnings=0
```

La camara **gira con el vuelo**: los triangulos visibles pasan de 1123 a 334 y
a 1722 segun el punto de vista **y** la orientacion, y el ultimo estado es el
encuadre del menu, `(2243, 487, 196)` con Euler `(-29, 0, 2842)`.

**LO QUE SIGUE ABIERTO (real, no de esta tanda).**

- El **estado de menu** que dispara el vuelo y el instante en que los elementos
  quedan visibles.
- El **criterio de las tangentes** del exportador del `.DFX` (se leen tal cual
  del registro; no se etiqueta la curva como Catmull-Rom ni Bezier).
- El opcode `0x4F` del header y por que el actor de la spline hermana
  (`0xCDF0`) no esta en la cabecera de nivel.
- El **atlas de texturas** (64 entradas) cubre el **82,2 %** de los vertices del
  vuelo, que toca **231** texturas distintas con la orientacion real.

Con la posicion, el punto de mira, las transformaciones, la orientacion y las
matrices integradas y validadas, **la camara del menu si se declara completa**;
lo que falta de S-3 no es la camara.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (4.9, 4.14, 6.2, 6.3, 6.4, 8.2,
8.3, 8.7 y 9), `PROJECT_STATE.md`, `ROADMAP.md` (decimoctava tanda y marcas de
superado en decimosexta/decimoséptima), `RESEARCH.md`,
`REVERSE_ENGINEERING.md` (leccion 26 actualizada, 27-29 nuevas) y
`docs/D3D11_FIRST_SCENE_PLAN.md`.

## 2026-11-13 - 0.0.0 - La orientacion de la camara del menu: el look-at del original, reproducido 428/428

Cierra la segunda mitad de la secuencia de camara del menu: los **428
angulos** que el original escribe durante el vuelo. Tanda de **investigacion y
validacion matematica**: no se toca el renderer, las texturas, el orden de
dibujo ni la trayectoria de posicion ya integrada.

**EL RESULTADO, QUE CAMBIA LA PREGUNTA.** Los angulos del menu **no** salen de
un cuaternion. El controlador de camara (`0x65CD80`) tiene **dos** trayectorias
**de 32 B** en el `.DFX` de MAP7 -- `0xC034` (posicion, actor `0x95EC`) y
`0xC39C` (punto de mira, actor hermano `0x961C`), con las mismas duraciones
(suma 428) -- y `0x406515` -> `0x40AE51` deriva los tres angulos de un
*look-at* entre las dos.

```
d0 = cam[0] - mira[0]        d1 = cam[2] - mira[2]        d2 = cam[4] - mira[4]
len     = (4*isqrt((d0^2+d1^2)<<4) + 8) >> 4      ; 0x40534F (raiz entera)
euler_x = -trunc(atan2(d2, len) * 2048/pi)      ; 0x464181 (Q12 de media vuelta)
euler_y = 0
euler_z =  trunc(atan2(d1, d0) * 2048/pi) + 0x400
```

La longitud **no** usa coma flotante: `0x4647EB` es una raiz cuadrada **entera**
y el `+8 >> 4` hace el redondeo. El `atan2` si es el de la CRT en doble
precision (`0x54C178` = pi, `0x54C180` = 2pi) y se trunca a `int16` en **Q12 de
media vuelta** (`2048 = pi`, `0x540950` con `fistpll` al modo de cero). El
`+0x400` son 90 grados.

**VERIFICACION (sin tolerancias).**
- **428/428** angulos contra la serie publicada, calculados **desde el `.DFX`**
  con enteros: `analysis/gen_menu_camera_rotation_ref.py` (la comprobacion va
  dentro del generador y aborta si no cuadra).
- **425/425** contra la **captura directa del ejecutable original**
  (breakpoint `0x406515`, volcado de `0x65CD80` y `0x5AC608`):
  `analysis/capture_menu_camera_rotation.py`.
- Referencia nueva: `analysis/menu_camera_rotation_map7.tsv` (428 filas:
  posicion de camara, punto de mira y los tres angulos).

**RESULTADO NEGATIVO, Y ES LO IMPORTANTE.** La trayectoria de **10 B** que
motivaba la pregunta existe y es una trayectoria de orientacion de verdad
(variante 1, `obj[+6] == 1`): objeto `0xD118`, array `0xD120`, 18 registros de
`D` (int16) + **cuaternion** (4 x int16, Q12; el primero es la identidad con
`w = -4096`), centinela en el registro 17 y 305 frames de segmento. Se evalua
con `0x53EF00` -> **`0x43158D`** (SLERP entero), con `0x431430` (producto
escalar de cuatro componentes, `sar 11`) y `0x431036` (decodificador de
cuaternion comprimido). Pero **no pertenece a la camara del menu**: volcando el
array de registros que ve cada evaluador (`0x53E98C` y `0x53E9C7`) en 16 289
impactos, su array **nunca se evalua**; el menu usa dos arrays de 32 B. La
hipotesis del enunciado era razonable y estaba mal, y lo que la resuelve es
medir que array se evalua en la sesion que importa.

**LO QUE SIGUE PENDIENTE.** ~~Integrar la orientacion en el port (hoy
`port/src/scene/scene_level.c` fija `euler = (-397, 0, 2802)`), identificar
las matrices `ctrl+0x4C` / `ctrl+0x26C` de `0x40A6F2` y el criterio de las
tangentes del exportador. La camara **sigue sin declararse completa**.~~

> **Superado el mismo dia.** La orientacion **ya esta integrada** (entrada
> siguiente): `scene_level.c` calcula el *look-at* en cada update desde la mira
> del `.DFX`, y `ctrl+0x4C` / `ctrl+0x26C` resultaron ser **puntos** de un
> muelle, no matrices. Sigue abierto solo el criterio de las tangentes y el
> estado de menu.

Detalle completo en `S3_MENU_CAMERA_SEQUENCE.md` seccion 8.

## 2026-11-13 - 0.0.0 - La trayectoria de camara del menu llega al renderer D3D11: los registros reales del .DFX, un paso por update logico y la geometria nueva en la GPU

La camara del menu deja de ser un modulo aislado: el port lee los 26
registros del propio `.DFX` del nivel, avanza la trayectoria **una vez por
update logico** (como el original) y vuelve a emitir la escena para que el
movimiento se vea en la imagen. Sin tocar el pipeline, los shaders, el atlas
de texturas, el *blending*, la niebla ni el orden de dibujo.

**LECTURA DE LOS REGISTROS REALES (nuevo).**
`gex_dfx_load_camera_path()` (`port/include/gex/asset/dfx.h`,
`port/src/asset/dfx.c`) recorre la cadena de punteros documentada en
`S3_MENU_CAMERA_SEQUENCE.md` 4.5 **dentro de la imagen compactada** del
`.DFX` (offsets de imagen, no direcciones de runtime):

```
cabecera de nivel 0x5FC -> slot 0 (opcode 0x4F) -> actor
actor 0x95EC + 0x28     -> entidad 0xC00C
entidad 0xC00C + 0x00   -> objeto 0xC02C
objeto 0xC02C + 0x00    -> 26 registros de 32 B en 0xC034
objeto 0xC02C + 0x04    -> cantidad (uint16)
objeto 0xC02C + 0x06    -> variante (uint8)
objeto 0xC02C + 0x07    -> flags (uint8)
```

Verificado sobre el `.DFX` real: `actor=0x95EC`, `entity=0xC00C`,
`object=0xC02C`, `keys=0xC034`, 26 registros, variante 0, flags 1; los 832 B
identicos al volcado runtime en `0x193E6F80`. El cargador **valida y
rechaza** (no adivina): variante distinta de 0, cantidad menor de 2, array
fuera de la imagen, duracion negativa o centinela ausente devuelven
`GEX_DFX_ERR_PATH`. Comprobado con otros niveles reales: **AZTEC16.DFX** y
**CIRCUIT0.DFX** se rechazan con `camera path not found or invalid`.

**ESCENA (nuevo).** `gex_scene_level_load_camera_path()` carga el nivel
igual que `gex_scene_level_load_camera()` y ademas lee la trayectoria del
propio `.DFX`, dejando el nodo en el estado original (indice 0, fraccion 0).
`gex_scene_level_camera_path_step()` hace por frame lo que hace el original:
un paso de `gex_camera_path`; si hubo muestra, escribe **solo la posicion** y
recalcula las matrices derivadas (`gex_cam_update`); y **re-emite** el nivel
con la camara nueva. La re-emision **es la misma** de la carga (mismo
`gex_bsp_walk`, mismo `gex_level_emit`, mismo `gex_geometry_build`): no hay una
segunda implementacion. Coste medido con MAP7: **0,50 ms por frame** (215 ms
los 428 frames). Tras el centinela devuelve 0 y **no escribe nada**.

**RENDERER.** `gex_d3d11_mesh_update()` (`gex/render/d3d11_mesh.h`) sustituye
el contenido de los buffers de vertices e indices por el de la geometria
nueva; los buffers se vuelven a crear y el renderer, que guarda el puntero a
la malla, toma los nuevos en el dibujo siguiente. La app engancha la secuencia
al **update logico** del bucle con la opcion `--camera-path` (un paso por
update, como `0x411B94` avanza el nodo una vez por update en el original).

**PRUEBAS (nuevo).** Tres suites exactas, sin tolerancias:

| Suite | Comprobaciones | Que cubre |
|---|---:|---|
| `test_camera_path_scene` | 2567 | La cadena de punteros (offsets, cantidad, variante, flags, centinela), los **26 registros** frente a la referencia, las **428 posiciones**, el comportamiento tras el centinela y el rechazo de niveles ajenos |
| `test_camera_path_tsv` | 1728 | Las **428 posiciones contra `analysis/menu_camera_map7.tsv` leido en tiempo de ejecucion** (no contra el header generado), primera `(2341, 4071, 3074)` y ultima `(2243, 487, 196)` |
| `test_camera_path_render` | 25 | Que la camara llega a la **GPU**: cambian la traslacion de la matriz y los triangulos, y el **buffer de vertices leido de vuelta de la GPU** es distinto antes y despues |

`port/build.ps1 test` -> exit 0, las tres suites nuevas mas el resto sin
regresion; `port/run_sanitizers.ps1` -> **32/32 OK** (O0/O2/asan/ubsan).

**EJECUCION REAL (ventana Win32, GPU hardware).**
`gexloop.exe --level C:\GEX_REZ\GEX2\level\map7.dfx --camera-path`:

```
textures: 166 distinctas en el vuelo, se piden las 64 mas usadas (limite del atlas)
textures: 64 decodificadas de 'map7.vfx' (atlas 2824 x 130), 0 fallidas
camera path: 26 records of 32 B, variant 0, flags 1
camera path: playing (26 records, one step per logical update)
stats: camera path: samples=110 finished=0 error=0 pos=(377, -313, 903) triangles=219
stats: camera path: samples=208 finished=0 error=0 pos=(5542, -8782, 752) triangles=41
stats: camera path: samples=328 finished=0 error=0 pos=(5027, 4718, 1385) triangles=365
stats: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) triangles=362
final: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) triangles=362
exit: clean, frame errors=0, clock warnings=0
```

La camara recorre la escena (los triangulos visibles cambian de 1123 a 41 y
a 362 segun el punto de vista) y **termina en `(2243, 487, 196)`**, el
encuadre del menu.

**NEGATIVOS Y LIMITES (no se ocultan).**

- ~~La **orientacion no se interpola**: la ruta de rotacion (registros de 10 B,
  `0x43158D` / `0x431036`) sigue sin decodificar, asi que la camara mantiene
  los angulos medidos iniciales y **solo cambia la traslacion** de la matriz
  de emision.~~ **Superado en la entrada siguiente**: la orientacion real es un
  *look-at* entre dos trayectorias de 32 B, ya integrado; la matriz de emision
  **si** gira. (La ruta de 10 B existe, esta descifrada, pero es de otro actor.)
- El **atlas de texturas tiene 64 entradas** y el vuelo toca **166** texturas
  distintas (el frame 0 solo 62) **con la orientacion fija de aquella tanda**;
  con el *look-at* integrado son **231** y la cobertura con las 64 mas usadas
  baja al **82,2 %**. Para no tocar el modulo de texturas ni el shader, la app
  recorre la trayectoria una vez y pide las mas usadas; el resto sale con el
  color del vertice.
- El **estado de menu** (cuando aparecen sus elementos) no esta aislado.
- El opcode `0x4F` del header y el papel de la spline hermana de `0xC394`
  siguen sin identificar.
- ~~**No se declara la camara completa**: esta tanda cierra la integracion de
  la trayectoria de **posicion** con el renderer.~~ **Superado en la entrada
  siguiente**, que integra la orientacion y valida el conjunto.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (6.4 nueva, 6.2 con la
validacion, 6.3 y 8 actualizados), `PROJECT_STATE.md`, `ROADMAP.md`
(decimosexta tanda), `RESEARCH.md`, `REVERSE_ENGINEERING.md` (lecciones 24-26)
y `docs/D3D11_FIRST_SCENE_PLAN.md` (10) actualizados.

## 2026-11-13 - 0.0.0 - La trayectoria del menu entra en el port: modulo portable con la aritmetica entera del original, validado 428/428

La camara del menu deja de ser un pendiente de investigacion y pasa a ser un
modulo del port, con la aritmetica **exacta** del ejecutable original. Sin
cambios de produccion: **no** se toca el renderer DX11, ni la emision, ni las
texturas, ni el orden de dibujo, ni la camara estatica ya integrada. La
conexion con el renderer es la tanda siguiente.

**MODULO (nuevo).** `port/include/gex/camera_path.h` y
`port/src/camera/camera_path.c` reproducen las tres rutinas medidas:

- `gex_camera_path_advance` (`0x53F252`): `frac = ((nodo[2]>>1)&0x7FFF) + 1`;
  si `frac >= D` (el `int16` de `array[idx*32]`, duracion en frames), `idx++` y
  `frac = 0`; el bit 0 de la palabra cruda (bit de modo) se preserva; al
  alcanzar el centinela devuelve 0 y no se escribe nada mas.
- `gex_camera_path_eval` (`0x53EF00`): copia directa del punto si `D == 0` o
  `frac == 0`; si no, `t = (frac << 15) / D` con **division con signo** y
  llamada a la Hermite.
- Hermite (`0x53DEB0`) en **Q15 y solo enteros**: `t2 = (t*t)>>15`,
  `t3 = (t2*t)>>15`, `h00 = 2t^3 - 3t^2 + 32768`, `h01 = 3t^2 - 2t^3`,
  `h10 = t^3 - 2t^2 + t`, `h11 = t^3 - t^2`; suma con **wrap de 32 bits**,
  `sar 15` y truncado final a `int16`.

**SIN COMA FLOTANTE.** No hay ninguna operacion en punto flotante en el
modulo: la coincidencia exacta de los 428 frames es la prueba de que la
aritmetica es la del original, no una aproximacion.

**ORIGEN DE LOS 26 REGISTROS (cadena real, no escaneo).** En la imagen
compactada de `level\map7.dfx` (`image_offset = 0x19800`): header de nivel
`0x5FC` (`4F/0 -> 0x95EC`, `4F/1 -> 0x961C`) -> actor `0x95EC` `+0x28` ->
entidad `0xC00C` -> `+0x00` -> objeto `0xC02C` (`+0x04` = 26, `+0x06` = 0
variante, `+0x07` = 1 flags) -> `+0x00` -> **26 registros de 32 B** en
`0xC034`. Los 832 B son **identicos byte a byte** al volcado runtime del array
en `0x193E6F80`. La cadena se usa en el **generador de la referencia**, no en
el runtime del port: el modulo **recibe los registros ya validados** y no
parsea el contenedor.

**PRUEBAS (nuevo).** `port/tests/test_camera_path.c` y la referencia generada
`port/tests/ref_menu_camera_path.h` (por `analysis/gen_menu_camera_path_ref.py`):
**1437 comprobaciones, 0 fallos**, sin tolerancias:

- 26 registros; 25 duraciones que suman **exactamente 428**; centinela con
  `D = 0` al final.
- las **428/428** posiciones medidas del original, eje por eje; primera
  `(2341, 4071, 3074)`, ultima `(2243, 487, 196)`.
- tras el centinela **no** se produce muestra ni se vuelve a escribir la
  posicion (comprobado con un valor centinela en el destino).
- fronteras de segmento (frames 19/20 y 32), bit de modo con `frac = 16384`
  (media Hermite calculada a mano), flags `0x02`/`0x04`, argumentos invalidos,
  indices fuera de rango y variante no modelada.

`port/build.ps1 test` -> suites OK (camera path 1437 checks, 0 fallos) sin
regresion en las demas; `port/run_sanitizers.ps1` -> **O0/O2/asan/ubsan,
24/24 OK**. Registrado tambien en `port/Makefile` (objetivo `test_camera_path`).

**NEGATIVOS Y LIMITES (no se ocultan).**

- La **variante de rotacion** (registros de 10 B, `0x43158D` / `0x431036`,
  cuaternio y Euler) **no** se ha podido decodificar: el modulo la **rechaza**
  de forma explicita en vez de aproximarla. Sigue pendiente.
- El **estado de menu** (cuando aparecen sus elementos) **no** esta aislado.
- El opcode `0x4F` del header de nivel y el criterio que selecciona el slot 0
  como camara **no** estan identificados; tampoco el papel de la spline
  hermana de 26 registros en `0xC394`.
- El **criterio de las tangentes** del exportador sigue sin establecer (no se
  etiqueta la curva como Catmull-Rom ni Bezier).
- Con los flags `0x02`/`0x04` el frame del centinela **reinicia el indice en el
  mismo frame** (copia el registro 0, no el centinela): es la conducta medida y
  se reproduce tal cual; su significado no esta establecido.
- **No se declara la camara completa**: falta la rotacion, el estado de menu y
  la conexion al renderer.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (§ 4.5 con la cadena, § 6
rehecha con el modulo, API y validacion, § 8 con la tarea siguiente),
`PROJECT_STATE.md`, `ROADMAP.md` (decimoquinta tanda), `RESEARCH.md` y
`docs/D3D11_FIRST_SCENE_PLAN.md` (§ 10) actualizados para que ya no digan que
el escritor, el avance del nodo o la formula estan pendientes.
`REVERSE_ENGINEERING.md` suma tres lecciones: 21 (localizar datos por cadena
de punteros, no por bytes), 22 (reproducir la conducta medida aunque parezca un
error) y 23 (documentar y parar lo que no se puede reconstruir con evidencia).

## 2026-11-13 - 0.0.0 - El algoritmo de la trayectoria de la camara, cerrado: `0x53F252` avanza el nodo, Hermite en Q15 y verificacion 428/428

Se cierra la investigacion del interpolador. Sin cambios de produccion en el
port: no se toca el renderer DX11, ni la camara del port, ni la emision.

**INSTRUMENTACION (aditiva).** `tools/frame-trace/tracer.cs` gana tres
opciones, todas opcionales y sin alterar las existentes: `watchdyn:<func>:<arg>:
<off>[:<len>]` (watchpoint de ESCRITURA en un puntero del **heap** resuelto en
el primer impacto de `<func>`), `probe:<addr>` (dword leido en cada impacto de
watchpoint, para **correlacionar** valores) y `dumpindraw:<arg>:<ptrOff>:<len>`
(bloque contiguo tras desreferenciar un argumento). Los volcados admiten
argumentos `0..4`. Se corrige el ruido de `# watchdyn SIN REGISTRO LIBRE`: una
direccion que no puede instalarse ya no se reintenta ni se registra en cada
impacto. Documentado en `tools/frame-trace/README.md`, incluidos dos detalles
que cambian la lectura de los logs: el EIP de un watchpoint de escritura es la
instruccion **siguiente**, y en un breakpoint a mitad de funcion los campos de
la pila quedan **desplazados uno**.

**QUIEN AVANZA EL NODO (medido).** `0x53E98C` llama a `0x53F252` en `0x53E997`
(**avanza**) y a `0x53EF00` en `0x53E9B0` (**evalua** en `0x005AC608`). Se
ejecuta **una vez por frame** desde `0x411B94` (bloque `0x411B8F` del update de
camara): 607 llamadas con el nodo de la camara, 607 desde `0x411B94`; **428**
llegan a evaluar = los 428 frames del vuelo (las 179 restantes son frames
posteriores al final, donde `0x53EF00` devuelve 0).

**EL AVANCE.** `frac = ((nodo[2]>>1)&0x7FFF) + 1` por llamada; si `frac >= D`,
`nodo[0]++` y `frac = 0`. `D` es el `int16` de `array[idx*32]`: la **duracion
en frames** del segmento. Las 25 duraciones medidas
(`20,13,10,10,15,10,15,14,25,39,24,26,23,17,15,18,14,13,14,15,15,15,15,15,18`)
suman **exactamente 428**, igual que los frames medidos por el otro camino.

**EL REGISTRO Y LA CURVA.** Correccion: la variante activa **no** es de 20 B
sino de **32 B** (16 int16), con `D` en `+0`, punto en `+2/+4/+6`, tangente de
salida en `+8/+0xC/+0x10` y tangente de entrada en `+0x14/+0x18/+0x1C`; el array
esta **incrustado en el objeto** (`obj[+0]` -> `obj+8`). Con
`S = [0x0054C1B0] = 15` (medido en runtime), `t = (frac15 << 15) / D` (Q15) y

```
h00 = 2t^3 - 3t^2 + 32768     h01 = 3t^2 - 2t^3
h10 = t^3 - 2t^2 + t          h11 = t^3 - t^2
out[k] = (int16)((P_a[k]*h00 + P_b[k]*h01 + T_a[k]*h10 + T_b[k]*h11) >> 15)
```

es decir **Hermite cubica** con aritmetica entera. No se etiqueta como
Catmull-Rom ni Bezier: el criterio con que se calcularon las tangentes guardadas
no se ha establecido.

**VERIFICACION.** Reimplementada en Python con enteros exactos
(`analysis/verify_menu_camera_interp.py`, sin datos del juego incrustados) y
comparada con las 428 muestras publicadas de `analysis/menu_camera_map7.tsv`,
partiendo solo del array capturado del proceso: **428/428 coincidencias
exactas** en los tres ejes, sin tolerancia. La primera muestra viva de
`0x005AC608` (`0x0FE70925 / 0x0C020FE7 / 0x00000C02` = `(2341, 4071, 3074)`)
es exactamente el frame 0 calculado. El **registro 25 es un centinela**
(`D = 0`, punto = encuadre final): con el, la secuencia termina sola y la
camara se queda en `(2243, 487, 196)`.

**RESULTADO NEGATIVO.** El contador `0x0064711E` (`0x006466D8+0x46`) **no**
gobierna el nodo: coincide con la fraccion en **4 de 607** escrituras, no
coincide nunca con el indice, llega a 50 y se reinicia de forma irregular. Lo
unico que se sostiene de lo publicado antes es que suma 1 por frame.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (§ 4.7 corregido, § 4.9-4.14
nuevas: registro, interpolador, avance, contador, verificacion y resumen),
`PROJECT_STATE.md`, `ROADMAP.md` (decimocuarta tanda), `RESEARCH.md`,
`REVERSE_ENGINEERING.md` (lecciones 17-20), `docs/D3D11_FIRST_SCENE_PLAN.md`
(§ 10), `tools/frame-trace/README.md` y el verificador reproducible
`analysis/verify_menu_camera_interp.py`.

## 2026-11-13 - 0.0.0 - El escritor de la camara del menu, localizado con watchpoints de escritura: 0x411BBB/0x411BCC/0x411BDD (posicion) y 0x4122E8/0x4122F6/0x412304 (orientacion)

Cierre de la investigacion del controlador de camara: se identifica **que
instruccion escribe** cada campo de la camara durante el vuelo y **de donde**
salen los valores. Sin cambios de produccion en el port.

**INSTRUMENTACION (aditiva).** `tools/frame-trace/tracer.cs` solo colocaba
breakpoints de EJECUCION; se le anade la opcion `watch:<addr>`: breakpoint de
ESCRITURA de 4 bytes en una direccion absoluta, que registra la instruccion
que escribe (EIP), el valor anterior y el nuevo, los registros y la
direccion de retorno. El comportamiento anterior no cambia y la opcion queda
documentada en `tools/frame-trace/README.md`.

**LO MEDIDO.** Con watchpoints sobre `cam+0x00/+0x04/+0x30/+0x34`:

| Escritor | Campo | Veces | Ventana |
|---|---|---:|---|
| `0x411BBB`/`0x411BCC`/`0x411BDD` | posicion X/Y/Z | **427** | 26,4-43,5 s |
| `0x4122E8`/`0x4122F6`/`0x412304` | Euler X/Y/Z | 563 | 25,9-48,9 s |

La posicion se escribe **una vez por frame, del frame 1 al 428**, y **deja de
escribirse** al terminar el vuelo (la camara queda fija). La orientacion se
escribe una vez por frame durante toda la sesion.

**LA COPIA.** `0x411B55..0x411BD9` copia tres `int16` desde un puntero
devuelto por `0x53E98C`; ese puntero es el buffer global `0x005AC608`, que
rellena `0x53EF00` mediante la interpolacion `0x53DEB0`. `0x53EF00` recorre
un **array de registros** (dentro de la imagen del `.DFX`) indexado por un
**nodo** con el indice (`int16`) y la fraccion de interpolacion (15 bits), e
interpola entre el registro actual y el siguiente. En runtime: `obj =
0x193C5F78`, nodo en `0x193C5F68` (heap, cambian entre ejecuciones).

**LO QUE QUEDA PENDIENTE.** Quien avanza el nodo (no capturado: vive en el
heap), la curva exacta de la interpolacion (lectura parcial del desensamblado)
y si el contador de `0x006466D8+0x46` gobierna la seleccion de datos o solo
acompana al avance.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (§ 4.8-4.10 nuevas),
`PROJECT_STATE.md`, `ROADMAP.md` (decimotercera tanda), `RESEARCH.md`,
`REVERSE_ENGINEERING.md` (leccion 15), `docs/D3D11_FIRST_SCENE_PLAN.md` (§ 10) y
`tools/frame-trace/README.md`. Sin cambios de produccion: el renderer, la
camara del port y el codigo de emision no se tocan.

## 2026-11-13 - 0.0.0 - Controlador de camara del menu: el fichero de datos es `level\map7.dfx` y el avance es por frame (no por reloj)

Segundo pase de la investigacion de la secuencia de camara al menu: se
decodifica **de donde** salen los datos de la trayectoria y **como** avanza,
con la misma instrumentacion (breakpoints de hardware y volcado de solo
lectura sobre una copia de trabajo del exe intacto).

**EL FICHERO.** `0x00461B90` carga un fichero entero en memoria (fopen
`0x00541060`, fseek `0x00540F90`, ftell `0x00540DE0`, malloc `0x00464FB3`,
fread `0x00540CA0`, fclose `0x00540C20`) y `0x00461E0B` devuelve su **imagen
compactada**: la region que sigue a la tabla de relocalizacion, en
`aligned*4` con `aligned = (count + 0x200) & ~0x1FF`, movida al principio del
buffer. Con un breakpoint en `0x00461B90` y volcado de la cadena de la ruta
(`dumpstr`, que no consume el limite de volcados) salen **todas** las rutas que
abre el juego:

| t (ms) | Ruta | Llamante |
|---:|---|---|
| 1 696 | `...\GEX2\gex.dfx` | `0x00461E20` (`0x461E0B`) |
| 25 764 | `...\GEX2\level\map7.vfx` | `0x00461C41` (`0x461C32`, texturas) |
| 25 766 | `...\GEX2\level\map7.dfx` | `0x00461E20` (`0x461E0B`) |

El control de camara del menu viene, por tanto, de **`level\map7.dfx`**, el
.DFX **del nivel**, cargado en el mismo instante (25,766 s) en que la camara
despega (25,96 s). Y como la imagen compactada es **la misma region que el
parser del port ya extrae** (`gex_dfx_container.image`), no hace falta E/S
nuevo: basta decodificar dentro de la imagen.

**EL NODO.** La posicion esta en `+0x28` (int16 x3): la primera entrada de la
imagen tiene ahi `(2795, 77, 268)`, que es exactamente la posicion de camara
de la primera muestra de la serie publicada. Y el **encuadre final del menu
`(2243, 487, 196)` aparece como literal en la imagen** (offset `0xC356`, una
sola ocurrencia): el encuadre del menu es **un dato del nivel**, no una
constante del codigo.

**LA TEMPORIZACION: POR FRAME.** En el estado de la ruta 3D (bloque global
`0x006466D8`) hay un **contador int16 en `+0x46` que suma 1 en cada frame**
(1 150 de 1 189 pasos consecutivos; el resto son reinicios por cambio de
escena). No hay `GetTickCount` ni delta de tiempo en el avance. Por tanto la
unidad a reproducir en el port son los **428 frames**, no los 17,1 s: a 60 fps
la misma secuencia duraria ~7,1 s.

**CORRECCION DE LO PUBLICADO EL 2026-11-12.** La idea de un "array de
registros de **0x200 B** indexado con mascara `0x1FF`" era **incorrecta**:
`0x200` es la **alineacion** de la imagen del .DFX y `0x1FF` su mascara
(la misma aritmetica que ya usa `port/src/asset/dfx.c` con
`GEX_DFX_ALIGN_ADD`/`GEX_DFX_ALIGN_MASK`). El repo ya lo documentaba en
`U1_DFX_RELOCATION_AUDIT.md` § C.6 ("B (imagen compactada)").

**LO QUE SIGUE PENDIENTE.** La representacion de la trayectoria: los puntos
**intermedios** no estan como literales en la imagen (el punto medido en el
frame 200 no aparece), asi que hay que decodificar que contiene el nodo. La
rutina **por frame** que escribe la posicion de la camara (la copia de
`0x43B56B` es la colocacion de arranque). El papel de `+0x10/+0x12/+0x14`. Y
el estado de menu.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (§ 4.1 corregido, § 4.5-4.7
nuevas, § 6 y § 8 actualizadas), `PROJECT_STATE.md`, `ROADMAP.md` (duodécima
tanda), `RESEARCH.md`, `REVERSE_ENGINEERING.md` (lección 15) y este registro.
Sin cambios de produccion: el renderer, la camara del port y el codigo de
emision no se tocan.

## 2026-11-12 - 0.0.0 - Secuencia de camara hasta el menu principal: capturada, medida y documentada (sin implementarla en DX11 todavia)

Nuevo hito de investigacion: reconstruir el comportamiento **del original**
desde un arranque en frio hasta que el menu principal queda visible y
estable sobre MAP7. Se captura y se comprende; **no se implementa** nada en
DX11 (no se inventa ni una interpolacion ni una camara cinematografica).

**METODO.** Copia de trabajo del juego fuera de `C:\GEX_REZ` (que solo se
lee), ejecutable **intacto** (`md5 692b12825003417cc4a5a9d4db13eebe`, el
mismo de las capturas anteriores), instrumentacion con el trazador del repo
(`tools/frame-trace/tracer.cs`: breakpoints de hardware, sin parchear un byte,
y volcado de memoria de solo lectura con `ReadProcessMemory`).

**LO MEDIDO.**

1. **Sin entrada del jugador el juego no llega a la ruta 3D**: se queda en el
   bucle de cine S4 (`0x00538017` a los 3,67 s, `0x0053A5FB` a los 3,78,
   15,08 y 25,83 s) y en 70 s **no** se ejecutan ni el update por frame
   (`0x0043E1BA`) ni la emision de geometria (`0x004269C2`).
2. **Al entrar en la ruta 3D la camara vuela sola**: arranca en el primer
   frame de la ruta (~25,0 s) y dura **428 frames** (~17,1 s a ~25 fps, medido
   con una sesion sin volcados: 20,2-24,8 updates/s), sin que ninguna tecla
   lo provoque.
3. **La trayectoria**: del encuadre por defecto del nivel `(2341, 4071, 3074)`
   con Euler `(-397, 0, 2802)` al encuadre del menu `(2243, 487, 196)` con
   Euler `(-29, 0, 2842)`; un arco largo (sube a `Y = 6503`, baja a
   `Y = -8346` y vuelve) con aceleracion inicial, crucero y frenada final
   hasta el alto total. Despus, la camara **no vuelve a moverse** en 1 300
   frames.
4. **El mecanismo**: la camara **no interpola, copia**. En `0x43B56B..0x43B5CC`
   (funcion `0x0043B11D`) se copia `controlador[+0x28/+0x2A/+0x2C]` a
   `cam[+0x00/+0x02/+0x04]` (y a `cam+0x118..`). El controlador se obtiene en
   `0x43B294` callingando `0x461E0B` -> `0x461B90`, que **abre un fichero**
   (`fopen`/`fseek`/`ftell`) y devuelve un array de registros de **0x200 B**
   indexado con `and $0x1FF`: el material de la trayectoria vive en datos.
5. **No es una cinematica de video**: el S4 corre antes y en su propio bucle
   bloqueante; el movimiento ocurre en la ruta 3D, con el nivel dibujandose y
   con la camara del nivel (`0x0065CD80`).
6. El ajuste polinomico de grado 3 deja residuos de 1 495-7 081 unidades
   sobre rangos de 3 361-15 497, del orden del propio recorrido: un polinomio
   de bajo grado no describe la trayectoria. Esto **no demuestra por si solo**
   una spline ni identifica el interpolador o el numero de puntos de control.
7. El menu **no se dibuja por las rutas 2D** (0 llamadas a `0x00432BBD` glifo
   y `0x00432DD1` rectangulo en los 650 frames de la ruta 3D) y el recuento de
   llamadas de estado por frame sigue a la **visibilidad** (317-2 353), no al
   menu.

**LO QUE QUEDA EXPRESAMENTE PENDIENTE.** El instante exacto de aparicion de
los elementos del menu (no hay captura de pixeles: la ventana del juego
devuelve negro, y el estado de menu no se ha aislado en el mundo de
`0x00648900`); la decodificacion del nodo de control (0x200 B) y el origen
concreto del fichero que abre `0x461B90`; y si el avance del controlador es **por frame** o **por tiempo** (relevante porque el port corre a 60 fps y el
original aqui a ~25).

**DATOS PUBLICADOS.** `analysis/menu_camera_map7.tsv` (las 428 muestras del
vuelo + la muestra estable, sin rutas ni logs) y
[`S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md) (metodo, tabla
temporal, mecanismo, perfil, limites y diseño para DX11). Los logs crudos
**no** se publican.

**DOCUMENTACION.** `S3_MENU_CAMERA_SEQUENCE.md` (nuevo), `PROJECT_STATE.md`,
`ROADMAP.md` (undécima tanda), `RESEARCH.md` y `REVERSE_ENGINEERING.md`
(lección 14). Sin cambios de producción: **el renderer no se toca**.

**VALIDACIONES.** `port/build.ps1 test` (todas las suites, 0 fallos) y
`port/run_sanitizers.ps1` (O0, O2, ASan y UBSan, 20/20 OK).

## 2026-11-12 - 0.0.0 - Modos de mezcla por comando y byte alto del color de vértice: medidos en el juego original y corregido el alfa del port

Cierra los dos puntos que la ronda anterior dejó abiertos en la auditoría de
materiales. Ambos se resuelven **midiendo**, no deduciendo: con el trazador
del propio repo (`tools/frame-trace/tracer.cs`, breakpoints de hardware, **sin
parchear un byte**) sobre una **copia de trabajo** del juego (exe con md5
`692b12825003417cc4a5a9d4db13eebe`, idéntico al original).

**1. MODOS DE MEZCLA POR COMANDO.** El original cambia de estado de mezcla
según el comando (la selección está en `0x46558A` y depende de las banderas
`0x04`/`0x02` del byte de comando y del «modo de iluminación» en
`[0x57B8EC]`). Con 160 086 llamadas capturadas en MAP7:

| `grAlphaBlendFunction` | Dónde | Cuándo en MAP7 |
|---|---|---|
| `(1,5,4,0)` | `0x465A3D` | 1 116 comandos: toda la geometría del nivel |
| `(1,4,4,0)` | `0x465A14` | **6** comandos (los triángulos de la textura 370) |
| `(4,0,0,0)` | `0x4657BC` | 128 primitivas 2D (opcode `0x28`) |
| `(4,4,0,0)` (aditivo) | `0x465831`/`0x465881` | **0 apariciones** |
| `(0,0,6,0)` (borra) | `0x465859`/`0x4659CA` | **0 apariciones** |
| `(1,1,4,0)` | `0x4658A3`/`0x4659F2` | **0 apariciones** |

Los 6 comandos con `(1,4,4,0)` son los del opcode `0xB6` cuya textura no es
ARGB_4444, y en la referencia del port corresponden **uno a uno** a los 6
triángulos con la textura 370.

**2. EL BYTE ALTO DEL COLOR DE VÉRTICE.** El vértice que el juego entrega a
Glide se capturó en ejecución (6 000 volcados de 0x40 B): el color viaja en
**tres flotantes** (B, G, R, en el espacio 0..2 de Glide) y **no hay canal
alfa** (los dos huecos son constantes 0.0 y 255.0). El byte alto del color del
comando (`0x34`/`0xB4`/`0x36`/`0xB6`) es el **opcode**
(`0xB4 | ((color0 >> 24) & 3)`), no un alfa: nunca llega a la GPU. El alfa de
la unidad de mezcla es una **constante 1.0** (con alfa 0 el *alpha test* que el
juego habilita descartaría toda la geometría; con alfa ≠ 1 la escena entera
sería translúcida).

**3. CORRECCIÓN EN EL RENDERER (mínima).** El *pixel shader* hacía
`color.a = color.a * t.a`: el alfa del texel **por el byte alto del color por
vértice**, un byte que en los datos del juego es el opcode (0xB4 → 0,706;
0x34 → 0,204). Ahora el alfa de salida es **el del texel** (y 1.0 si la
textura no trae canal alfa o si no hay textura). Afecta a los **32
triángulos** ARGB_4444 del frame 0 de MAP7; el caso opaco no cambia (ya
devolvía alfa 1, como el original). Prueba de regresión en
`port/tests/test_d3d11_pipeline.c`: un triángulo con color de vértice
`0x40FFFFFF` (alfa 0x40) y textura ARGB_4444 debe salir **opaco**; con el
comportamiento anterior la prueba **falla** (comprobado).

**4. LO QUE NO SE CORRIGE Y POR QUÉ.** Los 6 triángulos con `(1,4,4,0)`
necesitan el estado `SRC_ALPHA`/`ONE` (el original **suma** al destino) y el
port usa un único estado global. El diseño de la corrección queda cerrado
(marca de opcode en la emisión, resolución del formato por índice de textura
en el renderer, agrupación de los índices en tramos contiguos con un
`DrawIndexed` por tramo, **sin tocar cámara, profundidad, orden de dibujo ni
niebla**), pero **no se aplica en esta ronda**: afecta al 0,5 % de la escena y
exige tocar la ruta de emisión y el dibujo.

**5. DOCUMENTACIÓN.** `docs/D3D11_FIRST_SCENE_PLAN.md` (§4.2, §9.2, §10, §14.9,
§16.9, §18.5, §19.3 y §19.8 revisadas; §19.10 y §19.11 nuevas),
`PROJECT_STATE.md`, `ROADMAP.md` (décima tanda), `RESEARCH.md`,
`REVERSE_ENGINEERING.md` (lección 13 nueva), `U1F_RESULTADOS.md` (§8.4) y
este registro.

**6. PRUEBAS.** `port/build.ps1 test`: todas las suites, **0 fallos**
(`test_d3d11_pipeline` pasa de 324 a 325 comprobaciones con la nueva).
`port/run_sanitizers.ps1`: **20/20 OK** (O0, O2, ASan y UBSan × 5 binarios).
Ejecución real con **GPU hardware** y MAP7: 1 123 triángulos emitidos, 62
texturas, 20 frames, 0 errores de frame, salida limpia.

## 2026-11-12 - 0.0.0 - La ecuación de la mezcla alfa de Glide, cerrada sobre el driver real: `grAlphaCombine(3,4,1,0,0)` = alfa del texel × alfa del vértice, con `SRC_ALPHA`/`INV_SRC_ALPHA`

Cierre de la auditoría de materiales: la semántica de `grAlphaCombine` que las
rondas anteriores dejaron pendiente queda **demostrada** sobre el driver que el
proyecto usa de verdad. **No se cambia el renderer**: el port ya reproduce
exactamente el caso auditado.

**EL DRIVER REAL, IDENTIFICADO.** `C:\GEX_REZ\SMOKE_H4A\glide2x_gex_real.dll`
no es el driver 3dfx SST-1: es **nGlide 2.10** (Zeus Software), una
implementación *software* de Glide 2.x sobre D3D9. Evidencia: la cadena
`Software\Zeus Software\nGlide2` (VA `0x1013CA58`) y el hecho de que el
`glide2x.dll` empaquetado (243 472 B) reenvía sus exportaciones a
`glide2x_gex_real._grAlphaCombine@20`, `..._grAlphaBlendFunction@16`, etc.
(cadenas en `0xB5F3`, `0xB5B0`, …).

**EL PROGRAMA, OBTENIDO DINÁMICAMENTE.** En vez de interpretar a mano las
plantillas de operandos, un *harness* i686 (`i686-w64-mingw32-gcc`) carga la
DLL, llama a `grGlideInit` y a `grAlphaCombine(...)` y **vuelca el programa que
el driver genera** (buffer RVA `0x159250`, texto plano en el mini-lenguaje del
driver). El barrido de los cinco parámetros es por tanto exhaustivo y no
interpretativo.

Para `(3,4,1,0,0)` (el caso ARGB_4444):

```text
mov r5, c0
mov r6, v0
mov r7, r4.a
mul r8, r7, r6
mov r9.a, r8
```

Con los registros del driver (`r4` = texel efectivo, `v0` = color de vértice
interpolado, `c0` = color constante, `c5`/`c6` = 0.0/1.0, `r9` = color
calculado, `r10` = color tras la niebla y `oC0` = salida), la ecuación es:

```text
alfa de salida r9.a = r4.a × v0.a = alfa del texel × alfa del color de vértice
```

**EL ESTADO DE MEZCLA, DESCIFRADO.** `grAlphaBlendFunction` traduce sus cuatro
factores a estados D3D9 (`D3DRS_SRCBLEND`=19, `D3DRS_DESTBLEND`=20,
`D3DRS_SRCBLENDALPHA`=207, `D3DRS_DESTBLENDALPHA`=208, más
`D3DRS_ALPHABLENDENABLE`=27), con las constantes `D3DBLEND` verificadas en
`d3d9types.h`. La tabla resultante (factor de Glide → factor D3D9) es
**coherente con las nueve llamadas del juego**, que de otro modo no tendrían
sentido gráfico.

**LAS LLAMADAS REALES DEL JUEGO.** Desensamblando `GEX3D.EXE` (función
`0x46558A`) se lee el argumento de cada `push`: el juego empareja el caso
ARGB_4444 (`grAlphaCombine(3,4,1,0,0)`, elegido cuando el formato de la
textura en tiempo de ejecución es `0x0C`) con
`grAlphaBlendFunction(1,5,4,0)` → **`SRC_ALPHA`/`INV_SRC_ALPHA`, alfa
`ONE`/`ZERO`**. Los otros modos que usa el juego son `(4,0,0,0)` (substituye),
`(4,4,0,0)` (aditivo), `(0,0,6,0)` (borra), `(1,1,4,0)` y `(1,4,4,0)`.

**CONSECUENCIA: EL PORT NO CAMBIA.** El *pixel shader* del port hace
`color = float4(color.rgb·t.rgb, color.a·t.a)`
(`port/src/render/d3d11_pipeline.c:160`) y su estado global es
`SRC_ALPHA`/`INV_SRC_ALPHA` con alfa `ONE`/`ZERO`
(`d3d11_pipeline.c:558-561`): **exactamente** lo que hace el original. Los **32
triángulos** ARGB_4444 del frame 0 de MAP7 (2,8 % de la escena) **no requieren
ningún cambio** y la hipótesis `SRC_ALPHA`/`INV_SRC_ALPHA` queda **confirmada
con evidencia**.

**PENDIENTES QUE SE REGISTRAN (sin tocar el renderer).**
- El **modo de mezcla por comando**: el original cambia de estado de mezcla
  según el comando (seis cuádruplas distintas) y el port usa uno global. Para
  el caso auditado coinciden; no está establecido a qué geometría de MAP7
  corresponden los modos aditivos.
- **Qué es `v0.a`**: en nGlide es el byte alto del color de vértice, y en los
  datos del juego ese byte es donde el emisor empaqueta el opcode
  (`0xB4 | ((color0 >> 24) & 3)`), no un alfa. Ni el hardware 3dfx ni el port
  se pueden afirmar equivalentes en ese punto sin el byte alto de la paleta de
  vértices (`0x555158`) en ejecución o un framebuffer del juego.
- La semántica **original del SDK 3dfx** y la equivalencia **píxel a píxel**
  siguen sin poder afirmarse (no hay encabezados del SDK en el entorno y la
  captura de ventana del juego devuelve negro).

**DOCUMENTACIÓN ACTUALIZADA.** `docs/D3D11_FIRST_SCENE_PLAN.md` (§4.2, §19.3,
§19.8 reescrita y §19.10 nueva), `PROJECT_STATE.md`, `ROADMAP.md` (novena
tanda), `RESEARCH.md`, `REVERSE_ENGINEERING.md` (lección 11 resuelta y 13
nueva) y `U1F_RESULTADOS.md` (§8.2/§8.4). **Sin cambios de producción**: no
se toca el renderer, la cámara, el orden de dibujo, la profundidad ni la niebla.

## 2026-11-11 - 0.0.0 - Validación dinámica de S-2: la cadena de cámara del port, igualada bit a bit al ejecutable original

**Contexto.** S-2 (recorrido BSP, visibilidad de cámara y emisión de
geometría) se había validado solo de forma estática. Esta pasada
contrasta el port con el **proceso original en ejecución**, con puntos de
interrupción de **hardware** y volcado de memoria de solo lectura, sobre una
copia de trabajo aislada del juego (`C:\GEX_REZ` intacto, sin parchear el
binario). Nivel de referencia: **AZTEC16**, forzado como `LEVEL\MAP7.DFX`.

**Lo observado en el original.**
- 1 recorrido BSP (`0x401C00`), 1 emisión (`0x4269C2`) y ~1517 polígonos
  dibujados por frame; **307** hojas visibles en el primer frame medido.
- Estado completo de la cámara (`0x0065CD80`): posición
  `(2341, 4071, 3074)`, Euler `(-397, 0, 2802)`, marco local de 5 vectores,
  matrices A/B/M, `a_cam`, `b_cam` y base identidad.

**Tres defectos reales del port, corregidos.**
1. `ángulos Euler sin negar`: el original los niega antes de rotar
   (`0x46DE51`, `0x46DE67`, `0x46DE7D`; también en la rama alternativa
   `0x46DECA`/`0x46DEE3`/`0x46DF06`). Corregido en
   `port/src/camera/camera.c` (`gex_cam_build_orientation`).
2. `M2` aplicado por filas en vez de por columnas: el original transforma una
   **fila** de la matriz de trabajo y escribe el resultado en la **columna**
   destino (`0x46E038..0x46E11D`, helper `0x4698B0`, `M2` en `0x646BE0`).
   Corregido en `gex_cam_apply_m2`.
3. Tabla trigonométrica redondeada en vez de truncada: la tabla retail
   (`0x00646C20`) coincide con `trunc(4096*sin(2πi/4096))` en las 1024
   entradas vivas y difiere del redondeo en 502. Corregido en
   `gex_cam_init_tables`.

**Resultado.** Con la cámara capturada, el port reproduce **bit a bit** el
marco local, M, A, B, `a_cam` y `b_cam` del original. Regresión añadida
en `port/tests/test_camera.c`: `test_dynamic_reference_camera()` (valores
capturados del proceso original) y `test_table_truncation()`. Suite completa
del port (20 binarios) verde con `-O0`, `-O2`, ASan y UBSan.

**Lo que sigue abierto (S-2 no se completa).** El recuento de hojas visibles
no coincide: **307** en el original frente a **0** en el port con la misma
cámara. Como la cadena de cámara ya es equivalente bit a bit, la
divergencia está en el **espacio de datos del nivel**: el nodo raíz que
el original somete a la prueba (centro `(-5818,-2134,2124)`, radio 1100, tipo
1) no aparece en la imagen decodificada por `port/src/asset/dfx.c` de
`AZTEC16.DFX` ni de las copias `MAP7.DFX`. La estructura del nodo y la
fórmula de visibilidad sí coinciden; falta determinar qué
transformación aplica el original al contenedor `.DFX` al cargarlo.

**Documentación.** `S2_CAMERA_VISIBILITY.md` § 14 (validación
dinámica y correcciones), `S2_BSP_TRAVERSAL.md` § 8 (comparativa y
diagnóstico), `REVERSE_ENGINEERING.md` § 4.1 (reglas de la validación
dinámica), `RESEARCH.md` (fuente de contraste dinámica), `ROADMAP.md` y
`PROJECT_STATE.md` (estado). `PROJECT_STATUS.svg` **sin cambios**: MAIN no
cambia de verdad y S-2 sigue abierta.

Formato: `YYYY-MM-DD - versión - descripción`.

## 2026-11-11 - 0.0.0 - Emision de S-2 validada triangulo a triangulo contra el original: se corrige la profundidad de referencia (maximo, no minimo) y la semantica de aborto de la subdivision

La emision de nivel del port reproduce ahora **exactamente** la del
ejecutable original: mismo conjunto de triangulos, **mismo orden de dibujo** y
mismas fases de la subdivision.

**Defecto 1 (correccion de la pasada anterior): la profundidad de referencia
es el MAXIMO de las tres, no el minimo.** `0x426CC1..0x426D06` (y el mismo
patron en `0x4262BE..0x426300` y en `0x4278A6..0x4278E5`) calcula

```text
if (A <= B)  r = (B <= C) ? C : B;   /* max(B, C) */
else         r = (A <= C) ? C : A;   /* max(A, C) */
```

es decir `max(A, B, C)` con `A = [0x647430]`, `B = [0x64742C]` y
`C = [0x6474A0]`. El commit `65ea2c6` lo habia leido como minimo (confundiendo
`cltd`/`subl`/`sarl`, que es division por dos con redondeo hacia cero, con una
correccion de signo previa a un desplazamiento) e introduced una regresion en
el port.

Evidencia dinamica (frame de referencia, `map7.dfx`):

- De los 3429 poligonos, 55 tienen profundidad *minima* `< 0x6A4` y 27 la
  tienen *maxima* `< 0x6A4`. El original subdivide exactamente los 27
  (27/27 con el maximo; 27/55 con el minimo).
- El orden real de dibujo (`0x0046558A`, comandos de tipo `0x34`) coincide con
  la secuencia del port **1123/1123** usando el maximo, y solo **14/1123**
  usando el minimo.

Correccion: `max_depth()` restaurado en `port/src/emit/emit.c` y
`gex_emit_class.maxz` vuelve a llamarse `maxz` (el nombre `zmin` de la pasada
anterior era incorrecto).

**Defecto 2: en la subdivision solo `det2d >= 0` aborta.** El emisor cercano
`0x426256` devuelve 0 (y por tanto aborta la subdivision) unicamente cuando el
determinante 2D es `>= 0` (`0x42629A`); todos los demas rechazos (recorte,
bucket fuera de rango, poligono oculto, fuera de pantalla) devuelven 1 y la
subdivision continua. El original solo comprueba el valor de retorno tras los
tres primeros bloques (`0x4272D4`, `0x4273AC`, `0x4274A1`); los bloques 4 a 7
no abortan nunca. El port abortaba ante cualquier fallo del gate.

**La diferencia "1252 frente a 1123" era un artefacto de medicion.**
`0x0046558A` dibuja comandos de **todo tipo**: en el frame de referencia son
1123 triangulos (`0x34`), 128 de tipo `0x1C` y 1 de tipo `0x14`; estos ultimos
129 no son triangulos de nivel (el unico emisor de nivel es `0x00426256`, y el
lejano `0x00426588` no se usa en MAP7 porque `[0x65BF04] = 0xFFFF`). El punto
de medida correcto es `0x0042649C` (triangulo aceptado en el bucket).

**Rama de subdivision reconstruida** (`0x426E71..0x427816`): los puntos medios
se calculan en el espacio del vertice como `(a+b)/2` truncado y se guardan en
`0x6476A8..0x6476D8`; hay siete bloques (cuatro principales: `(v0,m01,m20)`,
`(m20,m12,v2)`, `(m01,m12,m20)`, `(m01,v1,m12)`; y tres slivers: `(v0,v1,m01)`,
`(m12,v1,v2)`, `(v0,m20,v2)` solo si `(color0>>24)&2 == 0`), cada uno con su
propia proyeccion (`0x46A1D0`) y su llamada al emisor.

**Validacion resultante** (frame de referencia, con `map7.dfx`):

| Magnitud | Original | Port |
|---|---|---|
| Poligonos proyectados | 3429 | 3429 (profundidades identicas bit a bit) |
| Poligonos subdivididos | 27 | 27 (los mismos) |
| Subtriangulos intentados / emitidos | 39 / 0 | 39 / 0 |
| Triangulos aceptados | 1123 | 1123 |
| Orden de dibujo | 1123 triangulos | 1123/1123 en la misma posicion |

Por frame, los triangulos aceptados son 1123, 1128, 1143, 1169, 1154 y 1157 en
ambos procesos.

**Pruebas.** Regresion nueva en `port/tests/test_level_emit.c` (datos en
`port/tests/ref_emit_frames.h`): conjunto y orden de dibujo, fases de la
subdivision por frame, poligonos subdivididos y profundidades bit a bit. Se
anaden contadores de fase a `gex_emit_output` (`subdivide_count`,
`subdivide_aborted`, `subtriangle_count`, `subtriangle_emitted`). Suite del
port verde con `build.ps1 test`, ademas de `-O0`, `-O2`, ASan y UBSan.

**Documentacion.** `S2_BSP_TRAVERSAL.md` 9.5 (reescrito: contexto, las dos
correcciones con su evidencia, la reconstruccion de la rama de subdivision y
del gate, la comparacion fase a fase y lo que queda abierto),
`S2_CAMERA_VISIBILITY.md` 14, `RESEARCH.md`, `REVERSE_ENGINEERING.md` 4.1
(reglas 6 a 8: comparar fases, medir en el punto correcto y clasificar por
tipo de comando, y validar la semantica de una comparacion con datos),
`ROADMAP.md`, `PROJECT_STATE.md`, `CHANGELOG.md` y
`docs/D3D11_FIRST_SCENE_PLAN.md` 4.3.

## 2026-11-11 - 0.0.0 - Cierre de auditoria de materiales de MAP7: la semantica de grAlphaCombine queda pendiente y se acota su impacto; auditoria de YIQ_422

Cierre de la auditoria de materiales: se corrigen las afirmaciones que
presentaban como demostrada la semantica de la mezcla alfa de Glide, se
localiza el material que permitiria derivarla y se audita la decodificacion
YIQ_422 del port.

**CORRECCION DOCUMENTAL.** La semantica exacta de `grAlphaCombine` **no**
esta demostrada. Lo demostrado es que el original mezcla **por poligono**
segun el formato de la textura y cuales son los argumentos exactos de las
llamadas; lo hipotetico es que `(3,4,1,0,0)` equivalga a
`SRC_ALPHA`/`INV_SRC_ALPHA`. Se corrigen `docs/D3D11_FIRST_SCENE_PLAN.md`
4.2 y 18.5 (que lo daban por conocido) y se marca como hipotesis en el
resto de la documentacion.

**MATERIAL LOCALIZADO PARA CERRARLA.** No hay encabezados del SDK de Glide
2.x en el repo ni en el entorno (busqueda recursiva). El glide-shim del repo
es un proxy que no implementa la semantica y `glide2x.dll` esta empaquetado.
Si, `C:\GEX_REZ\SMOKE_H4A\glide2x_gex_real.dll` es una **implementacion
software de Glide sin empaquetar**: su `grAlphaCombine` (RVA 0x182A ->
0x1004CB90 -> 0x10011510) genera el programa de la unidad de mezcla del
Voodoo copiando plantillas de operandos elegidas por el valor de cada
parametro (`mov r5, v0`, `mul r8, r8, r7`, `lrp r8, r7, r6, r5`,
`sub r7, c6, r6.a`, ...), con las tablas en 0x1013D010..0x1013D31C. Queda
documentado como el siguiente paso; **no se cambia el renderer** porque la
diferencia no esta demostrada.

**IMPACTO ACOTADO.** El caso opaco se reproduce con independencia de esa
aritmetica (el pixel shader devuelve alfa 1 y el estado global
SRC_ALPHA/INV_SRC_ALPHA substituye el destino, que es lo que hace el
original). El caso ARGB_4444 usa la mezcla alfa habitual; si la aritmetica
del original fuera otra, la diferencia se limitaria a los **32 triangulos** con
textura ARGB_4444 del frame 0 de MAP7 (el **2,8 %** de la escena).

**AUDITORIA DE YIQ_422.** La decodificacion en CPU del port coincide con la
**referencia software del SDK** (`swlibs/texus/lib/dequant.c`,
`_txImgDequantizeYIQ422` con `txYABtoPal256`, y `nccnnet.c`): disposicion de
bits (`iy=(b>>4)&0x0F`, `ia=(b>>2)&0x03`, `ib=b&0x03`), coeficientes
`Y+A+B` en escala 1:1, croma de 9 bits con signo, saturacion a 0..255, alfa
255 y **un byte por texel** (el "422" del nombre es el nombre del SDK para el
formato YAB de 8 bits con tabla NCC). El empaquetado de las **7 723 tablas
NCC** de los 37 `.VFX` originales coincide byte a byte con el del SDK. **No
se afirma equivalencia pixel a pixel** con el silicio del Voodoo: el juego
sube la tabla a la TMU (`grTexDownloadTable(tmu=0, type=0, registro+0x14)`,
comprobado en ejecucion) y el hardware expande el YIQ, mientras que el port
lo expande en CPU; compararlo exigiria capturar el framebuffer del juego, que
no es accesible con las herramientas disponibles.

**PRUEBAS.** `test_map7_alpha_textures()` se amplia: ya no comprueba seis
indices fijos, sino que obtiene los **indices de textura realmente usados**
por la geometria de MAP7 (62) y exige que el subconjunto con formato
ARGB_4444 sea exactamente el de la referencia, en los dos sentidos (que no
falte ninguna y que no sobre ninguna). Se ha comprobado que la prueba
**falla** ante una referencia incorrecta (4 fallos y salida != 0 al
sustituir el indice 6 por el 7) y que se salta limpiamente si faltan los
ficheros originales.

**SIN CAMBIOS DE PRODUCCION.** No se tocan el renderer, la camara, el orden de
dibujo, la profundidad ni la niebla. Suite verde con `port/build.ps1 test` y
con `-O0`, `-O2`, ASan y UBSan.

**DOCUMENTACION.** `docs/D3D11_FIRST_SCENE_PLAN.md` 4.2, 18.5 y nuevas
secciones 19.8 (la semantica de `grAlphaCombine`: lo demostrado, lo
descartado y lo pendiente, con las direcciones del driver software) y 19.9
(auditoria de YIQ_422); `PROJECT_STATE.md`, `ROADMAP.md` (octava tanda),
`RESEARCH.md`, `REVERSE_ENGINEERING.md` 4.1 (regla 11: distinguir
"demostrado" de "hipotesis" en la documentacion) y `U1F_RESULTADOS.md` 8.2
(material para cerrar la ecuacion). `PROJECT_STATUS.svg` sin cambios: MAIN no
varia.

## 2026-11-11 - 0.0.0 - Auditoria correctiva de materiales: la niebla por objeto era una hipotesis falsa, colores exactos y NCC aclarada

Auditoria del modulo anterior de materiales, con comparacion comando a
comando contra el GEX3D.EXE en ejecucion.

**LO QUE SE DESCARTA.** El modulo anterior afirmaba que el color de niebla
cambiaba por poligono u objeto y dejaba esa parte "pendiente". Es
**incorrecto**: la variacion de color entre poligonos la produce el
**factor** de niebla (que depende de la profundidad mediante la LUT), no el
color destino. Capturado el color destino y el factor en el punto exacto de
la mezcla (breakpoint en `0x46B727`) para las 3476 mezclas del frame 0 de
MAP7:

| Color destino (B,G,R) | mezclas | con factor distinto de cero |
|---|---|---|
| `(0x14, 0x14, 0x5A)` | 749 | 722 |
| `(0, 0, 0)` | 2728 | **0** |

El color destino no cambia durante la emision del nivel (un solo cambio en
3476 mezclas consecutivas) y las mezclas con color negro tienen factor 0, sin
efecto visible. Lo que si es cierto es que el juego *mecanismo* actualiza el
color por objeto (`0x43DE14` toma los bytes `+0x48/+0x49/+0x4A` de una
estructura y `0x43DE4D` los `+0x40/+0x41/+0x42`, despues de la llamada a
`0x471E5F`); en MAP7 todos los objetos del nivel tienen el mismo valor, asi
que no se nota.

**LA PRUEBA SE ENDURECE.** `test_material_reference()` comprobaba
`same_rgb > 0`, es decir una coincidencia parcial que no demostraba
equivalencia. Ahora exige la coincidencia **exacta**: `same_rgb == 1123`. El
valor medido es 1123/1123 (los tres canales RGB de los tres vertices de los
1123 triangulos). El byte de alfa del color0 del original no se compara
porque lo ocupa el opcode del comando.

**LO QUE SE RESUELVE.** La hipotesis que U1F_RESULTADOS.md § 8.2 dejo
abierta sobre el campo `+0x0C` del registro de textura en tiempo de
ejecucion: **es el formato** de la textura. Las seis texturas que el original
mezcla con alfa (`grAlphaCombine(3,4,1,0,0)`) son exactamente las de
formato **ARGB_4444** (`0x0C`) del `map7.vfx`; el juego convierte el YIQ_422 y
el ARGB_1555 a un formato opaco de 8 bits. Nueva regresion en
`port/tests/test_vfx.c`: `test_map7_alpha_textures()` comprueba que los
indices de referencia {6, 8, 185, 188, 234, 241} son ARGB_4444 y que ninguna
otra textura usada por la geometria lo es.

**NCC E ILUMINACION.** La tabla NCC de 112 B no es una paleta ni una fuente
de iluminacion: es la tabla de descompresion del formato **YIQ_422**, y el
juego la sube a la TMU con `grTexDownloadTable(tmu=0, type=0, registro+0x14)`
solo para el formato 1. Comprobado en ejecucion: en el punto de la llamada
(`0x466146`) los argumentos son `tmu=0`, `type=0` (= `GR_TEXTABLE_NCC0`) y el
puntero a la tabla de cada textura. En Glide la expansion YIQ->RGB la hace el
hardware con esa tabla; el port la reproduce en CPU al decodificar el `.VFX`
(verificada contra la referencia del SDK, no a nivel de pixel contra el
framebuffer del juego). La **iluminacion no interviene en la ruta de emision
de nivel**: el camino de nivel solo aplica la niebla al color del vertice; la
rutina que modula por la normal y la luz (`0x46AA14`) es la de **modelos**, que
el port todavia no dibuja.

**LO QUE SIGUE ABIERTO.** La semantica exacta de los argumentos de
`grAlphaCombine`: el port usa la mezcla alfa habitual
(`SRC_ALPHA`/`INV_SRC_ALPHA`), que es la lectura habitual de
`grAlphaCombine(3,4,1,0,0)`; los encabezados del SDK Glide 2.x no estan en el
repo, asi que la aritmetica exacta de la llamada queda sin verificar (afecta a
32 de los 1123 triangulos del frame 0). La procedencia en el `.DFX` de la
estructura de la que el juego toma el color de niebla por objeto. La
equivalencia a nivel de pixel de la expansion YIQ_422 del port con el hardware
original.

**PRUEBAS.** Suite verde con `port/build.ps1 test` y con `-O0`, `-O2`, ASan y
UBSan sobre camera, bsp, level_emit y scene_level.

**DOCUMENTACION.** `docs/D3D11_FIRST_SCENE_PLAN.md` § 19.5-19.7 (la
hipotesis descartada con sus medidas, la NCC, la iluminacion y los limites
reales), `S2_BSP_TRAVERSAL.md` § 5.7 (el color destino de la niebla y
quien lo actualiza), `S2_CAMERA_VISIBILITY.md` § 15.6,
`U1F_RESULTADOS.md` § 8.2 (la hipotesis cerrada, marcada como resuelta),
`PROJECT_STATE.md`, `ROADMAP.md` (septima tanda), `RESEARCH.md`,
`REVERSE_ENGINEERING.md` y este `CHANGELOG.md`. Las afirmaciones del modulo
anterior que quedaban obsoletas se corrigen sin borrar el historial.

## 2026-11-11 - 0.0.0 - Materiales de MAP7: estado por poligono reconstruido, textura correcta y mezcla por poligono

La emision de S-2 ya reproducia al original triangulo a triangulo; este
modulo reconstruye el **material** de cada poligono (la parte que decide el
aspecto) y lo contrasta comando a comando con el GEX3D.EXE en ejecucion.

**Metodo.** Con breakpoints de hardware en 0x0046558A (el consumidor de
comandos), 0x00540532 (grAlphaCombine) y 0x0054057A (grAlphaTest) se captura,
para el frame 0 del escenario map7.dfx, el comando de 0x34 B que el original
dibuja para cada poligono y el estado de Glide que fija antes de cada uno. La
referencia queda en `port/tests/ref_material.h` (1123 comandos).

**Defecto 1 (corregido): el indice de textura se leia del dword erroneo.**
0x46558A toma el indice de textura de `word[cmd+0x1E] & 0x3FFF`, es decir de
la mitad alta del **SEGUNDO** dword del registro UV de 12 B (offset +6). El
port lo leia del primero (+2) y por tanto seleccionaba **texturas
equivocadas**: con map7.vfx cargaba 4 texturas en lugar de 62 y muestreaba
otra cosa. Corregido: los 1123 indices coinciden ahora uno a uno con los del
original.

**Defecto 2 (corregido): la mezcla era global, no por poligono.** El original
decide el modo de mezcla por comando a partir del registro de textura en
tiempo de ejecucion (el campo +0x0C = el formato con el que el juego tiene la
textura): ARGB_4444 -> `grAlphaCombine(3,4,1,0,0)` (MEZCLA con alfa) y
formato opaco -> `grAlphaCombine(1,0,0,2,0)` (opaco). En el frame 0 de MAP7
las seis texturas que el original mezcla (6, 8, 185, 188, 234 y 241) son
exactamente las de formato ARGB_4444 del map7.vfx: el juego convierte el
YIQ_422 y el ARGB_1555 a un formato opaco de 8 bits.

En el port el estado viaja con la textura, igual que en el original: la tabla
de texturas del shader lleva un flag por entrada ("trae alfa") y el pixel
shader devuelve alfa 1 para las texturas opacas. Con el estado de mezcla
global SRC_ALPHA/INV_SRC_ALPHA eso equivale a substituir el destino
(src*1 + dst*0), de modo que **no cambia el orden de dibujo** y no hace
falta un depth buffer ni agrupar por modo.

**Niebla.** En la ruta de nivel el original mezcla la niebla en el color del
vertice, antes de la textura (0x46B727 con el factor LUT[z>>2]); el port ya
lo hacia igual. El color destino de la mezcla ([0x6468A0] B, [0x647574] G,
[0x647560] R) se captura del original: B=0x14, G=0x14, R=0x5A para el frame
0. Con ese valor el port reproduce **los 1123 colores por vertice** del
original (los tres canales RGB, triangulo a triangulo). La ruta lejana
(0x426588, que MAP7 no usa) hace la niebla despues de la textura, con un
segundo comando de 0x24 B.

**Pruebas.** Regresion nueva `test_material_reference()` en
port/tests/test_level_emit.c: profundidades, coordenadas de textura e indice
de textura de los 1123 comandos, mas el recuento de colores coincidentes. Se
actualizan los dos registros UV sinteticos de las pruebas (test_level_emit.c y
test_geometry.c) al offset real (+6) y la expectativa de vertices
deduplicados de test_scene_level.c (4914 -> 5148, porque el indice de
textura forma parte de la clave de deduplicacion). Suite verde con
port/build.ps1 test y con -O0, -O2, ASan y UBSan.

**Ejecucion real** con GPU hardware (D3D11 11_1) y ventana Win32 de 960x540:
MAP7 se dibuja con 62 texturas decodificadas de map7.vfx y la geometria
aparece con su aspecto real (muros, suelos y texturas del nivel) desde el
punto de vista de la camara del juego. Antes de la correccion la escena
salia como una mancha oscura: con el indice de textura equivocado se
muestreaban cuatro texturas ajenas y el color de niebla iba a negro.

**Documentacion.** docs/D3D11_FIRST_SCENE_PLAN.md 19 (materiales),
S2_BSP_TRAVERSAL.md 5.14, PROJECT_STATE.md, ROADMAP.md (sexta tanda),
RESEARCH.md, REVERSE_ENGINEERING.md 4.1 (regla 9) y este CHANGELOG.md.

**Limites abiertos.** El color de niebla **por objeto** (el original lo
actualiza durante la emision, en 0x43DE14/0x43DE4D, desde una estructura
cuyo origen en el .DFX no esta identificado); el emisor lejano y su segunda
pasada de niebla (implementados pero sin validacion dinamica, porque MAP7 no
los usa); los materiales NCC con iluminacion.

## 2026-11-11 - 0.0.0 - Camara original del juego integrada en el renderer D3D11: MAP7 se dibuja con la camara real

El escenario `map7.dfx` (el que carga el original) se representa ahora en el
renderer de Direct3D 11 con la **camara real del juego**: sin matriz
sintetica y sin encuadre automatico. El modo diagnostico anterior se
conserva como opcion independiente (`--diagnostic-view`).

**Matriz de emision reconstruida desde la camara.** El bloque de 0x20 B al
que apunta `cam+0xE0` no es la `O` de la camara: es la `O` con las filas 0 y
1 escaladas por 1,6 y con la traslacion `E * (-camPos)`:

| Paso | Direccion | Operacion |
|---|---|---|
| 1 | `0x46DFA2..0x46E11D` | `O = M2 * R` |
| 2 | `0x46E2A3..0x46E2E8` | fila 0: `(v << 9) / 0x140` |
| 3 | `0x46E2EC..0x46E33C` | fila 1: `(v * 0x180) / 0xF0` |
| 4 | `0x46E33C` | fila 2: sin escalar |
| 5 | `0x46E340..0x46E448` | escala por fila de `cam+0x490/492/494` (`imul` + `sar 12`) |
| 6 | `0x46E4C6..0x46E51D` | traslacion `E * (-camPos)` (`sar 12`) |

Implementado en `gex_cam_build_emit_matrix()` (`port/src/camera/camera.c`).
Con la camara de referencia del frame 0 reproduce **bit a bit** la captura del
proceso vivo:

```text
m = [-2636 -5998 0] [-3430 1508 -5374] [3074 -1352 -2343]
t = (7467, 4494, 1345)
```

**Camara de referencia (MAP7, frame 0)**, capturada del objeto de camara del
GEX3D.EXE (`0x0065CD80`) con el breakpoint en `0x004269C2`: posicion
(2341, 4071, 3074), Euler (-397, 0, 2802) en Q12 de vuelta, focal 0x140
(320), ancho 0x180 (384), corte lejano 8500, escala por fila 0x1000 y base
identidad desactivada. Los parametros de proyeccion (centro 256/192 y plano
cercano 160) los fija el juego en `0x4636DD..0x4636FB`.

**Integracion.**

- `port/src/camera/camera.c`: `gex_cam_build_emit_matrix()` y los campos
  `row_scale[3]`, `proj_cx`, `proj_cy` y `near_z` de `gex_camera`. El campo
  `far` pasa a llamarse `far_plane` porque `far` es una macro de los
  encabezados de Windows y rompia la compilacion del modulo Win32.
- `port/src/scene/scene_level.c`: `gex_scene_reference_camera()` y
  `gex_scene_level_load_camera()`, que recorre el BSP con la prueba de
  esfera de la camara y emite con la matriz de `cam+0xE0` en una sola pasada.
- `port/src/app/i4_main_win32.c`: `--level` usa la camara original;
  `--diagnostic-view` conserva la vista sintetica.

**Validacion frente al original** (referencias en
`port/tests/ref_emit_frames.h` y `port/tests/ref_map7_frames.h`):

| Magnitud (frame 0) | Original | Port |
|---|---|---|
| Hojas visibles | 307 | 307, mismas hojas y mismo orden |
| Matriz de emision | captura | identica bit a bit |
| Traslacion | (7467, 4494, 1345) | identica bit a bit |
| Triangulos aceptados | 1123 | 1123 |
| Orden de dibujo | 1123 triangulos | 1123/1123 en la misma posicion |

**Pruebas.** Regresiones nuevas: `test_emit_matrix_reference()` en
`port/tests/test_camera.c` (matriz de emision bit a bit contra la captura y
efecto de la escala por fila) y `test_map7_camera_mode()` en
`port/tests/test_scene_level.c` (hojas, matriz, triangulos y orden de
dibujo contra las referencias del original). Suite verde con
`port/build.ps1 test` y con `-O0`, `-O2`, ASan y UBSan sobre camera, bsp,
level_emit y scene_level (`port/run_sanitizers.ps1`, ahora en el repo).

**Ejecucion real** con GPU hardware (D3D11 11_1) y ventana Win32 de
960x540: el port dibuja MAP7 con las texturas de `map7.vfx` y las mismas
1123 primitivas que el original; la ventana muestra la geometria desde el
punto de vista de la camara del juego. La captura no se sube al
repositorio.

**Documentacion.** `S2_CAMERA_VISIBILITY.md` 15 (construccion de la matriz
de emision, camara de referencia, integracion, resultado y limites),
`S2_BSP_TRAVERSAL.md` 5.14, `docs/D3D11_FIRST_SCENE_PLAN.md`,
`PROJECT_STATE.md`, `ROADMAP.md`, `REVERSE_ENGINEERING.md` 4.1 (regla 8: una
matriz de proyeccion no es una matriz de vista) y este `CHANGELOG.md`.
`PROJECT_STATUS.svg` sin cambios: MAIN no varia.

**Limites abiertos:** el vuelo de camara frame a frame del original, la LUT
de niebla por vertice (`[0x64FEA8]`, solo afecta al color), el color de
niebla animado y los materiales.

## 2026-11-11 - 0.0.0 - Emision de S-2 validada contra el original: contexto real capturado y corregida la profundidad de referencia

**Contexto de emision capturado** (breakpoint de hardware en `0x004269C2`, nivel
`map7.dfx`, el mismo que carga el juego):

- `0x65CD60`: 9 `int16` Q12 (matriz de emision) y `+0x14`: 3 `int32`
  (traslacion). La matriz es **exactamente** la `O` del port escalada por 1,6
  en las filas 0 y 1 (`0x46DFA2`: `(v<<9)/0x140` y `(v*0x180)/0xF0`, y luego
  `x cam[0x490]/4096` y `x cam[0x492]/4096`, que valen 1).
- Proyeccion: focal `[0x646850]` = 320, cx `[0x646814]` = 256, cy
  `[0x646818]` = 192, `near_z` `[0x6474E8]` = 160.
- Niebla: LUT `[0x64FEA8]` (3464 `int16`), umbral `[0x65BF80]` = 6299, split
  `[0x65BF04]` = 0xFFFF, A `[0x647564]`, B `[0x647570]`, color `[0x6474C4]`.

**Defecto encontrado y corregido.** `0x426CC1..0x426D06` calcula
**min(A,B,C)** de las tres profundidades proyectadas, no el maximo: ese valor
decide la subdivision (`0x426D09`, umbral `0x6A4`), la niebla (`0x426D2F`),
la eleccion de emisor (`0x426DE8`) y la clave de bucket (`0x426303` en el
emisor cercano `0x426256`). El port usaba el maximo (`max_depth()`), con el
nombre `maxz` que resulto ser incorrecto. Correccion: `min_depth()` en
`port/src/emit/emit.c` y `gex_emit_class.maxz` renombrado a `zmin`; los tests
de emision se actualizan a la semántica real.

**Resultado.** Con la correccion, la **proyeccion del port reproduce bit a
bit** las profundidades capturadas del original (los 16 primeros poligonos del
frame de referencia) y el contexto de emision es identico. Regresion anadida en
`port/tests/test_level_emit.c` con los datos en
`port/tests/ref_emit_frames.h`.

**Lo que sigue abierto.** El port emite 1123 triangulos frente a los 1252
dibujos del original en el frame de referencia (y 1128/1356, 1143/1368,
1169/1395, 1154/1380, 1157/1386 en los cinco siguientes). La diferencia esta
**localizada en la rama de subdivision**: el port subdivide 110 poligonos y de
ellos no emite ningun subtriangulo (el gate los descarta: 1115 por `det2d` y
1191 por estar fuera de pantalla), mientras el original proyecta 831 veces mas
que poligonos tiene (4260 frente a 3429) y llama 3441 veces al emisor
cercano (el port, 1123). La equivalencia exacta de esa rama es el punto
pendiente de S-2: **S-2 no se declara completa**.

**Trazador.** `tools/frame-trace/tracer.cs` incorpora ahora opciones de
volcado de solo lectura (`dump:`, `dumpabs:`, `dumpind:`, `dumpraw:`,
`dumpabsraw:`, `dumpabsind:`, `dumpstack:`, `dumpstr:`, `regs`, `dumplimit:`),
documentadas en su README; son las que han permitido capturar el contexto de
emision y las profundidades del original.

**Documentacion.** `S2_BSP_TRAVERSAL.md` 9.5 (contexto, defecto corregido y
diferencia pendiente), `S2_CAMERA_VISIBILITY.md` 14.7, `RESEARCH.md`,
`REVERSE_ENGINEERING.md` 4.1 (regla 6: comparar fases, no solo totales),
`ROADMAP.md`, `PROJECT_STATE.md`, `CHANGELOG.md` y
`docs/D3D11_FIRST_SCENE_PLAN.md` 4.3.

Suite del port verde (20 binarios) con `build.ps1 test`, ademas de `-O0`, `-O2`,
ASan y UBSan sobre camera, bsp y level_emit.

## 2026-11-11 - 0.0.0 - S-2 validado contra el original: el nivel `map7.dfx` y la lista de hojas idéntica

**Hallazgo principal.** El ejecutable original **no** carga `AZTEC16.DFX`:
construye la ruta del nivel con el `sprintf` de `0x00463403` y usa
`C:\GEX_REZ\GEX2\level\map7.dfx` (ruta capturada en vivo con el trazador
sobre el argumento del cargador `0x00461E0B`). La discrepancia medida en la
tanda anterior (307 hojas visibles frente a 0) comparaba, por tanto, **niveles
distintos**: `AZTEC16.DFX` en el port frente a `map7.dfx` en el juego.

**Carga y buffer del nivel.** `0x00461E0B` lee el fichero, calcula
`aligned = ((count + 0x200) >> 9) << 9`, relocaliza con `0x004735C0` (los
DWORD de la tabla de offsets pasan a `B + v`) y compacta la imagen de
`B + 4*aligned` a `B`; devuelve `B` en `EAX` (`0x00461EC9`). Medido:
`B = 0x1940CF4C`, descriptor del nivel en `B + 0xDDE8`, y **raíz del BSP en
`B + 0x9CE94`**, exactamente el `root_bsp` que extrae
`gex_dfx_load_level`. El parser del contenedor y el descriptor del port son
correctos.

**Nodo raíz real** (48 bytes leídos de una vez): centro `(-5818,-2134,2124)`,
radio `19460`, normal `(-2034,-3034,536)` en `+0x0C`, tipo `1` en `+0x12`, y los
punteros a hijos ya relocalizados (el original guarda punteros absolutos; el
port guarda offsets en el mismo espacio de imagen).

**Resultado.** Con la cámara capturada y el nivel correcto, el port reproduce
**18/18 frames** consecutivos con el **conteo y la lista completa de hojas
visibles idénticos** al original (307, 306, 303, 301, 303, 302, 302, 307, 310,
305, 292, 291, 305, 308, 310, 309, 297, 295 hojas).

**Cambios en el repositorio.**
- `port/tests/test_bsp.c` + `port/tests/ref_map7_frames.h`: regresión con los
  18 frames de referencia (cámara, conteo y lista de hojas).
- `tools/frame-trace/tracer.cs`: opciones de volcado de solo lectura
  (`dump:`, `dumpabs:`, `dumpind:`, `dumpraw:`, `dumpabsraw:`, `dumpstack:`,
  `dumpindraw:`, `dumpstr:`, `regs`, `dumplimit:`), documentadas en el README.
- `port/src/render/d3d11_renderer.c`: se elimina el helper estático
  `release_partial`, no usado, que impedía que `port/build.ps1 test`
  terminara (el script aborta con cualquier aviso del compilador).
- `port/tests/test_d3d11_renderer.c`: comparaciones con `uint64_t` explícito
  (mismo aviso, en el test).

**Documentación.** `S2_BSP_TRAVERSAL.md` §9 (el nivel real, el cargador, el
nodo raíz y la comparación frame a frame), `S2_CAMERA_VISIBILITY.md` §14.6-14.7,
`PROJECT_STATE.md`, `ROADMAP.md`, `RESEARCH.md`, `REVERSE_ENGINEERING.md` §4.1
y `docs/D3D11_FIRST_SCENE_PLAN.md` §4.3: se corrigen las afirmaciones
obsoletas (la emisión ya estaba implementada; la validación dinámica del
recorrido y la visibilidad ya está hecha).

**Lo que sigue abierto.** La **comparación cuantitativa de la emisión**: el
original dibuja ~1517 polígonos por frame y el port emite sobre un contexto
reconstruido estáticamente, no sobre una captura del original. Hasta esa
comparación, el contrato de emisión (§11 del plan D3D11) no se da por validado
y **S-2 no se declara completa**.

## 2026-11-11 - 0.0.0 - Auditoría documental posterior al Módulo 4C: consolidación del estado real

Auditoría **solo documental** (sin cambios de funcionalidad) del repositorio
tras el commit `97c07ba` (Módulo 4C). Se corrigen afirmaciones que habían
quedado desfasadas y se dejan explícitas las limitaciones reales.

**Cifras corregidas.** El informe del Módulo 4C decía 3 010 comprobaciones de
`test_vfx`; el `CHANGELOG.md`, el `RESEARCH.md` y
`docs/VFX_TEXTURE_FORMAT.md` seguían con **2 968**, que era la cifra anterior
a añadir las pruebas del banco de texturas. El valor **real y verificado** es
**3 010** (`test_vfx: 3010 checks, 0 failures`); se ha ejecutado el código,
no estimado. Las entradas históricas del `CHANGELOG.md` (1 668, 2 223, 2 968)
**no se tocan**: son el registro fiel de cada commit.

**Otras cifras verificadas y corregidas** (ejecutando el código, sin estimar):
`test_level_emit` documentaba **38 809** comprobaciones y realmente hace
**38 855**; `test_d3d11_device` documentaba **314** y hace **332**. Se han
corregido en `docs/D3D11_FIRST_SCENE_PLAN.md`, `docs/D3D11_DEVICE.md`,
`docs/TESTING.md`, `S2_BSP_TRAVERSAL.md`, `ROADMAP.md`, `PROJECT_STATE.md`,
`README.md` y `port/README.md`. El renderer (R-3/R-4) documentaba **104**
comprobaciones: la cifra real es **145** con ventana y **15** en una sesión sin
escritorio (donde la parte de swapchain se omite), y así queda escrito. Las
entradas históricas del `CHANGELOG.md` **no se tocan**.

**Afirmaciones obsoletas corregidas**

- `PROJECT_STATE.md`: el bloque "Pendiente de integración" ya no incluye la
  creación de recursos de textura (Módulo 4C, hecho) y dice con precisión que
  el escenario **ya se renderiza con las texturas del `.VFX`** pero **todavía no
  con la cámara real**; el estado de los hitos marca el Hito 4 (texturas) como
  cerrado; y el punto de R-3 a R-5 ya no afirma que "lo que sigue sin existir
  es... texturas".
- `docs/D3D11_FIRST_SCENE_PLAN.md`: §4.2 ("Necesitan validación") y §9.2
  ("Pendientes expresos") seguían listando los *shaders* y el *formato NCC*
  como pendientes; ahora se marcan como **hechos** (con la referencia a la
  sección que lo demuestra) y se mantiene el *clipping*, el *blending* por
  polígono y el resto como pendientes. §15.8 y §15.9 (el registro del Módulo
  5A) se anotan como históricos y se duplicaban dos líneas idénticas
  (`WM_SIZE` y S-2). §5 (interfaz de "escena") y §16 ya no dicen que falten
  texturas.
- `docs/VFX_TEXTURE_FORMAT.md`: la tabla de ficheros y §7.5 ("Pruebas
  (reales)") reflejaban 2 968 comprobaciones.
- `RESEARCH.md` (S-31) y `ROADMAP.md` (S-4): misma cifra obsoleta.
- El bloque de 112 B de `+0x14` seguía llamándose "tabla de paleta" en
  varios sitios (`docs/D3D11_FIRST_SCENE_PLAN.md` §5 y §17,
  `PROJECT_STATE.md`, `REVERSE_ENGINEERING.md`,
  `docs/RENDERER_ARCHITECTURE_RESEARCH.md` y `docs/SUBSYSTEM_SEGMENTS.md`, en
  la descripción de `grTexNCCTable`): ahora es **tabla NCC** (`GuNccTable`).
- `docs/D3D11_FIRST_SCENE_PLAN.md` §15.9 (limitaciones del Módulo 5A)
  **duplicaba** dos líneas idénticas (`WM_SIZE` y S-2); se han eliminado.
- `ROADMAP.md` (S-5 y S-5b) seguían diciendo "falta: texturas" y "falta:
  carga del nivel real": ambos están hechos (Módulos 4C y 5B).

**Limitaciones que se conservan explícitamente**

1. La **cámara original** sigue sin validación dinámica: el encuadre es el
   **diagnóstico** del port, no el del juego, y de ella depende el factor de
   zoom de la UV.
2. **No hay *depth buffer***: se sigue el orden del painter (orden de emisión),
   como en el original.
3. **Niebla**: se aplica dentro del color por vértice, es decir **antes** de
   la textura; el original la aplica después, en el combinador de color.
4. **Blending alfa**: se aplica a todo el dibujo; el original lo activa **por
   polígono** según el formato de la textura.
5. **S-2 sigue abierta**: la validación dinámica del recorrido BSP, la
   visibilidad y la emisión de geometría contra el ejecutable original **no**
   se ha hecho y no se declara hecha.

`PROJECT_STATUS.svg` **no cambia**: MAIN sigue en 40 % (falta la cámara real y
el *depth buffer*).


## 2026-11-11 - 0.0.0 - Módulo 4C: las texturas del `.VFX` en Direct3D 11

El nivel real de AZTEC16 deja de mostrarse como una maqueta de color plano:
sus texturas originales (`.VFX`) se decodifican y se muestrean en D3D11.
Documentación: `docs/D3D11_FIRST_SCENE_PLAN.md` §18 y
`docs/VFX_TEXTURE_FORMAT.md` §9.

**Lo implementado**

- **Banco de texturas portable** (`port/include/gex/vfx_texture.h`,
  `port/src/asset/vfx_texture.c`): carga el `.VFX` del nivel y decodifica a
  RGBA8 (alfa recto) las entradas que la geometría usa de verdad, indexadas
  por el índice de textura de 14 bits. Una entrada con un formato sin
  decodificador **no** se sustituye por nada inventado: sencillamente no hay
  textura para ese índice y el shader dibuja ese polígono con el color por
  vértice.
- **Atlas D3D11** (`port/include/gex/render/d3d11_texture.h`,
  `port/src/render/d3d11_texture.c`): una textura 2D con todas las texturas
  del nivel dentro, cada una con **un texel de borde replicado** para que el
  filtrado bilineal no mezcle una textura con la vecina; su
  `ID3D11ShaderResourceView`, un sampler **lineal + WRAP** y el constant
  buffer con la tabla de búsqueda (índice del `.VFX` → tamaño y posición).
- **Shader**: el vertex shader pasa la UV y el índice de textura
  (`nointerpolation uint`, atributo por polígono) y el pixel shader muestrea
  el atlas y modula el color por vértice con el texel (`textura * color`, alfa
  incluido). El blending alfa se activa como en el original.
- **Aplicación** (`port/src/app/i4_main_win32.c`): con `--level` se deduce el
  `.VFX` del `.DFX`, se carga el banco, se crea el atlas y se enlaza al
  pipeline. **La ruta del cubo de prueba no cambia.**
- **Geometría**: la UV del vértice se normaliza **dividiendo entre 256** (no
  255): el byte 255 es el último texel, no el borde derecho, y con `/255` el
  sampler con WRAP devolvía el primer texel (costura en el borde de cada
  polígono). Sigue siendo reversible (`round(u * 256)` = byte original).

**Decisiones y su porqué**

- **La coordenada del original es `byte / 16.0f`** (`0x0046619D`, en el
  manejador 3D `0x00465E5A`), con un divisor **constante**: el byte de UV vive
  en un espacio independiente de la resolución de la textura. El port lo
  interpreta por defecto como coordenada en **texels** (la textura se repite
  cada `w x h` texels), porque es la única lectura que mantiene la **densidad
  de texels constante** entre texturas de distinta resolución. La lectura
  "normalizada" (el byte = fracción de la textura) también está implementada
  (`GEX_NCC_UV_MODE_NORMALIZED`) y se puede cambiar sin tocar la geometría;
  las dos producen imágenes distintas (el 69 % de los píxeles con geometría
  cambia) y se han capturado las dos en ejecución real.
- **Texture array descartada**: es la opción más directa (una rebanada por
  textura), pero en este equipo la creación de un array 2D con datos
  iniciales falla con `E_INVALIDARG` (hardware y WARP) y llega a colgar el
  driver. Es un límite del entorno, no del diseño.
- **Varias llamadas de dibujo descartadas**: romperían el orden del painter
  (el port dibuja en el orden de emisión, sin *depth buffer*).
- **Modos de filtrado del original**: el ejecutable no importa
  `grTexFilterMode`, `grTexClampMode` ni `grTexMipMapMode`, así que usa los
  valores por defecto de Glide 2.x (lineal, WRAP y sin mipmaps, lo que encaja
  con que los 15 251 registros medidos tengan `smallLod == largeLod`).

**Pruebas**

- `port/tests/test_vfx.c`: **3 010 comprobaciones, 0 fallos** (`-O0`, `-O2` y
  ASan/UBSan), incluido el banco de texturas (índices válidos e inválidos,
  entradas no decodificables, contraste con los originales).
- `port/tests/test_d3d11_pipeline.c`: **324 comprobaciones, 0 fallos** (WARP):
  creación y destrucción del atlas, argumentos inválidos, estado "ya
  inicializado" y una **prueba de muestreo** con un `.VFX` sintético de 64x64
  en `ARGB_4444` (la UV en el byte 32 debe pintar el texel 8: R = 136,
  G = 136, B = 255).
- Suite completa: **16/16 sin regresiones**.

**Ejecución real (GPU hardware, ventana Win32)**

`gexloop.exe --level ...\AZTEC16.DFX` (960x540, 120 presents, 0 errores de
frame, salida limpia): `textures: 2 decodificadas de '...AZTEC16.vfx' (atlas
132 x 34), 0 fallidas`. La captura de la ventana (`PrintWindow`) confirma que
la geometría sale **texturizada**: 3 101 colores distintos en la imagen (antes
era una maqueta de color plano) y el contenido de la textura se reconoce en el
panel con marco de la pared.

**Pendiente / límites**

1. La **cámara real del juego (S-2)** sigue sin validarse: el encuadre es el
   diagnóstico del port y el factor de zoom de la UV depende de esa cámara.
2. La **niebla** se aplica antes de la textura (el original la aplica después,
   en el combinador de color de Glide).
3. El **blending alfa** se aplica a todo el dibujo; el original lo activa por
   polígono según el formato de la textura.
4. El atlas tiene límites (64 texturas, 4 096 px por fila).


## 2026-11-11 - 0.0.0 - Auditoría correctiva del Módulo 4B: `GuNccTable`, `GR_TEXFMT` y decodificadores de píxel

Corrección de las conclusiones del Módulo 4B (`b71122a`) tras contrastarlas
con la documentación oficial de Glide 2.x y con el **SDK de Glide 2.x** (paquete
`glide 2002.04.10ds1`, el código de la biblioteca de 3dfx). Tres de las
conclusiones anteriores eran **incorrectas** y se corrigen aquí; el resto se
confirma. Detalle, evidencia y resultados negativos en
[`docs/VFX_TEXTURE_FORMAT.md`](docs/VFX_TEXTURE_FORMAT.md) §4 y §6.

**Correcciones:**

- El bloque de 112 B de `+0x14` **no es una paleta**: es una **`GuNccTable`**
  (`yRGB[16]` + `iRGB[4][3]` + `qRGB[4][3]` + `packed_data[12]` = 112 B
  exactos). La paleta de Glide 2.x (`GuTexPalette`) son 1 024 B y el `type = 0`
  que el juego pasa a `grTexDownloadTable` (`0x0046614A`) es
  `GR_TEXTABLE_NCC0` (la paleta sería `2`). Prueba byte a byte: el
  `packed_data` de **todas** las tablas de los 37 `.VFX` originales coincide
  con el que el SDK calcula desde los campos crudos.
- Los identificadores de `+0x0C` **sí** son los de la enumeración
  `GrTextureFormat_t` de Glide 2.x: **1 = `GR_TEXFMT_YIQ_422`**,
  **11 = `GR_TEXFMT_ARGB_1555`**, **12 = `GR_TEXFMT_ARGB_4444`**
  (`0 = `GR_TEXFMT_RGB_332`).
- Las dimensiones **sí** se derivan: el registro es un `GrTexInfo` de Glide 2.x
  con el orden **smallLod, largeLod, aspectRatio, format, data**; el LOD fija
  el lado mayor (`256 >> lod`) y el aspecto lo divide (`8x1`…`1x8`). El
  tamaño esperado del bloque coincide con `dword[+0x84]` en **15 251 de 15 251
  registros** de los 37 `.VFX` (formato 1: 7 723, 11: 4 698, 12: 2 830), todos
  con un único nivel.

**Resultado negativo que se descarta:** la discontinuidad horizontal menos
vertical no identifica un ancho porque mezclaba texturas de tamaños distintos;
con el tamaño ya demostrado la lectura del raster es inmediata y sale una
imagen coherente.

**Implementación (portable, sin D3D11, sin tocar los originales):**

- `port/include/gex/vfx.h` + `port/src/asset/vfx.c`: la semántica de la
  **tabla NCC** sustituye a la de "paleta"
  (`GEX_VFX_NCC_TABLE_BYTES`, `gex_vfx_format_has_ncc_table`,
  `gex_vfx_ncc_table_twin`, `gex_vfx_ncc_table_parse/pack`) y se añade el
  cálculo de dimensiones (`gex_vfx_texture_info_get`,
  `gex_vfx_texture_level_size/offset`).
- `port/src/asset/vfx_decode.c` (nuevo): **decodificadores CPU** de
  `ARGB_1555`, `ARGB_4444` y `YIQ_422` (con la tabla NCC), con salida **RGBA8**
  y alfa recto, validación de tamaños, truncamientos, desbordamientos y
  formatos no soportados (`gex_vfx_decode_level` despacha por el formato del
  registro).
- `port/tests/test_vfx.c`: **2 968 comprobaciones, 0 fallos** en Clang `-O0`,
  `-O2` y ASan/UBSan: dimensiones contra la tabla de tamaños de Glide 2.x,
  round trip del empaquetado NCC, decodificadores con valores conocidos a mano
  y contraste con los originales (tamaño de cada bloque, `packed_data` de
  cada tabla y decodificación determinista).

Documentación actualizada: `docs/VFX_TEXTURE_FORMAT.md` (reescrito),
`RESEARCH.md` (S-29 corregido y **S-30** nuevo), `REVERSE_ENGINEERING.md`,
`ROADMAP.md` (S-4), `PROJECT_STATE.md`, `docs/D3D11_FIRST_SCENE_PLAN.md`
(módulos **4B cerrado** y **4C** nuevo, que era el 4B de la integración
D3D11) y este `CHANGELOG.md`.

Estado: el **formato de píxel**, las **dimensiones** y el **contenido de la
tabla NCC** quedan **DEMOSTRADOS** y hay decodificadores CPU verificados, así
que el Módulo 4C (recursos `ID3D11Texture2D`, `ID3D11ShaderResourceView` y
binding) ya no está bloqueado por los datos. Sigue **DESCONOCIDO** el
`FONT.3DF` (ruta `gu3dfLoad`) y el formato 0 (`RGB_332`), que no aparece en
ningún `.VFX`. Fuera de alcance: no se ha tocado el renderer, los shaders ni
la escena. S-2 sigue sin validación dinámica contra el ejecutable y no se
declara completo. `PROJECT_STATUS.svg` no cambia (MAIN 40 %).


## 2026-11-11 - 0.0.0 - Módulo 4B: búsqueda del formato de píxel de las texturas VFX

Continuación del Módulo 4A: REA de las rutas que entregan los registros VFX a
Glide y análisis de los bloques de datos de los `.VFX` originales (solo
lectura). **No se implementa ningún decodificador**: el formato de píxel no ha
quedado demostrado y no se inventa.

Hallazgos (documentados en `docs/VFX_TEXTURE_FORMAT.md` §5):

* **El registro VFX es un `GrTexInfo` de Glide (DEMOSTRADO).** El `GrTexInfo`
  que el juego construye para la fuente (`0x0065BFA0`, relleno en
  `0x00432AB7..0x00432AE2`) tiene la misma disposición que el registro VFX:
  `+0x00/+0x04/+0x08` tres campos, **`+0x0C` = formato** y **`+0x10` = puntero
  a los datos**; el cargador de `.VFX` (`0x00461C32`) escribe ese puntero con
  `registro + 0x8C` y entrega el registro tal cual a `grTexDownloadMipMap` y
  `grTexSource`. Esto confirma la hipótesis que U-1f dejó abierta
  (`U1F_RESULTADOS.md` §8.2) para `+0x0C` y `+0x10`.
* **Comportamiento por formato (DEMOSTRADO):** el **formato 1** es el único que
  sube una **tabla de paleta** desde `+0x14` (`grTexDownloadTable`, en
  `0x0046614A` y `0x004670FC`); el **formato 12** es el único que activa el
  blending alfa (`0x00465667`); el formato 0 se distingue con otro modo de
  alfa. Los identificadores **no** son los de la enumeración `GR_TEXFMT` de
  Glide.
* **La paleta (DEMOSTRADO presencia, tamaño y compartición):** ocupa **112 B
  (`0x70`)** desde `+0x14`; el juego la **comparte** entre dos texturas
  copiando el bloque entero (`memcpy` de 0x70 B en `0x004732FB`). Medido en
  los originales: las 218 entradas de formato 11 y 12 de AZTEC16.VFX tienen el
  bloque **a cero** y las 42 de formato 1 lo tienen **con datos**; hay **un par
  de entradas con paleta idéntica** (25 y 83), que es justo el caso que
  resuelve ese `memcpy`.
* **Los bloques no son un raster plano (resultado negativo).** Para los tres
  formatos se midió la discontinuidad horizontal menos la vertical para
  anchos candidatos (4…256): el «mejor» ancho no es consistente ni dentro de
  un mismo grupo `(A,B,C,formato)`, así que los datos no son un raster 2D
  simple de 1 o 2 bytes por píxel (o la prueba no tiene señal suficiente).
* **Sin descompresor:** los bytes se entregan a Glide **verbatim**; no existe
  ninguna routine de descompresión en el ejecutable.

Implementación (portable, sin D3D11, sin tocar los originales):

- `port/include/gex/vfx.h` + `port/src/asset/vfx.c`: `gex_vfx_format_info_get()`
  (los datos demostrados de cada formato: paleta, alfa y tamaño del bloque) y
  `gex_vfx_palette_twin()` (la entrada que comparte paleta, que es la relación
  que el juego resuelve copiando el bloque).
- `port/tests/test_vfx.c`: **2 223 comprobaciones, 0 fallos** en Clang `-O0`,
  `-O2` y ASan/UBSan: los datos por formato de 1, 11, 12 y 0, la presencia de
  la paleta solo en el formato 1, la simetría de los gemelos de paleta y el
  par real de AZTEC16.VFX.

Estado: el **formato de píxel**, las **dimensiones** y el **contenido de la
paleta** siguen **DESCONOCIDOS**, así que **no hay decodificador** y el
Módulo 4C (recursos `ID3D11Texture2D`, `ID3D11ShaderResourceView` y binding)
sigue bloqueado: subir una textura sin decodificador sería inventar datos.
Fuera de alcance, como se pidió: no se ha tocado el renderer, los shaders ni
la escena. S-2 sigue sin validación dinámica contra el ejecutable y no se
declara completo. `PROJECT_STATUS.svg` no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Auditoría correctiva del parser VFX (cierre del Módulo 4A)

Dos correcciones sobre el commit `a7d8f0f`, **sin ampliar el alcance**: no se
implementan decodificadores, no se integran texturas en D3D11 y no empieza el
Módulo 4B.

1. **Validación estricta del EOF.** El parser recorría los `count` registros y
   aceptaba el fichero aunque sobraran bytes al final. Ahora, tras el recorrido,
   el offset final tiene que coincidir **exactamente** con el tamaño del
   fichero; si no, `GEX_VFX_ERR_FORMAT` y la estructura queda limpia y
   liberable. La corrección no invalida ningún fichero real: los 37 `.VFX` de
   `E2_A_ORIGINAL` (36 niveles + `GEX.VFX`) terminan exactamente en el EOF
   (medido byte a byte).
2. **Semántica de la paleta.** `gex_vfx_record.palette`/`palette_size` se
   publicaban para todos los formatos. Ahora **solo el formato 1** —el único
   para el que el juego sube una paleta con `grTexDownloadTable`— expone
   `palette`; para los formatos 11 y 12 valen `NULL` y `0`.

Pruebas: `test_vfx` sube de 1 122 a **1 668 comprobaciones, 0 fallos** en Clang
`-O0`, `-O2` y ASan/UBSan (`-fsanitize=address,undefined
-fno-sanitize-recover=all`). Se añaden casos sintéticos con 1, 2, 4 y 8 bytes de
cola, con dos registros más 16 bytes de cola, y con `count` 0 y datos; y
comprobaciones explícitas de la paleta para los tres formatos observados (1, 11
y 12), tanto en el contenedor sintético como registro a registro en
`AZTEC16.VFX`. Suite completa sin regresiones: test_sag 69 305, test_camera
889, test_bsp 37, test_level_emit 38 855, test_geometry 6 963,
test_geometry_shapes 355, test_scene_level 8 627, test_vfx 1 668, test_adpcm
60 052, test_audio 215, test_frame 410, test_input 826, test_i4_app 117,
test_d3d11_device 332, test_d3d11_mesh 108, test_d3d11_pipeline 287.

Documentación: `docs/VFX_TEXTURE_FORMAT.md` (§2.2, §6.1, §6.1.1 y §6.2.1),
`PROJECT_STATE.md`, `ROADMAP.md` y `RESEARCH.md` (S-28). **Sin cambios en las
conclusiones**: el contenedor sigue demostrado, el formato de píxel, las
dimensiones y la paleta completa **siguen sin demostrarse** y no se
implementan decodificadores. `PROJECT_STATUS.svg` no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Módulo 4A: parser del contenedor de texturas .VFX

Primera parte del Módulo 4: investigación del formato `.VFX` de Gex PC e
implementación portable del contenedor. La fuente de verdad es el ejecutable
original (`GEX3D.EXE`, solo lectura) y los ficheros originales, no las
herramientas externas.

Hallazgos (documentados en `docs/VFX_TEXTURE_FORMAT.md`):

- `0x00461C32` construye la tabla global de texturas `0x006488F4` desde el
  `.VFX` del nivel: `count` en `+0x00` y una tabla de registros con cabecera
  de `0x8C` B, tamaño del bloque de datos en `+0x84` y datos en `+0x8C`; el
  registro siguiente está en `registro + 0x8C + dword[+0x84]`. El recorrido
  así descrito termina **exactamente en el EOF** de los 44 `.VFX` del
  inventario.
- El puntero de `+0x10` lo **escribe el juego** (con `registro + 0x8C`): en
  el fichero hay un valor de relleno (`0x0064FE04`) que hay que **ignorar**.
- El formato de la textura está en `+0x0C`: en los originales solo aparecen
  1, 11 y 12 (42/73/145 registros en AZTEC16.VFX). Solo el formato 1 sube una
  tabla de paleta desde `+0x14` (`grTexDownloadTable`, `0x0046612C`) y el
  formato 12 activa el blending alfa (`0x0046568C`).
- El índice de textura de 14 bits de la geometría (`.DFX`) indexa **directo**
  la tabla del `.VFX` (`0x00465648`). En AZTEC16 los 9 609 polígonos usan los
  índices 0..3 y el `.VFX` tiene 260 entradas: todos los índices tienen entrada.
- Los bytes se entregan **tal cual** a Glide (`grTexDownloadMipMap`): **no hay
  descompresor** en el juego. Por tanto el formato de píxel, las dimensiones y
  la paleta completa **no están demostrados** y, siguiendo el enunciado, **no
  se implementan decodificadores**: no se inventa ningún formato.

Implementación (portable, sin Windows ni D3D11):

- `port/include/gex/vfx.h` + `port/src/asset/vfx.c`: parser del contenedor
  (`gex_vfx_open/parse/close`), tabla de entradas con los campos observados,
  bloques de datos crudos, y validación estricta de ruta, cabecera, offsets,
  tamaños, conteos y multiplicaciones; libera todo en error y es idempotente.
- `port/tests/test_vfx.c`: **1 668 comprobaciones, 0 fallos** en Clang `-O0`,
  `-O2` y ASan/UBSan: nombres y argumentos, contenedor sintético, entradas
  truncadas, tamaño desbordado, límite exacto, los ficheros originales
  (recorrido hasta el EOF, formatos y tamaños potencia de dos) y la
  correspondencia DFX→VFX.
- `port/Makefile` y `port/build.ps1`: nuevo test y nueva fuente.

Documentación: `docs/VFX_TEXTURE_FORMAT.md` (nuevo), `RESEARCH.md` (S-28),
`REVERSE_ENGINEERING.md` (Etapa C), `ROADMAP.md` (S-4), `PROJECT_STATE.md` y
este changelog.

Comparación con las herramientas externas (referencia, **sin copiar código**,
ambas sin licencia identificada): `gex2-tools` coincide en el contenedor y en
los valores de formato, pero sus nombres (`RGB8A1`, `R7G6B5A1`, `ARGB4`) y su
obtención de dimensiones ("tamaño + aspecto") no están respaldados por el
binario; `Gex3DViewer` confirma que la unidad correcta es el par `.DFX`+`.VFX`
por nivel.

Lo que **no** se declara: no hay decodificador de píxel, ni texturas D3D11, ni
integración en el renderer (eso es el Módulo 4B, y exige resolver antes el
formato de píxel). Los ficheros originales se han usado **solo en lectura** y
no se ha copiado ninguna textura ni imagen al repositorio. S-2 sigue sin
validación dinámica contra el ejecutable y no se declara completo.
`PROJECT_STATUS.svg` no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Módulo 5B: primera geometría real de AZTEC16.DFX

La aplicación `gexloop.exe` dibuja geometría real del nivel `AZTEC16.DFX` en su
ventana, con el pipeline D3D11 del Módulo 5A. Reutiliza los módulos que ya
existían; no hay una arquitectura paralela. Sin texturas, sin materiales y sin
cambios en el ejecutable original ni en `C:\GEX_REZ` (solo lectura).

Archivos nuevos:

- `port/include/gex/scene_level.h` + `port/src/scene/scene_level.c`: módulo
  portable que encadena `gex_dfx_load` → `gex_dfx_load_level` → `gex_bsp_walk` →
  `gex_level_emit` → `gex_geometry_build`, expone estadísticas y una vista
  diagnóstica, y libera cada bloque según su propio estado aunque la carga
  falle a mitad.
- `port/tests/test_scene_level.c`: 8 627 comprobaciones, 0 fallos.

Archivos modificados:

- `port/include/gex/emit.h` + `port/src/emit/emit.c`: el generador de niebla
  0x461895 pasa a ser público (`gex_emit_fog_generate`), de modo que la
  aplicación, la escena y la prueba de emisión comparten una sola
  implementación (antes estaba duplicada en la prueba). El generador además
  rellena `a_q12` y `b_q12` con la convención documentada, para que la ruta
  analítica (0x46A150) dé el mismo factor que la LUT.
- `port/src/app/i4_main_win32.c`: argumento `--level <ruta>`; con él se dibuja
  el nivel, sin él sigue el cubo de prueba; si la carga falla se informa del
  error y **no se dibuja geometría inventada**.
- `port/tests/test_level_emit.c`: usa el generador público y añade la
  coherencia entre la ruta LUT y la analítica (38 809 → 38 855 comprobaciones).
- `port/Makefile` y `port/build.ps1`: nuevo test y nuevas fuentes.
- Documentación: `docs/D3D11_FIRST_SCENE_PLAN.md` §16, `PROJECT_STATE.md`,
  `ROADMAP.md` (S-5b), este changelog.

La vista diagnóstica (NO es la cámara original): matriz de emisión sintética
(escala 0,25 en Q12, traslación de profundidad +0x1000, focal 320 del
original) con niebla generada por 0x461895 (`none_z = 3000`, `total_z = 5000`,
ruta del emisor lejano) y encuadre automático que recentra la geometría en el
espacio lógico 512x384. La visibilidad del BSP es «todas las hojas»: la
prueba de esfera de la cámara original necesita el estado de cámara del juego,
que el port todavía no tiene. **La validación dinámica de la cámara y del
recorrido BSP contra el ejecutable sigue pendiente.**

Hallazgos durante la implementación:

1. **La niebla saturaba y la imagen salía de un solo color.** Con los
   parámetros de niebla de la prueba (100/400) y el rango real de profundidad de
   la vista (z 3053..4896) el factor era 100 % en todo el nivel; la captura de
   la ventana mostraba un único color. Corregido con 3000/5000, que dan un
   degrade en el rango de la vista.
2. **El divisor de la LUT es `z`, no `z/4`**: el factor es 0 en
   `z <= none_z` y total en `z >= total_z`, como dicen los nombres de los
   campos. La primera lectura (divisor `z/4`) daba un rango imposible.
3. **El gate depende de la vista**: recentrar hace entrar polígonos que antes
   quedaban fuera de pantalla, así que el encuadre itera sobre la unión de las
   cajas envolventes (y el número de triángulos cambia de 2242 a 2854).
4. **Un error de signo en el primer encuadre** desplazaba la geometría en
   sentido contrario y el gate descartaba casi todo (2242 → 472 triángulos);
   detectado al medir la caja envolvente.
5. El generador de niebla estaba duplicado entre la prueba y el consumidor.

Estadísticas reales de AZTEC16.DFX con la vista diagnóstica: 16 082 entradas,
3 882 vértices y 9 609 polígonos en el descriptor, 815 hojas del BSP, 2 854
triángulos emitidos (1 427 pasadas de niebla), 0 descartados por profundidad,
4 914 vértices y 8 562 índices de geometría.

Primera visualización real: `gexloop.exe --level
C:\GEX_REZ\E2_A_ORIGINAL\LEVEL\AZTEC16.DFX` con ventana Win32 y **GPU real**
(dispositivo hardware): 15 frames presentados, 0 errores de frame, salida
limpia. La ventana se capturó con `PrintWindow` y se analizaron los píxeles:
88 630 de 470 000 (18,9 %) distintos del color de limpieza, caja de la
geometría x=220..574 y=152..539 y 23 574 colores distintos. La imagen muestra
las estructuras arquitectónicas del nivel con el degrade de niebla y los
artefactos del algoritmo del pintor (sin depth buffer). **La captura no se
publica en el repositorio**: es una evidencia local.

Pruebas: `test_scene_level` 8 627 (también `-O0` y ASan/UBSan),
`test_level_emit` 38 855, `test_geometry` 6 963, `test_geometry_shapes` 355,
`test_d3d11_pipeline` 287, `test_d3d11_mesh` 108, `test_d3d11_device` 332,
`test_i4_app` 117, `test_sag` 69 305, `test_camera` 889, `test_bsp` 37,
`test_adpcm` 60 052, `test_audio` 215, `test_frame` 410, `test_input` 826:
todas con 0 fallos.

Lo que **no** se declara: la imagen usa solo el color por vértice (falta el
Módulo 4 de texturas), la vista es diagnóstica y no la cámara del juego, no
hay depth buffer ni blending, y la geometría se carga una vez al arrancar.
S-2 sigue sin validación dinámica contra el ejecutable y no se declara
completo. `PROJECT_STATUS.svg` no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Auditoría del Módulo 5A y primera ejecución real

Auditoría del recorrido completo desde la inicialización hasta el cierre del
Módulo 5A (commit `967726e`) y **primera ejecución real de la aplicación** con
ventana Win32 y swapchain de Direct3D 11. Sin texturas, sin materiales y sin
cambios en el ejecutable original ni en `C:\GEX_REZ`.

Defectos encontrados y corregidos:

1. **Liberación parcial.** La limpieza de pipeline, malla y geometría estaba
   dentro de `if (geometry_ready)`: si la malla fallaba después de que el
   pipeline existiera, se perdían los shaders, el input layout, los estados,
   el constant buffer, el handle de `d3dcompiler_47.dll` y los triángulos del
   cubo. Ahora cada recurso se libera según su propio estado (todas las
   llamadas son idempotentes) y el renderer suelta la geometría antes de que
   la malla y el pipeline se destruyan, de modo que **nunca se dibuja con
   recursos destruidos**.
2. **El diagnóstico se perdía al limpiar.** `release_all()` deja la
   estructura a cero, así que el texto del error de compilación HLSL o el
   «no se pudo cargar d3dcompiler_47.dll» se borraba justo cuando el llamador
   iba a leerlo. Nuevo helper `fail_init()` que conserva mensaje y `HRESULT`.
3. **Normal sin normalizar en el sombreado del cubo.** El factor Lambert
   llegaba a 2,6 y las caras se quemaban a 255. Detectado **mirando la ventana
   real** (las pruebas offscreen no lo veían). Corregido normalizando la
   normal de la cara.
4. **Los errores de dibujo no se diagnosticaban.** El renderer ahora guarda
   `last_draw_status` y `last_draw_hresult`, y la aplicación imprime el estado
   del pipeline cuando un frame falla.

Comprobado además: orden de recursos COM (creación y destrucción inversos),
punteros prestados entre renderer, pipeline y malla, comportamiento sin
`d3dcompiler_47.dll` (la aplicación avisa y sigue limpiando y presenting) y
redimensionado (el pipeline recibe el RTV en cada frame, así que un cambio de
tamaño se refleja sin recrear recursos).

Se añadió inyección de fallos por etapa al pipeline
(`GEX_PIPELINE_TEST_FAULT_INJECT`, `gex_d3d11_pipeline_test_fail_stage`, diez
etapas) para comprobar que un fallo en cualquier punto no deja recursos vivos
y conserva el diagnóstico.

Primera ejecución real (sesión de escritorio interactiva, GPU real, no WARP):

```
window: class=GexNativeLoopWindow, 960x540 client area
renderer: Direct3D 11 (hardware)
geometry: cube, 12 triangles, vertex colors, no textures (512x384 logical)
frame limit reached (30 presents)
exit: clean, frame errors=0, clock warnings=0
```

Evidencia visual: la ventana se capturó con `PrintWindow` y se analizaron los
píxeles: 105 959 de 470 000 (22,5 %) distintos del color de limpieza, con la
caja del cubo centrada y los tres colores de sus caras visibles
((206,59,206), (91,26,26), (147,147,42)). **La captura no se publica en el
repositorio**: es una evidencia local.

Pruebas: `test_d3d11_pipeline` 287 comprobaciones (con inyección de fallos) y
137 (sin ella), 0 fallos; `test_geometry_shapes` 355, 0 fallos (también con
ASan/UBSan); suites anteriores sin regresiones: `test_sag` 69 305,
`test_camera` 889, `test_bsp` 37, `test_level_emit` 38 809, `test_geometry`
6 963, `test_adpcm` 60 052, `test_audio` 215, `test_frame` 410, `test_input`
826, `test_i4_app` 117, `test_d3d11_device` 332, `test_d3d11_mesh` 108.

Lo que **no** se declara: la geometría visible sigue siendo el cubo de prueba,
no una escena del juego; faltan texturas, materiales, *depth buffer*,
blending, la carga del nivel real y `WM_SIZE`. S-2 sigue sin validación
dinámica contra el ejecutable y no se declara completo. `PROJECT_STATUS.svg`
no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Módulo 5A: primer renderizado de geometría 3D con D3D11

Pipeline de dibujo D3D11 mínimo y completo: vertex shader, pixel shader,
`ID3D11InputLayout`, estados, `IASetVertexBuffers`/`IASetIndexBuffer`,
`DrawIndexed` e integración en el ciclo del renderer antes del `Present`. Sin
texturas, sin materiales NCC y sin blending complejo: **color por vértice**.
No se toca D3D11 existente (R-1…R-5), Win32, Glide, ejecutables ni assets;
`C:\GEX_REZ` solo se lee.

Archivos nuevos:

- `port/include/gex/render/d3d11_pipeline.h` + `port/src/render/d3d11_pipeline.c`
  — pipeline de dibujo (Windows-only): shaders, layout, estados, constant
  buffer, viewport y `DrawIndexed`.
- `port/include/gex/geometry_shapes.h` + `port/src/geometry/geometry_shapes.c`
  — geometría de prueba reutilizable y portable (cubo 3D de 12 triángulos con
  color por cara, sombreado y orden del pintor).
- `port/tests/test_d3d11_pipeline.c` (137 comprobaciones, offscreen con WARP) y
  `port/tests/test_geometry_shapes.c` (355 comprobaciones, portable).

Archivos modificados:

- `port/include/gex/render/d3d11_renderer.h` + `port/src/render/d3d11_renderer.c`
  — la geometría es opcional y **prestada**: `gex_d3d11_renderer_set_geometry`
  la registra y el renderer la dibuja entre el clear y el `Present`. Sin
  geometría, el comportamiento es exactamente el anterior.
- `port/src/app/i4_main_win32.c` — crea pipeline, cubo y malla, y los registra
  en el renderer; si algo falla, avisa por consola y sigue como antes.
- `port/Makefile` y `port/build.ps1` — nuevas pruebas y fuentes.
- Documentación: `docs/D3D11_FIRST_SCENE_PLAN.md` (§14 nueva; §3.2, §5.1,
  §5.2, §6.2, §7, §10 corregidos), `PROJECT_STATE.md`, `ROADMAP.md` (S-5).

Decisiones y hallazgos:

1. **Compilación HLSL en ejecución.** Auditoría del entorno: no hay `fxc.exe`
   (Windows SDK), pero sí `d3dcompiler.h` y `libd3dcompiler.a` en el toolchain
   y `d3dcompiler_47.dll` en `C:\Windows\System32`. Se compila en ejecución
   con `LoadLibraryA`/`GetProcAddress`, de modo que la aplicación no tiene
   dependencia de arranque y puede informar del problema. El HLSL vive como
   cadenas C en el módulo: no hay bytecode precompilado que mantener.
2. **Enlazador de shaders.** Con un parámetro suelto en el pixel shader
   (`float4 GexPS(float4 color : COLOR)`) el enlazador D3D11 conecta la
   entrada con el **registro 0** de la salida del vertex shader (SV_POSITION),
   y el color que llegaba era en realidad la posición recortada. El pixel
   shader recibe ahora la **misma estructura** que el vertex shader declara
   como salida. Cubierto por la prueba.
3. **`D3D11_INPUT_ELEMENT_DESC` no tiene campo `Offset`** (el del SDK de
   Windows): el byte offset va en `AlignedByteOffset`. El layout describe los
   28 B reales con los offsets publicados, incluidos 26 y 27.
4. **Orden de bytes del color.** El vértice guarda AARRGGBB en un `uint32` y
   D3D11 no admite `B8G8R8A8_UNORM` en un vertex buffer: con
   `R8G8B8A8_UNORM` los bytes se leen como BB, GG, RR, AA, así que el vertex
   shader reordena a (R,G,B,A). La prueba usa un color con R y B distintos
   para que un intercambio sea detectable.
5. **Coordenadas.** No se aplica ninguna matriz de cámara: el vertex shader
   convierte los píxeles lógicos (512x384, el espacio del original) a espacio
   de clip con escala uniforme y centrada, y escala la profundidad a [0,1] para
   que el *depth clip* no recorte nada.
6. **Estados.** Trianglelist, `CULL_NONE` (la emisión ya descartó por
   determinante 2D), blending desactivado y **sin depth buffer**: el orden de
   las caras lo resuelve el algoritmo del pintor, igual que en el original.

Resultados reales de las pruebas:

- `test_d3d11_pipeline`: **137 comprobaciones, 0 fallos** en Clang `-O0` y
  `-O2`, sin warnings propios. Offscreen con WARP: sin ventanas, sin swapchain
  y sin demos interactivas. Comprueba que se generan píxeles distintos del
  color de limpieza, que el color llega con R y B en su sitio y el alfa
  intacto, que el color por vértice se interpola, que la posición proyectada
  es la esperada (resize incluido), y los estados de error, la geometría
  vacía y la liberación repetida.
- `test_geometry_shapes`: **355 comprobaciones, 0 fallos** en Clang `-O0`,
  `-O2` y ASan/UBSan.
- Suites anteriores sin regresiones: `test_sag` 69 305, `test_camera` 889,
  `test_bsp` 37, `test_level_emit` 38 809, `test_geometry` 6 963, `test_adpcm`
  60 052, `test_audio` 215, `test_frame` 410, `test_input` 826,
  `test_i4_app` 117, `test_d3d11_device` 332, `test_d3d11_mesh` 108 — todas con
  0 fallos.

Lo que **no** se declara: no hay texturas, materiales, *depth buffer* ni
blending; la geometría visible es el cubo de prueba, no una escena del juego.
S-2 sigue sin validación dinámica contra el ejecutable y no se declara
completo; el primer escenario original no está terminado.
`PROJECT_STATUS.svg` no cambia (MAIN 40 %).

## 2026-11-11 - 0.0.0 - Módulo 3: geometría portable y buffers D3D11

Implementación del **Módulo 3** del plan del primer escenario, en dos módulos
separados por plataforma. No se tocan D3D11 existente (R-1…R-5), Win32, Glide,
ejecutables ni assets; `C:\GEX_REZ` solo se lee. No se introduce ningún shader,
ni carga `.VFX`, ni integración de dibujo: eso sigue siendo Módulo 4 y 5.

Archivos nuevos:

- `port/include/gex/geometry.h` + `port/src/geometry/geometry.c` — conversión
  portable `gex_emit_output → gex_geometry`, sin Windows ni D3D11.
- `port/include/gex/render/d3d11_mesh.h` + `port/src/render/d3d11_mesh.c` —
  creación y liberación de `ID3D11Buffer` de vértices e índices (Windows-only).
- `port/tests/test_geometry.c` (6 963 comprobaciones) y
  `port/tests/test_d3d11_mesh.c` (108 comprobaciones).

Contrato:

1. `gex_vertex` de **28 B sin relleno** con posición `float x,y,z`, color
   AARRGGBB por vértice, UV normalizadas 0..1, índice de textura de 14 bits,
   capa `int8_t` y flags `GEX_EMIT_F_*`. Offsets publicados como
   `GEX_VERTEX_OFFSET_*` y verificados con `_Static_assert`.
2. `gex_geometry_build` deduplica por **igualdad exacta de los 28 B** (FNV-1a +
   tabla abierta, carga ≤ 0.5). Es determinista: el primer vértice fija el
   índice y el orden del vertex buffer; el index buffer conserva el orden de
   emisión.
3. Los triángulos con `GEX_EMIT_F_DEPTH_CLIPPED` se descartan y se cuentan en
   `skipped_clipped` (sus x/y valen 0 por contrato).
4. `gex_geometry_build` valida punteros, `count > capacity`, `count*3`,
   representabilidad en `uint32_t`, tamaño de la tabla hash y cada
   multiplicación antes de reservar; en error `out` queda a cero. Estado
   `GEX_GEOM_ERR_ARG/RANGE/NOMEM/OVERFLOW`. `gex_geometry_free` es idempotente.
5. `gex_d3d11_mesh_create` crea buffers `D3D11_USAGE_IMMUTABLE` con
   `BindFlags` correcto, elige `DXGI_FORMAT_R16_UINT` si
   `vertex_count <= 65536` y `R32_UINT` si no, valida que todo índice esté en
   rango y no deja recursos COM vivos en ningún error. `BAD_STATE` protege un
   mesh vivo; `destroy` es idempotente y deja la estructura reutilizable.
6. `gex_d3d11_mesh_create_from_emit` encadena conversión y creación liberando
   siempre la geometría intermedia.

Resultados reales de las pruebas:

- `test_geometry`: **6 963 comprobaciones, 0 fallos** con
  `-DGEX_GEOM_TEST_FAULT_INJECT` (6 952 sin él), en Clang `-O0`, `-O2` y
  `-O1 -fsanitize=address,undefined -fno-sanitize-recover=all`, sin warnings
  con `-Wall -Wextra -Wpedantic`.
- `test_d3d11_mesh`: **108 comprobaciones, 0 fallos** en Clang `-O0` y `-O2`,
  sin ventanas ni demos interactivas: WARP y hardware (feature level 11_1),
  frontera R16/R32, lectura de vuelta de ambos buffers, errores y estados.
- AZTEC16 con la cámara sintética de prueba: `gex_level_emit` →
  `triangles=2242 fog=1121 vertices=3918 indices=6726`, vertex buffer de
  109 704 B e index buffer de 13 452 B creados con WARP, índices leídos de la
  GPU comprobados uno a uno, y determinismo bit a bit del index buffer entre
  dos conversiones.
- `test_level_emit` sigue en **38 809 comprobaciones, 0 fallos**. Se corrige el
  helper `fog_with_lut` de las pruebas: el bucle recorre `i < 0x3620`, como el
  generador real `0x461895` (rellena los 3 464 índices de la LUT); para
  `i <= 865` los valores no cambian, así que ninguna expectativa se relaja.

Lo que **no** se declara: no hay shaders, ni `ID3D11InputLayout`, ni texturas,
ni `DrawIndexed`, así que **no hay renderizado visible**; los buffers existen y
se verifican por lectura de vuelta. S-2 sigue sin validación dinámica contra el
ejecutable original y no se declara completo. `PROJECT_STATUS.svg` no cambia
(MAIN 40 %).

Integración: `test_geometry` añadido a `port/Makefile` y a `port/build.ps1 test`;
`test_d3d11_mesh` añadido a `port/build.ps1 test` (Windows-only). Documentación
en `docs/D3D11_FIRST_SCENE_PLAN.md` §12–§13, `PROJECT_STATE.md`, `ROADMAP.md`
(S-3) y `S2_BSP_TRAVERSAL.md`.

## 2026-11-11 - 0.0.0 - Decimonovena corrección (auditoría de la emisión BSP)

Auditoría y corrección de `port/src/emit/emit.c` y `port/tests/test_level_emit.c`
(18.ª pasada de S-2). Sin cambios en D3D11, Win32, Glide, ejecutables ni assets;
no se inicia el Módulo 3 y S-2 **no** se declara completo.

Defectos corregidos:

1. `xs`/`ys` sin inicializar en `gex_emit_project` cuando el vértice se descarta
   por profundidad (el original deja los globales del polígono anterior). El port
   fija `x/y = 0` y marca `GEX_EMIT_F_DEPTH_CLIPPED`, renombrada desde
   `GEX_EMIT_F_CLIPPED_XY` (0x01).
2. Aritmética de 32 bits con desbordamiento con signo y desplazamientos de
   implementación definida: helpers `add_wrap`/`sub_wrap`/`mul_wrap`/`neg_wrap`,
   `sar32` explícito, `idiv32` con `b == 0`/`b == -1` protegidos y copias de bits
   `i32_from_bits`/`bits_from_i32`. Reproduce el wrap de x86.
3. `gex_emit_collect`: offsets y sumas podían envolver en `size_t`; ahora se
   comprueban contra `image_size` y `GEX_EMIT_ERR_RANGE` cubre el caso, además de
   validar `leaves->leaves` nulo con `count > 0` (`GEX_EMIT_ERR_ARG`).
4. `test_mix_color` no probaba la mezcla real: se ejercita a través de
   `gex_emit_classify` con una LUT controlada (extremos, signo, truncamiento y
   saturación), sin ampliar la API.
5. Subdivisión, interpolación, emisores, niebla y orden LIFO se asumían por
   equivalencia. Verificado en el desensamblado y cubierto con pruebas:
   - la subdivisión (`maxz < 0x6A4`) tiene **prioridad** sobre `det2d`, niebla,
     emisor y gate de pantalla;
   - cuatro principales en el orden `(v0,m01,m20)`, `(m20,m12,v2)`,
     `(m01,m12,m20)`, `(m01,v1,m12)`, sin niebla y siempre con `0x426256`; un
     principal rechazado aborta la subdivisión conservando lo emitido;
   - hasta tres *slivers* si `(color0 >> 24) & 2 == 0`, con retornos ignorados;
   - `det2d = (x1-x0)(y2-y0) - (x2-x0)(y1-y0)`, descarte si `>= 0`;
   - gate completo (`[0x647578] & 0x60000`, vértice clipeado, bucket fuera de
     `[0, 0xC00)`, `poly+0x06 & 0x8000`, todos x/y al mismo lado);
   - `0x426588` emite el registro principal de 0x34 B con los colores del
     llamador y después el de niebla de 0x24 B (base `0x00FFFFFF`, sin UV), que
     el LIFO deja dibujado primero;
   - `layer` es `int8_t` (byte `uv+0x0B` con signo) y la clave de orden es
     `(maxz >> 2) + 4*layer`, descendente, con desempate solo por `seq`
     descendente (se elimina el desempate por `source_poly`).
6. AZTEC16 se usaba como validación con matriz identidad y niebla sintética, que
   no valida nada. Ahora se comprueba de forma **estructural y de determinismo**
   con una cámara sintética (escala 0.25, traslación `+0x1000`): 815 hojas,
   9609 polígonos, 1121 triángulos cercanos y 2242 lejanos (1121 con pasada de
   niebla), repetición bit a bit.

Resultados: **38 809 comprobaciones, 0 fallos** en Clang `-O0`, `-O2` y
`-O1 -fsanitize=address,undefined -fno-sanitize-recover=all`, sin warnings con
`-Wall -Wextra -Wpedantic`. Suite completa recompilada: `test_sag` 69305,
`test_camera` 889, `test_bsp` 37, `test_adpcm` 60052, `test_audio` 215,
`test_frame` 410, `test_input` 826, 0 fallos. GCC no está instalado en el
entorno (`gcc.exe` es un *shim* de Clang 22.1.8).

Documentación: `S2_BSP_TRAVERSAL.md` (§5 implementación y gate, det2d, slivers,
17.ª/18.ª pasadas, §7 limitaciones), `docs/D3D11_FIRST_SCENE_PLAN.md` (§11
revisado: structs, firmas con `state_flags`, flags, gate, validación),
`PROJECT_STATE.md` y `ROADMAP.md`. `PROJECT_STATUS.svg` sin cambios (MAIN 40 %).

## 2026-11-10 - 0.0.0 - Decimoctava corrección (implementación de gex_level_emit)

- Implementación del módulo puro `gex_level_emit` (S-2) en `port/src/emit/emit.c`
  + `port/include/gex/emit.h`, con pruebas en `port/tests/test_level_emit.c`,
  integradas en `build.ps1 test` y `Makefile`. Solo documentación de comportamiento
  original y código nuevo; no se tocan D3D11, Win32, Glide, ejecutables ni assets.
- `gex_emit_matrix` (cam+0xE0: 9 int16 Q12 row-major + traslación int32[3]),
  independiente de `gex_camera.m` (cam+0xE8).
- `gex_emit_project`: aritmética exacta de `0x46A1D0` (wrap x86 de 32 bits, sar 12,
  idiv truncado, descarte de profundidad antes de dividir, foca 0x140, centro
  0x100/0xC0, clamp de píxeles como decisión del renderizador).
- `gex_emit_classify`: determinante 2D convencional de `0x46B6B5` (descarta si >= 0),
  umbrales `0x65BF80`/`0x65BF04`, selección de emisor cercano (`0x426256`) /
  lejano (`0x426588`, con segunda pasada de niebla base blanca).
- `gex_emit_subdivide`: subdivisión en cuatro (0x6A4), punto medio con
  truncamiento hacia cero, solo emisor cercano.
- `gex_emit_sort`: ordenación por (promedio(z) >> 2) + 4 * capa, descendente,
  desempate LIFO.
- `gex_level_emit`: orquestador con reservas dinámicas seguras, comprobaciones de
  límites, detección de overflow y errores explícitos (`GEX_EMIT_ERR_*`).
- Niebla: LUT `0x64FEA8` (int16[3464], índice acotado a [0,3463]) y generador
  `0x461895`; mezcla `0x46B727` con clamp 0..255 después de sar 12.
- Pruebas: 627 checks, 0 fallos (clang O0+ASan/UBSan y O2); AZTEC16: 815 hojas,
  9609 polígonos extraídos, 112 triángulos emitidos (56 pasadas de niebla).
- Documentación: `S2_BSP_TRAVERSAL.md` (§5 alcance + nota de implementación),
  `docs/D3D11_FIRST_SCENE_PLAN.md` (§11 contrato definitivo), `PROJECT_STATE.md`,
  `ROADMAP.md` y este `CHANGELOG.md`.
- `PROJECT_STATUS.svg` sin cambios (MAIN 40 %). S-2 **no** se declara completo:
  falta validación dinámica contra el ejecutable original.

## 2026-11-10 - 0.0.0 - Decimoséptima corrección (proyección y niebla exactas)

- Reconstrucción **estática y solo documental** de la proyección y de la niebla
  de la ruta BSP. No se implementa `gex_level_emit`, no se tocan D3D11, Win32 ni
  Glide.
- **Matriz de emisión `cam+0xE0`** (`S2_BSP_TRAVERSAL.md` §5.14,
  `S2_CAMERA_VISIBILITY.md` §13): puntero a 0x20 B con 9 `int16` Q12
  **row-major** (`+0x00..+0x10`: fila 0 = x de pantalla, 1 = y de pantalla,
  2 = profundidad) y traslación `int32[3]` en `+0x14/+0x18/+0x1C`. La escribe
  `0x46DD40` cada frame (rotación → `M2` → escalado por columna con
  `cam+0x490/0x492/0x494` → traslación `-camPos`). **No** es `cam+0xE8`
  (visibilidad, `M = transpose(O)`) ni `cam+0xE4` (`O`); `gex_camera.m` no puede
  usarse como matriz de emisión.
- **`0x46A1D0` línea a línea** (§5.5, `U1H_RESULTADOS.md` §21.2): `M·v sar 12`
  + traslación; descarte si algún `z < 0xA0` o `z > 0xFFFF`
  (`[0x647578] |= 0x40000`) **antes** de dividir; `xs=(x*0x140) idiv z + 0x100`,
  `ys=(y*0x140) idiv z + 0xC0` con truncamiento hacia cero; clamp
  `[-0x400,0x3FF]` **después** de dividir; empaquetado `(y<<16)|(x&0xFFFF)`;
  `avgz = (z0+z1+z2) idiv 3`, bucket `avgz>>2` y factor de niebla.
- **Determinante de `0x46B6B5`** (§5.10): `(x1-x0)(y2-y0) - (x2-x0)(y1-y0)`,
  el convencional; se descarta si `>= 0`. Corrige la descripción previa, que lo
  daba negado.
- **LUT de niebla `0x64FEA8`** (§5.15, `U1_CONSOLIDACION.md` §4.4): es un
  puntero global fijado a `[desc+0x54]` en `0x43B7DC`; apunta a `int16[3464]`
  rellenada por `0x461895` con `B=(x<<12) idiv (x-y)`,
  `A=-((x*y) idiv (x-y))` clampado, `tabla[0]=0` y
  `tabla[i>>2]=clamp(B+((A<<12) idiv i),0,0x1000)` para `i=1,5,9,…<0x3620`.
  Equivale a niebla lineal en `1/z` (`factor(+0x4C)=0x1000`, `factor(+0x4E)=0`).
  La emisión no acota el índice `z>>2`; el puerto debe acotarlo.
- **Umbrales**: `0x65BF80 = (-(A<<12)) idiv B` y
  `0x65BF04 = ((int16)+0x50 != -1) ? 0x65BF80 : dword[+0x50]`, fijados por
  `0x461895`. Corrige la atribución previa a `0x4611ED`, que es **selección de
  LOD / dirección de portal** (escribe `+0xA0/+0xA4..+0xA8/+0xAA`) y no toca la
  niebla.
- **Reparto de color** (§5.7, `U1_CONSOLIDACION.md` §6.4 resuelto):
  `0x426256` no aplica niebla (usa los colores ya calculados por el llamador) y
  es el emisor de polígonos cercanos o forzados (`poly+0x06 & 4`);
  `0x426588` es el de polígonos lejanos y emite el registro principal de 0x34
  **sin** niebla más un **segundo registro de 0x24 con prefijo `0xE1`** que es
  la pasada de niebla (base blanca `0x00FFFFFF`). Corrige la afirmación previa
  de que `0x426588` usaba blanco en su registro principal.
- **`0x46AA14`, `0x40172B` y `0x4013A0`** (§5.10, §5.14): `0x46AA14` es
  iluminación + niebla de **modelos** (no proyecta; mezcla con `and 0xFF`);
  `0x40172B` es un *flush* de registros de objeto instalado en
  `level+0x4CA4`, no configuración de proyección; `0x4013A0` es el emisor de
  geometría de modelos y copia la traslación **`sar 4`** (vértices en Q4).
- **Contrato propuesto de `gex_level_emit`** (`docs/D3D11_FIRST_SCENE_PLAN.md`
  §11): contexto de emisión propio (`gex_emit_matrix`), niebla
  (`gex_emit_fog` + `gex_emit_fog_factor` con índice acotado), triángulo
  normalizado (`gex_emit_triangle`) y cinco fases separadas
  (`gex_emit_collect`, `gex_emit_project`, `gex_emit_classify`,
  `gex_emit_subdivide`, `gex_emit_sort`) con errores explícitos
  (`GEX_EMIT_ERR_*`) y capacidad dinámica segura.
- Documentación: `S2_BSP_TRAVERSAL.md` (§5.5, §5.7, §5.8, §5.10, §5.12,
  §5.13, nuevas §5.14 y §5.15, 16.ª auditoría, §7), `S2_CAMERA_VISIBILITY.md`
  (§13 nueva), `U1H_RESULTADOS.md` (§21 nueva y Anexo A), `U1_CONSOLIDACION.md`
  (§4.4 nueva, tabla del descriptor ampliada con `+0x40..+0x54`, §6.4 resuelto),
  `docs/D3D11_FIRST_SCENE_PLAN.md` (§11 nueva), `PROJECT_STATE.md`,
  `ROADMAP.md` y este `CHANGELOG.md`.
- Sin cambios de código, sin cambios de cifras de prueba (`test_camera` 889,
  `test_bsp` 37, 0 fallos) y sin cambios de `PROJECT_STATUS.svg` (MAIN 40 %).
  S-2 **no** se declara completo: falta la emisión en código y la validación
  dinámica contra el ejecutable.

## 2026-11-10 - 0.0.0 - Decimosexta correccion (ruta de emision de poligonos BSP documentada)

- Reconstruccion **estatica y solo documental** de la ruta de emision de
  poligonos del BSP de nivel. No se implementan buffers D3D11, shaders ni
  texturas.
- Documentado con evidencia del desensamblado (`S2_BSP_TRAVERSAL.md` §5):
  - Cadena `0x43DC3A` (instala emisores en `level+0x4C98..+0x4CA4`) ->
    `0x43DED0` -> `0x401C00` -> `0x4269C2` -> `0x426256`/`0x426588` ->
    buckets -> `0x469836` -> `0x46558A`, con los cinco argumentos de la
    llamada y el contrato de retorno (cursor final, no 0/1).
  - Buffer de comandos (`[0x64FEE0 + 4*k]`, `{contador, cursor, limite}`,
    comandos desde `+0x0C`) y bucket array (`0x64FF00 + 0x6000*k`, 0xC00
    slots de 8 B) como **estructuras distintas**; inicializacion con
    `0x465530(pool, 0xC00)`.
  - Formatos: poligono `0x14` B, vertice `12` B, registro UV `12` B (con
    `byte[+0x0B]` como capa de bucket) y comando `0x34` B con opcode en
    `+0x0B`; variantes `0x18`/`0x20` y segundo registro `0x24` de `0x426588`.
  - Proyeccion a **pixeles enteros de 10 bits** recortados a `[-0x400, 0x3FF]`
    y empaquetado `(y<<16)|(x&0xFFFF)`; clasificacion por `maxz`; subdivision
    en cuatro triangulos si `maxz < 0x6A4`; mezcla de niebla
    `desde + ((hacia-desde)*factor) sar 12`.
  - Culling 2D por determinante `0x46B6B5 >= 0`; orden de buckets
    `(z>>2) + 4*capa` recorrido de 0xBFF a 0 con LIFO (painter).
  - Diferencias con modelos (`0x425010`, vertices de 16 B, array `0x558800`,
    opcodes propios) y con la primitiva 2D `0x4FF06F` (linea, opcode `0x40`).
  - Correccion: la capacidad solo se reserva `0x34` B **por poligono**, no por
    comando, y los emisores no vuelven a comprobar el limite; un poligono
    subdividido puede desbordar.
- Documentacion: `S2_BSP_TRAVERSAL.md` (§5 nueva, §1/estado, historial 15.ª,
  limitaciones), `U1H_RESULTADOS.md` (§20 nueva), `U1_CONSOLIDACION.md`
  (§4.1 fila y cierre, §4.2 precision de modelos), `S2_CAMERA_VISIBILITY.md`
  (§9, consumidor de `cam+0xE0`), `docs/D3D11_FIRST_SCENE_PLAN.md`
  (Modulo 2 / Hito 2), `PROJECT_STATE.md`, `ROADMAP.md` y este `CHANGELOG.md`.
  Corregida la firma obsoleta de `gex_bsp_walk` con `const void *cam_ctx`.
- Sin cambios de codigo, sin cambios de cifras de prueba y sin cambios de
  `PROJECT_STATUS.svg` (MAIN 40 %). S-2 **no** se declara completo: falta la
  emision en codigo y la validacion dinamica contra el ejecutable.

## 2026-11-10 - 0.0.0 - Decimoquinta correccion (aritmetica de 32 bits con wrap x86 en BSP)

- Hallazgo: `gex_cam_plane_distance()` (`port/src/camera/camera.c`) sumaba los
  tres productos en `int32_t`. Con coordenadas grandes la suma supera
  `INT32_MAX` (o baja de `INT32_MIN`) y el desbordamiento con signo es
  comportamiento indefinido en C, aunque el original x86 envuelve el registro
  de 32 bits. El `>> 12` sobre un valor negativo tambien era de implementacion
  definida, y la distancia `+0x14` se leia con un cast `int32_t* -> uint32_t*`
  (violacion de aliasing estricto).
- Correccion en `camera.c`:
  - `gex_cam_plane_distance()` acumula en `uint32_t` (modulo 2^32), aplica
    `sar12()` sobre los bits del registro y resta `distance` con `sub_wrap()`.
  - `sar12()` se implementa sobre `uint32_t` con mascara `0xFFF00000`, sin
    depender de `>>` sobre negativos.
  - `gex_cam_sphere_visible()` usa `sub_wrap()`/`add_wrap()` para
    `T_A/B[i] - a_cam/b_cam[i]`, `-r` y `far + r`.
  - Se anaden `bits_i32()`, `bits_i16()`, `low_i16()` y `neg_i16()` (copias de
    bits con `memcpy` / truncado a 16 bits) y se usan en todas las conversiones
    que antes dependian de la implementacion: productos de matrices, `neg` de
    16 bits en las rotaciones y en `M2`, truncado de A/B, normalizacion y
    marco local. `norm_angle()` calcula el signo con una comparacion en lugar
    de `>> 31`.
- Correccion en `bsp.c`: la distancia `+0x14` se lee en un `uint32_t` local y
  se reinterpreta con `bits_i32()`; centros y normales usan `bits_i16()`. Sin
  casts de punteros ni conversiones de implementacion definida.
- Pruebas nuevas:
  - `test_camera`: modelo de referencia x86 independiente (`ref_sar12`,
    `ref_add32`, `ref_sub32`, `ref_plane_distance`, `ref_sphere_visible`) y
    casos deterministas: suma superior a `INT32_MAX` (3 x 32767^2 ->
    `-262192`), suma inferior a `INT32_MIN` (3 x -32768 x 32767 -> `262168`),
    resultado negativo antes de `sar 12` (-100), `0 - INT32_MIN`,
    `5 - INT32_MAX`, `-5 - INT32_MAX` (wrap a `2147483644`), 512
    configuraciones aleatorias de distancia de plano y 256 de visibilidad
    comparadas contra el modelo. Total: **889 comprobaciones, 0 fallos**.
  - `test_bsp`: distancia cruda `0x80000000` (`INT32_MIN`) y orden de hijos
    resultante, mas el caso `distance = 0`. Total: **37 comprobaciones,
    0 fallos**; AZTEC16 sigue en 815 hojas.
- Verificacion: `.\build.ps1 test` completo pasa; ambas baterias tambien
  pasan con `clang -fsanitize=address,undefined` y con `gcc`.
- Documentacion: `S2_CAMERA_VISIBILITY.md` (nueva subseccion de auditoria
  aritmetica y cifras), `S2_BSP_TRAVERSAL.md` (lectura de la distancia,
  historial 14.ª y cifras), `PROJECT_STATE.md`, `ROADMAP.md`,
  `docs/D3D11_FIRST_SCENE_PLAN.md` y contrato de `port/include/gex/camera.h`.
- Sin cambios de `PROJECT_STATUS.svg` (MAIN 40 %). S-2 **no** se declara
  completo: la emision de poligonos, la integracion D3D11 y la validacion
  dinamica contra el ejecutable siguen pendientes.

## 2026-11-10 - 0.0.0 - Decimocuarta correccion (auditoria de orientacion y visibilidad de camara)

- Auditoria estatica del commit `a3f433e` contra el desensamblado de
  `GEX3D.EXE`; cinco defectos corregidos en `port/src/camera/camera.c`:
  - `gex_cam_build_visibility_matrices()` calculaba `a_cam`/`b_cam` con `M` en
    lugar de con `A`/`B`. Ahora `a_cam = transform3(A, pos)` y
    `b_cam = transform3(B, pos)` (B completo, incluida su fila 2).
  - `gex_cam_sphere_visible()` calculaba `T_A`/`T_B` con `M` y volvia a
    transformar `pos`. Ahora usa `A`/`B` y lee `cam->a_cam`/`cam->b_cam`.
  - `gex_cam_build_local_frame()` truncaba los productos vectoriales a `int16`
    antes de `sar 12`; ahora el producto es `int32`, luego `sar 12` y despues
    truncado a `int16`.
  - La normalizacion aproximada ordenaba los valores con signo y permutaba las
    componentes; ahora ordena solo magnitudes y cada componente conserva su
    posicion.
  - `tab_sin`/`tab_cos` negaban el angulo y el builder volvia a negar los
    angulos de Euler. Ahora las identidades de cuadrante son correctas
    (`tab_cos` = `S[0x400-a]`, `-S[a-0x400]`, `-S[0xC00-a]`, `S[a-0xC00]`) y el
    builder pasa los angulos crudos, en orden Z -> Y -> X.
- `gex_cam_mat_mul` y el transformador de vectores usan acumulador `uint32`
  para reproducir el wrap de 32 bits de x86 sin comportamiento indefinido.
- B fila 2 (`cam+0xB4..0xB8`) se preserva desde el llamador: el original la lee
  para `b_cam` pero no se localizo su escritor. Se documenta como decision del
  port y nunca se compara en la visibilidad.
- `port/tests/test_camera.c` reescrito: **103 comprobaciones, 0 fallos**.
  Cubre tablas exactas, rotaciones exactas por eje (positivas, negativas y con
  vuelta), composicion Z->Y->X, rama alternativa y base, marco local exacto,
  cableado M/A/B con matrices no triviales, `a_cam`/`b_cam`, preservacion de B
  fila 2, limites de los seis semiplanos, radio unsigned, orden de hijos y
  predicado de hoja. La prueba BSP sintetica se desacopla del frustum (centros
  en el origen).
- `port/build.ps1` y `port/Makefile`: `test_camera` enlaza `src/bsp/bsp.c`;
  nuevo objetivo `test_bsp` con `-DGEX_BSP_TEST_FAULT_INJECT`, `bsp.c`,
  `camera.c`, `dfx.c`, `sag.c` y `-lm`. `.\build.ps1 test` completo pasa
  (camera 103, BSP 29, resto de suites OK); ASan/UBSan y `gcc` limpios.
- Documentacion actualizada: `S2_CAMERA_VISIBILITY.md` (angulos crudos,
  formulas de rotacion, valores normalizados, §11 y correcciones de auditoria),
  `S2_BSP_TRAVERSAL.md` (estado, comando de test, predicado `& 1`, historial
  13.ª), `PROJECT_STATE.md`, `ROADMAP.md` y
  `docs/D3D11_FIRST_SCENE_PLAN.md` (Modulo 2, Hito 2, siguiente hito).
- Limitaciones declaradas: las tablas sin/cos se generan como
  `round(4096*sin/cos(2*pi*i/4096))` y **no** se ha demostrado equivalencia bit
  a bit con las tablas retail; sigue sin haber validacion dinamica contra el
  ejecutable. S-2 no se declara completo: la emision de poligonos y la
  integracion D3D11 siguen pendientes. Sin cambios de `PROJECT_STATUS.svg`
  (MAIN 40 %).

## 2026-11-09 - 0.0.0 - Decimotercera correccion (implementacion de orientacion y visibilidad de camara en port/)

- Implementada la cadena de orientacion de camara en `port/`:
  `port/include/gex/camera.h`, `port/src/camera/camera.c`,
  `port/tests/test_camera.c` (39 pruebas deterministas, 0 fallos).
  Funciones: `gex_cam_init_tables()`, `gex_cam_build_orientation()` (0x46DD40),
  `gex_cam_orientation_finalize()` (0x46E643), `gex_cam_build_local_frame()`
  (0x402DC0), `gex_cam_build_visibility_matrices()` (0x405C41),
  `gex_cam_update()`, `gex_cam_sphere_visible()`, `gex_cam_plane_distance()`.
  Aritmetica Q12 exacta (int16 con signo, sar 12, idiv truncado, sin saturacion,
  sin punto flotante). Tablas sin/cos generadas matematicamente (BSS original
  no se localizo estaticamente).
- Implementada la prueba de visibilidad original (0x00401C00) en
  `port/src/bsp/bsp.c`: `gex_bsp_walk()` acepta `cam_ctx` opcional; cuando se
  proporciona aplica prueba de esfera contra 6 semiplanos y orden de apilado
  basado en `d = ((camPos·N) >> 12) − distance`; predicado de hoja corregido a
  `(tipo & 1) == 0`.
- `port/tests/test_bsp.c` actualizado a la nueva firma de `gex_bsp_walk`;
  29 pruebas, 0 fallos; AZTEC16 = 815 hojas. Todas las pruebas pasan con
  ASan/UBSan.
- Actualizados `S2_CAMERA_VISIBILITY.md` (secciones 11-12),
  `S2_BSP_TRAVERSAL.md` (§4, auditoria 12.ª), `PROJECT_STATE.md` (fecha
  2026-11-09, estado de hitos), `ROADMAP.md` (S-2),
  `docs/D3D11_FIRST_SCENE_PLAN.md` (Módulo 2, Hito 2).
- `port/build.ps1` y `port/Makefile`: agregado `test_camera` al target `test`.
- Sin cambios de `PROJECT_STATUS.svg` (MAIN 40 %). S-2 no se declara completo
  mientras falte integracion con emisión y validacion dinamica.
- **Nota (2026-11-10):** la auditoria de la entrada del 2026-11-10 (decimocuarta
  correccion) encontro cinco defectos en la implementacion descrita aqui:
  `a_cam`/`b_cam` y `T_A`/`T_B` se calculaban con `M` en lugar de `A`/`B`, el
  `sar 12` del marco local llegaba tarde, la normalizacion permutaba
  componentes y la trigonometria negaba el angulo dos veces. Las cifras de esta
  entrada (39 pruebas) y la lectura de «angulos negados» quedan superadas por
  la decimocuarta correccion.

## 2026-11-09 - 0.0.0 - Undecima correccion (visibilidad original de camara documentada)

- Nuevo `S2_CAMERA_VISIBILITY.md`: ingenieria inversa estatica y de solo
  lectura de `0x00401C00` (firma cdecl, pila, 6 semiplanos, radio sin signo),
  de `0x0046999C` (transformacion 3x3 int16 con `sar 12`, sin saturacion), de
  `0x00405C41` (matrices A/B, `cam+0xC8`, `cam+0xD4`), de `0x00402DC0`
  (vectores locales y normalizacion aproximada) y de la cadena
  `0x46DD40` -> `0x46E643`.
- Correcciones documentales: `cam+0x88` son 9 int16 (no 7) y existe B en
  `cam+0xA8`; `cam+0xC8/0xD4/0xD8` no son planos y `0x401C00` no los lee; el
  predicado de hoja es `(tipo & 1) == 0`; el orden de apilado depende del
  plano. Notas de correccion en `U1H_RESULTADOS.md` §6.1 y
  `U1_CONSOLIDACION.md` §4.1.
- Actualizados `S2_BSP_TRAVERSAL.md`, `PROJECT_STATE.md`, `ROADMAP.md` y
  `docs/D3D11_FIRST_SCENE_PLAN.md`. Sin cambios de codigo, pruebas ni
  PROJECT_STATUS.svg (MAIN 40 %).

## 2026-11-09 - 0.0.0 - Duodecima correccion (orientacion de camara y matriz M documentadas)

- Reconstruccion de la cadena de orientacion de camara (`0x46DD40` ->
  `0x46E643` -> `0x405C41`) documentada en `S2_CAMERA_VISIBILITY.md` §6:
  rotaciones Euler Z -> Y -> X (pre-multiplicacion, angulos negados) sobre
  `cam+0x30/0x32/0x34` (rama normal) o `cam+0x128/0x12A/0x12C` (rama
  alternativa si `[0x551644+0xa0] & 0x8`); matriz base `*[cam+0xF0]` o
  identidad si `cam+0x43C != 0`; cambio de ejes `M2 =
  4096*[[1,0,0],[0,0,-1],[0,1,0]]`; `O = M2 · R`; `M = *[cam+0xE8] =
  transpose(O) = R^T · M2^T`; `0x405C41` construye A (`cam+0x88..0x98`) y B
  (`cam+0xA8..0xB2`) aplicando M a los vectores locales de `0x402DC0`, y
  escribe `cam+0xC8 = A·camPos` y `cam+0xD4 = B·camPos`.
- Ejes verificados instruccion a instruccion: `0x46CD38` = ejes Z (fila
  2 identidad), `0x46C3A4` = ejes Y (fila 1 identidad), `0x46BA10` = ejes X
  (fila 0 identidad). `0x4698B0` rota un vector por la matriz global con
  `sar 12`.
- Incógnitas restantes: `cam+0xB4/0xB6/0xB8` (fila 2 de B) leida pero nunca
  escrita por la cámara; escalado por columna `cam+0x490/0x492/0x494`;
  consumidor de `cam+0x14/0x18/0x1C` y de `cam+0x43C`.
- Actualizados `S2_BSP_TRAVERSAL.md` (§4 e historial de auditorías, 11.ª
  pasada), `U1_CONSOLIDACION.md` (§4.1), `PROJECT_STATE.md` (línea S-2 e
  hitos), `ROADMAP.md` (S-2). Sin cambios de codigo, pruebas ni
  PROJECT_STATUS.svg (MAIN 40 %).

## 2026-11-08 - 0.0.0 - Decima correccion (descripciones de la Subfase E en ROADMAP)

- ROADMAP.md: S-1 y S-2 describen la implementacion existente (parser DFX y
  recorrido estructural validados) en lugar de ordenar su implementacion.
  Se separan las partes pendientes: integracion del escenario, visibilidad
  original de camara y emision de poligonos. Subfase E sigue EN CURSO y
  S-1/S-2 no se declaran completos.
- Sin cambios de codigo, pruebas ni PROJECT_STATUS.svg (MAIN 40 %).

## 2026-11-08 - 0.0.0 - S-2: novena correccion (sincronizacion del estado del proyecto)

- Eliminadas contradicciones residuales en PROJECT_STATE.md y ROADMAP.md:
  S-1 figura como implementado, la Subfase E como EN CURSO y el recorrido BSP
  como estructuralmente implementado con visibilidad/emision pendientes.
- D3D11_FIRST_SCENE_PLAN.md: modulos 1 y 2 alineados con el codigo real
  (rutas y API), Hito 2 marcado parcial, siguiente paso corregido.
- Sin cambios de codigo. 29 comprobaciones, 0 fallos. ASan+UBSan limpios.
  AZTEC16 = 815 hojas. PROJECT_STATUS.svg sin cambios (MAIN 40 %).

## 2026-11-08 - 0.0.0 - S-2: octava correccion BSP (consolidacion documental)

- Consolidacion de S2_BSP_TRAVERSAL.md, correcciones en D3D11_FIRST_SCENE_PLAN.md,
  ROADMAP.md, PROJECT_STATE.md. Sin cambios de codigo.
- 29 comprobaciones, 0 fallos. ASan+UBSan limpios. AZTEC16 = 815 hojas.

## 2026-11-08 - 0.0.0 - S-2: septima auditoria BSP (compilacion verificable y cierre documental)

- Compilacion normal sin inyeccion verificada (sin simbolos). Compilacion de
  tests con -DGEX_BSP_TEST_FAULT_INJECT verificada. 29 comprobaciones, 0 fallos.
  ASan+UBSan limpios. AZTEC16 = 815 hojas.

## 2026-11-08 - 0.0.0 - S-2: sexta auditoria BSP (aislamiento definitivo)

- Declaraciones de hooks de test eliminadas de bsp.h; declaradas solo en
  test_bsp.c. Compilacion normal sin estado global.
- 29 comprobaciones, 0 fallos. ASan+UBSan limpios. AZTEC16 = 815 hojas.

## 2026-11-08 - 0.0.0 - S-2: quinta auditoria BSP (aislamiento de fallos)

- Mecanismo de inyeccion de fallos movido a compilacion condicional; eliminado
  de la API publica. Pruebas deterministas de fallo de primera/segunda reserva.
- 72 comprobaciones, 0 fallos. ASan+UBSan limpios. AZTEC16 = 815 hojas.

## 2026-11-08 - 0.0.0 - S-2: cuarta auditoria BSP (memoria y pruebas de fallos)

- grow_visited recibe nvis y copia solo elementos validos; node_in_bounds usa
  resta anti-overflow; inyeccion de fallos de asignacion en tests.
- ASan+UBSan ejecutados sin errores. 44 comprobaciones, 0 fallos.
- AZTEC16 = exactamente 815 hojas.

## 2026-11-08 - 0.0.0 - S-2: recorrido BSP estructural de AZTEC16

- **Alcance:** módulo BSP en `port/` (`gex_bsp_walk`, predicado de visibilidad
  opcional), sin buffers, shaders ni integración con renderer.
- **Documento nuevo:** `S2_BSP_TRAVERSAL.md`.
- **Hechos:** AZTEC16 produce 815 hojas con predicado NULL; visibilidad original
  (cámara) documentada como dependencia no resuelta.
- **Pruebas:** 7 comprobaciones, 0 fallos.
- **`PROJECT_STATUS.svg`:** sin cambios.

## 2026-11-08 - 0.0.0 - S-1: parser del contenedor DFX (primer hito)

- **Alcance:** implementación del parser del contenedor `.DFX` en `port/`
  (`gex_dfx_parse`, `gex_dfx_load`, `gex_dfx_relocate`, `gex_dfx_load_level`),
  sin recorrido BSP, sin buffers D3D11, sin shaders ni texturas.
- **Documento nuevo:** `S1_DFX_PARSER.md` (arquitectura, formato, API, memoria,
  validaciones, pruebas, limitaciones).
- **Hechos:**
  - Formato implementado: `count` + offsets + imagen en `4*aligned`,
    `aligned = (count+0x200)&~0x1FF`; imagen lógica = `size - 4*aligned`.
  - Descriptor leído desde `image + image[0]`.
  - Relocalizador independiente con `delta` explícito (`gex_dfx_relocate_raw`).
  - `0x00461ECA` no implementado (sin llamadores; copia truncada).
- **Pruebas:** 76 comprobaciones, 0 fallos; validación con AZTEC16.DFX
  (16 082 entradas, 3 882 vértices) y GEX.DFX (322 entradas).
- **`PROJECT_STATUS.svg`:** sin cambios (MAIN sigue en 40 %; S-1 no completo).

## 2026-11-08 - 0.0.0 - Investigación de la variante alternativa del cargador DFX (0x00461ECA)

- **Alcance:** análisis estático instrucción a instrucción de `0x00461ECA`
  (variante del cargador `.DFX`), contrastado con `0x00461E0B`, el relocalizador
  `0x004735C0` y los bytes de `AZTEC16.DFX`/`GEX.DFX`. Sin ejecutar el juego,
  sin modificar `C:\GEX_REZ`, el port ni los assets, sin instalar herramientas y
  sin crear commits durante la investigación.
- **Documento ampliado:** `U1_DFX_RELOCATION_AUDIT.md` con la sección `H`
  (firma, pseudocódigo, tabla comparativa, cuantificación de la copia truncada,
  búsqueda de llamadores, implicaciones para S-1) y actualización de §F.
- **Hechos fijados:**
  - Firma real: `void *dfx_load_at(const char *path, void *dest)` (`cdecl`,
    2 argumentos, retorno en `EAX`).
  - Comparte lectura (`0x461B90`), cabecera, alineación, localización de la
    imagen y relocalizador; difiere en delta (`dest`), destino externo, copia
    2 048 B más corta, ámbito de arena (`0x4650B0`/`0x4650FD`) y retorno
    `dest`.
  - Si `dest == -1`: `dest = 0x801FC000 − roundUp4(tamaño)` (aritmética
    confirmada; el buffer completo termina en `0x801FC000`).
  - `0x00461ECA` **no tiene llamadores estáticos** en este build (sin
    `call`/`jmp`, sin VA literal, sin `.reloc`, sin exports).
  - Aplicada a `AZTEC16.DFX`: copia 477 004 B (2 046 B menos que la imagen
    lógica) y deja 22 punteros colgantes + 99 posiciones sin copiar; a
    `GEX.DFX` no pierde punteros.
- **Consolidación:** actualizados `U1_CONSOLIDACION.md`, `U1G_RESULTADOS.md`,
  `U1H_RESULTADOS.md`, `docs/U1_GEOMETRY_RECOVERY_PLAN.md`,
  `docs/D3D11_FIRST_SCENE_PLAN.md`, `ROADMAP.md`, `PROJECT_STATE.md`.
- **S-1:** no implementado ni iniciado. La variante no requiere una segunda
  ruta de carga (no se usa y su copia truncada rompe `AZTEC16`).
- **`PROJECT_STATUS.svg`:** sin cambios (MAIN sigue en 40 %, 14/35 puntos y
  6/12 hitos).

## 2026-11-08 - 0.0.0 - Auditoría definitiva de la carga y relocalización DFX

- **Alcance:** verificación estática instrucción a instrucción del cargador `.DFX` (`0x00461E0B`), del relocalizador (`0x004735C0`), del asignador/liberador de arena (`0x00464FB3`, `0x0046506B`) y del almacenamiento en `level[+4]` (`0x0043B2A9`), contrastada con los bytes reales de `AZTEC16.DFX` y `GEX.DFX`. Sin ejecutar el juego, sin modificar `C:\GEX_REZ`, el port ni los assets, y sin instalar herramientas.
- **Documento nuevo:** `U1_DFX_RELOCATION_AUDIT.md` (secciones A–G), referencia técnica principal de la mecánica del contenedor.
- **Corrección de transcripción resuelta:** `0x00461E62` recarga `ECX` con `aligned`; `imageBase = B + 4*aligned` es correcto y no dependía de `count`.
- **Hechos fijados:**
  - `aligned = (count + 0x200) & ~0x1FF` en **DWORDs**; imagen en `4*aligned`.
  - Relocalizador: `*(u32*)(imageBase + off) += delta`, con `imageBase = B + 4*aligned` y **`delta = B`**.
  - Compactación de `4*(roundUp4(tamaño)/4 − aligned)` bytes desde `B + 4*aligned` hasta **`B` (offset 0)**; después libera `4*aligned` y devuelve `B`.
  - `AZTEC16.DFX`: 544 586 B, `count` 16 082, `aligned` 16 384 dwords, imagen en `0x10000`, 479 050 B lógicos, copia de 479 052 B (2 B de padding), relleno de 1 204 B a cero.
  - `GEX.DFX`: 146 008 B, `count` 322, `aligned` 512 dwords, imagen en `0x800`, 143 960 B, relleno de 756 B a cero; `image[0]` no se relocaliza.
- **Cifras históricas refutadas:** `count` 131, imagen en 528, imagen GEX en 1 292, `aligned` 2 048 B para ambos, imagen GEX de 143 360 B, `delta = 0` y compactación a `B+4`. Causa común: confundir `4 + 4*count` (fin de tabla) con `4*aligned` (inicio de imagen).
- **Pendientes expresamente abiertos:** identidad exacta de los thunks de E/S,
  generalización de `[0x647FAC]`, llamadas calculadas (variante `0x00461ECA`
  analizada el mismo día, §H) y direcciones absolutas en ejecución.
- **S-1:** no implementado ni iniciado. `PROJECT_STATUS.svg` no cambia (MAIN sigue en 40 %, 14/35 puntos y 6/12 hitos).

## 2026-11-07 - 0.0.0 - Planificación: Primer Escenario Original en Direct3D 11

- **Alcance:** planificación técnica para transformar geometría BSP de niveles en datos renderizables por el port D3D11. Revisión completa de documentación U-1, arquitectura renderer existente y componentes D3D implementados. Sin implementar código, modificar assets ni ejecutar juego.
- **Nivel de prueba seleccionado:** AZTEC16.DFX (el más completo y mejor documentado con 544,586 B, 3,882 vértices, 9,609 polígonos, 3,462 normales).
- **Arquitectura propuesta:** 5 módulos (Parser DFX, Recorrido BSP, Generador de Buffers, Cargador de Texturas, Integración Renderer) con flujo completo desde DFX hasta renderizado D3D11.
- **Formatos demostrados:** contenedor .DFX, descriptor de nivel (10/15 campos demostrados), nodo BSP, polígono, vértice, normal, auxiliar UV, y 8 opcodes demostrados.
- **Hitos definidos:**
  1. Parser DFX Operativo - leer AZTEC16.DFX y extraer descriptor
  2. Recorrido BSP Funcional - implementar algoritmo de `0x401C00`
  3. Buffers D3D11 Generados - convertir vértices DFX (12B) a formato D3D11
  4. Texturas Cargadas - cargar .VFX y crear texturas D3D11
  5. Primer Renderizado Completo - renderizar AZTEC16 con D3D11
- **Bloqueos reales:** Shaders (no documentados en U-1), formato NCC (conversión a D3D11), sistema de coordenadas.
- **Siguiente hito concreto:** Implementar Módulo 1 (Parser DFX) con `gex_dfx_parse` y `gex_dfx_load_level`.
- **Evidencia clave:** `U1_CONSOLIDACION.md` (geometría BSP demostrada), código R-1 a R-4 (renderer base), AZTEC16.DFX (caso de prueba completo).
- **Documentación:** `docs/D3D11_FIRST_SCENE_PLAN.md` (plan técnico detallado), actualizados `ROADMAP.md`, `PROJECT_STATE.md`.

## 2026-11-07 - 0.0.0 - U-1: Consolidación documental final

## 2026-11-07 - 0.0.0 - U-1h: Auditoría final y corrección de afirmaciones

- **Alcance:** relectura estática de todas las conclusiones de U-1h contra `GEX3D.EXE`, `gex_full.asm` y los assets reales; sin ejecución, sin ventanas, sin modificar binarios ni assets. Nuevo §18 en `U1H_RESULTADOS.md` con método, correcciones y evidencias.
- **Correcciones de precisión:**
  - `0x4024B9` usa el radio de la **esfera de consulta** + `320`, no el radio del nodo; el radio `+0x06` solo lo usa `0x401C00`.
  - `0x24`/`0x2C` leen el índice de textura en `rec+0x1A`; `0x34`/`0xB4` en `rec+0x1E`; `0x24` lee UV2 en `+0x20/+0x21`, no `word[aux+2]`.
  - Rango no-op real: `0x38..0x3C`, `0x44`, `0x50..0xB0` y `0xB8..0xEC`.
  - Handler `0x30`: solo `guColorCombineFunction` + `grDrawTriangle`, **sin** `grConstantColorValue4`; tabla Glide por handler corregida y thunks verificados contra los imports de `glide2x.dll`.
  - Handler `0x2C`: es un **cuadrilátero** de 4 vértices (stride 8) que dibuja **2 triángulos**, no un triángulo; longitud `0x2C` confirmada. No se localizó un emisor que escriba el opcode `0x2C` de forma literal.
  - `0x64FB40` (no `0x0054FB40`): reencadenado `0x462240..0x4622AB`; `+0x12 = 0x180` o `0xE0` según `[level+0x6FB0]`, `+0x10 = 0x200`, `+0x00 = 0x14`; opcode `0xF0` escrito en la inicialización `0x4635BD`.
  - La descarga de tabla ocurre en `0x24`, `0x2C` y `0xB4` (no en `0x461C32`).
- **Hipótesis degradada:** la consulta esférica `0x4024B9` + `0x5015A9` demuestra el marcado `0x8000 | 0x40` de polígonos `0x20`, pero **no hay ningún polígono `0x20`** en `AZTEC16`, `CIRCUIT0` ni `REZOP2`; su uso como *pickups*/triggers no está confirmado.
- **Cita corregida:** U-1g §7.3 no afirmó «recorrido de dibujo»; dejó el recorrido como hipótesis sin algoritmo. U-1h demuestra que `0x41A203` es colisión segmento–BSP.
- **Documentación:** `U1H_RESULTADOS.md` §18, `U1G_RESULTADOS.md`, `ROADMAP.md`, `PROJECT_STATE.md` y `docs/U1_GEOMETRY_RECOVERY_PLAN.md`.

## 2026-11-06 - 0.0.0 - U-1h: Interpretación final del flujo 3D y del grafo `.DFX` completada

- **Semántica del flujo 3D y estructura del `.DFX` cerrada de extremo a extremo; Subfase C (U-1) terminada.**
  Contenedor validado en `AZTEC16.DFX`, `CIRCUIT0.DFX` y `REZOP2.DFX`: `count` + tabla de `count` offsets + relleno hasta `aligned = (count + 0x200) & ~0x1FF` dwords; imagen en `4*aligned`, offsets relativos a la imagen.
- **Hechos demostrados:**
  - Descriptor de nivel (`image[0]`): raíz BSP `+0x00`, nº/tabla de registros de 12 B `+0x10/+0x14`, vértices `+0x18`, polígonos `+0x1C`, normales `+0x20`, tabla de vértices `+0x24` (12 B), inicio de polígonos `+0x28` (0x14 B), tabla de normales `+0x2C` (6 B), objetos `+0x30`, tabla no identificada `+0x34`. Encadenado exacto en los tres niveles: `[+0x28]+nPolys*0x14 == [+0x24]` → `+nVerts*12 == [+0x2C]` → `+nNormals*6 == [+0x00]`.
  - Nodo BSP `0x20` B, unión interno/hoja: centro `+0/+2/+4`, radio `+0x06`, normal unitaria (escala 4096) `+0x0C..+0x11`, distancia `+0x14`, hijos `+0x18/+0x1C`; hoja con puntero y contador de polígonos y AABB. `+0x12` es tipo exacto: `1` interno, `2` hoja (2 807 nodos, sin otros valores). Hijo A = lado positivo de la normal.
  - Polígono `0x14` B: índices `+0/+2/+4`, flags `+0x06`, 4 índices con signo a normales, puntero a registro UV de 12 B en `+0x10`. Flags con consumidor: `0x8000` oculto, `0x4000` fuera de colisión, `0x0040` especial, `0x0020` marca de la consulta esférica (hipótesis: trigger).
  - Registro auxiliar UV 12 B: `byte[+0]=U0`, `byte[+1]=V0`, `byte[+4]=U1`, `byte[+5]=V1`, `byte[+8]=U2`, `byte[+9]=V2`; `word[+6]` = índice de textura de 14 bits, y el emisor añade `0x4000`.
  - Ruta de dibujo: `0x401C00` recorre el BSP y anexa hojas visibles a `[0x64FEA4]` (máx. 0x800); `0x4269C2` las emite; `0x426256`/`0x426588` escriben los comandos; `0x469836` recorre la lista y `0x46558A` despacha a Glide.
  - `0x41A203` = colisión segmento–BSP; `0x4024B9` + `0x5015A9` = consulta esférica que marca polígonos `0x20` (hipótesis: *pickups*/triggers; no hay polígonos `0x20` en los tres niveles).
  - Tabla de despacho corregida (mapa `0x469765`, handlers `0x469735`): 11 comandos activos (`0x20`, `0x24`, `0x28`, `0x2C`, `0x30`, `0x34`, `0x40`, `0x48`, `0x4C`, `0xB4`, `0xF0`); el resto son no-op.
  - `0x64FB40` = rectángulo 2D de fondo opcode `0xF0`, `0x14` B, `0x200×0x180`, negro; se reencadena como último comando del frame.
  - `.VFX`: `record[+0x0C]` = `GrTexInfo.format`; `record[+0x14]` = datos NCC *inline* para `grTexDownloadTable`; `0x461C32` no descarga la tabla.
  - `image[+0x8C]` = puntero relocalizado al nombre de nivel de 12 caracteres en `image+0xE0`.
- **Anomalías de U-1g resueltas estáticamente:** el opcode se escribe siempre **después** del color; el handler de `0x30` es `0x4673E9` y consume exactamente `0x20` B. La tabla opcode→handler de U-1g estaba desplazada una fila.
- **`GEX.DFX`:** mismo contenedor, pero **no es un nivel**; `image[0]` no está relocalizado, no hay BSP ni descriptor de nivel. Es un modelo/personaje con tabla de frames y nombre `"gex______"`. No se generaliza el formato de nivel.
- **Resultados negativos:** sin consumidor localizado para `desc+0x10/+0x14`, `desc+0x30`, `desc+0x34`, `desc+0x38/+0x3C`, bits de flags sin marcar, segundo registro de `0x426588` ni formato del modelo `GEX.DFX`.
- **Pruebas:** análisis estático con `llvm-objdump` y `tools/gexmap/pe.mjs`; validación binaria *read-only* de tres niveles y `GEX.DFX`; sin ejecución, sin ventanas, sin instalación de herramientas.
- **Documentación:** `U1H_RESULTADOS.md` (18 secciones + 2 anexos; §18 = auditoría final), `U1G_RESULTADOS.md` (nota de corrección y tabla de opcodes), `ROADMAP.md`, `PROJECT_STATE.md`, `docs/U1_GEOMETRY_RECOVERY_PLAN.md`.

## 2026-11-06 - 0.0.0 - U-1g: Relación de la ruta 3D con DFX/VFX completada

- **Formato del flujo de comandos de `0x0046558A` y de los contenedores `.DFX`/`.VFX` establecido y validado con assets reales.**
  `0x0046558A` dibuja **un** comando por llamada; el recorrido lo hace `0x00469836` sobre una lista enlazada de registros con cabecera de 8 B (`[0]` = longitud/flag de dibujo, `[4]` = siguiente; `-1` = fin). El opcode está en `byte[+0xB]`, el prefijo `0xE1` ocupa 4 B y fija `[0x57B8EC]`, y los vértices van *inline*.
- **Hechos demostrados:**
  - Pool de comandos `0x64FF00 + 0x6000*level[+0x14]`, doble buffer `0x64FEE0`/`0x64FEE4`, head `buf+0x5FF8`, inicialización `0x00465530(buf, 0xC00)`.
  - Dispatcher: `cmd = opcode & ~3`, índice `cmd-0x20` en el mapa `0x00469765`, 12 handlers en `0x00469735` (`0x20`/`0x24`, `0x30`/`0x34`, `0x40`, `0x48`, `0x4C`, `0x50`, `0x60`, `0x70`, `0x80`, `0xB4`, `0xF0`).
  - Recurso: `word[+0x1A] & 0x3FFF` → tabla `0x006488F4` → registro `.VFX`; `+0x14` = nivel (`>>14`); `record[+0x0C]==1` activa `grTexDownloadTable`, y se llama a `grTexSource`/`grTexDownloadMipMap`.
  - `.VFX`: `count` + registros de `0x8C + [+0x84]` B; `GEX.VFX` (1 588 B, 4 registros) termina exactamente en `0x634`.
  - `.DFX`: `{count, offsets[]}` + imagen relocalizable; `0x004735C0` suma la base a cada dword apuntado; `0x00461E0B` compacta la imagen; `0x0043B11D` guarda el resultado en `level[+4]` y carga **primero** el `.VFX`.
  - `GEX.DFX` (146 008 B): `count=322`, `aligned=0x200` dwords, imagen de 143 960 B, raíz en `0x2E0`, 90 punteros relocalizados en los primeros 512 B.
- **Resultados negativos:** no hay referencias cruzadas `.DFX`↔`.VFX`, ni tabla de texturas en el `.DFX`, ni identificador de recurso por comando distinto del índice de 14 bits, ni buffer de vértices separado.
- **Cuestiones abiertas:** solapamiento `+0x8`/`+0xB` en los triángulos, longitud `0x20` del opcode `0x30` frente a la lectura de `+0x20/+0x21`, estructura interna del grafo `.DFX`, semántica de `record[+0x0C]` y de `+0x14` del `.VFX`.
- **Pruebas:** análisis estático con `llvm-objdump`, `tools/gexmap/pe.mjs` y `analysis/EU`; validación binaria de `GEX.DFX`/`GEX.VFX` en solo lectura. REA no viable (`missing_analysis_engine`), sin instalar herramientas.
- **Documentación:** `U1G_RESULTADOS.md` (metodología, encuadre, opcodes, recurso de 14 bits, emisores, cadena de carga, formatos, hechos/hipótesis/negativos), `ROADMAP.md`, `PROJECT_STATE.md`.

## 2026-11-05 - 0.0.0 - U-1f: Relación índices-recursos completada con corrección documental

- **Última fase de recuperación de geometría original completada con correcciones fundamentales.**
  U-1f analiza cómo se relacionan los índices con los recursos (texturas, etc.) y corrigió errores en U-1a...U-1e: `0x00432BBD` es un glifo 2D (no triángulos 3D) y `0x00432DD1` es un rectángulo 2D sólido (no geometría 3D). La geometría 3D real está en `0x0046558A` con flujo de comandos hacia la tabla de texturas `0x006488F4`.
- **Hechos demostrados:** 
  - `0x00432BBD`: emisor de glifos 2D, índice de glifo → celda 16×16 de `FONT.3DF`
  - `0x00432DD1`: emisor de rectángulos sólidos 2D, sin textura
  - Geometría 3D real en `0x0046558A`: opcode en `byte[+0xB]`, índice de 14 bits hacia `0x006488F4`
  - `FONT.3DF` cargado por `0x004329EF`, `.VFX` construye tabla de texturas, `.DFX` alimenta flujo 3D
- **Hipótesis retiradas:** H1 (stride 12 bytes), H6 (cálculo de w, `0x00432DD1` = 3D)
- **Corrección documental:** actualizadas descripciones en `tools/gexmap/segments.mjs` y `docs/SUBSYSTEM_SEGMENTS.md` para reflejar hallazgos de U-1f.
- **Pruebas:** análisis estático con `llvm-objdump`, `tools/gexmap/pe.mjs` y `analysis/EU`; validación mediante desensamblado completo.
- **Documentación:** `U1F_RESULTADOS.md` (metodología, thunks, fórmulas, listas, ruta 3D, DFX/VFX, resultados negativos), `docs/U1_GEOMETRY_RECOVERY_PLAN.md` actualizado.

## 2026-11-03 - 0.0.0 - R-3: Direct3D 11 renderer con primera salida gráfica visible

- **Tercera y última pieza del renderer real, con primera salida gráfica visible.**
  `gex_d3d11_renderer` (`port/src/render/d3d11_renderer.c` + `gex/render/d3d11_renderer.h`, Windows-only) implementa el renderer real con `Present` call, clear del backbuffer y render target view. Primera presentación gráfica visible con Direct3D 11. Contrato: liberar RTV antes de `resize`; bitblt escala el backbuffer al cliente. Implementa el contrato `gex_renderer` definido en I-5.
- **Resultados:** `test_d3d11_renderer.exe` aporta 28 checks y `test_app.exe` 117 checks de aplicación (145 asociados a R-3), 0 fallos con Clang 22.1.8; batería completa 133 015 checks, 0 fallos en las 12 suites Clang.
- **Alcance demostrado:** primera salida gráfica visible mediante clear + `Present(0, 0)`. No se ha demostrado ausencia general de device loss ni estabilidad de sincronización a largo plazo.
- **Limitación de resize:** la prueba registra como INFO un fallo de `gex_d3d11_swapchain_resize` y continúa con el tamaño original; no garantiza resize exitoso en todos los entornos.
- **Decisión:** se confirma Direct3D 11 como API de renderizado principal para el proyecto.

## 2026-11-03 - 0.0.0 - R-4: Implementación de VSync, Debug Layer, diagnóstico y medición

- **Implementación completa de VSync configurable, Debug Layer, diagnóstico de dispositivo y medición del tiempo entre frames.**
  - VSync configurable: conecta vsync_retraces con SyncInterval de IDXGISwapChain::Present, manteniendo Flags=0.
  - Debug Layer: implementación de enable_debug_layer para solicitar la capa de depuración, gestionando DXGI_ERROR_SDK_COMPONENT_MISSING sin romper la inicialización normal.
  - Diagnóstico de dispositivo: detección de errores de Present relacionados con pérdida del dispositivo y consulta de GetDeviceRemovedReason.
  - Medición: añadida medición del tiempo entre frames utilizando el reloj monotónico existente.
- **Resultados:** 145 checks nuevos, 0 fallos con Clang 22.1.8; batería completa 133 160 checks, 0 fallos.
- **Características:** VSync activado/desactivado, configuración inválida detectada, Debug Layer disponible/no disponible, diagnóstico de errores de presentación.
- **Pruebas:** cubren todas las nuevas características con hardware y WARP cuando corresponda, sin abrir ventanas ni demos interactivas durante las pruebas. 17e0a0ca49dfbdc4fd45b0948129b7baebfd940d

## 2026-11-03 - 0.0.0 - R-2: swapchain DXGI sobre la ventana Win32 (sin presentar)

- **Segunda pieza del renderer real, sin `Present` ni dibujo.**
  `gex_d3d11_swapchain` (`port/src/render/d3d11_swapchain.c` +
  `gex/render/d3d11_swapchain.h`, Windows-only) obtiene la factoría desde el
  dispositivo de R-1 (`IDXGIDevice → IDXGIAdapter → IDXGIFactory`), crea una
  swapchain **bitblt `DXGI_SWAP_EFFECT_DISCARD`** de 2 buffers
  `R8G8B8A8_UNORM` en modo ventana sobre el `HWND` existente de I-4, conserva
  el backbuffer para R-3 y lo vuelve a obtener tras cada `ResizeBuffers`.
  Las interfaces de paso se liberan antes de volver; el módulo conserva solo
  swapchain + backbuffer y **nunca duplica el dispositivo**.
- **Decisiones:** bitblt como base medible (la comparación con flip-model
  queda para R-4, con `Present` real); 2 buffers por los 2 buffers de color de
  `grSstWinOpen` (`0x0046324D`); sin MSAA, sin cambio de modo, sin
  `ALLOW_MODE_SWITCH`; `vsync_retraces = 3` almacenado para el futuro
  `Present`, sin usar todavía.
- **Resize:** `ResizeBuffers(0, w, h, UNKNOWN, 0)` conserva buffers y formato;
  el backbuffer se libera antes y se readquiere después, también si el resize
  falla. `0×0` se rechaza con `BAD_SIZE` **sin llamar a DXGI** (ventana
  minimizada). Probados resize válido, mismo tamaño, repetido y el camino real
  de ventana (`SetWindowPos` → `GetClientRect` → `ResizeBuffers`). Contrato
  para R-3: liberar la futura RTV antes de redimensionar.
- **Hallazgos COM medidos:** el dispositivo pasa de **2 a 3** referencias al
  crear la swapchain y vuelve a **2** al destruirla; la swapchain arranca con
  **2** (una la retiene su propio backbuffer) y el backbuffer con **1**;
  liberar en orden backbuffer → swapchain devuelve **0** en ambos. El
  backbuffer referencia a la swapchain, así que liberar la swapchain primero
  **no** la destruye (`Release` → 1): el orden exigido queda demostrado.
- **Errores medidos y limpios:** `BufferCount = 1000` → DXGI lo rechaza con
  `DXGI_ERROR_INVALID_CALL` (`0x887A0001`) y el struct queda cerrado; `HWND`
  falso o destruido → `BAD_ARGUMENT`; tras destruir la ventana,
  `ResizeBuffers` devuelve `S_OK` (DXGI no valida el `HWND`: el fallo real
  aparecerá en `Present`, R-3) y el cierre sigue limpio.
- **Pruebas: `test_d3d11_swapchain` **572 checks, 0 fallos, 0 saltos** —
  idéntico con Clang 22.1.8 y GCC 16.1.0, sin avisos con
  `-std=c11 -O2 -Wall -Wextra -Wpedantic`. WARP y hardware real (FL 11_1).
  Sonda nueva `swapprobe.exe` (ventana real, WARP y hardware). Enlace
  `-ld3d11 -luuid` (los IID de DXGI viven en `libuuid.a`; no se necesita
  `-ldxgi` porque no se llama a `CreateDXGIFactory`). Batería completa:
  **132 870 checks, 0 fallos**; `m13-core` 120 y `gexmap` 22/22 sin cambios.
- **Errores encontrados y resueltos (todos de la prueba, no del módulo):**
  suponer 1 referencia en la swapchain (son 2 por el backbuffer), re-iniciar
  un dispositivo vivo en el bloque de dos ventanas (`BAD_STATE` correcto de
  R-1) y una aserción invertida al cerrar con ventana muerta; además faltaban
  `win32_window.c`/`key_state.c` y `-luuid` en el enlace de la prueba, y
  `ID3D11Texture2D_GetDesc` devuelve `void` en los headers WIDL.
- **Sin `Present`, sin clear, sin render target, sin geometría, sin texturas**
  (R-3 y siguientes). `gexloop` sigue con el renderer nulo, sin cambios en
  `loop_core.c`, `frame.c`, audio ni en la ventana. Doc:
  `docs/D3D11_SWAPCHAIN.md`.

## 2026-11-02 - 0.0.0 - R-1: dispositivo Direct3D 11 real (hardware y WARP)

- **Primera pieza del renderer real, sin swapchain ni dibujo.**
  `gex_d3d11_device` (`port/src/render/d3d11_device.c` + `gex/render/
  d3d11_device.h`, Windows-only con el patrón de `backend_dsound`) crea el
  dispositivo con `D3D11CreateDevice` en modo **HARDWARE** o **WARP**
  (selección explícita), pide la lista de feature levels 11_1→9_1 y **registra
  el nivel realmente obtenido**, entrega el contexto inmediato y libera todo
  COM en un `shutdown` idempotente que permite re-`init`. Fallo = struct a
  cero; doble `init` sobre un dispositivo vivo se rechaza sin tocarlo.
- **Resultado real en el PC mantenedor (Windows 11):** hardware y WARP
  creados ambos a **feature level 11_1**, flags 0x0, `S_OK`. La decisión
  D3D11 de I-5 deja de estar condicionada y queda **confirmada**.
- **Fallos medidos y limpios:** bits reservados de flags (`0xFFFFFFFF`) →
  `E_INVALIDARG` (0x80070057) con struct totalmente cerrado; capa debug sin
  SDK layers instaladas → `DXGI_ERROR_SDK_COMPONENT_MISSING` (0x887A002D),
  el código exacto que Microsoft documenta — `D3D11SDKLayers.dll` no está
  instalada en esta máquina y **no se descarga nada** para conseguirla.
- **Hallazgo COM:** el contexto inmediato arranca con 1 referencia, pero el
  device lleva referencias internas del runtime (el contexto mantiene vivo a
  su device), así que «device refcount == 1» no es un invariante válido. La
  verificación de fugas es conductual: referencia manual retenida, `shutdown`
  que libera las suyas, el objeto sobrevive solo con la manual y el
  `Release` final devuelve **0** (destrucción completa). Se ejecuta en WARP,
  hardware, ciclo de 3 re-inits, dos dispositivos simultáneos y rama debug.
- **Pruebas: `test_d3d11_device` **314 checks, 0 fallos, 0 saltos** — idéntico
  con Clang 22.1.8 (llvm-mingw) y con GCC de GNU 16.1.0 (MSYS2), sin avisos
  con `-std=c11 -O2 -Wall -Wextra -Wpedantic`. `d3d11.h` verificado idéntico
  por MD5 en ambos toolchains; enlace con `-ld3d11` (sin descargas).
  `build.ps1` integra la prueba en `test` y añade el target `probe` con la
  sonda `d3d11probe.exe`. Batería completa: **132 298 checks, 0 fallos**.
  `m13-core` 120 checks y `gexmap` 22/22 sin cambios (núcleo intacto).
- **Errores encontrados y resueltos:** las macros COM C de los headers WIDL
  requieren `COBJMACROS` antes de incluir `d3d11.h` (la cabecera lo define);
  el invariante inicial de refcount del device era falso y se sustituyó por
  la verificación conductual; `-Wswitch` por los niveles 12.x en el
  `switch` de nombres.
- **Alcance respetado:** sin swapchain, sin ventana gráfica nueva, sin
  geometría, shaders ni texturas; sin dependencias nuevas; `Makefile` POSIX
  sin compilar D3D11 (solo comentario); renderer nulo e I-4 intactos;
  `docs/PROJECT_STATUS.svg` sin tocar. Documentación oficial consultada
  (Microsoft Learn): `D3D11CreateDevice` y guía WARP.
- **Documentación:** `docs/D3D11_DEVICE.md` (nuevo),
  `docs/RENDERER_ARCHITECTURE_RESEARCH.md` (R-1 ejecutado, decisión
  confirmada), `PROJECT_STATE.md`, `ROADMAP.md` (R-1 cerrado), `BUILD.md`,
  `port/README.md`, `port/build.ps1`, `port/Makefile`.

## 2026-11-02 - 0.0.0 - I-5: investigación y diseño del renderer nativo

- **Hito de investigación; nada implementado.** No se dibuja nada, no se
  compila `d3d11`, no se tocan `loop_core.c`/`frame.c`/el planificador de
  audio, no cambian I-4 ni el build, no hay dependencias nuevas. `gexloop`
  sigue con el renderer nulo. `docs/PROJECT_STATUS.svg` sin tocar (mide MAIN).
- **Evidencia consolidada del render original (`docs/RENDERER_ARCHITECTURE_RESEARCH.md`
  §2).** El exe EU importa **exclusivamente Glide** (38 funciones de
  `glide2x.dll`, cero DirectDraw/Direct3D; censadas por familia). Inicialización
  confirmada: `grSstWinOpen` con 512×384 @ 75 Hz y **2 buffers de color, 0
  auxiliares** para juego (`0x0046324D`) y 640×480 @ 60 Hz para cine
  (`0x00537EA6`), tras una sonda `grSstQueryHardware` (`0x00424D82`). Presentación
  confirmada por traza: render **condicional** `0x0043DC3A` (instala callbacks,
  envía 2 listas), drenaje **doble** por frame (`grBufferNumPending` dentro del
  render y en el frame step) y `grBufferSwap(3)` que bloquea ~23 ms de los 40.
  El swap **encola y retorna** (semántica G-01): el freno es el spin-a-cero del
  frame siguiente — el original es *present-bound* por su bucle, no por el swap.
  Geometría: triángulos/líneas en espacio de pantalla con `w` (Glide no tiene
  matrices; el juego transforma en CPU, INFERIDO por ausencia de imports de
  transformación). Texturas: carga `.3df` (`gu3dfLoad`, `0x004329EF`),
  mipmaps y descarga parcial (`0x00461C32`/`0x00473238`), paletas NCC
  (`grTexNCCTable`, `0x00469836`); `FONT.3DF` es `.3df` `rgb332` 128×128.
  Cine vía `grLfbWriteRegion` (`0x00537D70`).
- **Comparativa de alternativas (§5).** Direct3D 11 (sistema, COM ya probado
  en el repo con DirectSound, **cabeceras y librerías verificadas hoy en ambos
  toolchains**, WARP determinista para pruebas sin GPU) vs OpenGL (compat
  profile deprecado, sin rasterizador software de sistema) vs capa Glide
  (nGlide/dgVoodoo: freeware cerrado con descarga; OpenGLide: LGPL-2.0 Beta
  sin actividad desde 2020; solo tendría sentido para reusar el binario, que
  este port excluye por diseño) vs rasterizador software propio C11 (plan B
  determinista). **Recomendación: Direct3D 11**, condicionada a R-1 (crear
  dispositivo): ningún programa D3D11/OpenGL se ha compilado ni ejecutado en
  el proyecto todavía.
- **Arquitectura propuesta (§6, sin código de producción).** Contrato
  `gex_renderer` agnóstico de la API (init/present/shutdown espejo del nulo)
  con vtable interna `begin_frame`/`present`/`on_focus_lost`;
  `gex_null_renderer` **se conserva** como implementación de prueba (los 117
  checks de `test_app` no cambian); backend `backend_d3d11.c` futuro,
  Windows-only y excluido del Makefile POSIX como `backend_dsound.c`; el
  `HWND` de I-4 entra por el config; la cadencia sigue siendo del bucle
  (`MsgWaitForMultipleObjectsEx`), no del Present; el drenaje doble del
  original **no se replica** deliberadamente (artefacto de cola de Voodoo).
- **Plan de validación incremental (§7):** R-1 crear/destruir dispositivo
  (HW+WARP), R-2 swapchain sobre el HWND, R-3 clear de color verificable por
  hash bajo WARP, R-4 presentación estable sin fugas (debug layer), R-5
  medición de `SyncInterval` 0/1/3 frente a los CSV del glide-shim (8 318
  swaps), R-6 errores/device-lost/cierre, R-7 geometría y textura sintética
  `.3df`+NCC, R-8 A/B visual contra el original (PC mantenedor). R-1…R-6 no
  requieren assets del juego; R-8 sí.
- **Incógnitas registradas (§8, sin inventar):** campos de `GrVertex` que
  rellena el juego (U-1), modos de combine/alpha/chromakey/fog (U-2),
  formatos de textura (U-3), estructura de las «2 listas» de `0x0043DC3A`
  (U-4), papel de `grSstControl` (U-5), `GEX.VFX` (U-6), tasa real de
  refresco en runtime (U-7). Decisiones pendientes D-1 (flip vs bitblt),
  D-2 (política de device-lost), D-3 (drenaje, decidido no replicar).
- **Documentación:** `docs/RENDERER_ARCHITECTURE_RESEARCH.md` (nuevo),
  `PROJECT_STATE.md`, `ROADMAP.md` (I-5 cerrado como investigación), `port/
  README.md`. Fuentes externas citadas con fecha de consulta (OpenGLide
  2026-11-02); sezero/glide sigue siendo semántica de referencia sin copiar
  código (GPL de 3dfx incompatible con el repo). REA no operativo; no se usó.

## 2026-11-02 - 0.0.0 - I-4: ventana Win32, entrada de teclado y reloj real

- **Primer proceso nativo ejecutable (`port/src/app/i4_main_win32.c` →
  `port/build/gexloop.exe`).** Abre una ventana Win32 real (clase
  `GexNativeLoopWindow`, 960×540), mantiene un bucle continuo, drena la cola de
  mensajes y conduce `gex_frame_run()` de I-3 con microsegundos de
  `QueryPerformanceCounter`. No hay SDL/GLFW/raylib ni dependencias nuevas:
  solo `user32`, `gdi32` y `winmm` del sistema.
- **`0x0043E719` deja de ser candidato de entrada (CONFIRMADO por la traza).**
  `docs/FRAME_STEP_TRACE.md` lo sitúa dentro del update (sitio `0x0043E2F5`,
  599/599 frames) como máquina de estados de acción sobre `WORD [obj+0x4E3E]`;
  no es entrada ni audio. La ruta de entrada del original es S5
  (`0x0043F80D`, `joyGetPosEx`/`joyGetDevCapsA`, `VkKeyScanA`), **HYPOTHESIS**:
  la fuente exacta de teclado no está confirmada. El port usa
  `WM_KEYDOWN`/`WM_KEYUP` como decisión explícita, no como reproducción.
- **Entrada (`port/src/input/key_state.c`).** Tablas de 256 códigos virtuales:
  nivel (`down`), flanco de bajada (`pressed`), flanco de subida (`released`),
  auto-repeat coalescido, `WM_KILLFOCUS` que libera todas las teclas y Escape
  interpretado después del frame. `WM_SYSKEYDOWN`/`WM_SYSKEYUP` se enrutan igual
  y se dejan pasar a `DefWindowProcW` para no romper Alt+F4.
- **Reloj (`port/src/platform/win32_time.c` + `clock.c`).** Frecuencia y
  contador de QPC; conversión portable ticks → µs con cociente y resto; guarda
  de retroceso (0 y `GEX_FRAME_WARN_CLOCK`, no error). En esta máquina QPC
  devolvió 10 000 000 Hz.
- **Cadencia y CPU.** Paso lógico 60 Hz (16 667 µs, preset desacoplado de I-3);
  presentación objetivo 120 Hz (8 333 µs), independiente del paso. Espera en
  `MsgWaitForMultipleObjectsEx(QS_ALLINPUT, MWMO_INPUTAVAILABLE)`. **Hallazgo
  medido:** sin tocar la resolución del temporizador, Windows (~15,6 ms) capaba
  la presentación a ~65/s; se añadió `timeBeginPeriod(1)` (con
  `timeEndPeriod(1)` al salir) y se midieron 104,9–107,7 presents/s y
  59,5–60,0 pasos/s. La diferencia hasta 120 es el redondeo a milisegundos de
  la espera; se documenta el valor efectivo, no se presenta 120 como medido.
- **Renderer nulo (`port/src/render/null_renderer.c`).** `present` se conecta al
  frame loop, devuelve 0 y contabiliza `presents`/`last_now_us`/`last_steps`,
  pero no dibuja: no hay dispositivo, superficie ni swap. `WM_ERASEBKGND`
  devuelve 1 y `WM_PAINT` solo valida la región. `pre_frame` y `update` son
  stubs que cuentan llamadas; no hay lógica de juego ni audio adjunto.
- **Pruebas nuevas:** `test_input.c` (826 checks), `test_app.c` (117) y
  `test_win32_time.c` (1 009). `build.ps1 all` pasa con 69 305 + 60 052 + 215 +
  410 + 826 + 117 + 1 009 + 50 = **131 984 checks, 0 fallos**. `tools/m13-core`
  sigue en **120 checks, 0 fallos**; `gexmap` 22/22 y `check`/`segments` sin
  problemas. Flags: `-std=c11 -O2 -Wall -Wextra -Wpedantic`, sin avisos.
- **Prueba real de ventana (Windows 11):** ventana localizada con
  `FindWindowEx`; W↓/W↑, A↓ + `WM_KILLFOCUS`, Escape y `WM_CLOSE`. Tres
  ejecuciones con código de salida 0, `exit: clean`, `frame errors=0`,
  `clock warnings=0`, `discards=0`, `aborted=0`, `backwards=0`; 2,20 s/107,7
  presents/s/60,0 pasos/s/1,38 % CPU, 1,56 s/104,9/59,5/1,93 % y 3,65 s/98,6/
  60,0/0,85 %. Los mensajes se entregaron con `PostMessage` (misma cola y
  `WndProc`), **no** con teclado físico.
- **Límites:** no hay renderizado, lógica de juego, cámara, colisiones ni
  assets; `gexloop` no adjunta audio. La ruta de entrada del original sigue sin
  confirmar. Sin `make` en este Windows (el `Makefile` se actualizó pero no se
  ejecutó). El `gcc.exe` del `PATH` es un driver de Clang 22.1.8 y no cuenta
  como segunda validación, pero se usó el GCC de GNU 16.1.0 de MSYS2 (fuera del
  `PATH`): misma batería, 131 984 checks y 0 fallos, sin avisos; `gexloop`
  compilado con GCC también arrancó limpio. Se corrigió el orden de las
  librerías en `build.ps1` (GNU ld no las resolvía antes de las fuentes).
  Integridad de los cuatro archivos personales no verificada; no se tocaron ni
  publicaron.
- **Documentación:** `docs/WINDOW_INPUT_PORT.md` (nuevo), `PROJECT_STATE.md`,
  `ROADMAP.md` (I-4 cerrado), `TESTING.md`, `BUILD.md`, `port/README.md`,
  `port/Makefile` y `port/build.ps1`. `docs/PROJECT_STATUS.svg` **no se toca**:
  mide MAIN, no componentes.

## 2026-11-01 - 0.0.0 - I-3: núcleo temporal y frame loop nativo integrado

- **El acumulador M-13 se mueve al port, sin copia divergente.** `m13_core.c`
  pasa a `port/src/core/loop_core.c` (misma semántica, prefijo `gex_loop_core_`)
  y `tools/m13-core/m13_core.h` queda como shim que traduce `m13_*` a
  `gex_loop_core_*`. `test_m13_core.c` **no se toca**: sus 120 checks ahora
  compilan y prueban la fuente del port. Se añade `gex_loop_core_rebase()` para
  reanclar el reloj tras una pausa.
- **Frame loop nativo (`port/src/core/frame.c`, `gex/core/frame.h`).**
  `gex_frame_run(now_us)` reproduce el orden medido en
  `docs/FRAME_STEP_TRACE.md`: `pre_frame` (`0x0043F80D`) → `update` × N
  (`0x0043E1BA`) → `gex_audio_sched_tick()` (`0x005380B3`) → `present`
  (`0x0043DC3A` + drenaje `0x0054053E` + swap `0x005404F6`). El tick de audio
  va **dentro** de la fase de presentación: una pasada con 3 updates de
  recuperación hace un solo tick, como el original.
- **Tiempo:** preset Original 1:1 (`step_us = 40000`, `original_mode = 1`,
  un update por present, sin acarreo) y preset desacoplado (`step_us = 16667`
  = 60 Hz, la cuantía del sello `16.666` que el update ya usa). No se elige
  40 ms como paso lógico: 40 ms es el periodo de **presentación** (swap
  bloqueante). El valor definitivo de `STEP` sigue pendiente de E-2.
- **Política explícita:** clamp de 250 ms antes del acumulador, catch-up
  máximo de 5 pasos con descarte contabilizado, reloj invertido ignorado y
  presentado una vez (`GEX_FRAME_WARN_CLOCK`), pausa que congela todas las
  fases y reanuda reanclando el reloj, y errores de callback/audio que abortan
  el frame sin ejecutar fases posteriores, vaciando el acumulador para no
  repetir el paso fallido. El frame loop no abre, cierra ni reinicia recursos
  que no posee.
- **Código nuevo:** `port/include/gex/core/loop_core.h`,
  `port/src/core/loop_core.c`, `port/include/gex/core/frame.h`,
  `port/src/core/frame.c`, `port/tests/test_frame.c` (410 checks),
  `port/tools/framedemo.c` (demo con reloj guionizado). `port/build.ps1` y
  `port/Makefile` ganan `test_frame` y `framedemo`; el `Makefile` de
  `tools/m13-core` compila el núcleo del port.
- **Resultados medidos (Windows 11, clang 22.1.8, `-Wall -Wextra -Wpedantic`,
  sin avisos):** `build.ps1 all` → 69 305 + 60 052 + 215 + **410** + 50 checks,
  0 fallos; `tools/m13-core` → 120 checks, 0 fallos; `node --test
  tools/gexmap/test.mjs` 22/22; `cli.mjs check` y `segments` OK. `framedemo`
  original: 4 frames → 4 pasos, 4 presents; desacoplado con `--dt 60000`:
  3 presents → 10 pasos (3, 4, 3), 3 ticks de audio.
- **Qué es y qué no es:** el reloj, el acumulador, el orden de fases, el
  planificador de audio, el catch-up y el ciclo de vida son reales.
  `pre_frame`, `update` y `present` son callbacks de prueba: **no** hay lógica
  del juego, ventana, entrada, renderer ni lectura de reloj real. No se afirma
  que el juego original se ejecute.
- **Regresión de `pre_frame` (2026-11-02):** T6b fija que el error deja
  `core.acc_us = 0` y `core.t_prev_us = now_us`, y que el frame siguiente no
  recupera el tiempo anterior: 15 ms acumulados → fallo en 20 000 µs → 0
  updates a 32 000 µs (12 ms desde el nuevo ancla) → 1 update a 48 667 µs.
  Verificado por mutación: quitar cualquiera de las dos líneas del fix produce
  11 fallos cada una. En I-3 no se usó un GCC de GNU (`gcc.exe` era un driver
  de Clang 22.1.8 con el mismo target; actualización 2026-11-02: el GCC de GNU
  16.1.0 de MSYS2, fuera del `PATH`, validó después la batería de I-4); el
  harness `tools/m13-core` se compiló a mano con los flags de su Makefile: 120
  checks, 0 fallos.
- **Discrepancias F1–F6** documentadas en `docs/FRAME_LOOP_PORT.md` §11: el
  drenaje en bucle y el swap bloqueante no se modelan; `0x0046300C` no se
  modela por falta de semántica; el sello temporal del update no se implementa;
  el modo desacoplado diverge a propósito del original *present-bound*; el
  manejo de errores de audio y la pausa son política del port.
- **Sin cambios** en `docs/PROJECT_STATUS.svg`: mide MAIN, no componentes.
- **Documentación:** `docs/FRAME_LOOP_PORT.md` (nuevo), `docs/FRAME_STEP_TRACE.md`
  (§7), `docs/M13_DECOUPLE_PROPOSAL.md` (§4), `PROJECT_STATE.md`, `ROADMAP.md`
  (I-3 cerrado), `TESTING.md`, `BUILD.md`, `README.md`, `port/README.md` y
  `tools/m13-core/README.md`.

## 2026-11-01 - 0.0.0 - I-2b: audio audible (backend DirectSound) y planificador

- **Backend de dispositivo: DirectSound, no SDL/WASAPI.** El original habla
  DirectSound (`0x00538551` crea dispositivo y primario, `0x005387f1` el
  secundario de `0x8000`, `0x005380B3` decide con `GetCurrentPosition`). Usar la
  misma API conserva 1:1 el cursor, el *wrap* de `DSBPLAY_LOOPING` y la regla de
  no sobrescribir la mitad que suena. No añade dependencias: `dsound.h` viene con
  el toolchain y `dsound.dll` con Windows (`-ldsound`). SDL2/SDL3 **no está
  instalado** en esta máquina (sin `sdl2-config`/`sdl3-config`, sin `SDL.h`, sin
  `pkg-config`), así que adoptarlo habría supuesto vendorizar código de terceros
  y una dependencia obligatoria para un solo *sink*. Se descarta y se documenta.
- **Código nuevo:**
  - `port/include/gex/audio/backend_dsound.h`, `port/src/audio/backend_dsound.c`
    — `gex_audio_dsound`: `DirectSoundCreate` + `SetCooperativeLevel` +
    `CreateSoundBuffer(0x8000)`; `submit` (Lock/Unlock de la mitad, `Restore` tras
    `DSERR_BUFFERLOST`, `Play(looping)` en el primer envío), `stop`, `cursor`
    (`GetCurrentPosition`), `pause`/`resume` y volumen `level*30 - 3000`
    (`0x0053886c`).
  - `port/include/gex/audio/sched.h`, `port/src/audio/sched.c` — planificador:
    `gex_audio_sched_init/due/tick/pause/resume`, el contrato de los llamantes de
    `0x005380B3` (`0x00463205`, `0x0053A5FB`, `0x0053FCB7`) y del prefill
    `0x00538842`. El tick lee el cursor del propio *sink*, la misma fuente que la
    bomba: una sola verdad (fue un fallo real detectado por una prueba roja).
  - `port/include/gex/audio/stream.h` — `gex_audio_backend` gana `pause`/`resume`
    opcionales; `stop` no es lo mismo que `pause`.
  - `port/tests/test_device.c` — 50 checks contra el dispositivo real; se
    auto-omite (`skipped`, salida 0) si no hay tarjeta.
  - `port/tests/test_audio.c` — 5 suites nuevas de planificador; 144 → **215**
    checks.
  - `port/tools/sagplay.c` — `--device`, `--help`, parseo posicional
    `[in.sag] [out.wav]`, uso del planificador y diagnóstico
    (`device:`/`submits:`/`cursor:`/`note:`).
  - `port/build.ps1` / `port/Makefile` — `test_device.exe` con `-ldsound`;
    `sagplay.exe` con `-lm -ldsound`; `sched.c` en las fuentes de audio.
- **Desviaciones D12–D14** documentadas en `docs/AUDIO_MIXER_RE.md` §11:
  `DSSCL_NORMAL` + ventana de escritorio en vez de `DSSCL_PRIORITY` + ventana del
  juego; `DSBCAPS_GETCURRENTPOSITION2` y `DSBCAPS_GLOBALFOCUS` añadidos a los
  `0xE0` originales; `stop` resetea la posición (`SetCurrentPosition(0)`) en vez
  de recrear el buffer secundario.
- **Evidencia en hardware (esta máquina, Windows 11, DirectSound emulado):**
  `CreateSoundBuffer` con los flags de D13 → `DS_OK`; `Lock` por mitades →
  `b1 = 16384`, `b2 = 0`; cursor a ≈44 100 B/s (22 050 Hz × 2 B);
  `Stop` congela el cursor y `Play` reanuda desde ahí (13 296 → 23 000 en
  250 ms); `test_device` 50/50; `sagplay --device` entrega 3 mitades y el *gate*
  difiere 56 veces en una ejecución real.
- **Qué es y qué no es:** el PCM llega a un dispositivo real y su cursor avanza a
  la frecuencia correcta, y la mitad escrita se lee por `Lock` y coincide
  muestra a muestra con `gex_adpcm_decode`. **No** se ha verificado la audición
  humana: el agente no puede oír; `sagplay --device` queda para el mantenedor.
  Sin `.sag` reales: todo con fixtures sintéticos.
- **Sin cambios** en `docs/PROJECT_STATUS.svg`: mide MAIN, no componentes.
- **Documentación:** `docs/AUDIO_MIXER_RE.md` (§10.1, §10.4, §11 D12–D14, §12,
  §13, §14.4 y nuevo **§16**), `docs/AUDIO_INIT_PATHS.md` (§10),
  `PROJECT_STATE.md`, `ROADMAP.md` (I-2b cerrado, punto de integración I-3/I-4),
  `TESTING.md`, `BUILD.md`, `README.md` y `port/README.md`.

## 2026-10-31 - 0.0.0 - Ruta de audio nativa: IMA ADPCM + bomba de streaming

- **Corrección de nomenclatura (CONFIRMADO):** `0x005380B3` **no es un
  mezclador**. Es una bomba de *streaming* de un único buffer; `0x00538285`,
  el bucle que quedaba sin leer, es un **decodificador IMA/DVI ADPCM de 4
  bits** (2 muestras por byte, nibble alto primero, estado continuo). No hay
  mezcla multi-voz en esta ruta.
- **Funciones reconstruidas instrucción a instrucción:**
  - `0x00538285` (388 B): decodificador ADPCM; orden exacto (paso del índice
    anterior, ajuste antes del delta, clamp `[-32768, 32767]`, índice `[0, 88]`).
  - `0x005380B3` (466 B): `Lock(0x4000)` → *gate* del cursor de reproducción →
    `read(0x1000)` → `decode` → `memset` de la cola corta → `Unlock`; media
    mitad de silencio y `Stop()` posterior.
  - `0x00538731` (379 B): carga del `.sag`, `CreateSoundBuffer(0x8000, 0xE0)`,
    reseteo de estado, prefill, `Play(looping)` y `SetVolume`.
  - `0x00538409`, `0x005384A3`, `0x005384ED`, `0x00538040/68/75/A6` y el setter
    de volumen `0x00538724`.
- **Tablas ADPCM recuperadas:** `adjust[16]` (`0x00558138`) y `step[89]`
  (`0x00558178`) son las tablas canónicas de IMA ADPCM, leídas de la única
  build presente (mod, `.data` a `+0x170`, verificado en tres anclas y en tres
  copias de la tabla). **HIPÓTESIS** para la imagen de referencia: falta leer su
  `.data`. El decodificador no las lleva incrustadas: se inyectan.
- **Código nuevo:**
  - `port/include/gex/audio/adpcm.h`, `port/src/audio/adpcm.c` — decodificador.
  - `port/include/gex/audio/stream.h`, `port/src/audio/stream.c` — buffer
    `0x8000`/`0x4000`, bomba, reproductor y *backend* inyectable
    (`submit`/`stop`/`cursor`).
  - `port/tests/test_adpcm.c` — vector dorado `07 F0` → `{0, 11, −19, −15}`,
    clamp, continuidad, fuente corta, tablas alternativas, 20 000 flujos
    aleatorios; **60 052 checks, 0 fallos**.
  - `port/tests/test_audio.c` — ciclo del buffer, formatos, payload corto,
    múltiplo exacto, truncado, equivalencia con decodificación de una pasada,
    *gate* del cursor, cola silenciosa, errores; **144 checks, 0 fallos**.
  - `port/tools/sagplay.c` — demo: `SLAG` sintético (tono 440 Hz) → PCM →
    `build/tone.wav`.
  - `port/build.ps1` / `port/Makefile`: targets `audio` y `test` ampliado.
- **Bug latente del original documentado y no replicado:** con un payload
  múltiplo exacto de `0x1000`, `read` devuelve `-1`, el original decodifica
  `0xFFFFFFFE` muestras y hace `memset(ptr1 - 4, 0, 0x4004)`. El port lo trata
  como fin de fuente (D8).
- **Desviaciones D7–D11** documentadas en `docs/AUDIO_MIXER_RE.md` §11.
- **Negativos / límites:** no hay `.sag` reales; no hay backend de dispositivo
  (la salida se verifica escribiendo un WAV y capturando muestras); no hay
  bucle de bombeo conectado al frame; la mezcla multi-voz, si existe, no está
  identificada.
- **Sin cambios** en `docs/PROJECT_STATUS.svg`: mide MAIN, no componentes.
- **Documentación:** nuevo `docs/AUDIO_MIXER_RE.md`; actualizados
  `docs/AUDIO_INIT_PATHS.md` (§4.2, §4.5, §6, §10), `docs/SAG_CONTAINER.md`
  (§1, §3, §9, §11), `PROJECT_STATE.md`, `ROADMAP.md` (I-2/I-2b), `TESTING.md`,
  `BUILD.md`, `README.md` y `port/README.md`.

## 2026-10-31 - 0.0.0 - Primer componente del port nativo: lector `SLAG`

- **Cambio de fase:** se abre la vía de implementación nativa en `port/`
  (C11, sin dependencias). No promociona Hito P ni MAIN: el panel sigue
  midiendo la ruta de mods/parches, y **no hay build jugable**.
- **Componente implementado:** lector del contenedor de audio `SLAG`.
  Transcripción instrucción a instrucción del parser `0x0053899C` y del
  cargador de fichero completo `0x005388AC`, más los auxiliares que usan
  (`0x00538B01` `read4`, `0x00538409` `read`, `0x00538A99` `tell`,
  `0x00538ACA` `seek`).
  - `port/include/gex/asset/sag.h` — API pura: `gex_sag_parse`,
    `gex_sag_load`, `gex_sag_release`, `gex_sag_status_name`.
  - `port/src/asset/sag.c` — parser sobre buffer en memoria (sin I/O, sin
    DirectSound, sin memoria global) + cargador que reproduce `fopen`/`fseek`/
    `ftell`/`malloc`/`fread`/`fclose`.
  - `port/tools/sagdump.c` — CLI que imprime lo que el lector entendió.
  - `port/tests/test_sag.c` — 29 casos + 2 fuzz; **69 305 checks, 0 fallos**.
  - `port/tests/make_demo_sag.mjs` — fixture sintético de 54 bytes.
  - `port/build.ps1` (Windows, no hay `make` aquí) y `port/Makefile` (POSIX).
- **Formato documentado:** `SLAG` + dword != `0xFFFFFFFF` + `WAVE`; chunks
  `tag`+`size`; `fmt ` → `memset(dest,0,18)` + `min(size,18)` + `seek(pos+size)`;
  `data` → devuelve el **tamaño declarado** con el cursor al payload. Nuevo
  `docs/SAG_CONTAINER.md` con mapa de funciones, algoritmo con direcciones,
  desviaciones y límites.
- **Desviaciones deliberadas (documentadas, §6):** separación
  `TRUNCATED`/`SENTINEL` (el `read4` original confunde lectura corta con el
  dword `0xFFFFFFFF`), comprobaciones de límites con `size_t`, flag
  `data_complete` para payload truncado, `NO_DATA` en lugar de `-1` para
  `fmt ` de tamaño 0 al final, y aritmética de 64 bits.
- **Negativos / límites:** no hay ningún fichero `.sag` real en el repositorio
  ni en disco (el árbol de la build mod solo contiene `GEX3D.EXE`), así que la
  validación es contra fixtures sintéticos; no hay imagen de referencia para
  comparar dinámicamente contra el parser original; no se reproduce audio.
- **Sin cambios** en `docs/PROJECT_STATUS.svg`: mide MAIN, no componentes.
- **Documentación sincronizada:** `PROJECT_STATE.md` (vía de implementación),
  `ROADMAP.md` (I-1…I-4), `BUILD.md`, `TESTING.md`, `README.md`,
  `REVERSE_ENGINEERING.md`, `docs/AUDIO_INIT_PATHS.md` §10, `.gitignore`
  (`*.sag`).

## 2026-10-31 - 0.0.0 - Rutas de inicialización de DirectSound (EU, estático)

- **Pregunta cerrada (en estático):** ¿es alcanzable el segundo
  `DirectSoundCreate` de `0x00538CB0`? **No por llamada directa.** Su único
  llamante es `0x00538FD5` (35 B, `basis=prologue`), que tiene **0 aristas
  entrantes** en `analysis/EU/calls.tsv`. No se afirma que sea código muerto:
  un `call` indirecto o una tabla de punteros serían invisibles al grafo.
- **Ruta viva:** `0x00538551` (467 B) es el **único** creador del dispositivo
  y tiene exactamente **dos** llamantes, ambos conectados a la entrada:
  - **A (arranque):** `0x00541B20` -> `0x00463278` (WinMain, sitio
    `0x00463A02`) -> `0x0053D822` -> `0x0053B10B` (`0x0053D82F`) ->
    `0x00538551` (`0x0053B120`).
  - **B (reproducción por nombre):** WinMain -> `0x00538017`
    (`0x004637F0`/`0x00463808`) -> `0x00537ED1` -> `0x0053A5A2` ->
    `0x00538731` (`0x0053A5D1`) -> `0x00538551` (`0x00538739`).
  - **C (voz, parcial):** `0x0053FF0D` -> `0x00538731` (`0x0054002A`) ->
    `0x00538551`.
- **Qué construye cada una (CONFIRMED por instrucción):** `0x00538551` crea el
  dispositivo, fija `SetCooperativeLevel(+0x18, hwnd, 3)`, crea el buffer
  primario (`DSBCAPS_PRIMARYBUFFER`, `dwBufferBytes=0`) y le aplica
  `SetFormat(+0x38, 0x005582E0)`; `0x00538731` crea el **único** buffer
  secundario (`dwFlags=0xE0`, `0x8000` B) desde un fichero cargado entero y su
  cabecera `SLAG`/`WAVE`/`fmt `/`data`, y lo arranca con
  `Play(+0x30, 0, 0, 1)`; `0x0053B10B` envuelve la creación una sola vez
  (`[0x5AC5C8]`) y deja `[0x5AC5F0]=1`.
- **Diferencias con la ruta sin llamantes:** `0x00538CB0` no crea buffer
  primario, no aplica `SetFormat`, **no comprueba** el `HRESULT` de
  `SetCooperativeLevel` y le pasa **un solo argumento de pila** (falta
  `dwLevel`). Viva y muerta solo comparten el thunk `0x005404F0` y la
  estructura `0x0057C330`.
- **Sin evidencia dinámica, y por qué:** la imagen de referencia
  (1 557 504 B, MD5 `692b12825003417cc4a5a9d4db13eebe`) ya no está en la
  máquina; la única build presente es un mod (1 559 040 B, MD5
  `3198350eb398db9a64771842d7781b4b`, entrada `0x00541FA0`) cuyo patrón de
  bytes no contiene `0x00538551`. Una traza suya no sería evidencia sobre el
  binario de referencia. Las tres rutas quedan como **existencia estática +
  ejecución no observada**.
- **Nuevo `docs/AUDIO_INIT_PATHS.md`** - método, política de evidencia, las
  cuatro cadenas con sitios, lectura de `0x00538551`/`0x00538731`/`0x0053B10B`/
  `0x00538CB0`/`0x005380B3`, comparación de las dos creaciones, límites,
  reproducción y siguiente paso.
- **Nuevo `tools/gexmap/audio.mjs`** - 14 globales, 19 fichas de semántica
  mecánica, 20 llamadas por vtable, 3 rutas vivas + 1 sin llamantes y
  `validateAudio()`. La ruta C se marca `partial` y el validador **exige**
  que no empiece en la entrada; si alguien la «arregla» sin evidencia, falla.
- **Pruebas:** `node --test tools/gexmap/test.mjs` -> **22/22** (6 nuevas de
  audio); `segments` -> 0 problemas; `check` -> ok.
- **Documentación sincronizada:** `docs/SUBSYSTEM_SEGMENTS.md` (S3, §5, §6.3,
  §8), `docs/FRAME_STEP_TRACE.md` (§11, cierre del objetivo anterior),
  `PROJECT_STATE.md`, `ROADMAP.md`, `README.md`, `tools/README.md`,
  `tools/gexmap/README.md`, `TESTING.md`. `docs/PROJECT_STATUS.svg` no se toca
  (mide MAIN, no RE).

## 2026-10-30 - 0.0.0 - Traza dinámica del frame step (EU, medida en ejecución)

- **Medido en ejecución, no inferido:** se instrumentó `GEX3D.EXE` EU (MD5
  `692b12825003417cc4a5a9d4db13eebe`) con un depurador propio y **breakpoints de
  hardware** (`Dr0`–`Dr3`, sin parchear un byte) en 9 sesiones con el update
  `0x0043E1BA` como **ancla de frame**, más 2 sesiones largas previas. Total
  observado: 2 326 frames.
- **Recorrido del frame confirmado:** `0x0043EA36` → entrada `0x0043F80D` →
  update `0x0043E1BA` (con render `0x0043DC3A` condicional a
  `WORD [obj+0x4E38]==0`) → drenaje de cola `0x0054053E` (bucle) → `swap(3)`
  `0x005404F6` → hoja `0x0046300C`. Orden idéntico en 1 723/1 724 frames.
  Periodo **p50 = 40 ms (25 FPS)**; swap ≈23 ms, trabajo de juego ≈14 ms.
- **Los 25 sitios del update, medidos:** 24 destinos distintos, **23 ejecutan
  exactamente 1 vez/frame**; `0x0045E5C5` es el único con dos sitios
  (`0x0043E3E6`, `0x0043E4F0`). **Negativo:** el *forwarder* `0x0047344B`
  (sitio `0x0043E31C`) dio **0/606**; `0x0043E63D`, `0x00423AFE` y `0x00423A6A`
  dieron **0/611**.
- **Semántica mecánica nueva (CONFIRMED, con la instrucción que la sostiene):**
  `0x0053F610` (acumulador 24.8, +1,0/frame con arg `0x100`), `0x0053F631`
  (registros de 0x2C B, índice de frame por módulo), `0x0045E5C5` (dos pasadas
  sobre la lista), `0x00460BF7` (banderas + copia de 3 WORD), `0x0041F714`
  (recorrido por pares de cadenas), `0x00436F6F` (tres recorridos de listas),
  `0x0046FACE` (pool de 0x20 B, 8 WORD a 0x1000, distancia
  `(30*max+12*min)>>5`), `0x00421E5A` (selección de bloque + despacho por
  `WORD +0x4E3E`), `0x0046E643`, `0x00540650`, `0x00540950`, `0x00465530`,
  `0x00421668`, `0x0043E719`, `0x0043E63D`, `0x0047344B`, `0x00473471`.
  Total **19 de 24 destinos con semántica (17 CONFIRMED + 2 HYPOTHESIS)**; los 5
  restantes se declaran sin asignar.
- **Hechos del update:** `memset(obj+0x78,0,0x28)` al inicio; al final
  `+0x10C = (GetTickCount()−[0x57B5FC])/16,666` (doble verificado en
  `0x0054C060`), `+0x104++` y `+0xA0 &= 0xF7FFFFFF`.
- **Nuevo `docs/FRAME_STEP_TRACE.md`** — método, entorno, tabla de los 25 sitios,
  semántica, negativos, límites y reproducción.
- **Nuevo `tools/gexmap/frame.mjs`** — datos declarativos (frame step, 25 sitios,
  render, bucle de cine, 19 semánticas) con `validateFrame()`; **0 problemas**.
- **Nuevo `tools/frame-trace/`** — `tracer.cs` (depurador con breakpoints de
  hardware, compila y corre), `summarize.mjs` (estadística por frame),
  `README.md` y `.gitignore`. Los binarios y los logs no se publican.
- **Pruebas:** `node --test tools/gexmap/test.mjs` → **16/16** (4 nuevas de
  frame: validación estructural, 25 sitios/24 destinos, tasas plausibles y
  evidencia de cada afirmación); `segments` → 0 problemas; `check` → ok.
- **Panel/SVG sin cambios:** `docs/PROJECT_STATUS.svg` mide MAIN (versión
  jugable), no hitos de RE; v3.6 intacto.

## 2026-10-30 — 0.0.0 — Primera segmentación por subsistemas (EU, HYPOTHESIS)

- **Nuevo `tools/gexmap/segments.mjs` + comando `segments`** — agrupa **65
  inicios** (2,58 % de los 2 523 de juego) en **siete subsistemas HYPOTHESIS**:
  paso de frame y tiempo (8), render Glide (10), audio/mezcla/voz (9),
  cinemáticas (12), entrada (9), shell Win32 (11) y registro (6). Cada miembro
  declara dirección, tamaño, base, llamadores, evidencia y confianza; el comando
  **recalcula** la evidencia (`I`/`T`/`A`/`G`/`O`) desde `analysis/EU/` y falla
  si una afirmación no se sostiene. Las capas manuales `S` (string) y `R`
  (desensamblado crudo) se registran con su detalle.
- **Nuevo `docs/SUBSYSTEM_SEGMENTS.md`** — método, reglas de confianza, tablas
  por segmento, recorridos crudos del frame/cine/audio/entrada, resultados
  negativos y siguientes pasos.
- **Medido (CONFIRMADO contra los artefactos):** 35 ALTA / 22 MEDIA / 8 BAJA;
  20 de las 24 anclas caen dentro de un miembro; 20 aristas directas entre
  grupos; 840 filas del mapa alcanzables desde `WinMain` solo por llamadas
  directas. El frame step real es `0x0043EA36` (entrada → update → espera de
  cola → swap(3) → `0x0046300C` → `ret`); el ancla `0x0043EA51` solo describía
  la espera y el swap.
- **Resultados negativos publicados:** de los 24 callees directos del update
  `0x0043E1BA`, solo 2 alcanzan una API a profundidad ≤3 (`0x0043DC3A` Glide,
  `0x0043E719` WinMM) y **18 no alcanzan ninguna ni a profundidad 12**; el
  segundo `DirectSoundCreate` (`0x00538CB0`) solo se alcanza vía `0x00538FD5`
  (prólogo, 0 llamadores); `0x0053FCB7` no alcanza APIs; el string
  `SOFTWARE\Crystal Dynamics\Gex2\1.00` tiene una única referencia en `.rdata`,
  no en `.text`; `W=no` no prueba código muerto (callbacks/indirectas).
- **Pruebas:** `segments` → **0 problemas**; `node --test tools/gexmap/test.mjs`
  → **12/12** (4 sintéticos + 5 invariantes del mapa + 3 de segmentación,
  incluido el rechazo de una confianza inflada y de una evidencia inventada);
  `check` → ok (2 655 inicios, 5 097 aristas, 24 anclas). Los artefactos de
  `analysis/EU/` **no se modifican** y **ByteMatch sigue en 0,00 %**.
- **Panel/SVG sin cambios:** no hay un hito nuevo de MAIN verificado; v3.6
  intacto. Ficheros modificados esta ronda: `tools/gexmap/{segments.mjs,cli.mjs,test.mjs,README.md}`,
  `docs/SUBSYSTEM_SEGMENTS.md`, `docs/FUNCTION_MAP.md`, `REVERSE_ENGINEERING.md`,
  `TESTING.md`, `PROJECT_STATE.md`, `ROADMAP.md`, `README.md`, `tools/README.md`,
  `CHANGELOG.md`.

## 2026-10-25 — 0.0.0 — Mapa estático de funciones + grafo de llamadas (EU)

- **Nuevo `tools/gexmap/`** — `map` (requiere el `GEX3D.EXE` EU original),
  `check` (valida sin binario, apto para CI), `query` (consulta una función) y
  `test.mjs` (tests offline). Lector PE32 propio, desensamblado con
  `llvm-objdump`, reparación de las 24 regiones donde el barrido lineal se
  desincroniza, grafo de llamadas directas e imports por función. README
  propio.
- **Nuevo `docs/FUNCTION_MAP.md`** — método, cifras, reconciliación con
  ByteMatch, ejemplo trabajado del update `0x43E1BA` y límites.
- **Artefactos derivados en `analysis/EU/`** — `functions.tsv` (2 655 filas,
  sha256 `530a648e…f675d`), `calls.tsv` (5 097 aristas, sha256
  `66def313…467e2`), `anchors.json` (24 anclas, sha256 `f750a720…9c389`) y
  `summary.json` (hashes, recuentos, reparaciones, límites). El binario no se
  copia al repo.
- **Medido (CONFIRMADO):** 1 448 inicios por `call` directa + 1 por entrada PE
  + 1 por primer byte de `.text` + 92 stubs = **1 542 inicios confirmados**;
  **132** stubs `jmp [IAT]`; **5 097** aristas (5 095 `call` + 2 `tail`); 0
  llamadas directas sin resolver; 24 anclas documentales (13 en inicio exacto,
  11 dentro, 0 fuera). Los **1 113** candidatos por prólogo son **HYPOTHESIS** y
  se publican aparte.
- **Corrección documental (`docs/BYTEMATCH.md`):** la afirmación «cada entrada
  listada es llamada de verdad, el método no puede inventar una» era falsa.
  De las 1 647 entradas del informe, **199 no son inicios confirmados** (95 son
  límite de instrucción pero no inicio; **104 ni siquiera son límite de
  instrucción**) y **94 inicios confirmados no están en el informe**. También se
  corrigen los «122 funciones que llaman a una API, todas thunks» (medido: 218
  funciones referencian imports — 86 `func` + 132 `thunk`) y los «40 thunks»
  del informe (el binario tiene 132 stubs; 40 son destinos de `call` directa).
- **Defecto corregido antes de publicar:** los stubs `jmp dword ptr [IAT]` se
  absorbían en la función anterior y le atribuían sus imports. Caso medido:
  `0x0054038E` (función real de 54 B, `ret` en `0x005403C3`) aparecía con 354 B
  de extensión y **50 imports**; ahora tiene **54 B, 0 imports** y los stubs son
  filas `kind=thunk` desde `0x005403C4`. La comparación se midió ejecutando el
  mapa con y sin la pasada de stubs.
- **Validación cruzada:** la entrada PE `0x00541B20` llama a `0x00463278`, la
  dirección que la documentación identifica como `WinMain`; la arista sale del
  desensamblado, no de la documentación. Además, las 40 funciones de la unidad
  `game/imports` del informe coinciden una a una con los 40 stubs del mapa
  marcados `kind=thunk` con `basis=call`.
- **Pruebas:** `check` → ok (2 655 inicios, 5 097 aristas, 1 354 462 B de
  `.text`, 24 anclas, hashes coincidentes); `node --test` → **9/9** (4 casos
  sintéticos + 5 invariantes); dos ejecuciones completas → **hashes idénticos**
  de los cuatro artefactos.
- **Límites / resultados negativos:** los 1 113 prólogos no se promueven; los
  tamaños son cotas superiores; el 100 % de cobertura es del union de
  extensiones; no hay evidencia dinámica; no se usó Ghidra ni REA; el mapa no
  sustituye al splitter ni al `symbols.txt` y **el porcentaje de ByteMatch sigue
  en 0,00 %**.
- **Panel/SVG sin cambios:** no hay un hito nuevo de MAIN verificado; v3.6
  intacto. Ficheros modificados esta ronda: `tools/gexmap/*`,
  `analysis/EU/*`, `docs/FUNCTION_MAP.md`, `docs/BYTEMATCH.md`,
  `REVERSE_ENGINEERING.md`, `TESTING.md`, `PROJECT_STATE.md`, `CHANGELOG.md`,
  `ROADMAP.md`, `tools/README.md`, `.github/workflows/byte-match.yml`.

## 2026-10-25 — 0.0.0 — S-27 verificada: referencia externa `Hydroloxed/gexdecomp` (Gex 1996 para Windows)

- **Nueva referencia secundaria:** `RESEARCH.md` S-27 — decompilación
  *matching* de **Gex (1996) para Windows** (`Hydroloxed/gexdecomp`, `main` @
  `8ba80780`, 2026-09-26). Se mantiene separada de Gex64Decomp (S-11,
  N64/MIPS): otro juego, otro motor y otra plataforma de análisis. Sin
  licencia declarada: **no se copia código**.
- **Verificado en origen (2026-10-25):** README (Ghidra → `unassemblize` →
  decomp.me, MSVC 4.0), estado temprano (1178 funciones marcadas, 32 con
  scratch, 28 al 100 %, 1136 `UNIMPLEMENTED`) y las cuatro funciones de
  temporización de `src/game/winmain.c` (`TIME_GetTicks` `0x00402fa0`,
  `RunTimer` `0x00404ab0`, `GameThread` `0x004050e0`, `WaitForNextFrame`
  `0x00405120`) **sin implementar**: no demuestran comportamiento. Los
  porcentajes son declarados por la fuente, no re-verificados aquí.
- **Límites:** direcciones y firmas de Gex 1996, **no trasladables** a
  `GEX3D.EXE` (Enter the Gecko 1998), que sigue siendo la fuente de verdad.
  Sin binarios, sin ejecución y sin cambios de código.
- **Desambiguación `S-26`:** nota en `RESEARCH.md` §0 — dos secciones
  históricas comparten identificador (A: E-1; B: Línea A); no se renombran
  para no romper las citas existentes y el siguiente ID libre queda fijado en
  `S-28`.
- **Panel/SVG sin cambios:** una referencia documental no es un hito
  verificado del panel (regla §6); v3.6 intacto. Ficheros modificados esta
  ronda: `RESEARCH.md`, `CHANGELOG.md`, `PROJECT_STATE.md`.

## 2026-11-05 — 0.0.0 — U-1f: relación índices-recursos y corrección de U-1a…U-1e

- **Análisis de U-1f:** completado el estudio estático de la relación entre los
  argumentos que construyen vértices y los recursos del juego. Resultado
  principal: **no hay relación entre las rutas 2D y la geometría 3D**; cada una
  tiene su propio modelo de datos. Documento:
  [`U1F_RESULTADOS.md`](docs/reports/u1/U1F_RESULTADOS.md).
- **`0x00432BBD` = glifo de texto 2D (no geometría 3D):** el primer argumento es
  un **índice de glifo**; se descompone en `col = glyph & 0xF` y
  `fila = glyph >> 4` y se convierte en coordenadas de textura sobre una rejilla
  de 16×16 celdas de 16×16 texeles con borde de 1 texel. Quad de 8×8 px,
  cuatro vértices con **stride 0x3C**, `1.0f` en `+0x20` (campo no verificado
  contra los headers de Glide), u/v en `+0x24`/`+0x28`, recurso único
  `grTexSource(0, [0x0057B5EC], 3, &0x0065BFA0)` (`FONT.3DF`).
- **`0x00432DD1` = rectángulo 2D sólido:** `x = arg1 & 0xFF`,
  `y = (arg1 >> 8) + 3`, `w = (arg2 & 0xFF) << 4`, `h = (arg2 >> 8) * 12`;
  el tercer argumento se ignora y **no se llama a `grTexSource`**. Único
  llamador `0x00434F18`.
- **Lista de visualización 2D:** base `0x0065BFC0`, registros de 6 B
  `{word, word, byte estilo, byte glifo}`, contador `0x0065CBE0` (máx. `0x1FF`),
  emisor `0x00432852`. Consumidores: `0x00434F18` y `0x00434FE9`; un rectángulo
  (`estilo == 0x40`) consume **dos ranuras**.
- **Carga de `FONT.3DF`:** `0x004329EF` (`strcpy`/`strcat` de `"\font.3df"` +
  `gu3dfGetInfo`/`gu3dfLoad` + `grTexTextureMemRequired` +
  `grTexDownloadMipMap`), único llamador `0x00463705`.
- **Geometría 3D real en `0x0046558A` (17 068 B):** lee un **flujo de
  comandos** (opcode en `byte[+0xB]`, extensión `0xE1`), un campo de **14 bits
  (`& 0x3FFF`)** indexa la **tabla de texturas `0x006488F4`**, y los vértices
  van *inline* en el flujo (no hay vertex/index buffer). Usa 9 `grDrawTriangle`,
  6 `grDrawLine`, 4 `grTexDownloadTable`, 2 `grChromakeyMode` y 1
  `grDrawPlanarPolygonVertexList` (`0x466B34`, 4 vértices).
- **Recursos de nivel:** `0x00461C32` construye `0x006488F4` desde el **`.VFX`**
  (`grTexDownloadMipMap`); `0x00461E0B` carga el **`.DFX`** con el lector
  `0x00461B90` (`fopen "rb"`) y lo relocaliza con `0x004735C0`; orquestador
  `0x0043B11D(dfx, vfx, nivel)`.
- **Correcciones retiradas de U-1a…U-1e:** «stride de 12 bytes» (el
  `imul …,0xC` de `0x00432E1B` es altura en píxeles), «cálculo de w» (se escribe
  una constante `1.0f` en `+0x20`; el `+8` es tamaño de quad), «`0x00432DD1` = ruta 3D» y «ambas generan
  geometría del mundo». Hipótesis H1 y H6 **retiradas**. Se anotan con nota de
  corrección en cabecera en `U1E_RESULTADOS.md` (historial conservado) y se
  reescribe `docs/U1_GEOMETRY_RECOVERY_PLAN.md`.
- **Resultados negativos:** ninguna referencia a `.DFX`/`.VFX`, `0x6488F4` ni
  buffers de vértices en las rutas 2D; ningún camino de datos 2D → 3D; los
  conjuntos de llamadores son disjuntos.
- **Alcance y límites:** análisis **estático read-only** con `llvm-objdump` y
  `tools/gexmap/pe.mjs`; REA no viable (`rea doctor` → `healthy: false`, sin
  Hopper/Ghidra). Sin ejecución, sin ventanas, sin instalación, sin modificar
  `GEX3D.EXE` ni `C:\GEX_REZ`. Quedan abiertos: `0x004338D7`,
  `[0x0057B600]`, layout del vértice de rectángulo 2D, layout de
  `grDrawPlanarPolygonVertexList`, significado de `registro[+0x0C]` y formato
  de cabecera `.DFX`/`.VFX`.
- **Panel/SVG sin cambios:** investigación estática en `dev/gex`, sin evolución
  de MAIN ni hito verificado; `PROJECT_STATUS.svg` (v3.6) intacto. Ficheros
  modificados esta ronda: `U1F_RESULTADOS.md` (nuevo), `U1E_RESULTADOS.md`,
  `docs/U1_GEOMETRY_RECOVERY_PLAN.md`, `docs/SUBSYSTEM_SEGMENTS.md`,
  `docs/RENDERER_ARCHITECTURE_RESEARCH.md`, `ROADMAP.md`, `PROJECT_STATE.md`,
  `CHANGELOG.md`. No se avanza a U-1g.

## 2026-11-04 — 0.0.0 — U-1e: relación geometría-índices

- **Análisis de U-1e (relación geometría-índices):** Se ha completado el análisis de la relación entre vértices e índices.
  - **Relación vértices-índices:** Los vértices se generan directamente a partir de los argumentos, sin secuencia de índices intermediaria.
  - **Tipo de datos de los argumentos:** Hay evidencia mixta que apunta a diferentes interpretaciones - la multiplicación por stride sugiere índices u offsets, mientras que el procesamiento a flotante sugiere coordenadas.
  - **Relación datos de entrada-vértices finales:** Los vértices finales se generan directamente a partir de los argumentos, sin evidencia de dependencia de datos externos durante la construcción.
  - **Comparación de rutas 2D y 3D:** Las rutas comparten la misma estructura básica, con diferencias en el procesamiento de los argumentos.
  - **Hipótesis confirmadas:** H1 y H6 han sido verificadas mediante evidencia directa del código.
  - **Cuestiones pendientes:** Queda por resolver U-1f.
- **Documentación actualizada:** Se ha creado `docs/U1_GEOMETRY_RECOVERY_PLAN.md` y se ha actualizado `ROADMAP.md`.
- **Sin cambios de código.** No se toca el renderer R-5, no se ejecuta el juego, no se instala nada y no se hace commit ni push. `PROJECT_STATUS.svg` no cambia (MAIN sin evolución).

## 2026-11-04 — 0.0.0 — R-4: estabilidad y diagnóstico Direct3D 11/DXGI

- **Implementación de R-4 (estabilidad y diagnóstico Direct3D 11/DXGI):** Funcionalidades específicas implementadas y probadas.
  - **Debug Layer:** IMPLEMENTADO Y PROBADO con fallback real cuando el SDK no está disponible.
  - **VSync:** IMPLEMENTADO Y PROBADO con conexión entre vsync_retraces y SyncInterval.
  - **Medición temporal:** IMPLEMENTADO Y PROBADO con cálculo de frame_time_us usando reloj monotónico.
  - **Tearing:** NO IMPLEMENTADO, solo investigado teóricamente.
  - **Diagnóstico de dispositivo:** PARCIALMENTE IMPLEMENTADO (solo detección, no recuperación).
  - **Pruebas:** Tests unitarios específicos para cada funcionalidad implementada.
  - **Documentación:** Implementación detallada en `port/src/render/d3d11_device.c` y `port/src/render/d3d11_renderer.c`.

## 2026-11-04 — 0.0.0 — R-5: renderer básico D3D11

- **Implementación de R-5 (renderer básico D3D11):** Pipeline de renderizado básico implementado.
  - **Estado:** Implementación completada del renderer básico (R-3), 104 checks, 0 fallos.
  - **Componentes implementados:** Present, clear del backbuffer, render target view.
  - **Pruebas:** Verificación en modo WARP (104 checks, 0 fallos). Las pruebas que crean HWND solo se compilaron, no se ejecutaron.
  - **Cobertura:** Renderer básico independiente de geometría sintética.
  - **Nota:** Geometría sintética específica con shaders y buffer de vértices aún no implementada.

## 2026-10-21 — 0.0.0 — ByteMatch: informe base verificado + corrección de la configuración inventada

- **Nuevo:** `tools/bytematch-report.mjs` — genera `report/EU/report.json` (esquema de
  informe objdiff v2) leyendo el `GEX3D.EXE` original y verificando tamaño, MD5 y SHA-256.
  Registra lo demostrable: `total_code` = **1 354 413 B** (suma de las 1 647 funciones
  identificadas), `total_data` = **196 096 B** de `.rdata`+`.data`+`.idata` en el fichero,
  `total_functions` = **1 647** puntos de entrada con llamada directa (`E8 rel32`) dentro de
  `.text` (cota inferior medida; el .EXE está stripped y no hay PDB) y 0 bytes emparejados.
  `--check` valida el fichero comprometido sin el binario (lo que corre el CI).
- **Nuevo:** el informe se divide en **2 unidades** medidas sobre el binario:
  `game/code` (1 607 funciones, 1 354 117 B) y `game/imports` (40 *thunks* `jmp [IAT]`
  nombrados con su importación real: `_grBufferSwap@4`, `_gu3dfLoad@8`, `RtlUnwind`…).
- **Nuevo:** `docs/BYTEMATCH.md` — cómo lee ByteMatch, cómo se construye su mapa de
  unidades, por qué el informe marca 0,00 % (verdadero), el método de recuento de funciones,
  por qué el binario **no** se puede trocear en subsistemas automáticamente (grafo de
  llamadas en un solo bloque, sin separadores de `.obj` recuperables) y qué falta para un
  informe real de objdiff.
- **Nuevo:** badge de progreso de ByteMatch en `README.md`.
- **Corregido:** `.github/workflows/byte-match.yml` — se elimina la descarga del binario
  `objdiff` y la invocación inválida `report generate --config --units --version`
  (objdiff 3.8.3 usa `[-p] [-o] [-f] [-c]`); ese era el motivo de las ~20 ejecuciones
  fallidas. Ahora valida el informe y lo sube como artefacto `EU_report`.
- **Eliminado:** `objdiff.yml`, `config/target.toml`, `config/match-units.toml` y
  `config/README.md` — esquema TOML inexistente en objdiff, punto de entrada erróneo
  (`0x00463278` frente al real `0x00541B20`), sección `.reloc` inexistente, reubicaciones
  y unidad `0x0043E1BA` nunca verificadas, y `pip install objdiff-cli` (no publicado).
- **Corregido:** `TESTING.md` §E-2.3 y `CHANGELOG` — los CSV del A/B **no** están en
  Drive `REZengineered/analysis/`; solo en el PC del mantenedor, con su sha-256. La copia
  a Drive sigue pendiente.
- **Corregido:** contabilidad de `total_code`/`total_data` — se usaba el tamaño **virtual**
  de las secciones. En `.data` eso son 1 120 528 B, de los que solo **189 952 B** están en el
  fichero: los ~930 KB restantes son memoria sin inicializar (buffer de runtime) que nunca
  existió en disco. Ahora se cuentan los bytes presentes en el fichero (`raw`), con lo que
  el reparto del .EXE queda en 87 % código / 12,6 % datos / 0,4 % resto.
- **Medido (2026-10-21):** estructura interna del binario, registrada en `docs/BYTEMATCH.md`:
  132 importaciones de 7 DLL; 1 643 de 1 647 funciones conectadas entre sí (un solo bloque);
  los 122 únicos puntos de contacto con el sistema son *thunks* de importación (el juego no
  tiene capa de envoltura propia); los huecos de relleno entre funciones (8–15 B) no
  permiten recuperar los `.obj` originales. Por tanto el troceado en subsistemas es trabajo
  de RE, no una medida, y el mapa de unidades real llegará con las unidades reimplementadas.
- Verificado con el parser real de ByteMatch (`src/report/parse.ts`): el informe parsea,
  se codifica a protobuf y vuelve idéntico. `matched_functions_percent` se fuerza a 0 para
  no heredar la convención de objdiff «total 0 = 100 %».
- Sin ejecutar Gex; sin modificar binarios; `docs/PROJECT_STATUS.svg` intacto.

## 2026-10-22 — 0.0.0 — VC6 toolchain: packaging script + CI workflow + docs

- **Nuevo:** `tools/package-msvc6.ps1` — empaqueta VC++ 6.0 SP6 + Platform SDK Feb 1998
  como `msvc6-toolchain.zip` (binarios `cl.exe`/`link.exe`/`lib.exe`, headers, libs)
  listo para subir como release asset `msvc6-toolchain`.
- **Nuevo:** `.github/workflows/msvc6-build.yml` — CI que descarga el asset, setea
  `PATH`/`INCLUDE`/`LIB`, compila test `.obj` con flags matching (`/Od /Ob0 /Oi- /Oy- /Gd /MT /Gy /Z7`)
  y prueba objdiff smoke test en Linux.
- **Nuevo:** `docs/MSVC6_TOOLCHAIN.md` — guía completa: requisitos, ejecución del script,
  publicación en `gh release create msvc6-toolchain`, uso en CI, y checklist para el
  matching real (splitter → symbols.txt → C → objdiff → bytematch).
- Este toolchain es el **bloqueante raíz** para objdiff matching: el binario original usa
  linker 5.00 (MSVC 5.0/6.0); sin toolchain idéntico, objdiff no puede producir `.obj`
  comparables byte a byte.
- Eliminado workflow diagnóstico `modern-msvc-test.yml` (cumplió su propósito).

## 2026-10-21 — 0.0.0 — Análisis motor timing/game loop con Ghidra (REA+WSL) + WSL/Linux flow

- **Nuevo:** `docs/TIMING_GAME_LOOP_ANALYSIS.md` — consolidación de todos los
  hallazgos RE sobre el motor de timing/game loop (exe EU original):
  flujo temporal reconstruido, tabla de direcciones clave (`0x43B36D`,
  `0x43E5DD`, `0x43E1BA`, `0x43EA51`, `0x43F80D`, `0x43DC3A`, `0x46324D`),
  análisis completo de `0x43E1BA` (update por frame: 25 callees, 1 caller),
  sello temporal `elapsed/16.666` verificado, PDB `gex3d.pdb`, anomalía
  34 ms vs 42–44 FPS (ABIERTA), hipótesis abiertas y gaps pendientes.
  **Primer análisis profundo con Ghidra sobre binario Gex.**
- **Actualizado:** `docs/REA_WINDOWS_ENABLEMENT.md` §7 — flujo WSL/Linux/macOS
  con Ghidra (recomendado); `tools/setup-re-env.ps1` hash SHA-256 real;
  `tools/README.md` nota sobre restricción x86 en Windows.
- Sin ejecutar Gex; sin modificar binarios; `docs/PROJECT_STATUS.svg` intacto.

## 2026-10-21 — 0.0.0 — E-2.3 A/B test ejecutado + Análisis motor timing/game loop con Ghidra (REA+WSL) + WSL/Linux flow

- **E-2.3 A/B test EJECUTADO (2026-10-21, PC mantenedor):** Original EU vs F-03 EU con glide-shim (QPC 10MHz). nGlide 2.10, VSync OFF. **Resultados:** Original EU = 21.2 FPS promedio (p50=40ms, alta varianza); F-03 EU = 43.2 FPS (p50=13ms, frame pacing consistente). **Conclusión:** F-03 ~2× más rápido, frame pacing 2x más consistente. Original EU ~21 FPS real (no 25), F-03 ~43 FPS (confirmado 42–44). Anomalía 34ms vs 42-44 FPS: límite 34ms en F-03 no es cuello de botella. Artefactos: `glide-shim_original.csv` (sha256 `f15b9b14…4a3f8`), `glide-shim_F03.csv` (sha256 `45f2e612…87845`) — **solo en el PC del mantenedor**; la copia en Drive `REZengineered/analysis/` sigue pendiente (no verificada).
- **Nuevo:** `docs/TIMING_GAME_LOOP_ANALYSIS.md` — consolidación completa hallazgos RE timing/game loop (exe EU): flujo temporal, direcciones clave, análisis `0x43E1BA` (25 callees, 1 caller), sello temporal, PDB `gex3d.pdb`, anomalía 34ms, hipótesis, gaps.
- **Actualizado:** `docs/REA_WINDOWS_ENABLEMENT.md` §7 — flujo WSL/Linux/macOS con Ghidra (recomendado); `tools/setup-re-env.ps1` hash SHA-256 real; `tools/README.md` nota restricción x86.
- Sin ejecutar Gex (salvo test A/B); sin modificar binarios; `docs/PROJECT_STATUS.svg` intacto.

## 2026-10-21 — 0.0.0 — WSL/Linux/macOS con Ghidra (alternativa recomendada) + hash real — nueva §7 con flujo completo
  para WSL/Linux/macOS con Ghidra 12.1.4 (activación WSL, JDK 21, descarga +
  verificación SHA-256 `ddac49f…`, instalación REA, variables de sesión,
  verificación y trabajo acotado). Esta es la **vía recomendada** para analizar
  `GEX3D.EXE` (PE32 x86), ya que las releases publicadas de REA en Windows
  solo admiten x86-64.
- **Actualizado:** `tools/setup-re-env.ps1` — hash SHA-256 real de Ghidra 12.1.4
  completado (antes era placeholder). `tools/README.md` actualizado con nota
  sobre restricción x86 en Windows.
- Sin ejecutar ni instalar nada; sin modificar `main` ni `PROJECT_STATUS.svg`.

## 2026-10-21 — 0.0.0 — Comparativa F-02 (2013 NTSC-D3D) vs original EU (documental, sin ejecutar)

- **Nuevo:** `docs/F02_VS_ORIGINAL.md` — consolidación de toda la evidencia
  documental sobre F-02 (exe 2013 NTSC-D3D, S-14): identidad, relación con
  otros fixes, inventario S-14, diferencias conocidas con EU (renderer, región,
  CD-check, música), aplicabilidad a EU (hipótesis: no aplicable), gaps
  pendientes. Sin ejecutar nada ni modificar binarios.
- Referencias cruzadas añadidas en `PATCH_ANALYSIS.md` (F-02), `KNOWN_ISSUES.md`
  (I-01, I-03, I-11) y `REVERSE_ENGINEERING.md` (§3).

## 2026-10-21 — 0.0.0 — Comparativa F-03 vs original EU (documental, sin ejecutar)

- **Nuevo:** `docs/F03_VS_ORIGINAL.md` — consolidación de toda la evidencia
  estática y observacional sobre F-03 (build 1998-06-29, no parche quirúrgico)
  vs el original EU: identidad de binarios, diff estático (82.9% bytes ≠),
  comportamiento observado (42–44 FPS vs ~25), análisis de timing (direcciones
  documentadas), mecanismo inferido, anomalía 34 ms vs 42–44 FPS (ABIERTA),
  hipótesis abiertas y gaps pendientes. Sin ejecutar nada ni modificar binarios.
- Referencias cruzadas añadidas en `KNOWN_ISSUES.md` (I-01), `PATCH_ANALYSIS.md`
  (F-03) y `REVERSE_ENGINEERING.md` (§3).

## 2026-10-16 — 0.0.0 — REA: diagnóstico de habilitación en Windows (documentado, sin ejecutar)

- **Nuevo:** `docs/REA_WINDOWS_ENABLEMENT.md` — REA como capa de
  orquestación/evidencia que necesita proveedor externo (Hopper/Ghidra/IDA);
  adoptada en el proyecto pero **sin demostración sobre ningún binario de
  GEX**; estado verificado del host Windows; `tools/setup-re-env.sh` pendiente
  y Linux-only; binarios GEX identificados (`GEX3D.EXE` = PE32 x86); límites
  reales del carril Windows (Ghidra **P0 experimental, solo lectura**, NTFS
  local) y aviso de versión (**x86 32-bit** solo en `main`; las releases
  publicadas, incl. 6.7.0, admiten solo x86-64):
  oportunidad de usar Ghidra+REA para el xrefs/call-graph del path temporal
  documentado (`0x43E1BA`/`0x43E5DD`/`0x43EA51`); y plan de habilitación
  (dependencias, descargas, integridad, ubicaciones, reversión) **pendiente de
  autorización**.
- **Revisión posterior (2026-10-16, auditoría del contenido publicado):**
  corregidas referencias cruzadas frágiles (se eliminaron números de línea del
  `CHANGELOG.md` que nuestra propia inserción desplazaba) y retirada la
  dirección `0x43EB76` (no documentada en el repo; provenía del análisis F-03 de
  la sesión) en favor de las direcciones ya documentadas del exe EU; añadidos
  los límites reales del proveedor Windows P0 y el aviso de versión x86.
- **Sin cambios de fase ni de ejecutable:** no se descargó, instaló, ejecutó ni
  modificó nada del juego; `docs/PROJECT_STATUS.svg` intacto (sin avance real).
- Actualizados por coherencia: `docs/TOOLKIT.md` §3/§5, `RESEARCH.md` §S-18,
  `PROJECT_STATE.md`, `REVERSE_ENGINEERING.md` §4.

## 2026-10-11 — 0.0.0 — Investigación documental: referencia externa `soul-re` (motor «Gex 2» en Soul Reaver PS1)

- **Nuevo informe:** `docs/research/SOUL_RE_ENGINE_REFERENCE.md` — análisis
  estático de `fmil95/soul-re` (MIT; commit
  `59d1ee87749da95b6ced413a9f60b30a6fb91d45`, verificado como el que mide el
  85,05 % publicado en decomp.dev; ejecutable principal 90,04 %; Code
  751,84 kB / Data 156,62 kB; 232 funciones aún en `INCLUDE_ASM`, mayoría en
  overlays).
- **Hallazgos clave (como REFERENCIA, no como hecho sobre Gex PC):** modelo de
  tiempo del motor (`timeMult` en punto fijo 4.12 con 4096 = frame de 33 ms,
  `frameRateLock` 30/20 fps, modo 24 fps, acumulador de frames lógicos) sobre
  `GAMELOOP_DoTimeProcess`; integración física `PhysicsMove` escalada por
  `timeMult`; orden de actualización por frame documentado en `GAMELOOP_Process`;
  modelo de objetos `Instance` con mensajería/consultas y desactivación por
  distancia en 1/8 por frame; streaming (cola de 40 entradas + `MEMPACK` con
  compactación) y overlays con tabla de reubicación + tabla de funciones
  versionada (`cinemax`); cámara por modos con amortiguación crítica; animación
  G2 con controladores procedurales y descompresión ADPCM de canales.
- **Límites explícitos:** sin ejecutar Soul Reaver ni Gex; sin modificar
  ejecutable/DLL/shim/Registro/instalación; ninguna afirmación se ha verificado
  contra `GEX3D.EXE` (la etiqueta «Gex 2 engine + game code» es del repositorio
  externo); hipótesis sobre los 25 FPS de Gex PC marcadas como tales, con método
  de verificación pendiente.
- **Panel/SVG sin cambios:** investigación documental no es un hito verificado
  del panel (regla §6); porcentajes intactos. Ficheros modificados esta ronda:
  el informe nuevo + `CHANGELOG.md` + `PROJECT_STATE.md`.

## 2026-10-11 — 0.0.0 — Smoke test in-game H4a OK (arranque real a menú, PC); panel v3.6 (solo estado verificado)

- **Smoke in-game H4a (PC mantenedor, Windows 11, reportado
  2026-10-11): OK.** Copia aislada `C:\GEX_REZ\SMOKE_H4A` con el
  ejecutable EU original (SHA-256 `d0932549…` = fila `GEX3D.EXE` de
  `docs/ORIGINAL_ARTIFACT_INVENTORY.md`, md5 `692b1282…`), shim H4a
  como `glide2x.dll` (SHA-256 `d0ea3151…`, el binario del run V-1
  H4a) y `glide2x_gex_real.dll` = DLL real V-0 (SHA-256
  `7cbd0958…299aab`); CD `D:` montado. El juego llegó al menú
  principal; proceso con código de salida 0 (cierre del usuario con
  Alt+F4). `InstallDir` (vista de 32 bits) apuntado temporalmente a
  la copia y RESTAURADO/verificado después como `C:\GEX_REZ\GEX2`.
- Primer intento: falló por CD no montado (entorno; NO fallo del
  shim). Log local del 2º intento
  (`preflight\smoke-h4a-launch-2.txt`) NO archivado en Drive: subir
  manualmente a `REZengineered/Reports/H4a/` si se quiere conservar
  allí. El modo del smoke (NOLOG/instrumentado) no consta.
- Alcance: ARRANQUE real — distinto de las estáticas V-0/V-1/V-1b
  (tablas de exports) y del arnés V-2 (carga en proceso contra una
  fake staged). NO demostrado aún: hooks durante partida, estabilidad
  prolongada, renderizado, compatibilidad plena ni tanda instrumentada
  (footer `# end` + `overflow=0`). Cautela permanente: no repetir
  cambios de Registro sin backup de la vista de 32 bits
  (`reg export … /reg:32`) y reversión documentada y verificada.
- Panel **v3.6**: SOLO dato de estado verificado → micro-línea
  «Shim OK V-0→V-2+P-W5 + smoke a menú» + fecha/ref (`3d342e8`).
  **Cifras sin cambios** (ningún hito/área cambia). Mismo diseño.
- Sync: TESTING (nueva sección Smoke in-game H4a), README shim
  (estado in-game + cautela Registro), PROJECT_STATE (blurb +
  Testing), PROJECT_STATUS/SVG (v3.6). Sin cambios de código ni
  binarios; el smoke se ejecutó en el PC del mantenedor, no desde
  Arena.

## 2026-10-11 — 0.0.0 — H4a: `exports_shim.txt` archivado en `Reports/H4a/` — archivo de evidencias V-1 completo

- El mantenedor subió el `exports_shim.txt` del run H4a a
  `REZengineered/Reports/H4a/` (creado 2026-10-11T02:40:13Z;
  mtime de origen `2026-10-10T23:26:16.281Z`, el segundo del run
  H4a): 36485 B, MD5 `0e3e7b06724be1add54e9f8b94d88c54`,
  SHA-256 recomputado en el sandbox
  `9b9170a6eb2817ea353c754c32ce0f15374b174f43dfd698406209ab746ca228`.
- V-1b intacto: `Reports/V1b/exports_shim.txt` sigue con 36483 B
  y SHA-256 `9a6f2bfe…53b6071` (idéntico al verificado la ronda
  anterior; MD5 de Drive == local en ambos).
- Los dos dumps difieren exactamente en 7 campos (14 líneas), y
  la tabla de 38 exports es idéntica: grafía inicial
  (`./glide2x.dll:` H4a vs `glide2x.dll:` V-1b), `Time/Date`
  (`Sun Oct 11 01:26:15` vs `Sat Oct 10 23:39:13` local),
  `ImageBase` (`6c040000` vs `6ca40000`; auto-image-base de ld =
  hash del dllname, única diferencia del comando: `./`),
  `CheckSum`, `Time/Date stamp` (`6acac997` = 23:26:15Z vs
  `6acab081` = 21:39:13Z) y
  las 2 direcciones derivadas (import/export). Confirma la
  identificación previa (predicción `./glide2x.dll:` + 01:26
  local) y descarta cualquier mezcla entre runs.
- Verificación cruzada de tiempos: stamp H4a 23:26:15Z = 1 s
  antes de `v1-h4a.log` (mtime 23:26:16.375Z) y del propio dump
  (23:26:16.281Z); stamp V-1b 21:39:13Z = 1 s antes de
  `v1b.log` (21:39:14Z).
- Sync: TESTING (V-1 H4a: archivo completo), README shim
  (reconciliación V-1b), PROJECT_STATE (pendiente → completo).
  PROJECT_STATUS sin cambios (no citaba el dump). **SVG/panel
  intactos** (documental). Sin cambios de código; sin mover ni
  alterar nada en Drive.

## 2026-10-11 — 0.0.0 — Evidencias V-1 H4a/V-1b/Matrix2/V-2 organizadas en `Reports/` (Drive): subcarpetas + hashes recomputados

- Organización (solo mover; sin duplicar ni borrar) en
  `REZengineered/Reports/`: `H4a/` (`v1-h4a.log`, `v2-h4a.log`),
  `V1b/` (`v1b.log`, `exports_real.txt`, `exports_shim.txt`),
  `Matrix2/` (`matrix2.log`), `V2/` (`v2_cleanupfix.log`); los 5
  artefactos P-W5 siguen en la raíz de `Reports/` (md5 intactos).
- Hashes recomputados 2026-10-11 en el sandbox sobre copias
  descargadas (MD5 de Drive == MD5 local en los 7 ⇒ descarga
  íntegra). SHA-256: `v1-h4a.log` `2fe53c6c…`, `v2-h4a.log`
  `da4319be…`, `v1b.log` `da8e375d…`, `exports_real.txt`
  `e44d0c76…`, `exports_shim.txt` `9a6f2bfe…`, `matrix2.log`
  `cc26ff90…`, y `v2_cleanupfix.log`
  `3ff4672a5602337fa02f03696df91469b31595dd923726e2e9aaafc4c3d824ea`
  (== SHA-256 documentado de V-2 ⇒ recomputado y coincidente).
- El único `exports_shim.txt` subido (había dos runs distintos,
  NUNCA mezclados) queda identificado como el de **V-1b** por dos
  señales independientes: su PE `Time/Date` `Sat Oct 10
  23:39:13 2026` (objdump imprime esa marca en hora local;
  calibrado con un PE sintético: 21:39:13Z ⇒ `23:39:13` en
  Madrid; `v1b.log` se escribió a 21:39:14Z) y la grafía de ruta
  sin `./` (V-1b) frente a `./` (`build-win32.sh`/H4a). El
  volcado de H4a NO está en Drive ⇒ pendiente de re-subida (se
  reconocería por `./glide2x.dll:` inicial y `Time/Date`
  ~`Sun Oct 11 01:26` local).
- Verificación cruzada: `p-w5-forwarder-probe.log` (no movido)
  recomputado
  `c630759a0782f5e174675202b65c0df42c66c63ee641eb7750139edec43e8b47`
  == SHA aportado por el mantenedor; `v1-h4a.log` lleva el
  SHA-256 del shim H4a `d0ea3151…`; `v1b.log` lleva el de V-1b
  `1f234c0a…ccb98217` (== TESTING).
- `matrix2.log` archivado cierra el pendiente H4b: build rc=1
  (ld no exporta los nombres decorados) ⇒ H4a es la forma buena.
- Sync: TESTING (V-1 H4a; MATRIZ-2/H4b), README shim (F-3;
  reconciliación V-1b), PROJECT_STATE (blurb + pendientes),
  PROJECT_STATUS (corrección puntual fila v3.5: SHA recomputado).
  **SVG/panel intactos** (organizar evidencias no es hito). Sin
  cambios de código: `gshim.c`/`.def`/arnés congelados.

## 2026-10-11 — 0.0.0 — P-W5: cierre documental — log SHA-256 + evidencias archivadas en Drive (`Reports/`)

- Evidencias P-W5 archivadas (subida manual del mantenedor) en
  `REZengineered/Reports/`; presencia, tamaños y contenido
  cotejados vía API de Drive desde el sandbox: log íntegro
  `p-w5-forwarder-probe.log` (2286 B; SHA-256 *aportado*
  `c630759a0782f5e174675202b65c0df42c66c63ee641eb7750139edec43e8b47`;
  contiene las 38 líneas `PASS:` + `PROBE SUMMARY: hooks=3/3
  forwarders=35/35 failed=0` + `PROBE: ALL PASS` +
  `PROBE_EXIT_CODE=0`), `forwarder_probe.c` (3719 B; mecanismo
  cotejado: solo resolución — ningún export invocado),
  `forwarder_probe.exe` (268240 B), `expected_iat.txt` (1019 B,
  idéntico por contenido al del repo) + informe P-W5.
- Alcance sin cambios: la prueba acredita resolución y propiedad
  de los 38 exports; **no** valida comportamiento en llamada ni
  arranque/funcionamiento de Gex. El SHA-256 del log es el
  aportado por el mantenedor (no recomputado desde el sandbox).
- Panel: sin cambio visible → SVG intacto (v3.5, métricas
  iguales); corrección puntual en la fila v3.5 de PROJECT_STATUS
  §5 («pendientes de archivar» → archivadas, log SHA-256);
  TESTING/README/PROJECT_STATE sincronizados.

## 2026-10-11 — 0.0.0 — P-W5 SUPERADO (resolución dinámica de exports, probe PC); registro en Reports + panel v3.5 (solo dato de estado)

- **P-W5 (resolución de los 38 exports con el cargador de Windows)
  SUPERADO en PC** (reportado 2026-10-11): `forwarder_probe.exe`
  en `/tmp/gex-pw5-e1-probe` → `PROBE SUMMARY: hooks=3/3
  forwarders=35/35 failed=0` + `PROBE: ALL PASS`, exit code 0.
  Los 3 hooks resuelven dentro del shim `glide2x.dll`; los 35
  forwarders dentro de `glide2x_gex_real.dll` (copia real
  renombrada). Sin llamadas a funciones exportadas y sin Gex.
- Alcance: cubre resolución + pertenencia de módulo. NO cubre
  conducta en llamada de los 35 (fuera del shim; la ejerce
  funcionalmente la fase in-game), in-game, rendimiento, ni el
  camino del IAT del exe (AC4 del plan; cobertura extra no
  exigida). Inferencias etiquetadas (no medidas): la copia real
  cargó bajo el nombre renombrado en ese entorno; los 35 no
  re-dirigen a un segundo salto en esa ruta (coincide con V-1b).
- Procedencia: resultado **aportado por el mantenedor**; binario,
  fuente y log del probe NO están en el repo (no auditados por
  Arena) → pendientes de archivar en `REZengineered/Reports/`.
  El commit exacto del árbol del probe no consta (rama en
  `551fae1`). Registro subido a Drive `REZengineered/Reports/`
  (informe con ficha tamaño/SHA-256/MD5; validación = reportado
  en PC; artefactos crudos pendientes).
- Panel **v3.5**: SOLO dato de estado verificado (micro-línea
  «Shim validado (V-0→V-2+P-W5, PC)») + fecha/ref. **Cifras
  intactas** (A1 32, A2 46, A3 0, A4 0, A5 33; global 20%; MAIN
  40%): P-W5 no completa ningún hito del panel.
- Producción intacta (`gshim.c`/`.def`/arnés); sin ejecutar Gex;
  DLL original intacta. Hitos abiertos sin cambios: procedimiento
  in-game, P-W1…P-W4, E-2, y los MAIN/A-x sin evidencia.
- Sync: TESTING (bloque P-W5 + alcance), README shim (estado
  V-0→V-2+P-W5, riesgos re-anclados), PROJECT_STATE (blurb +
  pendientes de archivo), PROJECT_STATUS/SVG (v3.5).

## 2026-10-11 — 0.0.0 — V-2 SUPERADO en PC (arnés 14/14 + SUITE ALL PASS); V-1b reconciliado; dashboard v3.4 sin cambios de cifras

- **V-2 SUPERADO** (PC mantenedor, reportado 2026-10-11, sobre
  `0c22556`): `W32HARNESS: 14 passed, 0 failed` + `W32HARNESS:
  ALL PASS` (W00–W11 reales, sin SKIP de entorno) + `SUITE: ALL
  PASS` + `V2_RC=0`; log `/tmp/v2_cleanupfix.log` SHA-256
  `3ff4672a5602337fa02f03696df91469b31595dd923726e2e9aaafc4c3d824ea`;
  `SKIP behaviour` en MINGW32 = esperado (etapa Linux-host); V-1
  PASS en la misma corrida. Cierra P-W6.
- Alcance: valida la DLL en el arnés (carga real en proceso,
  reenvío, resolución/fail-fast, orden, degradación, overflow,
  doble shutdown, DETACH/prebound) contra fake staged, sin Gex ni
  DLL real. Pendiente: in-game (smoke NOLOG + tanda real) y P-W5
  (35 forwarders vs DLL real). Efecto colateral: W01 PASS en PC ⇒
  `%llu`/`%lld` sin mangle en esa toolchain (F-1, contingencia).
- **V-1b RECONCILIADO: PASS 2026-10-10 se MANTIENE** (criterios
  documentados superados: arquitectura + presencia exacta +
  forwarders; registro recuperado coincide: rc=0, real 38/38).
  Falta de archivo concreta, sin reconstruir nada: `v1b.log`,
  `exports_shim.txt` y `exports_real.txt` nunca estuvieron en git
  (`.gitignore` excluye `*.log`) ni constan archivados → pendientes
  en `REZengineered/Reports/` (Drive), junto al log+SHA de V-1
  H4a y el resto de `matrix2.log`.
- **V-0 sin cambios:** identidad + SHA-256 `7cbd…9aab` (y MD5)
  documentados; DLL original no modificada ni ejecutada.
- **Dashboard v3.4** (PROJECT_STATUS.md + SVG): SOLO dato de
  estado verificado (instrumentación Glide validada V-0→V-2,
  2026-10-11) + fecha/ref `0c22556`; **cifras intactas** (A1 32,
  A2 46, A3 0, A4 0, A5 33; global 20%; MAIN 40%): ningún
  hito/área del panel cambió → sin cambios de pesos ni de estado
  de áreas.
- Producción intacta: `gshim.c`/`gshim.def`/`tests/win32/harness.c`
  y los 14 escenarios sin tocar.
- Sync: TESTING (bloque V-2 SUPERADO + alcance + P-W6 cerrado +
  notas F-1/F-2 con fecha), README shim (cadenas de re-run, estado
  V-0→V-2, riesgos abiertos re-anclados a la tanda in-game, nota
  de nombres in-game vs gate, reconciliación V-1b),
  PROJECT_STATE (V-2 superado + pendientes), MODERNIZATION_GOALS
  (M-13: MSVCRT + V-2), REVERSE_ENGINEERING (primer paso
  reversible: V-2 superado), PROJECT_STATUS/SVG (v3.4).

## 2026-10-11 — 0.0.0 — V-2: limpieza del scratch de fakelogic portable Linux ↔ MSYS2 (EBUSY); fix en árbol

- PC MSYS2 MINGW32 (reportado 2026-10-11, sobre `2a8e6da`):
  harness 14/14 `ALL PASS`; suite roja con `OSError: [Errno 16]
  Device or resource busy: '/tmp/tmpcit66x25'` al salir
  `tempfile.TemporaryDirectory` en FAKELOGIC (tras un hijo
  `_Exit(99)` y el exe recién escrito).
- Causa: `TemporaryDirectory` no reintenta los errores que no son
  `PermissionError` (`tempfile._rmtree` los re-lanza), se borraban
  directorios en mitad del flujo (uno por caso) y había lecturas sin
  `close` explícito; `ignore_errors=True` lo silenciaría (prohibido).
  Reproducido: el mismo EBUSY inyectado en `tempfile._rmtree` mata
  al código viejo con el traceback exacto del PC.
- Fix portable: ciclo de vida explícito (`mkdtemp` + `scratch_rmtree`
  con reintentos acotados), el dir cwd del hijo se vacía entre casos
  en vez de borrarse, `close` explícito, y scratch imborrable →
  FAIL ruidoso con la ruta (nunca ignorado).
- Pines: EBUSY de un disparo inyectado en la limpieza real de
  FAKELOGIC (pre-fix: muere con EBUSY; ahora pasa) y
  SCRATCHSELFTEST (transitorio reintentado / persistente devuelto /
  EACCES real reportado).
- Verificación: `SUITE: ALL PASS` (295 checks; win32logic 26),
  BEHAVIOUR 93/93, sin restos en /tmp. Matriz por plataforma en
  TESTING. Panel intacto (V-2 aún NO superado). Re-run PC pendiente.

## 2026-10-11 — 0.0.0 — V-2: harness PC 14/14; suite bloqueada por fakelogic (vehículo POSIX + `__stdcall` redefinido); fix en árbol

- PC MSYS2 MINGW32 (reportado 2026-10-11, sobre `85d72d2`):
  `W32HARNESS: 14 passed, 0 failed` / `ALL PASS`; `SUITE:
  FAILURES`, único fallo `fakelogic: real fakereal.c compiles`.
- CAUSA 1 (error duro, oculto por el truncado a 300 chars del
  diagnóstico): el vehículo de FAKELOGIC enlazaba
  `tests/behavior/harness_impl.c` (Linux-only: `<dlfcn.h>`,
  `dlsym(RTLD_NEXT)`, `-ldl`) → en MinGW `fatal error: 'dlfcn.h'
  file not found` y `-ldl` inexistente. Reproducido en target
  real `x86-windows-gnu`.
- CAUSA 2 (aviso ruidoso + ABI cdecl silenciosa): el stub
  redefinía `__stdcall`, que los compiladores Win32 predefinen
  (GCC `gcc/config/i386/cygming.h:135`; clang además
  `__declspec`) → `-Wmacro-redefined`.
- Fix: FAKELOGIC compila el `fakereal.c` REAL + mini-impl
  portable generado (`getenv`/`_Exit`, 25 líneas) sin `-ldl`;
  ambos stubs guardan las grafías Win32 con `#ifndef` (gana la
  definición del target); diagnóstico completo volcado al log
  en fallo.
- Pines nuevos (STUBTARGET): grafías guardadas en ambos stubs;
  cero diagnósticos de redefinición (predefines reales en el PC,
  emuladas en Linux); la definición del target sobrevive
  (`__stdcall` → atributo, no vacío). Negativos vs `85d72d2`:
  4 FAIL (`__stdcall` → EMPTY/cdecl).
- Verificación: suite Linux `SUITE: ALL PASS` (291 checks,
  BEHAVIOUR 93/93); vehículo nuevo compila+enlaza limpio en
  `x86-windows-gnu` real con `-Wall -Wextra -Werror`. Panel
  intacto (V-2 aún NO superado). Re-run PC pendiente.

## 2026-10-11 — 0.0.0 — V-2 re-run 11/14: W03 off-by-one + W05/W10 strict-99 (fix en árbol)

- PC MSYS2 MINGW32 (reportado 2026-10-11, sobre `002fd6a`):
  11/14. W03 `want 1 trip marker, got 0`; W05/W10 código 99
  (`finalize-before-forward violated`). Build, 38 exportaciones
  e integridad repo OK.
- W03: aserción off-by-one (38 vs prefijo de 37; único
  `strncmp` erróneo auditado mecánicamente). Fix: longitud
  vía `sizeof`. La shim sí emite el marcador (B2).
- W05/W10: finalize SÍ corre con IO bloqueada (notas loud);
  el STRICT exigía el artefacto imposible → 99. Fix: el fake
  acepta la nota de finalize como prueba de orden (solo
  finalize la escribe, solo antes del forward); el 99 sigue
  vivo sin finalize. Espejo en el fake Linux (B16a/b).
- Regresiones: TRIPSCAN (scan REAL, 1 trip), FAKELOGIC
  (`fakereal.c` REAL, 6 estados incl. 2×99), B16a/b. Cero
  cambios en `gshim.c`/`.def`. Panel intacto (V-2 aún no
  pasa). Re-run PC pendiente.

## 2026-10-11 — 0.0.0 — V-2 re-run 6/14: causa bind perezoso vs check temprano (fix en árbol)

- PC MSYS2 MINGW32 (reportado 2026-10-11, sobre `a827647`):
  W00/W01/W02/W03/W04/W05/W09/W10 FAIL con «fake: shim did
  not bind glide2x_gex_real»; W06×3/W07/W08/W11 PASS. Build,
  38 exportaciones e integridad repo OK (`V2_RC=1`).
- Causa raíz: `gshim.c` enlaza el backend SOLO en la primera
  llamada interceptada (`ensure_init`; DllMain ATTACH-only por
  diseño); `child_check_fake` corría tras `child_load`, antes
  de ninguna llamada → NULL por construcción. W11 pasa por
  preload; W06/W07/W08 no chequean. Staging exonerado.
- Fix: check movido tras `child_actions` (9 sitios, mismas
  aserciones STRICT, ninguna eliminada). Regresiones: B15
  conductual (`gshim.c` real: ATTACH no enlaza, 1.ª llamada
  sí, orden handle→path) + pin de orden en `test_harness`
  (9 checks presentes). `gshim.c`/`.def` intactos. Panel
  intacto (V-2 aún no pasa). Re-run PC pendiente.

## 2026-10-11 — 0.0.0 — V-1 H4a superado PC (38/38); V-2 bloqueada por 2 fallos harness (fix en árbol)

- PC mantenedor (reportado 2026-10-11, GCC i686 16.1.0): V-1 H4a
  PASS — build OK, 38/38 exactas, 0 extras. Artefactos (log
  completo, SHA DLL) pendientes de archivar.
- V-2 NO superada: los 14 escenarios fallan en `child_load`
  («shim module is not the staged copy»: `join_path` doblaba el
  separador tras la `\` final de `GetTempPathA` mientras
  `GetModuleFileNameA` devuelve la grafía normalizada) y
  `run-harness.sh` exigía `cmp` (ausente en ese MSYS2).
- Fix: `canon_path` (canonización absoluta estricta por fichero,
  nunca basename; ambas grafías en el diagnóstico) +
  `join_path` sin doble separador; `files_identical` (sha256
  stdlib, sin binarios) + compare shell para git. Regresiones:
  `test_harness` (join extraído verbatim + gcc) + 4 casos
  herméticos en `test_env`. `gshim.c`/`.def` congelados.
  Panel intacto (sin hito: V-2 aún no pasa).

## 2026-10-11 — 0.0.0 — F-3 RESUELTO por H4a: mismatch-alias + sin dllexport = 38 exactas

- Matriz-2 PC (GCC 16.1.0, sobre `e3bbe01`): H4a (`.def`
  `"_X@N"=X@N` + C sin dllexport) VERIFICA 38/38, 0 extras,
  `CHECK_EXPORTS: PASS`. H1/H2/H3 no superan (detalle pendiente).
- Causa refinada: dllexport-stdcall emite `X@N` + dedup por
  nombre (el viejo dedupaba por símbolo: V-1 2026-10-10). La
  nota «REFUTADA» previa queda corregida: la interacción sí —
  sospecha del mantenedor CONFIRMADA.
- Integrado (mínimo vs H4a, export-lines idénticas): `.def`
  mismatch ×2, C/fakes sin dllexport, variantes por cirugía
  `.def`, test_def/test_api prohíben dllexport + exigen H4a.
- V-1/V-2 NO superados (H4a validó la FORMA en /tmp, falta el
  árbol). Panel intacto (sin hito).

## 2026-10-11 — 0.0.0 — F-3 causa aislada: matriz A/B/D agota `.def`; fix H1 (dllexport autoridad)

- Matriz PC: A/B (alias con `_`) link FAIL, D (sin `_`) 38
  erróneas; ninguna grafía `.def` da 38 exactas. Modelo: lookup
  antepone `_`, verbatim en exportación, twins de mismatch,
  dedup dllexport∪.def. «dllexport causa twins» REFUTADA.
- Fix H1 PROPUESTO (pendiente PC): `.def` 35-forwarders +
  dllexport×3; fakes dllexport + variantes `-DFAKE_NO_*`;
  test_def/test_api invertidos; matriz H1/H2/H3/H4a/H4b decide
  (H4b adopta la propuesta usuario si da 38).
- Docs: TESTING (matriz+causa+H1) + README + PROJECT_STATE.
  V-1/V-2 NO superados; panel intacto (sin hito).

## 2026-10-11 — 0.0.0 — F-3: V-1 reintento BUILD PASS + verificación FAIL (38+3 twins); fix propuesto

- PC 2026-10-11 (MSYS2 MINGW32): alias `"dec"=interna-sin-_`
  enlaza pero MinGW-32 exporta TAMBIÉN los internos
  (`grBufferSwap@4` + 2 twins): `check_exports.py` rc=1. V-1
  2026-10-10 PASS intacto (hecho histórico, otro .def).
- Fix PROPUESTO (pendiente PC): alias exact-match `"dec"="dec"`
  en `gshim.def` + `fakereal_full.def`; objdump auto-detectado
  (triplete→plano→PATH, test_env hermético); regresiones
  (test_def exact-match, test_exports twins 38+3).
- Aislado verificado: harness/build-behavior solo temp; V-1
  directo escribe salidas documentadas gitignored (diseño).
  Docs: TESTING (F-3) + README + PROJECT_STATE. Panel intacto.

## 2026-10-10 — 0.0.0 — F-2 evaluado: benigno y justificado (sin cambios de código)

- Dictamen `-Wcast-function-type` (`gshim.c:312`, cast
  `GetProcAddress` → `void (__stdcall *)(int32_t)` para
  `_grBufferSwap@4`): lint determinista sobre patrón API;
  firma corroborada (SDK `1 4`, `.def`, V-1b 38/38 real).
  Primarias: fuentes repo + V-1b; secundaria: `FARPROC` web.
- Decisión: cast SIN cambios; supresión local solo si `-Werror`
  futuro lo exige. Límite: estático; dinámica en V-2/P-W5.
  F-2 evaluado, NO corregido (sin defecto).
- Sync: TESTING (V-1 + nota Diagnóstico incl. V-1b superada),
  shim-README, PROJECT_STATE. Panel intacto.

## 2026-10-10 — 0.0.0 — V-1b superado en PC (cruce vs DLL real 38/38)

- V-1b EJECUTADO en PC mantenedor (MSYS2 MINGW32, copia temporal
  aislada): PASS, exit 0. `build-win32.sh` con copia real
  verificada (sin instalar, sin Gex): ambas PE32/i386; cruce
  38/38 (0 adicionales), 3 interceptadas + 35 forwarders OK;
  shim temporal SHA-256 `1f234c0a…ccb98217` (NO en repo).
  Limitaciones: cruce estático; no prueba carga ni Gex.
- F-2, arnés W00–W11 y V-2 siguen PENDIENTES (sin evidencia nueva).
- Sync: TESTING, PROJECT_STATE, shim-README, tools-README, M-13,
  REVERSE. Panel intacto (V-1b no mueve indicadores).

## 2026-10-10 — 0.0.0 — Coherencia V-1: actualizar Diagnóstico TESTING (V-1 PASS / V-1b PENDING / F-2)

- TESTING «Diagnóstico suite en PC Windows»: la cláusula
  «V-1/V-1b pendientes de evidencia Win32 real» quedó obsoleta
  tras d8abd27; actualizada a V-1 superada PC (MSYS2 MINGW32,
  GCC 16.1.0, 38/38), V-1b PENDING (falta cruce vs DLL real) y
  F-2 pendiente de evaluación. Sin cambios de estado: nada nuevo
  pasa a superado. Entradas históricas intactas.

## 2026-10-10 — 0.0.0 — V-1 superado en PC (build Win32 + 38/38); V-1b pendiente; hallazgo F-2

- V-1 EJECUTADO en PC mantenedor (MSYS2 MINGW32, copia temporal
  aislada): PASS, exit 0. GCC 16.1.0, target `i686-w64-mingw32`;
  `V-1 BUILD: PASS`; DLL PE32/i386 temporal (SHA-256
  `c62868115001ebfb0d303ad5df6bc49a557e8adf342f0b19df89080c7dea6df4`,
  NO incorporada al repo); exports 38/38 exactas (0 adicionales),
  3 de código = interceptadas, 35 forwarders a `glide2x_gex_real`
  mismo nombre (`check_exports.py` modo shim-only).
- V-1b PENDIENTE (no ejecutado): falta cruce vs copia real
  verificada (argumento a `build-win32.sh`; 38 incl. interceptores;
  procedimiento seguro: copia temporal, sin instalar, sin Gex).
- Hallazgo F-2 (PENDIENTE de evaluación, sin corregir): warning
  de conversión entre tipos de función en `gshim.c:312` (cast de
  `GetProcAddress` a puntero-función `__stdcall`); código intacto.
- Sync: TESTING (V-1 PASS/V-1b PENDING), PROJECT_STATE, shim-README,
  tools-README, M-13, REVERSE. Panel intacto (sin ítems ligados a V-1).

## 2026-10-10 — 0.0.0 — Nota: rutas locales redactadas pre-publicación

- Las rutas absolutas del PC del mantenedor citadas en entradas
  anteriores y en KNOWN_ISSUES.md, TESTING.md y PATCH_ANALYSIS.md se
  sustituyen por `<DIR_PRINCIPAL>` (carpeta principal de instalación;
  ruta exacta omitida). Evidencia intacta: hashes, mensajes de error
  (`Cannot load font …\font3.dff`), valores de registro y
  reproducibilidad 3/3. Motivo: no divulgar la estructura local de la
  máquina. Corrección documentada aquí, no silenciosa.

## 2026-10-10 — 0.0.0 — Auditoría de sincronización y documentación (sin cambios funcionales)

- Alcance: inventario git/worktree + revisión cruzada de 18 documentos +
  re-ejecución de suites. Sin commit/push, sin Gex, sin instalaciones,
  sin tocar producción (`gshim.c`/`.def`/`build-win32.sh` intactos) ni
  reescribir historial previo.
- Re-ejecutado (sandbox Linux, evidencia propia): suite glide-shim verde —
  7 etapas ALL PASS, 199 PASS/0 FAIL, BEHAVIOUR 71/71, SKIP win32
  ruidoso; sumas por fichero 14+3+74+3+3+17+11 exactas; B1a–B14 sin B9
  (script=log=docs); `tools/m13-core` 120 checks/0 fallos (binario
  retirado con `make clean`); `expected_iat.txt` 38 nombres; arnés:
  14 escenarios, timeout 180 s, `%TEMP%\gshim_w32_<pid>`,
  `cmp`+`git status` presentes; árbol sin binarios (2 `.pyc` ignorados);
  enlaces internos OK; hashes V-0 idénticos en TESTING/RESEARCH/shim.
- Correcciones mínimas: README raíz (estructura `tools/`), BUILD.md
  (builds de herramientas), mención arnés W00–W11 preparado/pendiente-PC
  (PROJECT_STATE, tools-README, M-13, REVERSE), PATCH F-03 (BLOQUEADO
  matizado como histórico), shim-README (cabecera multi-etapa + etapa 9),
  comentario cabecera `run_tests.sh`.
- Clasificación reciente verificada, sin promociones: gshim v6 =
  implementado + validado estructural Linux + V-0 ejecutado PC (PASS);
  V-1/V-1b preparados sin ejecutar; arnés W00–W11 = implementado +
  validado estructural (22/22, warning-clean vs stub), NO compilado
  MinGW real, NO ejecutado Windows (P-W1…P-W6, F-1, A-1 abiertos);
  `env.sh`+`test_env` 11/11 verdes en Linux, re-ejecución PC pendiente.
- Panel PROJECT_STATUS.md + SVG v3.3 INTACTOS (cifras idénticas; la
  auditoría no es progreso verificable; A5.5/LICENSE §6 = revisión
  pre-publicación, no esta sincronización). Observaciones sin cambio:
  rutas locales pre-existentes (I-23/E-1.1, evidencia; revisar al
  publicar), `!tools/**` en `.gitignore` (cubierto por procedimiento).

## 2026-10-10 — 0.0.0 — Shim Glide: arnés nativo Win32 W00–W11 (sin Gex, sin DLL real)

- Nuevo `tests/win32/`: `harness.c` (padre+hijo, 14 escenarios en
  procesos/dirs temporales) + `fakereal.c` (doble de la real con
  conteos en vivo) + `.def` + `build-harness.sh`/`run-harness.sh`.
  Carga la DLL de producción por ruta absoluta contra la fake
  staged al lado: loader, GetProcAddress y DllMain reales, CERO
  cambios en `gshim.c` (sin hooks: la costura beside-shim ya
  existía; documentado por qué no hay inyección).
- Cubre init, reenvío×3 + args/retornos, NOLOG, escritura/footer,
  doble shutdown, resolución×3 + load-fail (111), overflow 262144,
  log/marcador bloqueados, prebound y DETACH no-op; orden
  finalize-antes-de-reenviar (STRICT). Aislamiento: solo copias
  temporales, DLL repo comparada tras correr, `git status` intacto.
- Suite: etapa 9 con SKIP ruidoso (construye con i686 en
  cualquier SO; conducta solo en Windows); `test_env` 8→11.
  Validado aquí: suite verde, SKIP, C warning-clean vs stub,
  parsers ensayados 22/22. PENDIENTE PC: compilación MinGW-32
  real + 14 escenarios + P-W1..P-W6 (ver TESTING). Hallazgo F-1
  (`%llu` vs MSVCRT) sin corregir: lo dictamina W01 en el PC.

## 2026-10-10 — 0.0.0 — Shim Glide: test_docs UTF-8 explícito (fallo cp1252 PC Windows)

- `test_docs.py` leía README.md/`gshim.c` con la codificación del
  locale y reventaba en el PC (cp1252 no decodifica el byte 0x81
  UTF-8 del README): lectura explícita `encoding='utf-8'` en ambas
  lecturas. `gshim.c`/`.def` decodifican en cp1252 sin reventar,
  por eso el resto pasaba; no se toca producción ni documentación
  de contenido.
- Regresión hermética `test_docs_encoding` 3/3 (contrato UTF-8
  estricto + precondición del bug + `test_docs` verde con la
  decodificación implícita desactivada; verificado que FALLA con
  el `test_docs.py` previo). Suite 14+3+74+3+3+17+8 y 71 verdes.
- Sync: conteos + nota TESTING. V-1/V-1b pendientes de evidencia
  Win32 real; V-2 no iniciado.

## 2026-10-10 — 0.0.0 — Shim Glide: suite portable (diagnóstico PC Windows) + env.sh

- Fallos en Git Bash del PC: alias de Store ocultaba a python y
  gcc-64 disparaba el `#error` de `gshim.c` (correcto: la guarda
  solo actúa bajo `_WIN32` no-x86). Dictamen: entorno + hueco de
  robustez de la suite, cero regresiones del shim.
- Ajuste: `tests/env.sh` (python `python3`/`python`/`py`
  verificado por ejecución; host gated a Linux + gcc nativo con
  SKIP ruidoso; c-syntax clasifica guard=SKIP, resto=FAIL) +
  `test_env` 8/8 hermético (más extremo a extremo simulando
  Store+py+mingw64: suite verde con SKIPs). `build-win32.sh`
  revisado sin defectos.
- Producción intacta; suites 14+3+74+3+17+8 y 71 verdes. V-1/V-1b
  pendientes de evidencia Win32 real; V-2 no iniciado.
- Sync: README (conteos + nota Windows), TESTING, PROJECT_STATE,
  MODERNIZATION M-13, tools/README. Panel intacto.

## 2026-10-10 — 0.0.0 — Shim Glide: V-0 superado + V-1/V-1b preparados (sin build aún)

- V-0 EJECUTADO en PC mantenedor (salida real): PASS — 1630208 B,
  SHA-256/MD5 exactos, PE32/i386, copia idéntica. Metadatos 3dfx
  2.61.00.0658 = marca esperada del payload nGlide 2.10 (9ª/S-22).
- V-1/V-1b preparados: `build-win32.sh` (toolchain i686 + línea
  fijada + sha256 + listados objdump con guardas + shim-only
  automático) y `check_exports.py` (veredicto automático sobre
  los binarios: real con las 38, modo shim-only, resumen FAIL
  coherente). Revisión D1–D4 aplicada. Auto-probados:
  `test_exports` 17/17; parser validado contra `objdump -p` real.
- Bloqueo honesto: sandbox Linux sin MinGW (`ld` sin PE) ⇒ build
  y veredicto reales pendientes del PC (MSYS2 MINGW32). Gex no
  ejecutado; V-2 no iniciado. Suites 14+3+74+3+17 y 71 verdes.
- Sync: README (V-0 OK + procedimientos), TESTING, PROJECT_STATE,
  MODERNIZATION M-13, REVERSE_ENGINEERING, tools/README. Panel intacto.

## 2026-10-10 — 0.0.0 — Shim Glide v6: setvbuf comprobado (cota 2 KB condicional + evidencia separada)

- Hallazgo: el retorno de `setvbuf` NO se comprobaba — si el CRT
  rechazaba el búfer de 2 KB, la v5 afirmaba igual la cota: falso.
- Solución: `open_log` comprueba `setvbuf(...) == 0`
  (`buf_pinned`); rechazo ⇒ reenvío intacto + datos completos +
  tanda LOUDLY marcada (`buf=default-UNPINNED` + `gshim_error.txt`)
  y descartada por el criterio error-file existente (nunca 111).
  Cabecera gana campo `buf=2048|default-UNPINNED` (crash-safe).
- B14: doble de `setvbuf` en el harness (forzado por env,
  passthrough `RTLD_NEXT` si no): 6 checks (reenvío, error,
  cabecera, 501 filas, sin fail-fast). `buf=2048` afirmado en
  B1a/B6. Suites verdes 14+3+74+3 y 71 conductual.
- Docs honestos: cota 2 KB = propiedad ESPERADA pendiente de
  confirmación en Windows (no promesa portable); evidencia
  separada — (a) OBSERVADO ≤2048 B en Linux/glibc (B13),
  (b) MSVCRT esperado por contrato C89, V-2 lo confirma (footer
  `max` + A/B). Tripwires `test_docs` ampliados (banean
  absolutos portables).
- Sync: README v6 (Impacto condicional + fila de fallo + riesgo
  MSVCRT), MODERNIZATION M-13, PROJECT_STATE, REVERSE_ENGINEERING,
  tools/README. Panel intacto (hitos, no conteos por auditoría).

## 2026-10-10 — 0.0.0 — Shim Glide v5: auditoría búfer CRT (fin del «cero syscalls»)

- Hallazgo: `fprintf` SÍ dispara escrituras implícitas al llenarse
  el búfer aunque no haya `fflush` (stdio estándar) — la v4 lo
  admitía como «residual» pero titulaba «cero syscalls»: falso y
  retirado de README + `gshim.c` (tripwire `test_docs`).
- Solución mínima: `setvbuf` 2 KB (C89 portable; MSVCRT y glibc
  lo respetan) ⇒ cada implícito ≤2 KB (~1–10 µs) con cadencia
  determinista (~1/100 filas) en ambos CRT; sin hilos ni
  bloqueos. Alternativas descartadas: búfer gigante (mata la
  forense de crash), sin búfer (syscall por fila), mmap/hilos
  (complejidad). Crash acotado a ~200 filas + cola de 64.
- `log_cost_us_max` SÍ captura los implícitos (ocurren dentro de
  la ventana medida) — documentadas 6 limitaciones (escalar, no
  transfiere entre máquinas, confla goteo+flush, sin finalize,
  sin NOLOG, page-cache/AV).
- Pruebas: B13 traza write() a nivel syscall (ptrace propio;
  LD_PRELOAD descartado: no ve escrituras intra-libc): máx
  exacto 2048 B con y sin finalize; 40 implícitos en tanda
  crash sin ningún `fflush` (prueba del punto 2). Suites verdes
  14+3+69+3 y 63 conductual. Sin Windows/Gex (V-x pendientes).
- Sync: README v5 (timing honesto + método), MODERNIZATION M-13,
  PROJECT_STATE, REVERSE_ENGINEERING, tools/README. Panel intacto.

## 2026-10-10 — 0.0.0 — Shim Glide v4: capacidad, I-O en path y marcador NOLOG

- Auditoría final pre-build (sin ejecutar Gex/compilar en Windows
  ni tocar instalaciones; dinámica NO declarada): (1) anillo a
  262144 stop-on-full (nunca reutiliza) + marcador `# overflow`
  + `fflush` una sola vez + nota error; `overflow=1` descarta la
  tanda siempre; análisis de capacidad (típico <5K, patológico
  <150K/60 s; footer `pending_calls` para re-dimensionar).
  (2) I/O en path: fuera el `fflush` cada 4096 (picos ~ms en el
  frame); goteo de 64 filas al búfer CRT sin syscalls por diseño;
  coste residual (~µs, 1/64 filas + flush CRT raros) medido por
  footer `max` + A/B NOLOG; crash acotado (~centenas de filas).
  Muestreo pending 1/1024→1/4096 (cambios siempre exactos).
  (3) Marcador NOLOG: fallos init/end audibles (error + tanda
  inválida para A/B); reenvío intacto.
- Nueva suite CONDUCTUAL (`tests/behavior`, 57 checks verdes):
  el `gshim.c` real compilado contra fakes Win32 (QPC/env/
  resolución programables): exactitud filas/footer/muestreo,
  tope + marcador, NOLOG, marcador roto, 111×4 + sin QPC,
  kill -9, doble shutdown, log bloqueado, DETACH no-op,
  fast-path. Estructurales 14+3+65 (10 pines v4 nuevos).
  Conductual ≠ validación Windows (V-0/V-1/V-1b/V-2 pendientes).
- Sync: README v4 (capacidad + timing + riesgos abiertos),
  MODERNIZATION M-13, PROJECT_STATE, REVERSE_ENGINEERING,
  tools/README. Panel intacto (auditoría ≠ hito).

## 2026-10-10 — 0.0.0 — Shim Glide v3: revisión final de riesgos pre-build

- Revisión punto por punto (sin ejecutar Gex ni tocar
  instalaciones/registro; validación dinámica NO declarada):
  (1) `DllMain` pasa a solo-ATTACH (DETACH no-op: cero I/O bajo
  loader-lock; riesgo deadlock evaluado); volcado final en hook
  `grGlideShutdown` (hilo del juego, idempotente) + incremental
  cada 4096. (2) `GSHIM_NOLOG=1` aislado: `gshim_log.csv` con un
  único punto de apertura (`open_log`, call-sites guardados);
  señal = `gshim_nolog.marker` (init+end, contadores A/B).
  (3) Política fail-fast documentada: sin QPC o símbolo
  irresoluble → `gshim_error.txt` + exit 111, nunca retornos
  ficticios; log no abrible → reenvío intacto + gap visible.
  (4) Fuera la inferencia por transitividad: hipótesis explícita
  + V-1b (volcado DIRECTO de exports de la DLL real renombrada).
- `.def`: 35 reenvíos + 3 código (Shutdown se une a Swap/Pending).
  Suite verde 14+3+55 + sintaxis; `test_init` cubre las 4
  propiedades (estructural, no conductual). Footer con `by=` +
  fila `X`; fallback `grSstWinClose` pendiente explícito de V-2
  (footer tras salida normal).
- Sync: README v2→v3 (política fallos + V-1b + formato),
  MODERNIZATION M-13, PROJECT_STATE, REVERSE_ENGINEERING,
  tools/README. Panel intacto (revisión ≠ hito).

## 2026-10-10 — 0.0.0 — Auditoría pre-ejecución del shim Glide (v2 + suite)

- Auditoría estática de `tools/glide-shim` (sin ejecutar Gex ni
  tocar instalaciones): 6 defectos encontrados y corregidos —
  D-01 exports de wrappers dependientes del auto-export (ahora
  `dllexport` + `.def` explícito), D-02 `LoadLibrary`/fopen en
  `DllMain` (ahora `DllMain` mínimo + init perezoso con guarda),
  D-03 `fflush` por swap (ahora anillo RAM 64K + volcado
  incremental), D-04 overflow `tick*1e6` (ahora ticks crudos +
  conversión offline), D-05 sin guarda de arquitectura (ahora
  `#error` si no-i386), D-06 carrera en init (Interlocked).
- Verificación nueva (más allá de IAT vs `.def`): exe PE32/i386
  re-confirmado, 38 imports Glide nombrados (0 ordinales, 0 sin
  decorar); aridades 38/38 contra SDK Glide 2.x
  (`sezero/glide`, `FX_CALL=__stdcall`; rama clásica en los 3
  prototipos duales). Sin MinGW/Wine/DLL real en sandbox
  (verificado ausente): build + dumpbin + dinámica quedan como
  validación V-1/V-2 en PC mantenedor (pins hash DLL Hito 1 en
  README). Compatibilidad plena NO confirmada.
- Nueva suite `./tests/run_tests.sh` (verde: 12+3+21 checks +
  `gcc -fsyntax-only`): `test_def` (38/38), `test_api`
  (4·nparams=@N), `test_init` (estructural, no conductual).
  README v2: construir + validar (V-0/V-1/V-2) + impacto timing
  (footer auto-coste + A/B `GSHIM_NOLOG`) + reversión.
- Sync: MODERNIZATION M-13, PROJECT_STATE, REVERSE_ENGINEERING,
  tools/README. Panel intacto (auditoría ≠ hito).

## 2026-10-10 — 0.0.0 — Pívot: I-23 identificada, R-audio confirmado, núcleo M-13 verificado, shim Glide (fuente)

- Autorización expresa (pívot 2026-10-10): modificar código,
  investigar dinámicamente (incl. origen I-23) y experimentos
  controlados; originales intactos + hashes + copias + restore
  points. Análisis sobre copia trabajo (md5 `692b1282…`, fuera
  del repo); nada redistribuido.
- I-23 causa IDENTIFICADA (estática): WinMain `0x463281–95` lee
  `InstallDir`/`CDDriveName` vía `0x442F41`
  (`HKLM\…\Gex2\1.00`, REG_SZ); `0x4329EF` compone
  `<InstallDir>\font.3df`, fallo → fatal `0x463011`. E-2 método
  REPARADO: E-2.3 (conmutación InstallDir por copia, `/reg:32`,
  restore point + criterios) LISTO PARA EJECUTAR en PC
  mantenedor; confirmación dinámica pendiente. Micro-item:
  `font.3df` vs `font3.dff` (1 dir listing).
- R-audio CONFIRMADO: fmt `0x55A708` (`<InstallDir>\audio\
  voiceuk\<n>.sag`, `0x53FF0D`) + `VOICEUK/` 400 `.SAG`;
  `0x53FCB7` decode completo (pump + scheduler 375 + array
  voces); tabla `0x5ACBE4` filas por voz (R2 WORD = canal voz,
  hipótesis fuerte) → audio wall-clock obligatorio, valida
  propuesta §4. `0x43F80D`: 3 llamadores efectivos
  (frame/init/cine) + `0x4D5763` muerto. IAT Glide: 38 imports
  con slots (`0x65F45C–0x65F4F0`).
- Nuevo `tools/m13-core` (núcleo §4 C11 + harness): 120 checks,
  0 fallos (gcc Linux 2026-10-10); NO integrado, M-13 PROPOSED.
- Nuevo `tools/glide-shim` (proxy instrumentación Fase A):
  fuente C + `.def` 36/36 verificado contra IAT; sin compilar
  ni ejecutar (sin MinGW/Wine en sandbox; requiere PC Windows).
- Sync: TESTING E-2/E-2.3, KNOWN I-23/I-01, MODERN FA-04/08/11 +
  M-13, REVERSE Etapa C + avance, ROADMAP método/E-2/Hito R,
  STATE Fase 1 + limitaciones, PATCH, RESEARCH, propuesta
  (§4 estado, §10 puerta). Panel intacto (ningún hito
  completado: E-2 listo ≠ ejecutado; causa I-23 ≠ fix).

## 2026-10-10 — 0.0.0 — M-13: revisión crítica Rev.1 de la propuesta (sin implementar)

- `docs/M13_DECOUPLE_PROPOSAL.md` Rev.1: 8 hallazgos aplicados —
  fronteras por-campo (`0x43DC3A`/`0x53FCB7`), fases A/B (FPS-1
  original inejecutable con throttle intacto), A no acelera
  (drenaje en el exe), tolerancias como placeholders + procedimiento
  k×σ_baseline (Hito R/MAIN-8), Q pared-absoluta aclarada, R-catchup
  como divergencia declarada, ORG-1 + C′ + REV-1/NREG-1/PASO-1
  corregidos, typo Original Mode. S-01…S-06 clasificados (P/N);
  nada refutado. Veredicto: MANTENER con REVISIÓN.
  M-13 PROPOSED; FA/M/hitos intactos; E-2 bloqueado; panel intacto.

## 2026-10-10 — 0.0.0 — M-13: propuesta de prototipo reversible sim/render (diseño)

- Nuevo `docs/M13_DECOUPLE_PROPOSAL.md` (diseño, NO implementación):
  arquitectura SIM/PRESENT + acumulador de paso fijo, pseudocódigo,
  puntos de intervención A/B/C (método lo decide Fase 3), riesgos
  R-* + supuestos S-*, criterios REV/SIM/FPS/PASO/NREG (umbrales
  propuestos), puerta de autorización (E-2 + Hito K + Fase 3).
  M-13 sigue PROPOSED; FA/M intactos; causa del límite de FPS no
  resuelta. Panel intacto (documentar no completa hitos MAIN).

## 2026-10-10 — 0.0.0 — Línea A+B: refs Glide/desacoplado + lectores `+0x10C` y 75 Hz

- Línea B (estático solo-lectura, exe EU md5 `692b1282…`, copia
  eliminada; nada ejecutado/modificado): lectores del cociente
  `+0x10C` LOCALIZADOS — R1 `0x53FED4` (snapshot→`ds:0x5ACBD4`,
  1W/1R) y R2 `0x451A0C` (delta→tabla `0x5ACBE5`→WORD; flags modo
  `ds:0x5ACBC4`∈{0,3} + `ds:0x5ACBC3`); alias `ds:0x551640`=
  `ds:0x551644`→`0x648900`; snapshot/restore contador `ds:0x65CD30`;
  `grSstWinOpen` juego=512x384@75 Hz pedidos (`0x46324D`), cine=
  640x480@60 Hz (`0x537EA6`); 25 FPS reforzado (sigue hipótesis:
  tasa real runtime sin confirmar); boceto desacoplado (diseño
  solo, sin implementar). Detalle: REVERSE_ENGINEERING Etapa C.
- Línea A (solo lectura; clones eliminados): catálogo S-26 —
  sezero/glide (impl `grBufferSwap`/`grBufferNumPending` minada),
  soul-re (Gex-2-engine: `GAMELOOP_DoTimeProcess` + `decoupleGame`,
  PSX/VBL), TRX (patrón paso-fijo+interpolación, ref. diseño),
  KAIN2-PC (débil: D3D, sin Glide, 2023). Detalle: RESEARCH S-26.
- FA-04 sigue PARCIAL (semántica tabla + dinámica E-2 pendientes).
  Panel intacto (sin hito).

## 2026-10-10 — 0.0.0 — Atribución estática `0x418FF8`: fn2 «tvend», ajena a M-13

- Puntero-dato único en `.data` `0x553378` (slot fn2 del registro
  «tvend» `@0x55336C`, tabla 60 registros `@0x5531C8`–`@0x553678`
  {idA, idB, fn1, fn2, fn3}: pantallas/entidades × mundos).
  Barrido byte-exacto: 0 refs estáticas a la tabla; 0 llamadores
  directos (108/110 fns; 2 markey solo intra-familia lvltv→markey,
  raíz huérfana). `0x418FF8` escribe `[obj+0x10C]=0x10`
  (`0x4190D5`): campos propios, NO el cociente/contador timing.
  Impacto M-13: ninguno. Falta cobertura dinámica (E-2/I-23).
  REVERSE_ENGINEERING fila + FA-04 actualizados. Nada ejecutado/
  modificado; copia eliminada. Panel intacto (sin hito).

## 2026-10-10 — 0.0.0 — E-3 documentado + M-13 estático: flujo temporal gameplay

- TESTING E-3 (nuevo, ejecutado solo-lectura 2026-10-10): superficie
  timing EU (Sleep+GetTickCount, t0 `0x43B36D`, `elapsed/16.666`
  `0x43E5DD`); candidatos (1) `push 0xFA0` `0x4637E4`, (2) Sleep idle;
  contexto candidato 1 = hold splash `\movie\logo` (estado 6, solo
  sub==1; tabla 12 slots `0x551668` vs 9 pares en disco — pregunta
  abierta); veredicto APTO reversible sin beneficio M-13. Nada
  ejecutado/modificado; copia eliminada; E-2 sigue BLOQUEADO (I-23).
- REVERSE_ENGINEERING Etapa C timing [~]: flujo temporal gameplay
  (init estado 3 → pre/update/sello → swap(3) → housekeeping, serie
  sin separación sim/render); throttle = `swap_interval` Glide
  (spec pública; 75/3 = 25 FPS, consistente Hito 1 — inferencia);
  consumidores mapeados (flag 1er frame sin lectores; `0x473238`
  ignora contador; `+0x10C` sin lectores en ámbito; `0x418FF8` no
  atribuible); sabido vs no-demostrable + próximo paso mínimo.
  FA-04 → PARCIAL; I-01 + M-13 apuntan. Panel intacto (acoplamiento
  sin prueba dinámica; A3.3 sigue 0/21).

## 2026-10-10 — 0.0.0 — Simplificación estratégica: ruta R→K→P + Olas 1–3

- ROADMAP: Fases 4–14 fusionadas en Hitos R/K/P + Olas 1–3 (IDs
  M/FA intactos); Hito P = MAIN 100% (sin tercera definición);
  Fase 1 recortada a restante real; catálogos F/S cerrados salvo
  necesidad de implementación.
- Clasificación: RUTA = FA-01/04/05/11, I-01/I-23, F-05/F-03/F-02,
  M-13+enablers; resto POSPUESTO (sin IDs eliminados). RE
  priorizado (B→C mínima→D mínima); Etapa A variantes [~] (E-1).
- Sync: E-2 BLOQUEADO (I-23) en STATE/TESTING/RESEARCH; P-F03
  cabecera factual; COMPAT matriz futura comprimida; README ruta
  + objetivos 3–4 acotados. Panel intacto (reorganización, §6).

## 2026-10-10 — 0.0.0 — I-23: dependencia de ruta fija (método E-2 bloqueado)

- Observación reproducida 3/3 (principal + copias A/B): renombrar
  `<DIR_PRINCIPAL>\` impide arrancar (`Cannot load font
  <DIR_PRINCIPAL>\font3.dff`). Método sin registro invalidado;
  mediciones no iniciadas. Origen sin investigar (orden expresa).
  KNOWN I-23 (nuevo) + TESTING E-2.2 + mapeo FA-11. Panel intacto.

## 2026-10-10 — 0.0.0 — E-2.1: copias A/B verificadas (hashes match)

- `E2_A_ORIGINAL` = original (md5), `E2_B_F03EU` = F-03 EU (sha256);
  principal conservada. Lanzamiento sin registro (carpeta propia).
  Mediciones pendientes de orden de inicio. Panel intacto.

## 2026-10-10 — 0.0.0 — E-2.0: backup original verificado (falsa discrepancia MD5)

- Paste mantenedor = pin repo = metadato Drive
  (`692b1282…`, match exacto case-insensitive): la diferencia era
  solo mayúsculas de PowerShell; docs correctos, sin corrección.
  Fuente de copia A verificada. TESTING E-2.0. Panel intacto.

## 2026-10-09 — 0.0.0 — E-1.1: identidad exe probado CONFIRMADA (sha256 match)

- Paste mantenedor (`<DIR_PRINCIPAL>\GEX3D.EXE`) =
  `7a9b6851…a3e8254`, match exacto vs bytes Drive EU (re-descarga
  + hash local + metadato; md5 `3198350e…` coherente). P-F03/B
  atribuido al exe analizado (build 1998-06-29); E-1 completo.
  Pin sha256 completo registrado en TESTING E-1.1. Staging
  eliminado; repo sin binarios. E-2 pendiente. Panel intacto.

## 2026-10-09 — 0.0.0 — E-1: F03-EU es build junio-1998, sin nueva API timing

- Descargas Drive→Arena verificadas (md5+sha256 3/3); análisis
  solo-lectura local (pefile+binutils); copias eliminadas después.
- RESEARCH S-26 (nuevo): huellas PE (links 05-18/06-29/06-24, x86
  GUI, mismo CRT); EU = build distinta (82.9% bytes ≠, 1/381
  bloques =); imports sin nueva API timing (+mciGetErrorStringA;
  Sleep+GetTickCount únicos); path `_demo` EU/US; EU≠US (67.3% ≠).
- PATCH F-03 + TESTING E-1 (ejecutado; scripts superados pero
  conservados) + KNOWN I-01 (mecanismo interno/de build) + STATE.
  E-1.1 (hash exe probado) pendiente mantenedor; E-2 pendiente.
  Panel intacto (sin hito).

## 2026-10-09 — 0.0.0 — P-F03/B: binarios F-03 + rama B (42–44 + speedup)

- RESEARCH S-25 (nuevo): `F-03_FPS_Limiter/` en Drive (EU 1559040 B
  md5 3198350e… mtime 1998-07-08; US 1665536 B md5 5dde47d8… mtime
  1998-06-24; TXT 682 B = README OP salvo URL corta); original EU
  re-confirmado; bytes inaccesibles desde aquí (egress bloqueado).
- PATCH F-03: tabla de binarios + TXT + stamps de era; US ≠ exe 2013
  S-14 (mismo tamaño, distinto hash). P-F03/B parcial: 42–44 FPS
  menú+juego, cinemáticas ≈15, sim acelerada, audio normal (rama
  «FPS↑» inesperada → E-1.1 identidad).
- TESTING: sección P-F03/B + E-1 (captura estática solo-lectura con
  scripts) + E-2 (micro-test sim-vs-FPS) pendientes de autorización;
  matriz actualizada. KNOWN I-01 (OBSERVADO, mecanismo pendiente) +
  I-02 (dato 42–44), STATE, COMPAT Notas. Panel intacto (sin hito).

## 2026-10-09 — 0.0.0 — Lote tools: H-01/H-02 + R-03/R-04 + upscale (S-24)

- RESEARCH S-24 (nuevo, hub): gex2-tools (extractor .VFX→PNG PC, sin
  licencia), Gex3DViewer (visor/exportador PC WIP, sin licencia),
  GexPSXLZSS (LZSS BIGFILE PS1, sin licencia), unLoKable (suite
  audio CD, MIT; 0 correspondencias PC EU) + upscale Mega «Screen
  Titles» (nada verificable: HTTP 500). API GitHub, sin clonar/
  compilar/ejecutar/descargar.
- PATCH_ANALYSIS: nueva categoría H-xx (herramienta específica Gex
  PC) con H-01/H-02 + R-03/R-04 (referencias secundarias) + filas
  de relación + taxonomía. M-23: candidatos externos anotados.
- CREDITS: SK83RJOSH + SalsaGal; MatBourgon ampliado. Panel intacto
  (investigación, sin hitos).

## 2026-10-09 — 0.0.0 — P-F03: prueba A/B del limitador F-03 preparada

- Enlace exacto verificado: PCGW «3DFX FPS Limiter EU/US patch» →
  tgames t12190 (URL legacy + canónica www, `patch-patch` vivo);
  adjunto SOLO-miembros (sin URL directa pública; registro gratuito
  requerido para revelarlo).
- F-03: README del autor archivado verbatim; negativos: sin nº de
  versión, sin nombre/tamaño de archivo, sin hashes, sin FPS objetivo.
  Detector `voiceuk`=EU cruzado con inventario §§6/8 (match nominal);
  entorno Win11+nGlide fuera del alcance declarado (solo 3Dfx HW +
  Win98–XP); evidencia funcional publicada: nula.
- TESTING.md: protocolo P-F03 (A/B ABA en copias aisladas, métricas,
  criterios pre-declarados, reversión) PENDIENTE DE AUTORIZACIÓN
  (A1–A4). Sin descargas, sin ejecución, sin modificaciones.
  Panel intacto (plan, sin hitos).

## 2026-10-09 — 0.0.0 — Lote 2: parches oficiales/comunitarios, FPS, música, mandos

- RESEARCH S-23 (nuevo): parche oficial 3dfx + Generic Update (3dfxzone
  1.18 MB, readme v1.0 verbatim ©1999 Midway/US; añade `gex23Dfx.exe`
  a base `gex23d`; genérico sin describir; `GX2PATCH.ZIP` no localizado;
  sin changelog/FPS/EU). S-01/S-07/S-08 ampliados (PCGW re-verificado,
  MAW extras 609/570 KB, AF liens: espejo F-01 356 Ko + packs).
- PATCH_ANALYSIS: F-13 oficial (nuevo) + F-01 (espejo AF) + F-03 (FPS
  objetivo sin declarar; limitador≠desbloqueador) + F-10 (verbatims
  Xbox/música; cerrado, no reutilizable). Taxonomía F-xx ampliada.
- KNOWN I-01/I-02/I-19 + PROJECT_STATE actualizados. 25 FPS: ningún cap
  documentado coincide (30/24); PAL⇒25 no establecido; R-1 vigente.
  Panel intacto (investigación, sin hitos).

## 2026-10-09 — 0.0.0 — 9ª sesión: atribución nGlide 2.10 CONFIRMADA + panel v3.3

- TESTING 9ª (equipo real, solo lectura): imports PE x86 = 6 DLL sistema
  (KERNEL32/USER32/GDI32/ADVAPI32/WINMM/VERSION), sin D3D/DXGI/Vulkan
  estáticos ⇒ por sí solos compatibles con época Y wrapper dinámico
  (dicotomía 8ª corregida: era falsa).
- Atribución CONFIRMADA por cadena de hashes (sin ejecutar nada):
  instalador S-14 = oficial nGlide 2.10 (md5/SHA1 de Zeus, t=557) =
  muestra Falcon 3cfcd03a…; su drop `glide2x.dll` = SHA-256 7cbd… =
  DLL cargada ⇒ Gex usa nGlide 2.10 (backend dinámico). RESEARCH S-22:
  autenticidad + tabla de drops + resolución escenarios.
- Panel v3.3 (solo datos): A2.3 «Atribución origen (L)» ✓ → A2 37→46%
  (25/54), global 18→20% (57/285); MAIN 40% intacto; corrige cabecera
  §4.4 (stale 15/54). Fila v3.3→(este commit): registrar en siguiente.

## 2026-10-09 — 0.0.0 — 8ª sesión: registro sin fechas, payload pendiente, imports propuestos

- TESTING 8ª (equipo real + Drive, solo lectura): nGlide 2.10 en
  registro pero InstallDate/InstallLocation vacíos ⇒ vía temporal
  inconclusa (sin inferencias); configurador 2.10 triple-confirmado;
  DLL 7cbd reconfirmada (continuidad ×3).
- Instalador `nGlide210_setup.exe` fijado en `S-14_extracted` (3301587 B,
  md5/SHA-256; coherente con corpus) pero payload sin inspeccionar:
  bloqueo técnico (binario no transitable, sandbox sin salida a Drive),
  no de permiso; .exe ni ejecutado ni descargado. Sin referencia
  pública del payload (negativo documentado).
- Siguiente paso único: lista de imports PE de la DLL (script PowerShell
  incluido, algoritmo validado; sin instalar nada). Atribución a nGlide
  2.10: SIN DEMOSTRAR. Panel intacto.

## 2026-10-09 — 0.0.0 — 7ª sesión: hash idéntico, sin sustitución, vendedor indeterminado

- TESTING 7ª (equipo real, solo lectura): `SysWOW64\glide2x.dll` =
  mismo hash 7cbd… (1630208 B) ⇒ sin sustitución; relectura 2.61.00.0658
  (disputa 3ª cerrada: error transcripción); ProductName ES vs EN en
  igual hash (recurso multilingüe probable); `nglide_config.exe` existe
  ⇒ instalador ejecutado, uso por Gex sin demostrar.
- RESEARCH S-22: resolución + docs oficiales nGlide (backend D3D+Vulkan,
  Glide 2.60, sin política de sobrescritura documentada; foro: aparece
  en Agregar/quitar) + 3 escenarios de coexistencia. d3d9 sigue sin
  probar nada.
- Siguiente paso mínimo: registro desinstalación (versión/fecha) +
  versión y lectura del configurador. Sin cambios de hitos/%: panel
  intacto («¿nGlide?» sigue vigente).

## 2026-10-09 — 0.0.0 — Atribución Glide: nGlide sin demostrar + corpus S-22

- Análisis de atribución (sin nuevos datos del PC): demostrado = carga
  de `SysWOW64\glide2x.dll` + wrapper=SÍ; que la implementación sea
  nGlide 2.10 NO demostrado (metadatos 3dfx vs marca nGlide; 3 nulos;
  sustitución sin confirmar). Panel: «nGlide probable» → «¿nGlide?»
  (solo redacción, sin cifras; wrapper=SÍ intacto).
- RESEARCH S-22 (corpus público): hash antiguo 7cbd… circula (dllme,
  1.6 MB, MD5 f59d9780…); dllme lo etiqueta 2.61.00.0658 ⇒ cadena
  2.60.0.658 de 3ª sesión EN DISPUTA; nGlide v1.x declara ProductName
  propio. TESTING 3ª/5ª anotados.
- Siguiente paso mínimo (solo lectura, PC): hash+metadatos completos
  de la DLL + presencia/lectura del configurador. Sin slow-mo/FPS aún.

## 2026-10-09 — 0.0.0 — 6ª sesión: A/B VSync nulo + intros ≈15 (estimado)

- TESTING 6ª sesión (equipo real): A/B VSync On/Off ⇒ ≈25 FPS en ambos
  (método: Steam; cierra laguna de método); VSync solo DESCARTADO como
  causa; líder: límite propio del juego. Intros percibidas ~15 FPS
  (NO medido; formato/frecuencia sin confirmar). Parpadeo = 1 cambio
  de modo. Sin tocar originales ni registro.
- KNOWN (I-01/I-02/I-14/I-22), COMPATIBILITY, PROJECT_STATE actualizados;
  §4.10/Trazabilidad A2.2 al día; registro v3.2→6114f0b. RESEARCH sin
  cambios (revisado; sin fuentes nuevas).
- Sin cambios de hitos ni porcentajes (resultado nulo, completa ningún
  criterio): dashboard intacto (v3.2).

## 2026-10-09 — 0.0.0 — 5ª sesión: nGlide 2.10 + 25 FPS + wrapper=SÍ (A2.2)

- TESTING 5ª sesión (equipo real): nGlide 2.10 instalado; `glide2x`
  2.61.00.0658 (ficha nueva; hash/tamaño pendientes); ≈25 FPS estables
  (método pendiente); Aspect/Refresh nulos; un parpadeo; RTSS/Steam
  inservibles (limitación de tooling). Experimento A/B VSync definido,
  pendiente de autorización.
- Wrapper=SÍ (A2.2 L ✓): instalador nGlide→SysWOW64 + render en HW
  moderno sin 3dfx. A2 28→37%, global 16→18% (52/285). MAIN intacto
  (40%). API efectiva y procedencia siguen abiertas.
- Panel v3.2 (solo datos): SVG + MD sincronizados; siguiente hito =
  causa 25 FPS (FA-05, I-01/I-02). KNOWN (I-01/I-02/I-21/I-22),
  COMPATIBILITY, PROJECT_STATE y RESEARCH (S-02) actualizados.

## 2026-10-09 — 0.0.0 — Regla permanente: dashboard solo con avance real

- `docs/PROJECT_STATUS.md` §6: nueva regla permanente — el SVG es el
  dashboard oficial; solo se actualiza ante cambio real y verificable
  (hito con evidencia, % justificado, cambio de estado, nuevo hito,
  corrección); sin avance real, SVG y MD intactos, sin commits vacíos;
  diseño aprobado conservado; informe por sesión.
- `docs/REPO_SYNC_RULE.md`: referencia cruzada a la regla.
- SVG intacto (sigue v3.1); sin cambios de cifras, metodología o diseño.

## 2026-10-09 — 0.0.0 — Panel de progreso v3.1: ajustes visuales

- `docs/PROJECT_STATUS.svg` v3.1 (760×700, misma tarjeta): «40%» MAIN
  reducido de 124 a 68px; secundarias ampliadas (resumen 12px, áreas
  26/9.5/9px, stats 15px, pie 9.5px); banda ámbar 100% sustituida por
  la etiqueta `VERSIÓN JUGABLE` bajo la barra; espacios redistribuidos.
  Composición, colores y estructura intactos. Cifras idénticas.
- `docs/PROJECT_STATUS.md` v3.1: geometría y registro actualizados; el
  significado completo del 100% MAIN (leyenda + avisos) permanece en
  §4.9. Metodología, evidencias y alcance sin cambios (ref `e9e846c`).
- README sin cambios. Sin preview raster (entorno sin renderizador;
  auditoría estática).

## 2026-10-09 — 0.0.0 — Panel de progreso v3.0: rediseño visual tarjeta

- `docs/PROJECT_STATUS.svg` v3.0 (760×700): tarjeta negra/morada estilo
  HUD retro — «40%» gigante + barra MAIN ancha con ticks 25/50/75,
  6/12 hitos y 14/35 puntos; leyenda ámbar `100% MAIN = PRIMERA
  VERSIÓN JUGABLE PREPARADA PARA PRUEBAS` + aviso de no distribución;
  global 16% secundario; 5 mini-tarjetas de área; resumen compacto.
  Sin scripts ni remotos; decoración mínima.
- `docs/PROJECT_STATUS.md` v3.0: misma metodología, cifras, evidencias
  y alcance MAIN (ref `e9e846c`); solo cambian resumen literal,
  geometría documentada y registro. Cifras idénticas a v2.0.
- README sin cambios (enlace y descripción siguen vigentes).
  Sin preview raster (entorno sin renderizador; auditoría estática).

## 2026-10-09 — 0.0.0 — Panel de progreso v2.0: héroe MAIN + jerarquía mejorada

- `docs/PROJECT_STATUS.svg` v2.0 (760×960): héroe MAIN (40%, 14/35 PTS,
  6/12 hitos, EN CURSO) con leyenda `100% MAIN = PRIMERA VERSIÓN JUGABLE
  PREPARADA PARA PRUEBAS` y aviso de no distribución; global 16% (47/285)
  independiente; 5 áreas con nombres claros y estados texto+color; resumen
  CONSEGUIDO/EN INVESTIGACIÓN/SIGUIENTE HITO. Estilo HUD negro/morado.
- `docs/PROJECT_STATUS.md` v2.0: alcance MAIN verificable en 12 hitos
  (6 completados con evidencia: inventario/tests/Hito 1/Fase 1; 6
  pendientes incl. API gráfica y wrapper); distingue jugable vs
  distribuible vs completo; procedimiento conjunto SVG+MD.
- README: aclaración MAIN vs global. Cifras de áreas sin cambios.
  Sin preview raster (entorno sin renderizador; auditoría estática).

## 2026-10-09 — 0.0.0 — Panel SVG de progreso + metodología (PROJECT_STATUS v1.0)

- Nuevo `docs/PROJECT_STATUS.svg`: panel de diagnóstico retrofuturista
  (morado/negro, estático, sin scripts ni remotos) con 5 áreas + global.
- Nuevo `docs/PROJECT_STATUS.md`: fuente de verdad — metodología de hitos
  ponderados (XS1/S2/M3/L5/XL8), estados verificables, fórmulas, exclusiones
  N/A documentadas, evidencias y procedimiento de actualización Arena.
- Cifras iniciales v1.0: global 16% (47/285 PTS); A1 32%, A2 28%, A3 0%,
  A4 0%, A5 33%. Trazables a FA/M-xx, TESTING, KNOWN_ISSUES y BUILD/LICENSE.
- README: sección «Panel de progreso» + fila en la tabla de docs.
- Fase 1 en curso; RE no iniciada; exe intacto. Sin preview raster (entorno
  sin renderizador SVG; validado por auditoría estática).

## 2026-10-09 — 0.0.0 — Hito 1 (4ª sesión): fecha/firma Glide + plan de publicación

- TESTING.md: nota 4ª sesión — producto exacto `Glide® for Voodoo Banshee®`
  (precisión de transcripción); fecha mostrada en Propiedades 2019-09-15
  00:54:48 (campo sin identificar, no atribuir); sin pestaña/firma digital
  visible. Fecha + ausencia de firma NO determinan procedencia; hash
  identifica contenido, no autenticidad; carga = pista, no prueba de API
  ni descarte de wrapper. I-21/I-22 sin causa definitiva.
- Publicación futura (planificación, nada implementado): BUILD.md (requisitos
  de distribución BYO + validación local), LICENSE.md §5 (evaluación
  jurídica por método, 6 métodos, pendiente) y §6 (lista de revisión:
  licencias, avisos, dependencias, historial, privacidad, docs), ROADMAP
  (6 hitos transversales, todos pendientes).
- README: resumen inglés corregido (`*Gex: Enter the Gecko* — REZengineered`).
- RESEARCH/COMPAT/KNOWN/GOALS sincronizados (4ª sesión). Fase 1 en curso;
  RE no iniciada; exe intacto. Sin autorización legal declarada.

## 2026-10-09 — 0.0.0 — Hito 1 (3ª sesión): ficha Glide Banshee 2.60 + SHA-256

- TESTING.md: nota 3ª sesión — `SysWOW64\glide2x.dll` (1630208 B):
  `3Dfx Interactive, Inc. Glide DLL`, producto `Glide para Voodoo
  Banshee` (®), versión 2.60.0.658, SHA-256 registrado; `3dfxSpl2.dll`
  (`3dfx Splash Screen` 1.0.0.4). Ambas cargadas en `GEX3D.EXE`.
  Interpretación: compatible con Glide 3dfx, pero NO prueba
  originalidad ni descarta wrapper. I-21/I-22 sin causa atribuida.
- RESEARCH (S-21 corroborado + hipótesis de origen), COMPATIBILITY
  (ficha en nota Hito 1), KNOWN_ISSUES (I-21: ficha registrada),
  GOALS (FA-02/FA-03: ficha sí, origen/wrapper UNKNOWN).
- Siguiente paso único: fechas + firmas digitales del fichero (solo
  lectura). Fase 1 en curso, Fase 2 sin iniciar, RE no iniciado.

## 2026-10-09 — 0.0.0 — Hito 1 (2ª sesión): glide2x cargada + M-26 intro omisible

- TESTING.md: nota 2ª sesión — `glide2x.dll` CARGADA (SYSTEM32 = físico
  SysWOW64 por redirección WOW64) + `3dfxSpl2.dll` (splash Glide 2.x,
  S-21); ruta Glide = hipótesis muy sólida, identidad pendiente.
  `ddraw/d3d9/dxgi/atidx9loader32` presentes, rol UNKNOWN (no implican
  renderer); GPU AMD probable. Puntos 7–8 actualizados; parpadeos
  multimonitor en transiciones de vídeo registrados.
- KNOWN_ISSUES: I-21/I-22 observados 2 veces (sin nuevos IDs); mapeo
  ampliado (I-21→M-04, I-22→M-05/M-19).
- M-26 Skippable Intro (PROPOSED, P3, sin fase): GOALS (Nivel 11) +
  mapa, ROADMAP (M-01…M-26 + bullet Fase 1), PROJECT_STATE, RE (FMV),
  RESEARCH (S-21 splash), CREDITS (r/3dfx).
- Siguiente paso único: ficha del fichero Glide físico (Detalles +
  `certutil` SHA256, solo lectura). Fase 1 en curso, Fase 2 sin iniciar.

## 2026-10-09 — 0.0.0 — Hito 1: enumeración 64-bit vacía = artefacto WOW64 (nota + paso)

- TESTING.md: nota post-Hito 1 — `(Get-Process GEX3D).Modules` desde
  PowerShell 64-bit solo muestra la capa WOW64 (7 módulos: exe + `ntdll`
  + `wow64*`); el filtro gráfico vacío es un artefacto de medida y no
  dice nada sobre el renderer (ni a favor ni en contra de Glide).
- Siguiente paso único: repetir la consulta desde PowerShell de 32-bit
  (`SysWOW64...powershell.exe`), solo lectura, sin instalar nada.
- Sin cambios de fase ni de estados FA: FA-02/FA-03 siguen UNKNOWN.
  Fase 1 en curso, Fase 2 sin iniciar, M-25 PROPOSED.

## 2026-10-09 — 0.0.0 — Hito 1: primera prueba funcional EU en Win11 (F-05 sin F-01)

- TESTING.md: Hito 1 ejecutado en PC del mantenedor (Win11 64-bit):
  instalación manual `<DIR_PRINCIPAL>` (532 ficheros, MD5 del exe
  verificado), `.reg` (`Version`=2, `InstallDir`, `CDDriveName`=`D`),
  imagen CloneCD montada como `D:`; arranca, entra en nivel, movimiento +
  música/SFX OK. Exe inalterado (sin parches); nGlide no instalado
  durante la prueba. Renderer UNKNOWN (splash 3DFX no probatorio;
  `glide*.dll` en SysWOW64 de procedencia desconocida, carga sin confirmar).
- KNOWN_ISSUES: I-15/I-16 parcialmente confirmados (1 config); I-11 no
  reproducido aquí; I-06 intacto + nuevos I-21 (bandas/HUD) e I-22
  (iconos multimonitor) como observaciones propias; cabecera actualizada.
- COMPATIBILITY (fila Win10/11 + nota Hito 1), PATCH_ANALYSIS (F-05
  ejecutado sin F-01), RESEARCH (S-01), MODERNIZATION_GOALS (nota runtime
  FA, estados sin cambiar), TOOLKIT (Windows parcial), README /
  PROJECT_STATE / ROADMAP (testing: Hito 1) sincronizados.
- Fase 1 en curso, Fase 2 sin iniciar, M-25 PROPOSED. Siguiente paso:
  identificar la DLL gráfica cargada con PowerShell (solo lectura).

## 2026-10-09 — 0.0.0 — Evaluación de entornos Windows (sin probar)

- TESTING.md: alternativas A (Win moderno+wrapper), B (VM parcial), C
  (HW época referencia) + checklist 14 requisitos (IMP/REC/ESP) + MVP
  (A) y referencia ideal (C). Ninguna config declarada compatible.
- Sync: TOOLKIT §5.2 [~], PROJECT_STATE/ROADMAP (máquina pendiente,
  faltan datos HW). Fase 1 en curso, Fase 2 sin iniciar, M-25 PROPOSED.

## 2026-10-09 — 0.0.0 — Protocolo de pruebas + matriz FA (Windows, sin ejecutar)

- TESTING.md: protocolo reproducible (entorno, hashes, instalación,
  pasos/veredicto, artefactos, fallos, custodia, limitaciones
  moderno-vs-época) + matriz priorizada FA-04…FA-15 (14 pruebas, sin
  nuevos IDs). Base EU-Glide; US/D3D/parches solo comparadores.
- ROADMAP `M-01…M-24` revisado: correcto como está (describe la Fase 0
  cerrada 2026-10-08; M-25 vive en Fase 1). Sin cambios; M-25 PROPOSED.
- Sync: PROJECT_STATE/ROADMAP (testing [~], máquina pendiente).
- Fase 1 en curso, Fase 2 sin iniciar. Nada ejecutado.

## 2026-10-09 — 0.0.0 — Matriz documental FA-01…FA-15 (sin RE)

- MODERNIZATION_GOALS: nueva sección de cobertura documental (15 filas:
  conocido, evidencia+fuente, tipo, relevancia EU, falta, siguiente
  acción, estado). 4 BASE DOCUMENTADA (FA-01/02/03/09), 8 PARCIAL, 3
  PENDIENTE (FA-04/07/15). Tabla FA intacta (todo TO INVESTIGATE).
- RESEARCH: patrón de guardado `GEX2%d%d%c.GEX` (estático) aflorado a la
  lista verificada (ubicación UNKNOWN). Sin nuevos IDs, sin binarios.
- Sync: PROJECT_STATE/ROADMAP (FA documental [~], dinámica → Fase 2+).
- Fase 1 en curso (no cerrada), Fase 2 sin iniciar, M-25 PROPOSED.

## 2026-10-09 — 0.0.0 — Revisión cruzada F-01…F-12 + S-14 (solo documental)

- PATCH_ANALYSIS: nueva sección de revisión cruzada (tabla de seguimiento
  F-01…F-12, duplicidades, análisis S-14 en 5 puntos, prioridades
  documentales). Sin fusiones, sin nuevos IDs, sin binarios.
- Correcciones mínimas: RESEARCH S-02 («exe capeado» → cita motivadora,
  veredicto F-04); PATCH F-01 (ambigüedad `voice`/`voiceuk` explicitada).
  F-05/F-06/F-07/F-12 ya cumplían (sin cambios); historial intacto.
- Sync: PROJECT_STATE/ROADMAP (revisión cruzada anotada en fixes [~]).
- Fase 1 en curso, Fase 2 sin iniciar, M-25 PROPOSED. Duplicidad
  confirmada: ninguna; probable: F-04↔F-02 (descriptiva, pendiente binario).

## 2026-10-09 — 0.0.0 — S-14: inventario nominal + README leído (carpeta extraída)

- `S-14_extracted` (subida por el mantenedor): 22 entradas inventariadas
  solo por nombre+metadatos (README, Game Files con exe 2013 + 15 WAV, 3
  instaladores); README.txt leído íntegro (montar Gex3DD3D.ccd, copiar
  exe+music, nGlide, _inmm DirectShow, sin disco). Nada ejecutado.
- Clasificación: inventario+README CONFIRMADOS a nivel documental;
  procedimiento NTSC-D3D DECLARADO (no verificado); binarios/WAV/EU
  aplicabilidad DESCONOCIDOS. Sin nuevos IDs.
- Sync: RESEARCH (S-14), PATCH_ANALYSIS (F-09), PROJECT_STATE/ROADMAP
  (S-14 [x], binarios→Fase 2), KNOWN_ISSUES (I-11 _inmm), COMPATIBILITY
  (fila D3D), REVERSE_ENGINEERING (Etapa D: exe 2013 candidato).
- Fase 1 en curso, Fase 2 sin iniciar, M-25 PROPOSED. Historial intacto.

## 2026-10-09 — 0.0.0 — S-14: inventario interno bloqueado (solo metadatos)

- Acceso + hashes re-verificados (2ª comprobación, Drive solo lectura):
  ambas copias intactas (MD5/SHA-256 coinciden, no trashed, sin modificar).
- Índice ZIP + README: BLOQUEADOS en este entorno con evidencia —
  `read_file_text` falla (25 MB cap vs 411301184 bytes) y `download_file`
  solo ofrece bytes completos o URL no consumible; copia completa al
  workspace prohibida. Sin descarga, extracción ni ejecución.
- Sync: RESEARCH (S-14: re-verificación + bloqueo), PATCH_ANALYSIS (F-09),
  PROJECT_STATE/ROADMAP (S-14 [~] con bloqueo). Contenido sigue
  DESCONOCIDO; Fase 1 en curso, Fase 2 sin iniciar.
- Historial preservado: entradas anteriores intactas.

## 2026-10-09 — 0.0.0 — Precisión F-12 + inspección documental S-14

- Bloque A: F-12 ya no presenta el menú debug como confirmado
  (PATCH_ANALYSIS: «Qué es (DECLARADO POR LA FUENTE)» + «Valoración» con
  atribución explícita; COMPATIBILITY y REVERSE_ENGINEERING suavizados
  igual). A2 verificado sin cambios: Last updated 2026-10-09, M-25
  PROPOSED, Fase 1 en curso, Fase 2 sin iniciar.
- Bloque B: S-14 con metadatos Drive autorizados (solo lectura): 411301184
  bytes, MD5/SHA-256 registrados, copia `research/` bit-idéntica;
  discrepancia 411/~393 resuelta con evidencia (unidades). Página releída:
  cita corregida («Includes…»), README no publicado por separado.
  Contenido sigue DESCONOCIDO; S-14 sigue investigación pendiente.
- Sync: RESEARCH (S-14 reestructurado + pendiente), PATCH_ANALYSIS (F-12,
  F-09), PROJECT_STATE/ROADMAP (S-14 [~]). Sin binarios, sin descargas al
  sandbox, sin ejecución, sin fase avanzada.
- Historial preservado: entradas anteriores intactas.

## 2026-10-09 — 0.0.0 — Nueva propuesta M-25: selección de voces UK/USA

- MODERNIZATION_GOALS: +M-25 Voice Pack Selection (UK/USA), PROPOSED, P3
  provisional, Nivel 10 (Audio/Voces), sin fase (post-11, TBD); refs
  cruzadas M-20 (Audio) y M-24 (textos, no confundir); mapa actualizado.
- RESEARCH: nueva S-20 (reparto Gould/Phillips: Wikipedia verificada +
  VGFacts/BTVA; general, no PC-específica) + UNKNOWNs base de M-25.
- Sync: ROADMAP (M-01…M-25, item Fase 1), PROJECT_STATE (ampliación +
  Last updated), REVERSE_ENGINEERING (Etapa C audio/voces), COMPATIBILITY
  (nota variante regional), PATCH_ANALYSIS (F-01/F-03 → M-25), CREDITS.
- Sin implementación, sin binarios tocados, sin fase avanzada.
- Historial preservado: entradas anteriores intactas.

## 2026-10-09 — 0.0.0 — Lote 1: investigación documental de fixes (F-01…F-12)

- PATCH_ANALYSIS: F-01…F-09 re-investigados en sus fuentes (hilos leídos
  íntegros, citas verbatim) + F-10 (music handler), F-11 (NO-CD D3D) y F-12
  (debug tool, confirma menú debug en build D3D) catalogados. F-04 queda
  como probable duplicado de F-02 (sin pieza separada); F-06 no validado
  (hilo VOGONS no resuelto); t12123 (repack full-game) fuera de alcance.
- RESEARCH: S-01/S-02/S-03/S-04/S-05/S-08/S-09/S-14 re-verificadas (S-02
  absorbe el hilo Zeus «No music in Gex 2»: winmm/MCI + `_inmm.dll`).
- KNOWN_ISSUES: notas Lote 1 en I-01/I-11/I-12/I-14/I-16 (I-14 debilitada a
  hipótesis débil; I-11/I-12 con nuevos reportes adyacentes).
- COMPATIBILITY (fila «versión D3D»), REVERSE_ENGINEERING (Etapa D:
  F-01…F-12), PROJECT_STATE/ROADMAP (Fase 1 [~] en fixes) sincronizados.
- Historial preservado: entradas anteriores intactas.

## 2026-10-08 — 0.0.0 — Regla permanente de sincronización + revisión global

- Nueva regla permanente `docs/REPO_SYNC_RULE.md`: cada cambio relevante
  exige revisión global (README/ROADMAP/PROJECT_STATE/CHANGELOG/objetivos/
  issues/RE/compatibilidad/testing), corrección de contradicciones y
  checklist final antes del commit. Sin avances de fase unilaterales.
- Primera aplicación: Fase 0 cerrada, Fase 1 en curso en README, ROADMAP
  y PROJECT_STATE (antes decían Fase 0); ROADMAP Fase 1 con inventario
  completado y entorno/S-14 pendientes; Fase 2 anota el estático
  adelantado sin darse por iniciada.
- Evidencia Fase 1 propagada sin convertir hipótesis en hechos:
  REVERSE_ENGINEERING (Etapa A ✅, B+ bloqueadas), RESEARCH (nueva
  sección «Verificado por el proyecto», originales recibidos),
  KNOWN_ISSUES (notas estáticas en I-03/I-05/I-11/I-15/I-16/I-19, ningún
  issue reproducido), COMPATIBILITY (fila EU confirmada), PATCH_ANALYSIS
  (T-01/T-04: D3D = US/F-01, no EU), MODERNIZATION_GOALS (M-07: sin
  DirectInput en EU; avance parcial FA), TOOLKIT (Etapa A ejecutada),
  TESTING/BUILD/CREDITS (punteros, fase, crédito Mysticore).
- Historial preservado: entradas anteriores intactas.

## 2026-10-08 — 0.0.0 — Fase 1: inventario de artefactos originales (solo docs)

- Nuevo `docs/ORIGINAL_ARTIFACT_INVENTORY.md`: inventario completo de
  `REZengineered/originals/` (1585 ficheros): `disc_image/` (volcado
  CloneCD: hashes, TOC 1+16 pistas, aritmética de sectores) y
  `original_install/` (raíz 19+2, `GEX2/`, `LEVEL/` 72, `AUDIO/` 37,
  `VOICEUK/` 400, `MOVIE/` 18, `DIRECTX/` 85 + `DRIVERS/` 5×189).
- Identificados con evidencia: instalador InstallShield 5.x (stub NE +
  CABs `ISc(` v4), `GEX3D.EXE` (PE32, Glide exclusivo, rama
  `3dfx\release_europe`), edición europea v1.00.000 (`SETUP.INI` +
  `DATA.TAG`), DirectX 4.05.01.1600, CD mixto masterizado ≥1998-05-19.
- Conciliación CD→instalación vía manifiesto de `DATA1.CAB` (100%):
  400/400 voces, 72/72 niveles, 37/37 TADs, 18/18 vídeos.
- Verificación: 30 descargas temporales con SHA-256 30/30, eliminadas
  tras el análisis; el repo no contiene bytes del juego original.
- PROJECT_STATE: checklist y limitaciones actualizados. STOP Fase 1.

## 2026-10-08 — 0.0.0 — Nuevas ideas M-24 (localización) y X-02 (Rust/Bevy)

- M-24 Localization (PROPOSED, P3): estudio futuro de localización de
  textos (English original + Español + otros); solo textos, sin doblaje;
  English = source of truth; Trilogy no reutilizable ni referencia.
- X-02 Posible rewrite Rust/Bevy (DEFERRED, long-term research, prioridad
  muy baja): solo registrar la posibilidad lejana; no es fase de
  implementación; no abandona el engine original.
- ROADMAP Fase 14 menciona X-02 como long-term (sin fase de implementación).
- Nada implementado; prioridades actuales intactas.

## 2026-10-08 — 0.0.0 — Objetivos M-01…M-23 y roadmap por fases (solo docs)

- Creado MODERNIZATION_GOALS.md: FA-01…FA-15, M-01…M-23, X-01 (DEFERRED);
  todo PROPOSED / TO INVESTIGATE; jerarquía de implementación.
- ROADMAP reordenado en fases 0–14 (entender → base → sencillo →
  dependiente → complejo → experimental).
- RESEARCH: áreas de investigación futura (reportado vs hipótesis vs futuro).
- COMPATIBILITY: dimensiones futuras + matriz hardware (vacía) + Linux/Wine
  como secundario (X-01 DEFERRED).
- TESTING: categorías futuras; KNOWN_ISSUES: mapeo a objetivos (sin nuevos
  issues); PATCH_ANALYSIS: mapeo fixes → objetivos; REVERSE_ENGINEERING:
  vínculo con FA/M; README: enlace a goals.
- Nada implementado; ninguna afirmación convertida en hecho.

## 2026-10-08 — 0.0.0 — Taxonomía estricta + Fase 0 estricta + wrappers ronda 2

- README: eliminada la explicación del juego de palabras del nombre (queda
  solo el nombre del proyecto). Logo IA pendiente (no crear gráficos).
- PATCH_ANALYSIS: taxonomía §0 (ORIGINAL / F-fix / T-wrapper / R-referencia)
  + regla explícita: nada catalogado se asume solución final.
- Nuevos T-04 (DDrawCompat), T-05 (DxWnd, upstream por confirmar), T-06
  (WineD3D for Windows); fuente S-19.
- S-14: catalogado como material de investigación; prohibido moverlo al
  sandbox o modificarlo. Originales y análisis binario pospuestos por
  decisión del mantenedor (PROJECT_STATE, RESEARCH).

## 2026-10-08 — 0.0.0 — Referencias del mantenedor + jerarquía + herramientas

- Jerarquía fijada: PC original = fuente de verdad; otras versiones solo
  secundarias; Gex Trilogy fuera de referencias (README, RESEARCH §0).
- RESEARCH: S-11/S-12/S-18 enriquecidos (Gex64Decomp, Trilogy-demoted, REA);
  nuevas S-14 (PC Version Setup Package speedrun), S-15 (guía PS1),
  S-16 (DxWrapper), S-17 (dgVoodoo2).
- PATCH_ANALYSIS: F-09 (setup package) + sección herramientas T-01..T-03.
- Copia privada de S-14 en `Drive → REZengineered/research/` (411 MB,
  pendiente de extraer README e inventario).

## 2026-10-08 — 0.0.0 — Entorno RE sandbox operativo

- `tools/setup-sandbox-re.sh`: venv (`pefile`, `capstone`, `yara-python`) +
  REA CLI 5.0.0 en `/opt/rea-toolkit`. Verificado con self-test.
- `tools/setup-re-env.sh`: script (sin probar) para entorno completo
  Ghidra 12.1.4 + JDK 21 en máquinas con internet completo.
- Verificado e imposible en sandbox: JDK/Ghidra/Rizin/radare2 (documentado
  el porqué en `docs/TOOLKIT.md`); `rea doctor` confirma falta de backend.
- Estructura Drive `REZengineered/{originals,backups,analysis,builds,research}`.
- Actualizados PROJECT_STATE, TOOLKIT, tools/README.

## 2026-10-08 — 0.0.0 — Inicialización Fase 0

- Creación de la estructura inicial del repositorio.
- Documentos base: README, PROJECT_STATE, ROADMAP, RESEARCH, KNOWN_ISSUES,
  PATCH_ANALYSIS, COMPATIBILITY, REVERSE_ENGINEERING, BUILD, TESTING,
  CREDITS, LICENSE, CHANGELOG.
- Guías: `docs/TOOLKIT.md`, `docs/ENGINEERING_LOG_TEMPLATE.md`.
- `.gitignore` orientado a no redistribuir material propietario.
- Recopilación inicial de fuentes públicas (PCGamingWiki, foros, proyectos).
- Mapa inicial de problemas conocidos (todos **sin verificar**).
- Catálogo inicial de fixes comunitarios (todos **sin analizar técnicamente**).
- Sin modificaciones del juego (correcto según la Fase 0).
## 2026-11-12 — Comparativa manual PS1 PAL vs PC europeo

- Nuevo `docs/PS1_PC_BEHAVIOR_COMPARISON.md`: registra tres diferencias observadas por el mantenedor: attract/demo mode por inactividad en el menú PS1 (varios niveles, no en el primer nivel jugable), loop musical continuo en PS1 frente a pistas que terminan en PC, y ausencia en PS1 de la cinemática de Ubisoft presente en PC.
- Se separan observaciones de hipótesis: no se atribuye la cinemática a una decisión de distribución; la identificación de uno de los escenarios demo como Gexzilla queda pendiente.
- Loop musical catalogado como posible mejora/opción; antes de implementarlo investigar S-02 (`_inmm.dll`, reporte comunitario aislado) y F-10 (handler externo que declara loops, binario no inspeccionado). No se afirma que sean fixes verificados para PC EU.
- `RESEARCH.md` y `PROJECT_STATE.md` enlazan la comparativa. PS1 permanece como referencia secundaria; el baseline de fidelidad sigue siendo PC.
