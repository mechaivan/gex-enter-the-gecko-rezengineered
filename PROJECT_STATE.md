# PROJECT_STATE — Estado del proyecto

**Project:** Gex: Enter the Gecko — REZengineered
**Phase:** 1 — Research & Original PC Documentation (Fase 0 cerrada 2026-10-08)
**Version:** 0.0.0
**Original artifact inventory:** COMPLETE (2026-10-08, EU v1.00.000)
**Reverse Engineering:** Deep RE started (Etapa A documented in Phase 1; bounded static E-3/M-13 + Línea A/B executed read-only 2026-10-10 under explicit authorization - no Ghidra/decomp; static function map + call graph + per-function imports on the EU exe 2026-10-25, `docs/FUNCTION_MAP.md`; first evidence-based subsystem segmentation 2026-10-30, `docs/SUBSYSTEM_SEGMENTS.md`; dynamic frame-step trace with hardware breakpoints 2026-10-30, `docs/FRAME_STEP_TRACE.md`; static DirectSound init routes 2026-10-31, `docs/AUDIO_INIT_PATHS.md`; U-1f completada 2026-11-05 con corrección de U-1a…U-1e, `docs/reports/u1/U1F_RESULTADOS.md`; U-1g completada 2026-11-06, `docs/reports/u1/U1G_RESULTADOS.md`)
**Implementation:** Started 2026-10-31 — native port skeleton in `port/` (C11, no dependencies): reader for the `SLAG` audio container (`0x0053899C` + loader `0x005388AC`), 29 test cases + fuzz, 69 305 checks, `docs/SAG_CONTAINER.md`; **audio route** implemented the same day (`0x00538285` IMA ADPCM decoder + `0x005380B3` streaming pump + `0x00538731` player) with an injectable backend, 60 052 + 144 checks, `docs/AUDIO_MIXER_RE.md`; **audible audio** added 2026-11-01 (I-2b): real DirectSound backend (`dsound.h`/`-ldsound`, no new dependency) and the frame-loop scheduler, 215 + 50 checks including the device suite, `docs/AUDIO_MIXER_RE.md` §16; **native frame loop** added 2026-11-01 (I-3): the M-13 accumulator moved into `port/src/core/loop_core.c` (single implementation, the prototype harness now compiles it), `port/src/core/frame.c` reproduces the measured order pre-frame → update × N → audio scheduler → present, 410 checks (incluida la regresión T6b del error de `pre_frame`) + `framedemo`, `docs/FRAME_LOOP_PORT.md`; **first native process** added 2026-11-02 (I-4): real Win32 window, `WM_KEYDOWN`/`WM_KEYUP` routing, focus loss, `QueryPerformanceCounter` clock and the I-3 frame loop behind a null renderer (`gexloop.exe`), 826 + 117 + 1009 new checks and a real-window run (Escape and `WM_CLOSE`, 0 errors), `docs/WINDOW_INPUT_PORT.md`; **renderer research & design** added 2026-11-02 (I-5): original Glide surface fully censused (38 imports), present sequence confirmed, alternatives evaluated (D3D 11 recommended over OpenGL/Glide-layer/software, conditioned on device-creation test R-1), `gex_renderer` contract proposed with the null renderer kept for tests, validation plan R-1…R-8; `docs/RENDERER_ARCHITECTURE_RESEARCH.md`; **D3D11 device** added 2026-11-02 (R-1): `gex_d3d11_device` creates/destroys the device in hardware and WARP modes (both reached feature level 11_1 on the maintainer machine), 205 new checks with Clang 22.1.8 and GCC 16.1.0, leak check by manual-refere... (line truncated to 2000 chars)
**Testing:** Hito 1 + 5ª–9ª sesión (2026-10-09, PC mantenedor; nGlide 2.10, ≈25 FPS Steam, wrapper = nGlide 2.10 CONFIRMADO por payload-hash, imports solo-sistema/backend dinámico; A2 46%, global 20%; resto pendiente) + smoke in-game H4a (2026-10-11, PC mantenedor: arranque real hasta menú; registro restaurado)
**Sync rule:** [docs/REPO_SYNC_RULE.md](docs/REPO_SYNC_RULE.md)
**Last updated:** 2026-12-26 - añadida S-36 (auditoría de solo lectura de la fidelidad facial del anfitrión `tuxgex2_` de MAP7 —boca y hocico— con recaptura real del original: `orig_ref.png` = fotograma real n=307 = pose 1456, no 1458; sin cambios de código ni porcentajes; pendiente de revisión y aprobación del usuario) y S-35 (descarte de caras traseras y orden por buckets de profundidad del anfitrión `tuxgex2_` en DX11; ver sección S-35; implementación + pruebas + capturas reales; sin cambios de porcentajes; el usuario ha aprobado el avance visual del anfitrión mostrado en S-35; la comparación exhaustiva de todas las poses sigue abierta). **S-36 (2026-12-23):** auditoría de solo lectura de la fidelidad facial (boca y hocico) frente al original real recapturado (`GEX3D.EXE` con nGlide 2.10 + `ffmpeg -f gdigrab`; `menu2.mkv` FFV1, 45 s, 675 fotogramas): `orig_ref.png` es píxel a píxel el fotograma real n=307 en la cara (0 px distintos en `660..760 × 200..290`; rojo brillante 10 px en `703..709 × 243..245`), que corresponde a la pose **1456** y no a 1458 (mapeo n303..n311 → 1444, 1447, 1450, 1454, 1456, 1459, 1462, 1465, 1468; paso ≈+3 fotogramas del juego por capturado); barrido de 245 poses: 1456 mejor (`acc 0,882`, MAE 5,9, IoU naranja 0,663), 1450 0,862, 1452 0,846, 1454/1453 0,842, 1457 0,828 y 1458 baja a `acc 0,766`, MAE 10,7, IoU 0,594; la «cuña roja» era en gran parte pose equivocada. Boca = 37 polígonos planos `0x05FF` sin textura ni UV (20 rojos `(172,0,0)` 351–354, 548–559, 573–576; 9 rojo oscuro `(190,54,54)` 347, 561, 564–568, 571, 572; 8 rosa `(187,95,95)` 110, 111, 348–350, 560, 569, 570); línea oscura = darkred/pink sombreados (561, 349, 347, 560, 348) superpuestos a los rojos (575, 573, 552); en 1456 ganadores 561:19, 349:17, 575:11, 347:9, 560:6, 348:4; mandíbula = grupo rígido subpartes 14–19 (16,3° constante en 1452–1462); 6 texturas del anfitrión (ojos, camisa, cuello/pajarita, cuerpo/cabeza) ajenas a boca/hocico, todas las UV `layer=0` y base `0x808080`. Capturas DX11 reales D (cámara congelada 429, 960×540 normalizadas a 1024×768, comparadas a 512×384): original n307 `R=5 r=6 d=118 o=322 other=509`; port D 1456 IoU naranja 0,608, `acc 0,884`, `R=8 r=19 d=107 o=305 other=521`; port D 1458 IoU 0,565, `acc 0,791`, `R=23 r=35 d=102 o=276 other=524`; variantes en 1456: D/C/FIFO `acc 0,882`, ascendente 0,743, B 0,734, A 0,531; capturas reales 1456 máscara rosa IoU A 0,195, B 0,366, C 0,700, D 0,710 y rojo brillante 157/115/15/14 px; cerrar mandíbula en 1458 no mejora (0,634 con 0°; 0,812 con ángulo completo). Emulación aproximada del degradado del original (512→bilineal ×2→RGB565→512) acerca `d` 107→115 y `other` 521→514; residuo de 3 px rojo brillante + ~12 px de transición en el borde de 575 atribuible a filtrado/cuantización, fase exacta/rasterizado; sin defecto de código demostrado. S-35 D correcta; corrección mínima propuesta (sin implementar, pendiente de revisión y aprobación): usar la pose 1456 (entorno 1454–1456) como referencia facial y comparar a 512×384 o con el mismo degradado; sin cambios de código, porcentajes ni SVG. Evidencias en `%TEMP%\s36\` (galería `galeria_s36.html`) y `%TEMP%\s36_evidencias.zip`. **S-35 (2026-12-22):** implementación en `actor_scene.c`/`actor_scene.h`/`scene_level.c`/`scene_level.h`/`i4_main_win32.c` del descarte `det2d` (`<0` emite, `>=0` descarta) y del orden por buckets `(z0+z1+z2)/12 + layer*2` (tabla `0xC00`, LIFO, lejos→cerca) solo para el anfitrión, con variantes A–D (`--actor-host-mode`, por defecto D); sin z-buffer global ni cambios en nivel/menú/resto de actores/materiales/animación; pose 1458: 315 emitidos / 300 descartados (290 traseras + 10 degeneradas), buckets `[153..207]`, `actor_triangles=771`; la simulación S-34 daba 316/299 por `floor ×2` (único cambio: polígono 360); D frente a `orig_ref.png`: máscara rosa IoU 0,699 (A 0,222, B 0,407, C 0,699), HOLE 100 % rosa (original 98,2 %), EXTRA 0 % rosa (original 1,9 %); suite 31 bloques, 231 727 comprobaciones, 0 fallos (`test_actor_scene` 15 253); evidencias en `%TEMP%\s35\` y `%TEMP%\s35_evidencias.zip`. **S-33 (2026-12-20):** implementación en el anfitrión `tuxgex2_` de las tres correcciones de S-32: (1) los 109 polígonos texturados usan la base real `[UV+0xC] = 0x808080` y conservan la tabla `min(2c,255)` tras Q12, retirando el tinte S-28; los 506 planos mantienen payload crudo y bypass; captura DX11 real con camisa brillante `(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original; (2) retirada la escala 3/4 sin respaldo, caja 446–451 px de alto (+3/+4 % sobre ~433 px del original); (3) reproductor original por subpartes con datos reales de `MAP7.DFX` (tabla de seno, 40 padres, 8 clips idle, planificación BP 0–3224 y bucle idle extrapolado desde 3225), matemática Q12 con redondeo floor, jerarquía `Mw`/`Pw` y capturas DX11 que cubren los 8 slots idle; 443 idéntico a F2 428 (0 px), 428 vs 429 solo cambia el anfitrión y las llamas, 1458 reproduce la pose de `orig_ref.png`; suite completa 31 bloques, 219 637 comprobaciones, 0 fallos; sin cambios de porcentajes; avance visual aprobado por el usuario en las capturas revisadas; quedan diferencias residuales y validación de más poses; evidencias locales en `%TEMP%\s33\` y `%TEMP%\s33_evidencias.zip`)

### S-36: auditoría de fidelidad facial del anfitrión `tuxgex2_` (boca y hocico) en DX11 (2026-12-23, solo investigación)

Detalle completo en
[`docs/reports/scene/S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md`](docs/reports/scene/S36_HOST_ACTOR_FACIAL_MOUTH_FIDELITY_AUDIT.md).

**Qué se hizo.** Auditoría de solo lectura de la boca (línea oscura fina con
pequeño punto rojo) y el contorno del hocico del anfitrión `tuxgex2_` de MAP7 en
DX11 frente al original, para identificar la causa de la «cuña roja grande» de
la comparación en pose 1458 y documentar la corrección mínima si se demostrara.
Sin cambios de código, geometría, texturas, UV, materiales, iluminación,
animación, culling/buckets ni porcentajes. La suite de S-35 (31 bloques,
231 727 comprobaciones, 0 fallos) no se modificó ni reejecutó.

**Recaptura real y pose.** Se ejecutó el original `GEX3D.EXE` (MD5
`3198350EB398DB9A64771842D7781B4B`) con nGlide 2.10 y se grabó el escritorio
con `ffmpeg -f gdigrab` a 15 fps, 1024×768. `menu2.mkv` (FFV1 sin pérdida,
45 s, 675 fotogramas) contiene el ciclo completo (≈14,4 s; gesto de oler la flor
repetido en n=307, 523 y 656). `orig_ref.png` es **píxel a píxel n=307** en la
cara `660..760 × 200..290` (0 px distintos, MAE 0,00; rojo brillante 10 px en
ambos, caja `703..709 × 243..245`). El mapeo por máscara naranja a 512×384 de
n303..n311 frente a las poses 1440..1468 da n303→1444, n304→1447, n305→1450,
n306→1454, **n307→1456**, n308→1459, n309→1462, n310→1465, n311→1468/1440
(paso ≈+3 fotogramas del juego por capturado; IoU 0,687 en n307→1456). El
barrido de 245 poses frente a `orig_ref.png` da mejor resultado en **1456**
(`acc 0,882`, `MAE 5,9`, IoU 0,663), seguido de 1450 (0,862), 1452 (0,846),
1454/1453 (0,842) y 1457 (0,828); **1458** baja a `acc 0,766`, `MAE 10,7`,
IoU 0,594. La «cuña roja» era en gran parte pose equivocada.

**Geometría, materiales y texturas.** La boca son 37 polígonos planos `0x05FF`
sin textura ni UV: 20 rojos `(172,0,0)` (351–354, 548–559, 573–576; tramo
visible 575, 573, 552), 9 rojo oscuro `(190,54,54)` (347, 561, 564–568, 571,
572) y 8 rosa `(187,95,95)` (110, 111, 348–350, 560, 569, 570). La línea oscura
es la superposición de darkred/pink sombreados (561, 349, 347, 560, 348) sobre
los rojos; el punto rojo es la parte descubierta de 575/573/552. En 1456 los
ganadores son 561:19, 349:17, 575:11, 347:9, 560:6 y 348:4; 575 solapa con 561
6,12 px² a 512. La mandíbula (subpartes 14–19) es un grupo rígido con 16,3°
constante en 1452–1462. Las 6 texturas (T441/T444/T446 ojos 16×16; T463 camisa
32×32; T465 cuello/pajarita 32×32; T319 4×4 en 92 polígonos) no se usan en
boca ni hocico; todas las UV `layer=0` y base `0x808080`. No hay pérdida de
geometría, UV, color ni animación.

**Capturas DX11 reales y comparación.** Capturas D con cámara congelada 429 y
`--actor-frame` 1444..1468 (960×540 normalizadas a 1024×768 y reducidas a
512×384), caja de boca `330..370 × 108..132`: original n307 `R=5, r=6, d=118,
o=322, other=509`; port 1456 IoU naranja 0,608, `acc 0,884`, `R=8, r=19,
d=107, o=305, other=521`; port 1458 IoU 0,565, `acc 0,791`, `R=23, r=35,
d=102, o=276, other=524`. Variantes simuladas en 1456: D/C/FIFO `acc 0,882`;
orden ascendente 0,743; B 0,734; A 0,531; en capturas reales 1456 máscara rosa
IoU A 0,195, B 0,366, C 0,700, D 0,710 y rojo brillante 157/115/15/14 px. Cerrar
la mandíbula en 1458 no mejora la pose (0°: 0,634; ángulo completo: 0,812). La
emulación aproximada del degradado del original (512→bilineal ×2→RGB565→512)
acerca `d` 107→115 (original 118) y `other` 521→514 (original 509); el residuo
queda en 3 px de rojo brillante y ~12 px de transición en el borde de 575,
atribuible a filtrado/cuantización, fase exacta y rasterizado. D de S-35 es
correcta y no hay defecto de código demostrado.

**Corrección mínima propuesta (sin implementar).** Ninguna en renderer,
geometría, texturas, UV, materiales, iluminación, animación o buckets: usar la
pose **1456** (entorno 1454–1456) como referencia facial en lugar de 1458 y
comparar a 512×384 o con el mismo degradado en ambas imágenes. El ZIP de evidencias (184 archivos) y las comparativas principales se revisaron visualmente el 2026-12-26: la secuencia confirma la correspondencia de la pose 1456 y no aporta motivo para modificar el renderer. La adopción de 1456 como referencia normativa queda pendiente de aprobación final del usuario. Evidencias en `%TEMP%\s36\` (galería `galeria_s36.html`) y `%TEMP%\s36_evidencias.zip`; sin cambios de porcentajes
(MAP7 10/15 = 67 %, barra principal 10 % = 1/10).

### S-35: descarte de caras traseras y orden por buckets de profundidad del anfitrión `tuxgex2_` en DX11 (2026-12-22, renderer)

Detalle completo en
[`docs/reports/scene/S35_HOST_ACTOR_CULLING_BUCKETS.md`](docs/reports/scene/S35_HOST_ACTOR_CULLING_BUCKETS.md).

**Qué se hizo.** Implementación en el port de la corrección de render deducida
en S-34, solo para el anfitrión `tuxgex2_`: descarte de caras traseras por
`det2d` (`det < 0` emite, `det >= 0` descarta; incluidas las degeneradas
`det == 0`) y orden por buckets de profundidad
`(z0+z1+z2)/12 + layer*2` (`flags & 0x200`), tabla de `0xC00` entradas, LIFO
intra-bucket y recorrido lejano→cercano (bucket descendente y, a igual bucket,
índice de polígono descendente). Sin z-buffer global; el pipeline D3D11 no
cambia (`CULL_NONE`, sin depth buffer); nivel, menú, lámparas, antorchas, OVNI,
geometría, UV, materiales, iluminación, escala y animación no se tocan.

**Variantes y API.** `gex_actor_host_mode` A/B/C/D en `actor_scene.h` y
`scene_level.h`, con `--actor-host-mode A|B|C|D` en `i4_main_win32.c` (por
defecto D, comportamiento normal): A sin descarte/sin orden (idéntico píxel a
píxel a S-33), B solo descarte, C solo orden, D descarte + orden. Se añadieron
estadísticas `host_emitted`, `host_culled_back`, `host_culled_degenerate`,
`host_culled`, `host_depth_clipped`, `host_bucket_dropped`,
`host_bucket_min/max` y `host_mode`; la detección de OVNI del log usa ahora
`ufo_visible` en lugar de `actor_triangles > 1071`.

**Recuentos.** Pose 1458 con la cámara real de la captura (matriz S-32) y la
proyección truncante del port/original: 315 emitidos, 300 descartados (290
traseras + 10 degeneradas), buckets `[153..207]`, 0 recortes y 0 descartes por
bucket fuera de rango, `actor_triangles=771` (315 + 380 + 76; OVNI oculto).
La simulación S-34 con `floor ×2` daba 316/299: el único polígono que cambia de
signo es el 360 (`det = -44` floor, `+3` truncante); `zero_ids` de 1458:
`[27, 81, 84, 350, 498, 549, 550, 559, 568, 569]`. Tabla de 12 poses/clips:
410 330/269/16, 411 333/270/12, 428 327/279/9, 429 333/273/9, 443 330/269/16,
480 279/325/11, 704 334/268/13, 724 274/325/16, 850 305/302/8, 875 277/321/17,
935 285/318/12, 1030 303/306/6, 1458 315/290/10; buckets 136..213.

**Capturas DX11 reales.** 10 poses A–D (`428, 429, 443, 480, 724, 850, 875,
935, 1030, 1458`) más la variante por defecto en 1458: D por defecto = 0 px
distintos; A = captura S-33 (0 px). Frente a `orig_ref.png` en 1458 (caja del
anfitrión): máscara rosa original 3 790 px; A 1 909 (IoU 0,222), B 2 790
(0,407), C 3 152 (0,699), D 3 150 (0,699). Región HOLE (1 866 px): original
98,2 % rosa / 0,6 % oscuro; A 0 % / 98,7 %; B 47,9 % / 52,0 %; C 99,9 %;
D 100 % rosa RGB (213,0; 126,0; 147,7) frente a (212,4; 126,3; 147,0).
Región EXTRA (625 px): original 1,9 % rosa; D 0 %. Caja pecho/pajarita:
original 3 165 px rosa (12,8 %), D 2 817 (11,4 %). B deja agujero oscuro en la
camisa (970 px oscuros donde D es rosa en 1458; 406 en 724); C conserva caras
traseras de contorno (C−D 581–1 822 px). Paneles `s35_{full,head,chest,armhand,hip,legs,feet}.png`,
`s35_multipose_ABCD.png`, `s35_D_poses.png`, `s35_fullframe_orig_vs_D.png`.

**Pruebas.** `cd port; .\build.ps1 test`: 31 bloques, 231 727 comprobaciones,
0 fallos (`test_actor_scene` 15 253, 0 fallos; +12 090 de S-35). Cubren
frontales/traseras/degeneradas, orden descendente de buckets, LIFO
intra-bucket, profundidades fuera de rango y recorte, recuentos por pose y
fotograma (414: 296/247/72 buckets 428..488, 938; 428: 327/279/9 146..210, 969;
704: 334/268/13 144..208, 790), aislamiento de nivel/menú y lámparas/antorchas/
OVNI y no regresión de materiales/iluminación/animación.

**Residuales y limitaciones.** Fondo/encuadre/nivel (diff de imagen completa
770 497 px, heredado de S-33/S-19), tono de camisa en zonas sombreadas y ojo
más claro (S-33), pose 1458 no píxel a píxel (×2, redondeo x87, overrides
`obj+0xb8`, BP≥3225, slots 8–52), sin capturas del original en otras poses, sin
z-buffer global; consumidor estático de la tabla `0xC00` no localizado
(limitación heredada de S-34). Evidencias en `%TEMP%\s35\` (galería
`galeria_s35.html`) y `%TEMP%\s35_evidencias.zip`. S-35 pendiente de revisión
visual del usuario; S-33 sigue pendiente. Sin cambios de porcentajes
(MAP7 10/15 = 67 %, barra principal 10 % = 1/10).

### S-34: auditoría de integridad geométrica y reconstrucción del modelo original del anfitrión `tuxgex2_` (2026-12-21, solo investigación)

Detalle completo en
[`docs/reports/scene/S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md`](docs/reports/scene/S34_HOST_ACTOR_GEOMETRY_INTEGRITY_AUDIT.md).

**Qué se hizo.** Auditoría de solo lectura de la geometría original del
anfitrión `tuxgex2_` de MAP7 (`MAP7.DFX`), de su reconstrucción en el port DX11
y de la causa real de los defectos visuales de S-32/S-33. Sin cambios de código,
materiales, iluminación, escala, animación, jerarquía ni porcentajes.

**Veredicto de integridad.** El original está íntegro y coincide con el port:
334 vértices, 615 polígonos (506 planos `0x05FF` + 109 texturados `0x07FF`),
40 subpartes con partición exacta de los 334 vértices y padres coincidentes
(39/39 + raíz), 18 registros UV (`0xD01BC..0xD044C`, todos mode 0, layer 0,
base `0x808080`), 6 texturas (T319 92 pol., T441/T444/T446 4 cada una, T463 3,
T465 2), 0 índices inválidos y 0 polígonos con índice repetido. Anomalías
conservadas del original: pol. 554 y 556 de área 3D nula (v154/v155 duplicados),
cara duplicada `(205,206,208)` en pol. 347/567 y 8 grupos de posiciones
duplicadas. Los campos `+4=0` y `last_poly` (+6; suma 617) de subparte no los
usa la ruta de dibujo del anfitrión; los 388 polígonos mixtos no son defecto
porque el original transforma por vértice (`0x470f96` → `0x469e70`), igual que
`host_load_rig`/`host_anim_apply`.

**Causa real (render, no geometría).** La rama `0x471552` → `0x470f96` →
`0x425010` del original (a) descarta caras traseras con `det2d` (`0x46b6b5`):
emite si `det<0` y descarta si `det>=0`; en la pose 1458 emite 316 y descarta
299 (48,6 %); y (b) ordena por buckets de profundidad
`(z0+z1+z2)/12 + layer*2` (`0..0xBFF`, tabla de `0xC00` entradas con pares
`(cmd,next)` y LIFO por bucket). El port emite los 615 en orden de modelo
(`actor_scene.c` `emit_mesh`: `gex_emit_project` + `gex_emit_output_push`, sin
`emit_gate`/`emit_backfacing`), añade los actores después de `gex_emit_sort`
del nivel (`scene_level.c:870`) y no tiene z-buffer (`d3d11_pipeline.c`:
`CULL_NONE`, `DepthEnable=FALSE`, `DepthWriteMask=ZERO`, `DepthFunc=ALWAYS`).
El comentario S-19 de `scene_level.c` (“se conserva el orden del modelo”) es
incorrecto para el anfitrión.

**Simulación y métricas (pose 1458, 1024×768).** Variantes A (port: orden de
modelo sin culling), B (solo culling), C (solo buckets), D (culling + buckets
descendentes = emisor original), E (buckets ascendentes), F (sin culling,
profundidad). A reproduce los defectos; D y F salen limpias; B sigue sucia
(D−B = 5 913 px distintos) y E falla (D−E = 9 688 px): el original necesita
culling y orden. En A, 16 000/43 308 px de silueta (36,9 %) tienen ganador
trasero (cabeza/cuello 23,1 %, torso 34,6 %, cadera/cola 53,8 %, piernas
54,5 %, pies 26,8 %). Región HOLE (1 977 px): original real 91,5 % rosa / 0 %
oscuro; port real 2,4 % rosa / 95,7 % oscuro; sim A traje; sim D 100 % rosa.
Región EXTRA (1 843 px): original 0,8 % rosa; port 32,4 % rosa; sim A 100 %
rosa; sim D 0 %. IoU máscara rosa frente al original real: D 0,605, A 0,159,
port real 0,259. Polígonos traseros más visibles en A: 262 (T319 sub10, 906 px;
D muestra T463 frontal), 208 (T319 sub11, 480 px), 260 (T319 sub27, 544 px),
596 (sub34, 470 px), 200 (sub32, 384 px), 129 (sub20, 766 px).

**Evidencias locales.** `%TEMP%\s34\`: `tables_raw.txt`, `resumen_datos_s34.txt`,
`compare_out.txt`, `defects_out.txt`, capturas reales original/port, paneles
`s34_{full,head,chest,armhand,hip,legs,feet}.png`, `s34_panel_orders.png`,
variantes `sim_*.png`, galería `galeria_s34.html` y ZIP
`%TEMP%\s34_evidencias.zip`. Sin datos personales. Limitación: consumidor
estático de la tabla de buckets no localizado; dirección descendente y LIFO
inferidas por `0x425010` y confirmadas por simulación D vs E. Suite sin cambios
en código: 31 bloques, 219 637 comprobaciones, 0 fallos (repetida). Sin cambios
de porcentajes (MAP7 10/15 = 67 %, barra principal 10 % = 1/10). Diagnóstico
pendiente de revisión/aprobación del usuario antes de autorizar una corrección;
S-33 sigue pendiente de revisión visual.

### S-31: implementación D2/D3 — iluminación Q12 y color por vértice del anfitrión `tuxgex2_` (2026-12-16, renderer)

Detalle completo en
[`docs/reports/scene/S31_VERTEX_LIGHTING_IMPLEMENTATION.md`](docs/reports/scene/S31_VERTEX_LIGHTING_IMPLEMENTATION.md).

**Qué se hizo.** Se implementan en el port la iluminación Q12 por vértice y el
color por vértice del anfitrión `tuxgex2_` (D2/D3), solo en su ruta; farolas,
antorchas, OVNI y nivel conservan la emisión anterior. La fórmula es la de S-29
confirmada por S-30: `d_k = max(0, sar12(L_k·n))`, `i_c = min(0x1000, amb_c +
sar12(Σ M[c][k]·d_k))`, `lit_c = sar12(base_c·i_c)` y mezcla de atmósfera por
`fade` (0 en el fotograma 428), todo entero y sin transformar las normales.

**Datos y reconstrucción.** La normal es el byte `+6` del vértice de 12 B
indexando la tabla de 244 normales Q12 `0x558800` (FNV-1a `0x67AED074`); el
anfitrión usa 166 índices distintos sobre 334 vértices, máximo 241. La luz se
reconstruye de `imagen+0x748` (registro 0), con la traspuesta de la matriz de la
pose 0 y la rama de luz adjunta (`node+0xA0 != 0`, estado capturado en S-30);
el ambiente es `(80,80,80)` y la atmósfera del paso de actores `imagen+0x48 =
(8,6,36)`. Sin luz válida no se inventan datos: el anfitrión conserva la ruta
antigua.

**Color base.** Planos: `payload` crudo `0x00BBGGRR` (225,186,31 en la piel) sin
dividir ni pasar por la tabla antigua. Texturados: tinte S-28 `0xFF633942`
deshecho ×2 → `(198,114,132)`; la base real `[UV+0xC] = 0x808080` se valida
pero no se usa como base visible (limitación declarada: la camisa original mide
`(213,125,143)`). El resultado Q12 (tres colores independientes por triángulo)
se copia en `geometry.c` sin `min(2c,255)` mediante el nuevo flag
`GEX_EMIT_F_VERTEX_LIT 0x20u`; el alfa se conserva.

**Pruebas.** `port/build.ps1 test`: 31 bloques, 219 150 comprobaciones, 0
fallos (`test_actor_light` 1 577, `test_actor_scene` 2 676, `test_geometry`
7 057, `test_actor` 123). Cubren las 244 normales, los 166 índices del
anfitrión, casos de fórmula, límites, tres colores independientes, bases
plana/texturada/tinte, ausencia de doble tabla/doble iluminación, aislamiento
de farolas/antorchas/OVNI/nivel (642 triángulos ajenos sin flag ni tinte) y
comparación con los valores de S-30.

**Evidencias y validación.** Capturas reales DX11 del port en 960×540
(fotograma 428 y 429 con la cámara congelada en la muestra 429), galería HTML,
ZIP, mapas de diferencias, recortes por región y muestras RGB locales en
`%TEMP%\s31\` (no publicados): S-31 vs S-28 cambia 10 745 px solo en el
anfitrión (bbox `x[516..620] y[197..428]`, 0 fuera); 429 vs 428 solo anima
llamas (642 px). La fidelidad visual **no se declara aceptada** hasta revisión
del usuario: el port queda más oscuro que el original y persisten D4 (pose y
escala), D5, D6, el encuadre/menú y la base texturada S-28 frente a
`0x808080`. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 %
(1/10); D2/D3 implementados en código, aceptación visual pendiente.

### S-32: auditoría de pose, iluminación y materiales del anfitrión `tuxgex2_` (2026-12-17, solo investigación)

Detalle completo en
[`docs/reports/scene/S32_HOST_ACTOR_POSE_LIGHTING_MATERIALS_AUDIT.md`](docs/reports/scene/S32_HOST_ACTOR_POSE_LIGHTING_MATERIALS_AUDIT.md).

**Qué se hizo.** Investigación en lectura, sin modificar el renderer, la cámara,
el BSP, el cielo, el menú ni otros actores, para separar las causas reales de
las diferencias visuales del anfitrión `tuxgex2_` de MAP7 (pose/orientación/
escala, iluminación y materiales/texturas). Se usó la traza de 2 841 poses del
anfitrión en fotogramas 239..3224 (`%TEMP%\s32_probe13.log`,
`%TEMP%\s32_poses_p12.pkl`), el modelo real de `MAP7.DFX` (334 vértices, 615
polígonos, 40 subpartes), las texturas reales de `MAP7.VFX`, capturas DX11
nuevas del port y una reconstrucción analítica offline con la fórmula Q12 y la
luz real capturada.

**Pose y escala (Investigación A).** La pose estática del port
(`actor_pose_gex.h`) coincide exactamente (40/40 registros) con los fotogramas
410 y 443 del original, no con el 428 ni con la pose de `orig_ref.png`; el
original anima la pose por subpartes (matriz raíz constante `m=(-2559,3197,
-3197,-2559,0,0,4096)`, `p=(2850,175,22)` en las 2 841 poses; bucle idle de 33
fotogramas con 32 poses distintas; 245 poses distintas y 16 segmentos no-idle
en 239..3224). La referencia original `orig_ref.png` corresponde al segmento
1440–1468, con mejor ajuste geométrico en el fotograma 1458 (error 118,2).
`--actor-frame 1458` no anima el port: la captura es idéntica a la del 428 (0
píxeles distintos). La escala 3/4 de `actor_scene.c:454-455` no está
justificada: con la misma cámara, el original mide ~433 px de alto, el port
3/4 mide 329 px (−24 %) y a escala 1,0 proyecta 449 px (+4/+6 %). La hipótesis
de matriz traspuesta queda descartada (`actor_scene.c:437-439` coincide con
`0x4698b0`).

**Iluminación (Investigación B).** En los fotogramas 241..3846 la luz del
anfitrión es constante (`L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,
2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, ambiente
`(80,80,80)`, atmósfera `(8,6,36)`, `fade=0`; solo 239 no tiene luz adjunta y
240 tiene `fade=17`). La fórmula Q12 de S-30/S-31 es correcta: reproduce los
colores planos del original, que ya coinciden en el port. La luz no es la causa
de la diferencia de brillo.

**Materiales y color (Investigación C).** El modelo tiene 615 polígonos (506
planos + 109 texturados): T319 (92 pol., textura casi negra, mediana `(0,0,0)`)
es el traje/solapas/mangas; T463/T465 (5 pol., blancas con banda/V negra) son
camisa, cuello y pajarita, sin material aparte; T441/T444/T446 (12 pol.) son
ojos/cabeza. Todos los texturados llevan base real `[UV+0xC] = 0x808080`. El
port usa en su lugar el tinte S-28 `(198,114,132)` y, además, el flag
`GEX_EMIT_F_VERTEX_LIT` (`actor_scene.c:899`, `geometry.c:113-121`) le salta la
tabla `min(2c,255)`; el original aplica esa tabla ×2 a los texturados (no a los
planos). La prueba controlada base × tabla (modelo real, pose 1458, luz real,
texturas reales) da: camisa brillante original `(193,2 113,5 140,0)`, con base
real + tabla `(191,8 113,5 143,5)` (mejor caso; error L1 11,6 en la región
completa de camisa), con base real sin tabla `(84,6 45,2 27,3)` (0 píxeles con
R≥120), con tinte sin tabla —ruta actual del port— `(152,0 51,2 72,5)`
(captura DX11 real del port: `(148,9 50,6 73,5)`), con tinte + tabla `(234,5
102,6 144,1)`. El tinte S-28 compensaba a medias la falta del ×2. Queda sin
localizar la instrucción exacta donde nace el ×2 en los texturados del actor
(la ley efectiva está demostrada; se propone una traza corta en
`0x467d85..0x467dbf`/`0x46b6b1`).

**Propuesta (no implementada).** P1: base real `0x808080` + tabla `min(2c,255)`
solo en los texturados del anfitrión (p. ej. no marcar `GEX_EMIT_F_VERTEX_LIT`
en texturados; mantenerlo en planos) y retirar el tinte S-28 de la base visible.
P2: escala 1,0. P3: reproducción de la animación por subpartes (D4). P4: traza
del mecanismo del ×2. P5: correcciones documentales. Ninguna corrección se
declara resuelta hasta revisión y confirmación del usuario.

**Evidencias.** Capturas DX11 reales (`port428_new`, `port429_new`,
`port1458_new`), comparativas lado a lado y recortes de cabeza, chaqueta,
camisa+cuello+pajarita, brazos y piernas, variantes de color, hojas de poses y
galería HTML + ZIP en `%TEMP%\s32\` y `%TEMP%\s32_evidencias.zip` (locales, no
publicados, sin datos personales; las reconstrucciones analíticas están
etiquetadas como tales y no son imágenes generadas). Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

### S-33: implementación de materiales texturizados, escala 1,0 y animación por subpartes del anfitrión `tuxgex2_` (2026-12-20, renderer)

Detalle completo en
[`docs/reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md`](docs/reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md).

**Qué se hizo.** Se implementan en el port las tres correcciones demostradas por
S-32, solo en la ruta del anfitrión `tuxgex2_`; farolas, antorchas, OVNI y nivel
conservan su emisión.

**Fase 1 — Materiales texturizados.** Los 109 polígonos texturados leen la base
real `[UV+0xC] = 0x808080` y conservan la tabla `min(2c,255)` tras la
iluminación Q12 (no llevan `GEX_EMIT_F_VERTEX_LIT`); los 506 planos mantienen el
`payload` crudo `0x00BBGGRR` como base Q12 final y siguen saltando la tabla. Se
retira el tinte S-28 de la ruta visible (`actor_double_clamp` y
`actor_host_tint_base` eliminados; `GEX_ACTOR_HOST_TINT` queda como referencia
histórica). Captura DX11 real (pose 17, R≥120): camisa brillante
`(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original y
`(191,8 113,5 143,5)` de la reconstrucción offline; la captura S-32 anterior
daba `(148,9 50,6 73,5)`.

**Fase 2 — Escala 1,0.** Se elimina el bloque 3/4 de S-19 y la constante
`kAnchor`. Caja proyectada de 446–451 px de alto (+3/+4 % sobre ~433 px del
original; 3/4 daba ~329 px, −24 %). Posición, orientación y otros actores sin
cambios.

**Fase 3 — Animación por subpartes.** `actor_anim_gex.h` (generado de
`MAP7.DFX`, verificado byte a byte contra `s33_objdata.bin`): seno real
`0x646c20`, 40 padres de `inst+0x1c`, 8 clips idle reales (slots 0–7; 32, 28,
28, 27, 37, 28, 22 y 51 fotogramas) y planificación de 3 225 entradas BP 0–3224.
El reproductor `host_anim_*` de `actor_scene.c` reproduce `0x46fe16`:
`Rx(e0)*Ry(e1)*Rz(e2)`, producto Q12 con `sar 12` y wrap int16, traslación
`sar12(A*t)`, escala de columnas con redondeo floor, jerarquía
`Mw[i]=mul(Mw[padre],L[i])`, `Pw[i]=Pw[padre]+sar12(Mw[padre]*t)` y raíz
constante `(-2559,3197,0,-3197,-2559,0,0,0,4096)`, `(2850,175,22)`. Cronología:
BP 0–617 de la traza de escrituras; 618–3224 por coincidencia exacta de las 40
subpartes con las poses de S-32 (2 607/2 607, 73 ambiguas resueltas por
continuidad); BP≥3225 repite el bucle idle del clip 0 de 33 ticks como
extrapolación documentada. `poses[459..510]` es el clip 7 (idle de 51 frames),
no una T-pose. El emulador con floor reproduce las 2 841 poses capturadas; con
truncamiento el clip 7 solo coincidía en 3/52.

**Pruebas.** `port/build.ps1 test`: 31 bloques, 219 637 comprobaciones, 0 fallos
(`test_actor_scene`: 3 163 comprobaciones, 0 fallos, +487 sobre S-31). Cubren
base real y tabla solo en texturados, bypass en planos, aislamiento de 642
triángulos ajenos, proyección, 28 casos de reproductor con hash FNV-1a 64, raíz
constante, 410/443 == `actor_pose_gex.h` (40/40), 382 == pose 1458 en subpartes
clave, emisión real (`host_diff(410,443)=0`, `host_diff(428,429)=586`) y
aislamiento (`lamparas_diff=0`, `antorchas_geom=0`, `cache=0`).

**Validación visual real.** Capturas DX11 en `%TEMP%\s33\`: F1, F2 (428/429) y
12 de F3 que cubren los 8 slots idle (416, 428, 429, 443, 480, 724, 850, 875,
935, 1030, 1458 y 410 sin anfitrión por la compuerta S-18 <414, no modificada).
F3 443 vs F2 428 = 0 píxeles distintos; F3 428 vs F2 428 = 39 796 px todos dentro
de la caja del anfitrión y 0 fuera; 428 vs 429 cambia la pose del anfitrión y
las mismas llamas/antorchas (875 px fuera de la caja); 1458 alinea silueta y
materiales con `orig_ref.png` pero conserva diferencias de fondo/encuadre y
residual de entonación en zonas sombreadas. Comparativas, zooms de camisa,
cuello, pajarita, traje, cabeza, brazos y piernas, mapas de diferencias,
galería HTML (`galeria_s33.html`) y ZIP (`%TEMP%\s33_evidencias.zip`) locales,
sin datos personales. Incertidumbres documentadas: instrucción exacta del ×2,
ruta formal de redondeo x87, overrides `obj+0xb8=0x195c1a9e`, BP≥3225 y slots
8–52. La fidelidad visual **no se declara aceptada** hasta revisión del usuario.
Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

### S-30: captura dinámica de la iluminación del anfitrión `tuxgex2_` (2026-12-15, solo investigación)

Detalle completo en
[`docs/reports/scene/S30_RUNTIME_LIGHTING_CAPTURE.md`](docs/reports/scene/S30_RUNTIME_LIGHTING_CAPTURE.md).

**Qué se hizo.** Investigación de captura en ejecución, sin tocar el
ejecutable, el renderer ni el port. Se usó `tools/frame-trace/tracer.exe`
(breakpoints de hardware, solo `ReadProcessMemory`) sobre el ejecutable EU
(MD5 `692B12825003417CC4A5A9D4DB13EEBE`) en la copia de trabajo
`C:\GEX_REZ\SMOKE_H4A`.

**Captura.** En una misma sesión se para en `0x45FAE0` (el nodo del anfitrión,
posición `(2850,175,22)`, índice `+0x4F = 0`) y en `0x46ACD0` (sombreado por
triángulo). La luz propia del nodo, leída ya escrita, es:

```
L = (-2263, 3029, 1570, -1567, -3449, -1555, 1472, -2718, 2913)
M = ( 4096, 1381, 4080,  2377,  1108,  1968,  1525,  2746,   688)
amb = (80,80,80)   atm = (8,6,36)   fade = 0
```

La piel (`0x301FBAE1`) recibe **exactamente** ese juego de luces, y el nodo
inmediatamente anterior a cada sombreado es el del anfitrión: la cadena completa
se cierra en una sola sesión.

**Verificación.** Con esos valores, la fórmula de S-29 acierta **506 844 de
506 844** sombreados de vértice (**89 379 de 89 379** con color base distinto
de cero) en 764 fotogramas de otra sesión. Se confirma el contrato de
`0x46ACD0`: un color por triángulo y tres normales (`0x646820/828/830`) que
producen tres colores (`0x6474C4`, `0x6474C0`, `0x6474C8`).

**Correcciones a S-29.** El ambiente real es `(80,80,80)`: `FUN_00460678` lee
`*(arg0+4)` y en ejecución esa estructura contiene `0A 0A 0A`, no `E8 DD 00`.
La atmósfera del actor es `(8,6,36)` (`imagen+0x48`, copiada en `0x43DE0C`
antes de `0x471E5F`), no `(20,20,90)` (`imagen+0x40`, restaurada en `0x43DE4A`
para el paso de nivel). El `fade` en el sombreado es `0`.

**Colores.** 6 231 vértices de piel: media `(127,62,10)`, 73,0 % con R < 202 y
un vértice `(163,85,21)`, a 3 unidades de `(162,86,22)` medido en S-27. Con el
ambiente estático de S-29 nada podría bajar de `(101,79,0)` (luminancia 76,6),
pero S-27 mide p10 = 69: el valor estático queda refutado.

**Veredicto.** A. No se implementa el sombreado y D2/D3 no se declaran
resueltos. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 %
(1/10).

### S-29: traza completa de la iluminación por vértice del anfitrión `tuxgex2_` (2026-12-14, solo investigación)

Detalle completo en
[`docs/reports/scene/S29_VERTEX_LIGHTING_TRACE.md`](docs/reports/scene/S29_VERTEX_LIGHTING_TRACE.md).

**Qué se hizo.** Investigación de solo lectura, sin tocar código, tests,
assets, `.DFX`/`.VFX`, cámara, geometría, BSP, cielo ni orden de dibujo. Se
reconstruyó instrucción a instrucción la ruta de iluminación por vértice del
anfitrión de MAP7 y se contrastó con el port sin modificarlo.

**Ruta demostrada.** `0x46AA14`: `d_k = max(0,(L_k·n)>>12)`;
`i_c = min(0x1000, amb_c + (Σ M[c][k]*d_k)>>12)`; `c_c = (base_c*i_c)>>12`;
`c_c += ((atm_c-c_c)*fade)>>12`. La normal es la cruda del vértice
(`0x646820`, byte `+6`), no la de mundo de `0x46999C`, que solo elige la luz
del objeto. Las luces (`0x646860/66/6C`) y la matriz de color
(`0x646880..0x646890`) se copian en `FUN_0046056C` de un registro de 64 B y las
luces se rotan con `0x4698B0` antes de guardarse.

**Hallazgos.** La tabla de luces del nivel está en `imagen+0x748` (8 registros
de 64 B); las listas `+0x694`/`+0x70C` no son luces. El ambiente real es
`(1856,1760,0)` —no `(0,1760,1856)`— y la atmósfera `(20,20,90)` —no
`(36,6,8)`—. El anfitrión no está en la tabla de objetos: su índice
`nodo+0x4F` nace en 0 y solo lo cambian la carga de un registro de nivel o las
luces dinámicas por proximidad (`0x4B87xx`). El `fade` del actor es 0 (`z≈650`,
raíz en 6302,8): no recibe niebla. Y el 86,1 % de los 24 344 píxeles de piel
medidos tienen R < 202, el mínimo que impondría `min(2c,255)` con el ambiente:
**el actor no pasa por la tabla `0x555158`**, mientras el port la aplica a todo
y pinta `2*(payload//2)`, ~1,38× más claro que el original (`payload*i/4096`,
`i≈0,72`).

**Veredicto.** B: ruta demostrada, pero falta el parámetro dinámico concreto
(índice `nodo+0x4F` y, con él, `L0..L2` y `M` del fotograma 428). Cómo
obtenerlo: leer `0x646860`/`0x646880` en ese fotograma con el ejecutable
original en marcha; este host no tiene traza dinámica. No se implementa nada y
D2/D3 no se declaran resueltos. Sin cambios de porcentaje: MAP7 10/15 = 67 %,
barra principal 10 % (1/10).

> **Nota de rectificación (S-30/S-31).** El ambiente `(1856,1760,0)` y la
> atmósfera `(20,20,90)` de esta sección quedan rectificados por S-30: el
> ambiente real es `(80,80,80)` y el actor ve `(8,6,36)` (`imagen+0x48`), con
> `fade = 0`. El dato dinámico que faltaba se capturó en S-30 y S-31 implementó
> D2/D3 en la ruta del anfitrión; el registro original de S-29 se conserva en
> `docs/reports/scene/S29_VERTEX_LIGHTING_TRACE.md` con notas de rectificación.

### S-28: corrección del tinte de la camisa del anfitrión `tuxgex2_` (2026-12-13, corrección de renderer — D1)

Detalle completo en
[`docs/reports/scene/S28_HOST_ACTOR_SHIRT_TINT_FIX.md`](docs/reports/scene/S28_HOST_ACTOR_SHIRT_TINT_FIX.md).

**Qué se hizo.** Se corrige el único defecto de material que S-27 dejó
demostrado: `GEX_ACTOR_HOST_TINT` valía `0xFF636942` (bytes `0x63,0x69,0x42`) y
producía `(198,210,132)`; el valor medido exige `0xFF633942` (bytes
`0x63,0x39,0x42`), que produce `(198,114,132)`. El error fue escribir el canal
verde decimal (`57 = 0x39`) como si fuera hexadecimal (`0x69`). No se toca la
decodificación del `payload`, no se añade ninguna compensación y no cambia ningún
otro material.

**Usos comprobados.** La constante solo llega al anfitrión
(`actor_scene.c:603`); farolas, antorchas y OVNI usan `GEX_ACTOR_NO_TINT`, y el
tinte se aplica únicamente a los polígonos texturados.

**Pruebas.** Nueva regresión `check_host_tint()`: 109 texturados con el tinte,
0 con otro valor; pipeline `0xFFC67284` presente y `0xFFC6D284` ausente; 634
texturados ajenos sin tinte; 0 triángulos con el tinte fuera del anfitrión entre
los 3079 de la escena. `test_actor_scene` 1313 → **1323, 0 fallos**; suite
completa **216 136 comprobaciones, 0 fallos**.

**Validación visual.** Captura DX11 a 960×540 con la cámara congelada en la
muestra 429 y el fotograma 428, igual que S-27. Diferencia píxel a píxel: **759
píxeles, todos con R y B intactos y el verde scaled por 114/210 (±1)**, en la caja
`x[547..587] y[203..327]` (camisa). Los siete colores planos conservan recuento y
caja exactos. Tono de la camisa frente al original: G/B 0,864 vs 0,874 (Δ 1,2 %),
R/G 1,737 vs 1,704 (Δ 1,9 %); la luminancia queda un 8 % por debajo, que es el
término de luz que falta (D2/D3). La referencia original se recuperó de la
comparativa de S-19 tras la limpieza de `%TEMP%` y se verificó idéntica
(componente rosa: 2730 px, `x[627..666] y[320..402]`, media `(213,125,143)`).

**Veredicto.** D1 cerrado técnicamente. Sin cambios de porcentaje: MAP7 10/15 =
67 %, barra principal 10 % (1/10). Siguen pendientes D2/D3 (color por vértice),
D4 (escala 3/4 y pose), D5 (z-buffer de actores) y D6 (grupos azul/púrpura). La
fidelidad visual del anfitrión **no** se declara aceptada: queda a la revisión del
usuario sobre `%TEMP%\s28\`.

### S-27: auditoría de fidelidad visual del anfitrión `tuxgex2_` (2026-12-13, solo investigación)

Detalle completo en
[`docs/reports/scene/S27_HOST_ACTOR_VISUAL_FIDELITY_AUDIT.md`](docs/reports/scene/S27_HOST_ACTOR_VISUAL_FIDELITY_AUDIT.md).

**Qué se hizo.** Auditoría de solo lectura del anfitrión de MAP7 con capturas
reales: DX11 del fotograma 428 (960×540, cámara congelada en la muestra 429) y
referencia original EU (1024×768). Se auditó por separado cabeza/hocico/cresta,
ojos, smoking/camisa/corbata, manos, piernas, pies y cola, con un mapa
subparte → región de pantalla de las 40 subpartes y 615 triángulos, y se midió el
color por material en las dos capturas. No se ha modificado código, assets,
`.DFX`/`.VFX`, geometría, iluminación, materiales, cámara, BSP ni cielo.

**Defectos demostrados.**

1. **El tinte de la camisa está mal escrito.** `GEX_ACTOR_HOST_TINT` vale
   `0xFF636942`, cuyos bytes son `(0x63,0x69,0x42)` → `min(2c,255)` =
   `(198,210,132)` (verde claro). El valor medido y documentado era
   `(198,114,132)`, que exige `0xFF633942`. En la captura hay 336 px exactos
   `(198,210,132)` en la camisa; el original da `(213,125,143)`. Es un defecto
   de material de un byte, independiente de la luz.
2. **No hay color por vértice.** El emisor repite un color plano a los tres
   vértices (`actor_scene.c:761`). Medido: la piel del original tiene 11 761
   colores distintos (sd de luminancia 21,9), el verde 4 391 (sd 27,4) y la
   camisa 2 225 (sd 9,8); en el port cada material tiene **un solo color exacto,
   sd 0**.
3. **El brillo no está modulado.** Media de la piel: original `(151,81,22)`,
   port `(224,186,30)`. Los factores necesarios `(0,67; 0,44; 0,73)` están todos
   en `[0,1]`, así que la fórmula Q12 demostrada en S-22 los alcanza sin
   constantes inventadas.
4. **Escala 3/4 y pose de la escultura** (ya documentado en S-19): el actor del
   port mide 105×232 px y va de frente; el original está en perfil 3/4. La
   orientación no se puede atribuir sin conocer el fotograma de la captura
   original; la escala sí está demostrada.
5. **Orden por profundidad sin z-buffer de actores** (S-19 §3.5), sin cambios.

**Hipótesis abiertas.** Los grupos azul `(0,104,154)` y púrpura `(78,0,136)`
caen en zonas oscuras o verdes del original; ni la luz (que solo oscurece) ni el
ambiente lo explican por sí solos, y sin traza no se puede leer `M`, `atm`,
`fade` ni el estado del fotograma 428. Queda abierto, no se declara defecto.

**Qué falta para el sombreado.** La fórmula y casi todos los parámetros están
disponibles: el byte `+6` del vértice indexa la tabla estática `0x558800` (244
normales unitarias Q12; `tuxgex2_` usa 166 índices, máximo 241), el ambiente del
nivel es `(R,G,B) = (0,1760,1856)`, la matriz de color sale de `imagen+0x18..0x30`,
la atmósfera del actor es `(36,6,8)` y el port ya construye la matriz del objeto y
el generador de niebla. Falta exponer la normal en el contrato de `actor.c`,
conectar la rama por vértice y el `fade` real (que exige traza).

**Veredicto.** Auditoría cerrada. Sin cambios de porcentaje: MAP7 10/15 = 67 %,
barra principal 10 % (1/10). La fidelidad visual del anfitrión **no** se declara
aceptada: queda a la revisión del usuario sobre las capturas locales
(`%TEMP%\s27\`).

### S-26: corrección del orden de canales del `payload` de los actores (2026-12-13, corrección de renderer)

Detalle completo en
[`docs/reports/scene/S26_ACTOR_PAYLOAD_CHANNEL_ORDER_FIX.md`](docs/reports/scene/S26_ACTOR_PAYLOAD_CHANNEL_ORDER_FIX.md).

**Qué se hizo.** Se aplica en `port/src/scene/actor_scene.c` la conclusión de
S-25: el color del polígono plano es `0x00BBGGRR` (`byte0 = R`, `byte1 = G`,
`byte2 = B`). La decodificación pasa a `actor_payload_color`, conserva la
división entre 2 y deja que `geometry.c` aplique una sola vez la tabla
`min(2c,255)`. No se toca ninguna otra parte del renderer.

**Hallazgos y resultado.**

1. **Interacción demostrada:** con `0x301FBAE1` = `(225,186,31)`, la emisión
   entrega `(112,93,15)` y la tabla devuelve `(224,186,30)`; sin dividir la
   tabla satura a `255`, y dividiendo dos veces se pierde la compensación.
2. **Los siete grupos del anfitrión** producen el color del motor en emisión y
   tras el pipeline; el recuento de píxeles y las cajas de las capturas son
   idénticos antes y después, solo con los canales reordenados.
3. **Regresiones:** 545 comprobaciones nuevas (768 → 1313) en dos niveles, con
   límites, canales iguales o cero y detección explícita de una futura
   inversión R/B. `port/build.ps1 test`: 0 fallos en toda la suite.
4. **Validación visual:** captura DX11 a 960×540 con la cámara congelada en la
   muestra 429 y el fotograma 428 de S-24. Manos y pies pasan de cian a
   naranja/amarillo del motor, la cresta a rojo y el hocico/vientre a azul; el
   smoking no cambia.

**Veredicto.** Corrección técnica cerrada. La aceptación visual queda pendiente
de que el usuario revise las capturas locales (`%TEMP%\s26\`). Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10). Sigue pendiente el
sombreado por vértice del original (el naranja plano del port no alcanza el
`(161,80,11)` iluminado) y el z-buffer de actores.

### S-25: cargador y expansor de `tuxgex2_` y origen del color base efectivo (2026-12-12, solo investigación)

Detalle completo en
[`docs/reports/scene/S25_MODEL_LOADER_EFFECTIVE_COLOR_TRACE.md`](docs/reports/scene/S25_MODEL_LOADER_EFFECTIVE_COLOR_TRACE.md).

**Qué se hizo.** Auditoría del cargador `.DFX`, de la tabla de relocalización y
del expansor de polígonos del modelo, siguiendo la ruta archivo → imagen →
comando → `FUN_00425010`/`FUN_004258BD` → `FUN_0046ACD0`, sin tocar renderer,
ejecutable, `.DFX`/`.VFX` ni assets.

**Hallazgos medidos.**

1. **El `payload` no cambia en carga.** La tabla de relocalización de MAP7 tiene
   25 620 entradas; 109 caen en `polígono+8` y son exactamente los polígonos
   texturados (punteros UV). Ninguno de los 506 colores no texturados se
   relocaliza ni se reescribe: llegan a memoria byte a byte.
2. **Tampoco cambia en la preparación.** `FUN_00471552` recorre los polígonos y
   `FUN_00425010` (o su gemela `FUN_004258BD`) copia el `payload` verbatim a
   `0x6474C4` y el resultado a `cmd+8`. La rama `flags & 8`, que copiaría el
   color sin luz, no se ejecuta en ningún polígono (`0x05` ×506, `0x07` ×109).
3. **Orden de canales demostrado.** `FUN_0046ACD0` usa `0x6474C4/C5/C6` como
   R/G/B, con ambiente `0x646BC0/0x647568/0x64755C` y niebla
   `0x6468A0/0x647574/0x647560`. El dword del `payload` es `0x00BBGGRR`
   (`byte0 = R`), no `0x00RRGGBB`.
4. **El grupo problemático es naranja en el motor.** `0x301FBAE1` =
   `(225,186,31)`; el port lee `(31,186,225)`. La mano original medida
   `(161,80,11)` es la base multiplicada por `(0,716; 0,430; 0,355)`, factores
   ≤1: no hace falta ninguna rampa de luz.
5. **No hay diferencia estructural entre grupos.** `0x301FBAE1` (255),
   `0x301F9000` (146) y `0x309B6800` (54) comparten flags, comando de `0x20` B
   y función de luz; 388 de 615 polígonos cruzan subpartes y el grupo no es una
   región contigua. Solo cambia el valor del `payload`.
6. **Residual de subparte.** Los 40 registros tienen `+4 = 0`; `+6` vale −1 en
   tres y `(+6 + 1)` suma 617 en los 37 restantes; los rangos `+8/+A`
   particionan los 334 vértices. El port asigna por rango de vértices y dibuja
   los 615 polígonos; no afecta al color.

**Veredicto.** Origen del color base demostrado: ni reescritura del `payload`
ni rampa de luz; el defecto es el intercambio R/B del port. No se modifica el
renderer: el arreglo se propone como S-26, con capturas y aceptación del
usuario. Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 %
(1/10). Línea base: 572 + 15 checks, 0 fallos.

### S-24: matriz del nodo, descriptor de comandos y medición de la ruta de color (2026-12-11, solo investigación)

Detalle completo en
[`docs/reports/scene/S24_ACTOR_NODE_MATRIX_AND_RUNTIME_MEASUREMENT.md`](docs/reports/scene/S24_ACTOR_NODE_MATRIX_AND_RUNTIME_MEASUREMENT.md).

**Qué se hizo.** Auditoría estática de los dos escritores que S-22 dejó abiertos
(`[obj+8]+0xE0` y `obj+0x24`), comprobación de las vías de medición dinámica
disponibles y revisión de las dos hipótesis de S-23 para el grupo
`0x301FBAE1`, sin tocar renderer, ejecutable, `.DFX`/`.VFX` ni assets.

**Hallazgos medidos.**

1. `[obj+8]+0xE0` es un **puntero** a una única matriz `3×3 int16` estática en
   `0x65CD60` (BSS), instalada por el constructor de nodo `FUN_004046CC`
   (`0x404ADC–0x404AE2`) y rellenada por `FUN_0046DD40`. No es una matriz por
   nodo ni un escalar. `obj+0x24` es el descriptor de comandos del slot de doble
   búfer, escrito en `0x424B7F` dentro de `FUN_00424A93`.
2. **Medición dinámica: no disponible.** `rea doctor` no encuentra Hopper,
   Ghidra ni IDA; `rea execute-rizin-command` responde `capability_unavailable`
   (`ERR_REA_WINDOWS_NATIVE`) y `rea debug-with-rizin` exige Linux (`/proc`).
   Sin traza no se pueden leer `0x6474C4`, `0x646854`, `0x6468A0` ni el estado
   de mezcla del fotograma 428.
3. **El alfa `0x30` no mezcla:** el emisor escribe `+0xB = 0x30` como constante
   y `FUN_0046ACD0`/`FUN_0046AA14` solo tocan los bytes RGB. La hipótesis (a)
   de S-23 queda descartada.
4. **El emisor por defecto del actor es `FUN_00425010`** (`[g+0x4C9C]`): los 506
   polígonos no texturizados (flags `0x05`) toman la rama de tres colores por
   vértice; `FUN_0042D6D7` (bit `0x100`) es una variante y su op 5 solo aplica
   con `flags & 1 == 0`. El `payload` es el color **base**.
5. **La atmósfera del actor está en el registro del nivel** (`[g+4]+0x48..4A =
   36,6,8`; `+0x40..42 = 90,20,20`) y la fórmula multiplicativa no puede subir
   el rojo por encima de 90. Por tanto el color base efectivo de los 255
   polígonos de `0x301FBAE1` no es el `payload` del fichero (H1); la vía de una
   niebla cálida (H2) exigiría un registro no documentado.
6. La cifra `(224,111,47)` de S-19 **no aparece** en las capturas archivadas; el
   naranja real del actor es ≈`(161,80,10)` y el cian del port `(30,186,224)`.

**Veredicto.** Escritores localizados y demostrados; alfa descartado; el grupo
`0x301FBAE1` queda acotado a un único punto (el color base efectivo en
ejecución). No se modifica el renderer. Sin cambios de porcentaje: MAP7
10/15 = 67 %, barra principal 10 % (1/10). Línea base: 572 + 15 checks, 0 fallos.

### S-23: constructor de la lista expandida de polígonos del actor (2026-12-10, solo investigación)

Detalle completo en
[`docs/reports/scene/S23_ACTOR_EXPANDED_POLYGON_CONSTRUCTOR.md`](docs/reports/scene/S23_ACTOR_EXPANDED_POLYGON_CONSTRUCTOR.md).

**Qué se hizo.** Auditoría estática del despacho de dibujo por objeto, sin tocar
renderer, `.DFX`/`.VFX` ni assets: se siguió `FUN_0043DC3A → FUN_00471E5F →
FUN_00471552 → FUN_004258BD/FUN_00425010`, se verificaron los argumentos reales
del emisor y su epílogo, y se comprobó el recorrido del dword de color desde el
`payload` hasta el comando.

**Hallazgos medidos.**

1. La lista expandida es una **lista de comandos** emitida en el descriptor
   `obj+0x24` `{cuenta, cursor, fin}` y encadenada por código de profundidad en
   una tabla de `0x6000` B (`0x64FF00 + obj->0x14 · 0x6000`, `0xC00` entradas de
   8 B). El emisor se invoca **por puntero** (`+0x4C98 = 0x4258BD`,
   `+0x4C9C = 0x425010`, instalados por `FUN_0043DC3A`), lo que explica sus
   0 llamadores directos.
2. `FUN_00471E5F` carga la matriz de luz del nodo (`+0x88..+0x98`) y el pivote de
   `[modelo+4]`; `FUN_00471552` recorre subpartes (24 B) y polígonos (12 B) y
   llama al emisor con el descriptor de comandos `{cuenta, cursor, fin}`.
3. **Color base:** el polígono plano copia su `payload` verbatim a `0x6474C4`;
   el texturado usa `[registro UV+0xC] = 0x34808080`. No hay tabla de materiales
   ni remapeo intermedio.
4. **Orden de canales demostrado:** el dword llega sin reordenar a `cmd+8` y
   Glide lo interpreta como `0xAARRGGBB`; el byte alto (`0x30`/`0x34`) es alpha.
   La lectura `0x00RRGGBB` del port es correcta y no queda permutación pendiente.
   *(Rectificado por S-25: el orden real es `0x00BBGGRR`, `byte0 = R`; el port
   intercambia R/B.)*
5. El grupo `0x301FBAE1` es `(31,186,225)` con el orden ya demostrado y la
   fórmula es multiplicativa: no puede alcanzar `(224,111,47)`. El defecto está
   en el color base que usa el original para esos 255 polígonos (mezcla alfa del
   `0x30` o remapa de material), medible solo en ejecución.
   *(Superado por S-25: el grupo es naranja `(225,186,31)` y la mano medida
   `(161,80,11)` es su versión iluminada; no hay mezcla alfa ni remapeo.)*

**Veredicto.** La construcción y el `payload → color base` quedan cerrados; el
color efectivo del grupo anómalo y los parámetros del fotograma 428 no se pueden
medir sin traza dinámica. No se modifica el renderer. Sin cambios de porcentaje:
MAP7 10/15 = 67 %, barra principal 10 % (1/10).

### S-22: color por vértice y `shade` del actor de MAP7 (2026-12-09, solo investigación)

Detalle completo en
[`docs/reports/scene/S22_VERTEX_COLOR_LIGHTING.md`](docs/reports/scene/S22_VERTEX_COLOR_LIGHTING.md).

**Qué se hizo.** Auditoría estática de la ruta de color, sin tocar renderer,
`.DFX`/`.VFX` ni assets: desensamblado completo de `FUN_004258BD` y de los
evaluadores de luz `FUN_0046AA14` (un vértice) y `FUN_0046ACD0` (tres vértices),
localización de los escritores de todos los parámetros de luz, volcado de la
tabla de normales `0x558800` desde `.data` del ejecutable y volcado de los
registros de vértice, polígono y UV de `tuxgex2_` con sondas C.

**Hallazgos medidos.**

1. La fórmula de color está **demostrada** y es punto fijo Q12, por canal:
   `d_k = max(0,(L_k·n)>>12)`; `i_c = min(0x1000, amb_c + (Σ M[c][k]·d_k)>>12)`;
   `c_c = (base_c·i_c)>>12`; y después
   `c_c += ((atm_c − c_c)·fade)>>12`. La luz **solo oscurece**; el término de
   atmósfera es el único que puede aclarar o teñir. No existe
   `color × shade / 255`.
2. El `shade` (`vértice+6`) es un **índice de normal**, no un brillo. La tabla
   `0x558800` es una esfera estática de **244 normales unitarias Q12** de 8 B por
   entrada (índices 0..243), inicializada en `.data`; `tuxgex2_` usa 166 índices
   distintos con máximo 241. El emisor `FUN_004258BD` carga esas normales por vértice y llama a
   `FUN_0046ACD0`.
3. La ruta del actor (`FUN_00470F96 → 0x469E70`) **no calcula color**: transporta
   tres colores ya presentes en el polígono expandido de 24 B. Por tanto el color
   se resuelve en el constructor `obj[+8][+0xE0]`, que **sigue sin localizarse**
   (20 escritores de `+0xE0` revisados sin atribución).
4. Registro de polígono de 12 B confirmado: `int16 v0,v1,v2; u8 normal plana;
   u8 flags; u32 payload`. Banderas `0x05` (506 polígonos) y `0x07` (109). El
   bit `0x02` marca texturizado: el payload es un **offset a un registro de UV de
   16 B** cuyo `+0xC` es el color, constante `0x34808080` (gris). Sin ese bit el
   payload es un dword de color que el port lee como `0x00RRGGBB`; S-25
   demuestra que el orden real es `0x00BBGGRR` (`byte0 = R`).
   *(Aplicado por S-26: `actor_scene.c` decodifica ya `byte0 = R`.)*

**Veredicto.** El mecanismo queda reconstruido y el `shade` identificado; la
causa del tono del grupo `0x301FBAE1` no se cierra porque la luz es multiplicativa
y el constructor no está localizado. No se modifica el renderer: implementar con
luz/atmósfera no medidas sería introducir constantes arbitrarias. Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

### S-21: fidelidad de material, color e iluminación del actor de MAP7 (2026-12-08, solo investigación)

Detalle completo en
[`docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md`](docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md).

**Qué se hizo.** Auditoría estática de la ruta de dibujo de actores, sin tocar
renderer, `.DFX`/`.VFX` ni assets: volcado literal de la tabla `0x555158`,
desensamblado de `FUN_00471552` y su llamador `FUN_00471E5F`, y volcado del
descriptor de modelo de `tuxgex2_` y del `shade` por vértice.

**Hallazgos medidos.**

1. La tabla de `0x555158` **no es una paleta de color/luz**: es un `float` por
   entrada con valor `min(2*i,255)` (0→0,0; 1→2,0; 128→255,0). Es una rampa de
   brillo x2, exactamente la que `geometry.c` ya reproduce. No aporta tono.
2. `FUN_00471552` **no resuelve color**: consume un registro de **triángulo ya
   expandido** (tres posiciones absolutas + tres colores por vértice en
   `+0x14/+0x18/+0x1C`) que construye aguas arriba `instancia+8 → +0xE0`; ese
   constructor (pose + material/luz) es el verdadero objetivo pendiente y **no se
   localizó** en S-21.
3. El descriptor de modelo de `tuxgex2_` **no lleva paleta**: `+0x08`, `+0x0C` y
   `+0x2C` son cero; `+0x20` no son normales por vértice; `+0x28 = 0x15B86` apunta
   a más geometría, no a una tabla de 256 colores.
4. El campo `shade` por vértice (`vértice+6`) es sombreado real (varía dentro de un
   mismo polígono; el grupo `0x301FBAE1` tiene 227/53/240) y el port lo ignora.

**Veredicto.** La hipótesis de S-19 de una tabla de color de 256 entradas en
`0x471552` queda **descartada**. El defecto de tono del grupo `0x301FBAE1`
(cian `(31,186,225)` en el port frente a naranja en el original) no se resuelve
con ninguna permutación global ni con la tabla de brillo: procede de la resolución
por vértice de material/luz. No se implementa una corrección a ojo; se propone una
paleta **medida** como aproximación para una sesión futura. Sin cambios de
porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

**Rectificación posterior (S-22, 2026-12-09).** El punto 4 y el veredicto anterior conservan el registro histórico de lo que se creyó en S-21, pero su interpretación de `shade` como sombreado/intensidad queda **corregida**: el byte `vértice+6` es un índice de normal de la tabla `0x558800` (244 normales unitarias Q12). No existe `color × shade / 255`; la iluminación real es la fórmula Q12 reconstruida en el bloque S-22 anterior. La propuesta de paleta medida de siete grupos también queda retirada como siguiente paso previsto. Véase [`docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md`](docs/reports/scene/S21_MAP7_MATERIAL_COLOR_FIDELITY.md) §13 y el [informe S-22](docs/reports/scene/S22_VERTEX_COLOR_LIGHTING.md).

### S-20: auditoría de compatibilidad con pcrecomp (2026-12-08, solo investigación)

Detalle completo en
[`docs/reports/S20_PCRECOMP_COMPATIBILITY_AUDIT.md`](docs/reports/S20_PCRECOMP_COMPATIBILITY_AUDIT.md).

**Qué se hizo.** Auditoría de investigación, sin tocar renderer, arquitectura,
ejecutable ni assets: se auditó primero el port (estado S-19, cadena
`.DFX`/`.VFX` → BSP → emisor → DX11), después `sp00nznet/pcrecomp`
(HEAD `a23ba8b`, MIT) leyendo código y documentación, y por último se midió la
API gráfica real del ejecutable con sus propias herramientas.

**Hallazgos medidos.**

1. `GEX3D.EXE` (EU, SHA-256 `d0932549…3886`): **132 imports de 7 DLL**, con
   **38 funciones de `glide2x.dll`** y **cero** de `DDRAW`/`D3D*`/`OPENGL32`.
   Gex renderiza **solo con Glide 2.x**; no hay backend Direct3D que activar.
2. **pcrecomp no implementa Glide** en ninguna parte (0 coincidencias de
   `glide`/`3dfx`/`Voodoo` en 385 ficheros). Su `gpu3d`/`d3d6`/`win32hle`
   se enganchan a COM de Direct3D/DirectDraw, que el ejecutable no usa.
3. `tools/disasm/callgraph.py` con nuestras cotas reproduce **exactamente**
   nuestro grafo: **5 090 aristas, 0 diferencias**. Validación de
   reproducibilidad, no cobertura nueva.
4. `tools/pe/debug_symbols.py`: 0 % de atribuciones (release sin asserts).
5. `lift32.py`/`disasm32.py` no ejecutables aquí (falta Capstone y no se
   instaló): calidad del lifting **no medida** y no afirmada.
6. La única carencia real del port que `gpu3d` modela es la **cadena de
   mipmaps** (`d3d11_texture.c` usa `MipLevels = 1`); se resolvería como
   trabajo propio, no integrando pcrecomp.

**Veredicto.** No se integra. La intersección útil es documental
(`docs/GPU3D.md` como lista de comprobación de estados de z para el pendiente
de *depth buffer* de S-19). Los pendientes de S-19 siguen abiertos y los
porcentajes no cambian: MAP7 10/15 = 67 %, barra principal 10 % (1/10).

### S-19: fidelidad visual de los actores dinámicos de MAP7 (2026-12-07/08)

Detalle completo en
[`docs/reports/scene/S19_MAP7_ACTOR_FIDELITY.md`](docs/reports/scene/S19_MAP7_ACTOR_FIDELITY.md).

**Método.** Auditoría contra la captura real del menú original de PC
(1024×768, `GEX3D.EXE` con nGlide + `gdigrab`), comparando cajas, medias de
color de región (el muestreo de Glide es 16 bits con dithering) y los datos del
`.DFX`. No se ajusta ningún color a ojo: cada constante sale de una medida y
cada medida está en el informe.

**Siete correcciones.** (1) `gex_emit_project` copia **tres** colores y
`actor_scene.c` pasaba `&p->color`: los vértices 1 y 2 leían los dwords
siguientes del registro y salían casi negros — el "moteado" de S-18. (2) Los
planos del actor se emitían con **textura 0**, y el atlas del nivel contenía la
textura 0 del `.VFX` (un muro gris) que el shader multiplicaba sobre la piel:
se introduce el centinela `GEX_ACTOR_NO_TEXTURE` (`0x3FFF`). (3) El "smoking
deformado" era el **orden**: se probaron bucket descendente, ascendente y orden
del modelo, y solo el del modelo deja hocico, cuello y manos por encima. (4) El
**ancla** vuelve a ser el origen de la pose `(2850,175,22)` (proyecta a los
pies, `(634,598)` de 1024×768); la retroproyección de S-18 caía en la esquina
del encuadre. (5) La pose trazada es la de la **escultura `gex_____`** e
incluye su escala de objeto: el anfitrión salía **1,35× grande** (206×450 px
frente a 148×333 del original) y se corrige con **3/4 sobre el ancla**
(150×330 px, dentro de 2 px del original). (6) Los texturados del anfitrión no
van en blanco: la camisa `463`/`465` es blanca en el `.VFX` y sale **rosa**
`(198,114,132)` en la referencia, así que se aplica el factor medido
`(0,78/0,45/0,52)` (`GEX_ACTOR_HOST_TINT`). (7) La llama de `tork____` estaba
187 unidades por debajo de su sitio y de canto: el vector local `+0x0C` de las
subpartes de llama (`(0,-17,187)` y `(0,-12,187)`) no se aplicaba y los quads
`mode = 1` no se dibujaban como billboard. Ahora el vector se lee y se suma
antes de girar, y esos triángulos se proyectan sobre el plano de la cámara: la
llama queda sobre la boca con 534 y 440 px² de área proyectada.

**Antorchas y farolas.** Sus posiciones y su geometría son correctas (dos
antorchas `tork____` en `(4098,585,384)` y `(4098,-284,384)`; cuatro farolas
`slim____` en `(3640,1270,97)`, `(4276,-1094,97)`, `(5766,3325,-290)` y
`(6272,2599,-290)`; 38 y 95 polígonos por instancia). Con el pivote y el
billboard la llama ya está sobre la boca; el tono queda más claro que el
original (`(183,136,66)` frente a `(170,83,56)`) y el poste de la farola es
grueso y oscuro en el original y fino y verde en el port. Ambas diferencias
apuntan a la modulación de material/luz del motor, no a la geometría.

**Pendientes documentados.** La tabla de color/luz del motor que resuelve los
siete colores planos (uno de ellos, `0x301FBAE1`, sale cian donde el original es
naranja), la pose del propio `tuxgex2_` (la actual es la de la escultura y por
eso el actor mira al público) y el tono final de la llama y del cesto. Pruebas:
`test_actor_scene` 768 comprobaciones y `test_actor` 103, sin fallos. Sin
cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % = 1/10.

### S-18: actores dinámicos de MAP7 en el port DX11 (2026-12-05)

Detalle completo en
[`docs/reports/scene/S18_MAP7_ACTORS.md`](docs/reports/scene/S18_MAP7_ACTORS.md).

**Método.** S-18 reabre la conclusión de S-17 sobre el OVNI y audita los actores
del menú con evidencia nueva: la tabla de objetos de 48 B del `.DFX`, un volcado
en ejecución de las subpartes del anfitrión y una traza de 280 muestras de la
órbita del OVNI. No se estima ninguna posición a ojo y no se toca la cámara, la
geometría, el cielo ni las texturas ya validados.

**Anfitrión.** El Gex animado es `tuxgex2_` de `MAP7.DFX` (clase `0xCD068`,
modelo `0xCD0CC`): **334 vértices, 615 polígonos, 40 subpartes**, radio 298,
texturas `319/441/444/446/463/465` y 506 polígonos con color plano del payload.
La escultura central `gex_____` de `(2850,175,22)` es estática y no es el
anfitrión. **Corrección a S-17:** las clases de personaje **no** tienen una
subparte. La pose idle se reconstruye desde un volcado de **40 registros de
32 B** (base 3×3 Q12 por columnas + 3 `int32` de posición de mundo) y se aplica
a los vértices locales de `tuxgex2_`. Su ancla **(2641,99,0)** se obtiene
retroproyectando el apoyo de los pies de la referencia, `(480,364)` en 512×384,
sobre el plano `z=0` con la cámara medida del fotograma 428; es una
**reconstrucción documentada**, no una lectura de runtime (el anfitrión lo
coloca el código del jugador y no está en la tabla de objetos).

**OVNI.** Sí existe: `dork____` (clase `0xD0834`, modelo `0xD0884`, 96
vértices, 186 polígonos, 1 subparte, radio 715). Registro `0x988C` en
`(8692,-11413,-398)` con `yaw = -2048`. La traza devuelve **280 muestras
únicas** (32 848–59 980 ms, 25 Hz): primer pase de 121 muestras (290
fotogramas), **hueco de dibujo de 14,57 s** (874 fotogramas) y segundo pase de
159 muestras (381 fotogramas). El port mapea `muestra = (frame-414)·5/12`; el
OVNI se dibuja en 414–703, desaparece en 704–1577 y vuelve en 1 578–1 958. La
primera muestra coincide con el final del vuelo (fotograma 414).

**Farolas y antorchas.** Cuatro `slim____` en `(4276,-1094,97)`,
`(5766,3325,-290)`, `(6272,2599,-290)`, `(3640,1270,97)`: son farolas, no el
anfitrión (corrección a S-17). Dos `tork____` en `(4098,585,384)` y
`(4098,-284,384)`, con el flipbook `565..569`/`570..574` que avanza una textura
por actualización desde el fotograma 414.

**Implementación.** `gex/actor_scene.h` + `actor_scene.c` (mallas, pose,
órbita, flipbook y color del payload), con los datos generados
`actor_pose_gex.h` y `actor_orbit_dork.h`. La capa se emite después del nivel y
del menú; el sufijo se retira antes de re-emitir y `actor_triangles` se resetea
al reconstruir la emisión. El reloj avanza con la trayectoria y, con el menú
detenido, solo se re-emite la capa de actores. La aplicación prioriza las 43
texturas de actor en el atlas y añade `--actor-frame N` para capturas
reproducibles.

**Verificación.** `test_actor_scene` con **741 comprobaciones**: recuentos (615
+ 380 + 76 + 186), puerta del reloj (0 actores en el 413; 1 257 en el 414),
ancla del anfitrión `x=[414..567] y=[74..381]`, hueco del OVNI en el 704
(1 071 triángulos) y flipbook (414: 565/570; 415: 566/571). Suite completa en
verde. Capturas DX11 reales en 414, 428, 600, 704 y 1 620.

**Alcance.** MAP7 sigue en **10/15 (67 %)** y la barra principal en **10 %
(1/10)**: los actores entran en el entregable 8 ya contado y el encuadre exacto
del menú (entregable 13) sigue abierto. **Pendiente:** ciclo completo del idle
(solo hay una pose medida), `depth buffer` para oclusiones, tono exacto del
anfitrión en DX11 (la captura sale algo más oscura que el render offline con
las mismas texturas), encuadre del menú, pantalla inferior del televisor y
navegación funcional.

### S-17: comportamiento dinámico de MAP7 — llamas, Gex y el supuesto UFO (2026-12-01)

Detalle completo en
[`docs/reports/scene/S17_MAP7_DYNAMIC_ACTORS.md`](docs/reports/scene/S17_MAP7_DYNAMIC_ACTORS.md).

**Método.** S-17 parte de la escena estática validada en S-16 y audita el
movimiento real sobre una grabación de 241 fotogramas (640×480, 30 fps) del
ejecutable original. Cada región se compara con MAD y con imágenes exactas; una
animación solo se declara si el recorte aísla al actor. No se repite la
investigación de S-14/S-15/S-16 ni se aproxima geometría.

**Llamas.** La antorcha del menú **sí anima**: sobre 90 fotogramas tiene
exactamente **5 imágenes** y la secuencia avanza siempre `0→1→2→3→4→0` (las
repeticiones son fotogramas duplicados por la captura), un paso por fotograma
dibujado, sin interpolación ni temporizador propio. La prueba estructural está
en el `.DFX`: `tork____` tiene 23 v / 38 p / 3 subpartes; la 0 es el soporte
(texturas 562/563/564 opacas) y las subpartes 1 y 2 son **dos quad billboard
aditivos** (`mode = 1`) con las texturas **565** y **570**, separadas
exactamente 5. `MAP7.VFX` contiene diez registros consecutivos `565..574`
idénticos en formato (ARGB_1555), tamaño (8×16) y ratio: dos ventanas de 5. La
llama de nivel `370` es una textura única de 32×32 y **no** anima: no se
inventa una animación para ella.

**UFO.** El cielo del menú es estático: MAD consecutiva máxima 0.665, mediana
0.000, 3 imágenes exactas en 90 y **0 píxeles brillantes**. No hay objetos
voladores ni platillo; las estrellas son los tiles `325..365` que S-15 ya
emite.

**Gex.** Hay dos figuras. La central, de espaldas tras el televisor, es
**estática** (recorte 150×150: 5 imágenes en 241 fotogramas, MAD máxima 1.03).
El **anfitrión de esmoquin** del borde derecho **anima de forma continua**
(142 imágenes distintas en 241, MAD hasta 52.5). El menú reproduce la pose idle
del anfitrión. Todas las clases de personaje tienen **1 subparte**, así que no
hay articulación de subpartes: el mecanismo (transformación rígida o cambio de
textura/UV) no está probado. Queda corregida la atribución anterior: el recorte
`x=568..640` que se llamó "Gex de pie" contenía al anfitrión, no a la figura
central.

**START.** El rótulo parpadea entre la textura 600 (lavanda, media RGB
27,24,45) y la 604 (roja, 51,8,1) en tramos de 9–10 fotogramas (≈0.32 s). Está
medido, pero no se implementó para no alterar el fotograma estático validado.

**Inventario.** 151 registros de objeto de 48 B: 115 con clase, 16 clases y 36
vacíos. El registro solo tiene clase (`+0x00`) y dos offsets a la tabla de
stride 12 (`+0x04`, `+0x20`); **no** contiene base ni posición. Clases: 55
`tvbutn__`, 21 `tork____`, 8 `armsm___`, 6 `tvmenu__`, 5 `treburn_`, 4
`tile____`, 4 `slim____`, 3 `speaker_`, 2 `guard___`, y una de `loadtv__`,
`taxi____`, `start___`, `password`, `dork____`, `ctrlbutn`, `bobbox__`.

**Implementación.** `gex/flame.h` + `flame.c` (ventanas de flipbook, portable),
campo `mode` en `gex_actor_uv` y `test_flame` con **144 comprobaciones**. La
suite completa queda en verde y la captura DX11 final es **byte a byte
idéntica** a la de S-16 (1 555 200 bytes, 0 diferencias).

**Alcance.** No se toca ningún ejecutable, asset ni fichero original. ByteMatch
no registra correspondencias nuevas. MAP7 sigue en **10/15 (67 %)** y la barra
principal en **10 % (1/10)**.
**Pendiente/bloqueado:** la colocación de actores (base Q12 + posición) no
está en el `.DFX` y el trazador aún no la ha devuelto; la identidad de clase
del anfitrión, el mecanismo de su animación y el parpadeo de START quedan
documentados como abiertos.

### S-16: chromakey, topología del cielo y límites visuales de MAP7 (2026-11-30)

Detalle completo en
[`docs/reports/scene/S16_MAP7_VISUAL_FIDELITY.md`](docs/reports/scene/S16_MAP7_VISUAL_FIDELITY.md).

**Método.** S-16 cierra las preguntas que S-15 dejó abiertas sin repetir su
investigación. Cada punto se resuelve por evidencia positiva (código o datos)
o negativa (ausencia demostrada); nada se aproxima.

**Chromakey.** El arranque del menú fija `grChromakeyMode(1)` +
`grChromakeyValue(0)` y el emisor por polígono solo lo apaga para ARGB_4444
(la textura trae alfa) y para el formato 0. La clave 0 descarta el texel
**totalmente transparente** (alfa 0 y RGB 0), no cualquier negro. Se añade
`gex_vfx_format_uses_chromakey` (YIQ_422 y ARGB_1555 sí; ARGB_4444 no), el
banco deja el recorte en el alfa (ARGB_1555 con palabra `0x0000` → 0, el resto
→ 255) y el atlas usa ese alfa. Medido en MAP7: los rótulos `600..607` tienen
el bit de alfa a 1 en sus 4 096 texeles y **no** se recortan (igual que en la
captura original, donde la pantalla del televisor es negra y opaca); solo cinco
sprites (`5`, `403`, `417..419`) llevan fondo de palabra 0. Resultado: la
captura difiere en **3 píxeles de 518 400** (borde de una hoja del decorado que
pasa de negro opaco al fondo, el recorte que hace el original); el resto es
idéntico y no hay regresión. `test_vfx` sube a **3 636 comprobaciones**.

**Topología 7×5.** Los 48 triángulos de cada panel son 24 celdas de una rejilla
7×5 (35 vértices). El orden no es uniforme: fila-mayor en los paneles 0, 1, 2 y
4–9; la columna 0 va **primero** en los paneles 10–15 y **al final** en el
panel 3. La emisión de S-15 ya era correcta. Se valida con un volcado
independiente y con `test_map7_grid_topology`: 16 paneles × 24 celdas y los 48
triángulos usados una sola vez. `test_sky` sube a **564 comprobaciones**.

**Estrellas.** La clase `starz___` existe en el banco pero no está colocada
entre los 151 objetos del nivel: las estrellas del menú están pintadas en los
tiles del cielo (`325..365`) que S-15 ya emite. Sin código nuevo.

**Guirnalda de luces.** No existe en MAP7: ninguna de las 19 clases es de
luces, `tvmenu__` tiene un único modelo de 8 vértices y `tvbutn__` 20 modelos
de 4/8 vértices; las capturas original y del port no la muestran. Se documenta
como **no reproducible** y no se implementa.

**Encuadre.** La cámara de S-15 no se modifica; la comparación ampliada del
televisor mantiene la composición.

**Alcance.** No se toca ningún ejecutable, asset ni fichero original. ByteMatch
no registra correspondencias (implementación portable, no byte a byte). MAP7
sigue en **10/15 (67 %)** y la barra principal en **10 %**: S-16 cierra
preguntas con evidencia, pero no añade un elemento visual nuevo verificado.
**Pendiente:** guirnalda (no reproducible), presentación del televisor, `u16`
auxiliares del registro UV y campos de objeto sin identificar.

### S-15: el cielo original de MAP7 se dibuja en DX11 (2026-11-28)

Detalle completo en
[`docs/reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md`](docs/reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md).

**Síntoma y método.** S-14 localizó el cielo (lista BG de 16 paneles en la
cabecera del `.DFX`) pero no lo integró: el menú seguía usando el degradado
aproximado de S-13. S-15 lo implementa en el port y lo valida con ejecución real
en GPU. No se re-investiga el formato: se parte del contrato de S-14 y solo se
resuelven la matriz de emisión y la escala de la traslación.

**La matriz de emisión.** `FUN_0040172B` llama a
`FUN_004013A0(*(param_2 + 0x70), ...)`; `param_2` es la cámara y `*(param_2+0x70)`
es el byte `0xE0`, la **misma matriz que usa el nivel** (`cam+0xE0`).
`FUN_004013A0` lee sus 9 `int16` y las traslaciones `+0x14/+0x18/+0x1C` con `>>4`,
equivalentes a los `emit_t` del port ya en valor final. El cielo se proyecta con
la matriz del fotograma tal cual.

**Vértices absolutos.** Los vértices del banco son coordenadas del nivel; la
posición del panel (±16 000) y el radio (8 747..8 871) son datos de *culling*, no
un desplazamiento. Sumarlos duplicaba la distancia y sacaba el cielo de la escena.

**Implementación.** Módulo portable `port/include/gex/sky.h` +
`port/src/scene/sky.c`: carga y valida el banco, emite un comando por triángulo
en orden del banco (`gex_emit_project`, color `0x25808080`, `opcode 0x24`, mezcla
opaca), descarta por profundidad y por pantalla como el original y recoge las
texturas. `gex_scene_level` pasa a construir la lista por capas
`[fondo diagnóstico][cielo][nivel ordenado][rótulos]`, con
`gex_scene_level_set_sky` y contadores `sky_triangles`/`sky_skipped`/`sky_panels`/
`sky_textures`; `triangles` sigue midiendo solo el nivel. `--no-sky` retira la
capa; `--backdrop gradient` queda como diagnóstico **detrás** del cielo. El atlas
sube a 512 entradas (16 392 B) para 231 + 41 + 8 = 280 texturas.

**Datos.** 16 paneles, 48 polígonos por panel (**768 triángulos**), 35 vértices,
radios 8 747..8 871 y las **41 texturas** `325..365`; el sol (`350..363`) está en
los paneles 4 y 8. No se inventan quads, celdas ni animaciones.

**Verificación.** `build.ps1 test` completo en verde; `test_sky` (nuevo) aporta
**530 comprobaciones**; `test_scene_level` (14 902) y `test_camera_path_scene`
(2 907) se adaptan al prefijo del cielo (la pose final pasa de 65 a 89 texturas
distintas). `gexloop.exe` en GPU real: 20 triángulos de cielo en el fotograma 0,
máximo **184** en el 57, **80** en la pose final (428); el sol se emite en 2–4
triángulos durante el vuelo (máximo 16) y en 14 en la pose final, tapado por la
sala. Capturas: cielo morado del atardecer con estrellas, sin huecos, e idéntico
con el degradado detrás.

**Alcance.** No se toca ningún ejecutable, asset ni fichero original. ByteMatch
no registra correspondencias (`sky.c` es una reimplementación portable, no
byte a byte). La barra principal sigue en **10% (1/10)**; MAP7 sube de 9/15 a
**10/15 (67%)** al cerrar el fondo real. **Pendiente:** orden de celdas de los 7
paneles especiales, origen de las estrellas, guirnalda de luces, encuadre exacto
del menú, `u16` auxiliares del registro UV y chromakey del original.

### S-14: el fondo del menú de MAP7 es un anillo de 16 paneles de cielo (2026-11-24)

Detalle completo en
[`docs/reports/scene/S14_MAP7_MENU_BACKGROUND.md`](docs/reports/scene/S14_MAP7_MENU_BACKGROUND.md).

**Síntoma y método.** S-13 dejó el fondo del menú como aproximación (degradado
de tres paradas) porque no encontraba el emisor: los tiles 325..365 no encajaban
como rejilla y el BSP no los usaba. Para cerrarlo se habilitó por fin el carril
nativo: **WSL2 Ubuntu + JDK 21 + Ghidra 12.1.4 + REA 6.7.0** (instalación local,
sin `sudo`, variables de sesión), con `rea doctor --provider ghidra` →
**`healthy:true`** e `rea inspect` aceptando el **PE32 x86**. Todo el trabajo
sobre una copia verificada por SHA-256; originales intactos.

**Hallazgo principal: no es un fondo 2D, es geometría de cielo.** La cabecera
de nivel tiene un par `(cuenta, puntero)` en `+0x20`/`+0x24` = **(16, 0x45CC)**
que apunta a un banco de **16 registros de 24 B**. Cada registro describe un
panel: `{flags(bit0=oculto), 48 polígonos, ptr vértices, ptr polígonos, x, y, z,
radio, 35 vértices}`. Cada panel es una rejilla **5×7 = 35 vértices** (8 B:
`s16 x,y,z`) y **24 quads = 48 triángulos** (12 B: `v0,v1,v2,flags,uv_ptr`). Los
16 paneles rodean el centro del nivel `(−4364,−3239)` con radio ≈ 8 765 y
separación ~18–22°: un **cilindro de cielo**. Se dibujan **todos** en cada
frame; no hay animación ni selección de fotograma.

**Emisor original, localizado y decompilado.** `FUN_0043DD7A` (frame) registra
`FUN_0040172B` en `+0x4CA4` y lo invoca; `FUN_0040172B` recorre los 16 registros
(salta los que tienen el bit 0), fija la matriz por panel, hace *culling* con el
radio y llama a `FUN_004013A0`; `FUN_004013A0` proyecta cada triángulo y lo
encadena como comando **`0x24`** de 36 B (3 × `(x,y)` + 3 × `(uv,textura)`) en
el buffer 2D del frame; `FUN_004659DA` lo rasteriza con `grTexSource` +
`grDrawTriangle`.

**Texturas, UV y orden.** Las **41** texturas `325..365` se usan **todas**, en
ventanas de **4×6 celdas** por panel. El registro UV (12 B) lleva `(u8 u, u8 v)`
por vértice y la **textura en `u16 +0x06`** (verificado en los 768 triángulos;
el rasterizador la lee en `cmd+0x1A`). El **sol** está en el bloque `350..363`
de los paneles 8 y 4 (los que miran a `+X`). `hideBG`/`unhideBG` alternan el bit
0 de cada registro.

**Corrección de S-13.** Los tiles **sí** forman rejilla, pero no una textura
estirada: son ventanas de 4×6 sobre un panorama de 41 rodajas. La hipótesis
«textura estirada de `331..333`/`342`» queda descartada.

**Alcance.** Investigación **estática**, sin cambios en el port ni en assets.
No se aumentan porcentajes: el panel sigue igual (S-14 no implementa nada).
**Pendiente:** orden de celdas de 7 paneles con topología distinta, integrar los
24 quads por panel en `gex_comp2d` y aclarar el origen de las estrellas.

### S-13: el compositor 2D del ejecutable - reconstruido y cableado (2026-11-22)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` §29.

**Síntoma y método.** S-11 dejó el fondo del menú como un color plano medido.
Faltaba recuperar las rutinas 2D originales y dar al port una capa 2D
reutilizable sin tocar la geometría 3D. Análisis **estático** del PE32 x86 con
`llvm-objdump` (volcado en `s13_dis.txt`) más las mediciones publicadas. REA
6.7.0 sigue sin motor nativo (`healthy:false`), así que no hay descompilador ni
traza en vivo.

**Hallazgo principal: no hay una rutina 2D, hay cinco caminos.** Rectángulo
sólido `0xF0` (`0x64FB40`/`0x00469268`), rectángulo de interfaz `0x00432DD1`,
quad texturado `0x2C`/`0x24`, glifo `0x00432BBD` sobre `FONT.3DF` y línea `0x40`
(`0x004FF06F`). El `0xF0` es un clear sólido de 512×384 reencadenado al final del
frame: explica el fondo **del vuelo**, no el degradado del menú.

**Los tiles 325..365 no son una rejilla 1:1.** 41 texturas, todas opacas, cada
una con un degradado vertical entero; `325`/`365` planos e idénticos,
`358..361` con el sol, `327`/`362`/`363` verdes. Descartadas con evidencia la
tabla literal en `.data`/`.rdata`, `GEX.DFX`, la lista de polígonos de MAP7 y el
emparejamiento vertical. Hipótesis de trabajo: el cielo del menú es una textura
estirada del grupo `331..333`/`342`.

**Corrección.** Nuevo `port/include/gex/comp2d.h` + `port/src/scene/comp2d.c`
(cinco primitivas + `tiles` y degradado), `gex_emit_output_copy`/`prepend` en
`gex/emit.h`, `gex_scene_level_set_backdrop` en `gex/scene_level.h` y la opción
`gexloop.exe --backdrop gradient` con las tres paradas medidas por S-11. El fondo
se prepende una sola vez y `add_menu` ordena solo el tramo del nivel (sin eso se
duplicaba y podía quedar delante).

**Verificación.** `test_comp2d` nuevo (**148** comprobaciones); `test_backdrop`
nuevo en `test_scene_level` (**14 899**); suite 0 fallos; sanitizers
O0/O2/ASan/UBSan **TODO OK**. Captura real GPU (`s13_menu_bg.ppm`): fila lógica
32, original (15,10,51) vs port (14,10,50); fila 80, (29,10,74) vs (28,10,74).
Sin regresión con `--backdrop off` (por defecto).

**Pendiente.** El fondo del menú sigue siendo aproximación documentada (faltan el
emitter y su tabla); la guirnalda de luces no se reproduce; el banding RGB555 no
se replica; el encuadre del menú sigue distinto (§27.6).

### S-12: las «superficies blancas» de MAP7 - texturas fuera del atlas (2026-11-21)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` §28.

**Síntoma y método.** En el vuelo congelado aparecían superficies **lisas y
claras** (blanco, lavanda, rosa) que parecían «volúmenes inflados» y geometría
sin material, sobre todo en las poses 1, 36, 69, 101 y 166. Para separar datos
de camino D3D11 se construyó un rasterizador software (512×384) que replica el
*vertex shader* y el *pixel shader* del port. Software y GPU coinciden casi
píxel a píxel: el defecto **no está en D3D11** sino en los datos entregados.

**Causa raíz demostrada.** `--textures-final` construía el atlas con las
texturas del **fotograma final** (65 índices) mientras el port dibuja **todo el
vuelo**. La muestra 133 usa **97** índices distintos: **64 fuera del atlas**,
que afectaban a **1 030 de 1 834 triángulos**. Cuando el índice no está en la
tabla de búsqueda el *pixel shader* **no falla**: devuelve el color por vértice
sin textura, que es el bloque liso claro observado. La geometría era correcta;
el material no.

**Corrección.** `port/src/app/i4_main_win32.c`: el conjunto del vuelo se calcula
siempre; `--textures-final` solo se aplica si el vuelo **no cabe** en el atlas
(con aviso por `stderr`). En MAP7 el vuelo son **231** índices y con las ocho
texturas del menú **239 ≤ 256**. Sin cambios en shader, atlas, UV, mezcla,
orden, cámara, proyección, BSP, niebla ni color.

**Verificación.**

- Dos invariantes nuevos en `test_texture_usage`; `test_camera_path_scene`
  **2 877→2 879** comprobaciones, 0 fallos.
- Suite completa **0 fallos**; sanitizers O0/O2/ASan/UBSan **44/44 TODO OK**.
- Capturas reales 960×540 GPU hardware en las ocho poses y menú, antes/después.
- Pose 133: MAD 6,73→**0**; poses 36/69/101/166: MAD 41,22/45,29/39,05/28,14→**0**.
- Atlas: 2 986×130 (65)→**4 080×326 (231)**; menú 4 026×130 (73)→**4 066×326
  (239)**.
- **Sin regresión en la ruta por defecto:** poses 36, 166 y 278 sin
  `--textures-final` **byte-idénticas** a S-11 (SHA-256).

**Hipótesis descartadas.** El cian de la papelera es **auténtico**: las
texturas 86/87/88 son mimbre gris y el color lo pone el vértice (`0x0E8FFF` =
RGB(14,143,255), azul de bolsa; la tabla `0x555158` satura G y deja cian). El
borde negro dentado de la colina en la pose 101 también está en el original. El
sangrado del atlas queda descartado por el borde replicado. En la pose del menú
no falta ninguna textura (el `tex=0` es el panel sintético).

**Limitación.** REA no está instalado en este host: la evidencia son el código
estático, las mediciones publicadas y la grabación real del original; no hay
sincronía exacta pose↔fotograma (fps variable).


### S-11: el fondo de MAP7 - medido en el original y corregido (2026-11-20)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` §27.

**Síntoma y método.** El port limpiaba a `{0.2f,0.2f,0.8f}` = **(51,51,204)**,
un azul de marca que no aparece en ninguna captura del original. La referencia
es una grabación externa real del ejecutable (`gdigrab`, 640×480, 38 s), con
vuelo ≈6,3–15,9 s y menú estático 16,2–30 s; 60 fotogramas a 5 fps, 48 a 30 fps
y 10 fps sobre la parada. La comparación es por hitos visuales: **no hay
sincronía exacta pose↔fotograma** porque el fps del original es variable.

**Medición.** Fondo del vuelo **plano `(8,9,40)`** en esquinas y bandas de
cielo de los 60 fotogramas. En el menú el original monta un fondo 2D de
interfaz con degradado `(15,10,51)`@`y=40` → `(46,10,118)`@`y=220` y estrellas.

**Hallazgo.** `MAP7.VFX` tiene **652 texturas**; **325..365** son ese atlas de
fondo (tiles 16×16/32×32) y sus medias reproducen el degradado. La tabla del
nivel (**16 292 polígonos**, 9606 vértices) usa 320..324 y 366..370 y **nunca
325..365**: el fondo de la interfaz **no se puede emitir con el BSP**. El tile
325 es plano y vale `(8,8,41)`, coherente con el fondo del vuelo.

**Corrección.** `gex_scene_background_rgba()` + `GEX_SCENE_BACKGROUND_R/G/B`
(8/9/40) en `port/include/gex/scene_level.h` y `port/src/scene/scene_level.c`;
`i4_main_win32.c` limpia con la función y no con el azul. Sin cambios en
cámara, proyección, BSP, culling, atlas, UV, mezcla, orden, niebla ni R/B.

**Verificación.**

- Nueva `test_background_color` (9 comprobaciones); `test_scene_level`
  14 857 comprobaciones, 0 fallos.
- Suite completa **0 fallos**; sanitizers O0/O2/ASan/UBSan **44/44 TODO OK**.
- Capturas reales 960×540 GPU hardware (`--camera-path-freeze
  1/36/69/101/133/166/225/278` y menú).
- Cobertura del fondo: pose 225 28,19 %→**46,14 %**; menú 9,59 %→**32,20 %**.
- Menú vs. original: MAE 44,72→**39,79**, PSNR 12,25→**13,36 dB**.

**Limitación.** El encuadre del menú sigue difiriendo. La cámara de reposo está
medida (fila `# estable` del TSV, muestra 427), pero no la del menú renderizado;
descartado que sea solo focal (×1,405 desplaza y recorta la estatua). No se
toca cámara ni proyección sin medición nueva.

### S-10: la visibilidad BSP de MAP7 - confirmada y cableada sin predicados (2026-11-19)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 26, `docs/reports/scene/S2_BSP_TRAVERSAL.md`
§ 10 y `docs/reports/scene/S2_CAMERA_VISIBILITY.md` § 15.8.

**Hallazgo.** La premisa «`scene_visible_all` dibuja todas las hojas» **no**
describía el código: desde S-3 los modos con cámara pasan `cam_ctx` a
`gex_bsp_walk`, que aplica la prueba de esfera original de los seis semiplanos.
El predicado era redundante. El control lo demuestra: con `cam=NULL` la pose
final vuelve a dar **1483** hojas / **1818** triángulos; con cámara da **249 /
1722**.

**Correcciones.**

- Eliminado `scene_visible_all`; los dos recorridos usan `visible = NULL` y la
  visibilidad la decide solo `cam_ctx`. La vista diagnóstica sigue recorriendo
  las 1483 hojas, ahora declarada explícitamente como «sin cámara».
- `scene_emit_with_camera` reconstruye la cadena de orientación (`gex_cam_update`)
  sobre una copia local antes del recorrido y de la emisión, como hace el
  original antes de `0x401C00`.
- La aplicación ya no imprime las estadísticas del fotograma inicial como si
  fueran las de la pose congelada (`frozen pose stats` + `(initial frame)`).

**Verificación.**

- Nueva `test_map7_visibility_flight`: 18 fotogramas medidos reproducidos
  (conteo y lista), conteo variable, subconjunto estricto de las 1483 hojas,
  pose final 249/1722, cadena reconstruida con A/B vacíos y determinismo.
- Suite completa **0 fallos**; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- Capturas reales GPU hardware (`--camera-path-freeze 1/36/69/101/133/166/225/
  278` y menú): 307/1123, 402/1676, 455/1730, 122/414, 353/1834, 166/787,
  127/414, 119/437 y 249/1722 (1742 con menú). Control todas-las-hojas vs.
  cámara: PSNR medio 24,45 dB (36), 26,03 (69), 29,37 (278) y 37,86 (menú).
- Sin regresión: capturas byte-idénticas a S-9 (PSNR infinito); menú, llama y
  231 texturas del vuelo intactos.

**Pendiente.** Comparación píxel a píxel con el framebuffer original en poses
intermedias (sin captura de referencia), el rectángulo 2D de fondo `0x64FB40`,
la pantalla inferior del televisor y el intercambio R/B. Ninguno es de
visibilidad BSP.

### S-9: oscuridad general de MAP7 — la tabla de color de Glide (2026-11-19)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 25 (y cierre de § 19.11).

**Síntoma.** El vuelo de MAP7 se veía más oscuro que el original, sobre todo en
las sombras: hierba, madera y suelo casi negros. § 19.11 había dejado abierta la
«escala del color» al ver flotantes como 40.0 o 180.0 en el vértice de Glide.

**Causa raíz demostrada.** El motor no entrega el byte de color del comando: lo
convierte con una **tabla de 256 flotantes en `0x555158`**, leída del ejecutable,
con `tabla[i] = min(2·i, 255)` (0→0,0; 1→2,0; 20→40,0; 127→254,0; 128→255,0;
255→255,0). La tabla se aplica al **construir el vértice** (`0x467d85`–`0x467dbf`,
justo antes de `grDrawTriangle` en `0x467e5b`), **después** de la niebla
(`0x46B727`, llamada desde `0x426d41`–`0x426dc5`), que mezcla sobre el byte
crudo. nGlide usa ese flotante como **0..255 sin normalizar** y lo trunca
(medido con un arnés de 32 bits y el `glide2x.dll` real: 0,5→0; 1,0→0;
127,5→127; 255→255; 510→255). Por tanto el color efectivo del original es
`min(2·byte, 255) / 255`. El port hacía `byte / 255`: mitad de brillo hasta 127
y más oscuro aún por encima, porque el original satura en blanco desde 128.

**Corrección.**

- `port/src/geometry/geometry.c`: `vertex_from_triangle` aplica la tabla
  (`color_to_vertex`) a R/G/B; el alfa no se toca. Se hace en la construcción
  del vértice y **no en `emit`**, para que el registro de comando siga siendo
  byte-exacto frente al original.
- El panel sintético del menú se entrega como su mitad exacta (`0xFF08080C`)
  para que la pantalla conserve `0xFF101018`; el panel está fuera de encuadre.
- No se tocan niebla, R/B, escala de texturas, atlas, cámara, orden, scissor ni
  mezcla.

**Verificación.**

- Nueva `test_color_table` con los valores medidos; actualizados
  `test_geometry`, `test_d3d11_mesh`, `test_d3d11_pipeline`, `test_menu` y
  `test_scene_level`. `test_geometry` añadido a la matriz de sanitizers.
- Suite completa sin fallos; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- Capturas reales 960×540 en poses congeladas (`36/69/101/133/166/225/278`),
  antes/después: la luminancia media sube de 34,3→45,0 (36), 27,0→37,7 (69),
  33,9→45,1 (101), 32,3→45,9 (133), 38,5→53,5 (166), 43,5→57,4 (225) y
  48,2→65,3 (278); el centro sube entre el +62 % y el +100 %. El blanco puro
  sigue en el 0,00 % (máximo 0,38 % en los brillos de la llama): no se pierde
  detalle.
- 231 texturas en el vuelo y 239 con el menú (cobertura 100 %); menú, logo y
  llama sin regresión (`test_menu` 223, `test_actor` 80, 0 fallos).

**Pendiente que sigue abierto:** pantalla inferior del televisor (§ 22.6),
intercambio R/B (§ 23.5) y `poly#116`.

### S-8: anomalías visuales de MAP7 — atlas incompleto y ancho del atlas (2026-11-18)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 24 y
`docs/VFX_TEXTURE_FORMAT.md` § 9.8.

**Síntoma.** Durante el vuelo de cámara aparecían zonas extensas lisas,
gris/azuladas, que ocupaban muros, rampas y suelo en vez de la geometría
texturizada; en algunos encuadres parecían bloques planos desproporcionados.

**Causa raíz (dos defectos del port, no de la geometría).**

1. **El atlas tenía un máximo de 128 entradas y el vuelo usa 231.** La
   aplicación pedía solo las 128 texturas más usadas del recorrido; las
   restantes no están en la tabla `gex_tex_entries`, y el pixel shader, cuando
   no encuentra el índice, devuelve el **color por vértice** (ya con niebla) y
   alfa 1: superficie plana. Medido píxel a píxel sobre el triángulo ganador en
   el espacio lógico 512×384: `samples=36` 7 723 px, `69` 29 771, `101`
   28 302 (17,0 % de los píxeles cubiertos), `133` 3 408, `166` 9 782,
   `225` 3 742, `278` 0.
2. **`atlas_layout` devolvía el ancho de la última fila, no el máximo** de
   todas ellas. Con 128 texturas la fila 0 medía 4 070 px y la última 1 278,
   de modo que el atlas se creaba de 1 278 px: `blit_with_border` escribía con
   ese paso y las texturas de la fila ancha invadían las filas siguientes;
   además `atlas_uv = origen / atlas_w` superaba 1 y el WRAP las leía de otra
   zona. Era una **corrupción global del atlas, latente desde el Módulo 4C**.
   Al pedir 231 texturas la última fila pasaba a medir 1 616 y las anteriores
   4 064/4 080, y la corrupción empeoraba.

**Correcciones.**

- `GEX_D3D11_TEXTURE_MAX_ENTRIES` 128 → **256**; `gex_tex_entries[512]` en el
  HLSL (dos `float4` por entrada) y constant buffer de 8 208 B, muy por debajo
  de los 64 KiB de D3D11. La aplicación pide las **231** del vuelo (cobertura
  **100 %**) y 239 con el menú.
- `atlas_layout` devuelve el **ancho máximo** de fila.
- `--camera-path-freeze N`: avanza exactamente N muestras y congela la cámara.
  Antes, el número de muestras por present dependía del reloj y dos capturas
  del «mismo» fotograma podían caer en poses distintas.

**Verificación.**

- Suite completa de `port` sin fallos; sanitizers O0/O2/ASan/UBSan **TODO OK**.
- `test_d3d11_pipeline` **504 comprobaciones, 0 fallos**, con la nueva
  `test_texture_set_multiatlas`: 130 texturas de 32×32 fuerzan dos filas (la
  última más corta) y comprueban ancho 4 080, alto 68 y texeles concretos de la
  fila 0 (texturas 0 y 100) y de la fila 1 (129); además cruza el antiguo límite
  de 128.
- Atlas real: `1278×260` (128 entradas con el bug) → **`4080×326`** (231
  entradas corregidas); el menú carga 239 y el atlas es `4066×326`.
- Capturas reales 960×540 con GPU hardware, mismo comando y **pose congelada**
  en `samples=36/69/101/133/166/225/278`, antes (128 + bug de ancho) contra
  después (231 + corrección): cambian entre **36,4 % y 47,0 %** de los píxeles.
  En `samples=101` el muro de los grafitis pasa de bloques lisos grises a la
  textura legible. El menú y la llama no muestran regresión (captura y
  `test_menu` 223 / `test_actor` 80, 0 fallos).

**Descartado y pendiente.**

- **No hay defecto de triangulación, índices, vértices, UV, materiales ni orden
  de dibujo:** la emisión ya estaba validada 1123/1123 con el mismo orden, y la
  UV de cada textura no se recorre más de una vez (S-5).
- **El patrón de bloques en la hierba** está presente en los propios datos de
  las texturas de 64×64 YIQ_422 (volcadas a PPM y comparadas); no es corrupción
  del atlas.
- **La oscuridad general** era la incógnita de § 19.11: el original entrega a
  Glide `min(2·byte, 255)` (tabla `0x555158`) y el port normalizaba el byte.
  **Corregido en S-9** (§ 25).

### S-7: mezcla de renderizado por comando (2026-11-18)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 19.12 y
`docs/VFX_TEXTURE_FORMAT.md` § 9.7.

**Qué se implementó.** La selección de mezcla que el original hace en
`0x46558A` antes de cada comando, transportada hasta el renderer D3D11. No es un
caso especial de la textura 370: es la regla completa. La cámara, la
profundidad, el orden de dibujo, el scissor, el menú y la niebla **no se han
tocado**.

**La regla** (`gex_emit_blend_for_command`), con el opcode del comando y el modo
de textura (bits 14-15 del word de textura):

| Condición | Modo |
|---|---|
| `opcode & 0x04 == 0` u `opcode & 0x02 == 0` | `ALPHA` |
| modo 0/1 y la textura es ARGB_4444 | `ALPHA` |
| modo 0/1 y la textura no tiene alfa | `ADDITIVE` |
| modo 2 | `ERASE` (`0,6,0,0`) |
| modo 3 | `ADDITIVE_ALPHA_OFF` (`1,4,0,0`) |
| modo > 3 | `ADDITIVE` |

El menú (flags 0) y la pasada de niebla conservan `ALPHA`. `has_alpha` no se
adivina: la aplicación pasa a `gex_scene_level_set_alpha_textures` **todos** los
registros del `.VFX` con `format == 12` (ARGB_4444). En MAP7 son **103**.

**Cómo viaja.** Cada triángulo lleva `opcode`, `texture_mode` y `blend`
(`gex_emit_assign_blend` los reasigna en cada re-emisión, incluidas las 428
muestras de la trayectoria). `gex_geometry_build` agrupa los índices en **tramos
contiguos** con el mismo modo, saltando los clipeados y sin cambiar el orden; el
pipeline hace un `OMSetBlendState` + `DrawIndexed` por tramo. Una malla sin
tramos recibe un tramo `ALPHA` completo (compatibilidad).

**Los cinco estados D3D11:** `ALPHA` (`SRC_ALPHA`/`INV_SRC_ALPHA`, alfa
`ONE`/`ZERO`), `ADDITIVE` (`SRC_ALPHA`/`ONE`, alfa `ONE`/`ZERO`), `OPAQUE`
(`ONE`/`ZERO`), `ERASE` (`ZERO`/`INV_DEST_COLOR`, alfa `ZERO`/`ZERO`) y
`ADDITIVE_ALPHA_OFF` (`SRC_ALPHA`/`ONE`, alfa `ZERO`/`ZERO`). `pipeline->blend`
sigue siendo el alias de `blends[ALPHA]`.

**Resultado en MAP7.** 1 123 comandos → **1 117 `ALPHA` + 6 `ADDITIVE`** (los 6
de la textura 370, opcode `0xB6`, modo 1, `ARGB_1555`), **11 tramos**. Los 12
comandos `0xB6` con texturas 185/234/241 quedan en alfa porque su formato es
ARGB_4444.

**Pruebas y evidencias.**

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
0..2 (§ 19.11) y el intercambio R/B (§ 23.5) siguen abiertos y no se han
tocado. `ERASE`, `OPAQUE` y `ADDITIVE_ALPHA_OFF` están implementados y probados
de forma sintética, pero MAP7 no los ejercita.

### S-6: auditoría visual de MAP7 en el port D3D11 (2026-11-17)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 23.

**Método.** Se compara el **mismo encuadre** en los dos ejecutables, a la
resolución de referencia del original (512×384), con la cámara validada
(`samples=428`, `pos=(2243,487,196)`, `euler=(-29,0,2842)`). El encuadre es
correcto: el texto del menú cae a **±1 px** entre original y port (START
original `(104,142)-(186,160)` / port `(104,143)-(187,160)`; LOAD original
`(110,173)-(198,199)` / port `(111,172)-(199,199)`). Toda la auditoría se hace
por **medición** (`probe_pixel`, `polyprobe`, `leafprobe`, `emitprobe`,
`menuprobe`) y no por inspección visual.

**1. El parche plano `(16,16,24)` de abajo-derecha es el panel del televisor
del menú, no el suelo.**

- `MENU_PANEL_COLOR 0xFF101018` en `port/src/scene/menu.c`: 12 triángulos sin
  textura (el `.DFX` no le da UV: `uv_ptr = 0x20800080`).
- `menuprobe` lo proyecta en `(310,305)-(741,848)` del espacio lógico y cubre
  **14 956 px** de los 196 608 de la pantalla, en la esquina inferior derecha.
  Es exactamente la región del defecto.
- **Refutada** la hipótesis anterior ("parche de suelo con la textura 265
  plana"): la textura 265 decodifica en grises (56–83) y el suelo se dibuja con
  la matemática esperada — `emitprobe` da el triángulo ganador `poly#136`
  (tex 265, color interpolado `(44,77,152)`, texel ≈63 → `(11,19,38)`) y la
  captura sin `--menu` muestra `(11,19,38)` en ese píxel. El parche solo
  aparece con `--menu`, y la diferencia entre las dos capturas del port es de
  43 944 px con la forma exacta del panel y de los rótulos.
- **Causa demostrada del exceso:** el port **añadía la escena del menú después
  del ordenado del nivel**, así que el panel se dibujaba el último y tapaba el
  suelo. El original dibuja los actores por el **mismo** renderer ordenado por
  buckets, con la clave `(maxz>>2) + 4·layer`: el panel tiene 146..291 (en la
  zona visible, 277..291), el suelo 193..242 y los rótulos 134..135. Con el
  orden descendente del original (mayor = más lejos = antes), el panel queda
  **detrás** del suelo —el original muestra suelo en toda su proyección— y los
  rótulos **delante** (`poly#116`, clave 25..39, queda debajo de ellos).
- **Corregido:** el menú se emite en dos partes según las dos rutas medidas
  (`GEX_MENU_PART_PANEL` antes de `gex_emit_sort`, `GEX_MENU_PART_LABELS`
  después). Captura con `--menu`: los 9 puntos del panel coinciden
  **exactamente** con la captura sin menú y la región de los rótulos es
  **idéntica** a la de S-5 (0 px distintos de 17 550). Pruebas en
  `test_scene_level` (+1 771) y `test_menu` (+30). Detalle en § 23.1.

**2. Las esquinas azules `(51,51,204)` no son geometría ausente.**

- Ni con las **249 hojas** que ve la cámara (2 820 polígonos) ni con las
  **1 483 hojas** del nivel entero (16 292 polígonos) hay un solo polígono que
  cubra `(20,20)`: `polyprobe` y `leafprobe` dan cobertura vacía en ambos
  casos.
- `(51,51,204)` = `{0.2f, 0.2f, 0.8f}` = el **clear de marcador** de
  `port/src/app/i4_main_win32.c:528`. En el original ese azul no existe: el
  original pinta un **rectángulo 2D de fondo** de 512×384 (`0x64FB40`, handler
  `0x00469268`) con un degradado morado/oscuro medido en `(15,8,46)`,
  `(17,8,64)` y `(20,8,71)`.

**3. El fuego rectangular con fondo negro es la mezcla de la textura `370`.**

- La llama usa la textura **370** (32×32, `ARGB_1555`): alfa 255 en los 1 024
  texeles y fondo **negro**. El original la dibuja con
  `grAlphaBlendFunction (1,4,4,0)` — **aditiva** — en los 6 triángulos del
  opcode `0xB6`; el port usa el estado global `(1,5,4,0)`, así que el negro
  del fondo se vuelve opaco y tapa lo que hay detrás. **Corregido en S-7**
  (§ 19.12): la mezcla se elige por comando.

**4. Límites laterales: el port no recortaba a la zona lógica. (Corregido.)**

- El original dibuja en una superficie de **512×384**: fuera de ella no hay
  framebuffer y nada puede aparecer. El port escala esa zona a la ventana
  (960×540 → factor 1,40625 y bandas de 120 px), pero dibujaba **fuera** del
  rectángulo: en la captura de referencia, **29 941 px** de la banda izquierda
  y **35 680 px** de la derecha (de 64 800 cada una) tenían geometría que el
  original recortaría.
- **Corrección implementada:** `ScissorEnable = TRUE` en el rasterizador y
  `RSSetScissorRects` en `gex_d3d11_pipeline_set_target`, con el rectángulo
  calculado por `gex_d3d11_pipeline_logical_rect` — **la misma matemática del
  vertex shader** (`scale = min(vw/rw, vh/rh)`, centrado, bordes hacia fuera).
- **Prueba de regresión:** `test_logical_rect` (+66 comprobaciones, 409 en
  `test_d3d11_pipeline`): 960×540 → `(120,0,720,540)`; 4:3 exacto → todo el
  destino; más ancho → bandas laterales; más alto → bandas arriba/abajo;
  argumentos nulos → rect a cero; y la propiedad de que el rectángulo cabe en
  el destino y contiene el centro.
- **Verificación en ejecución:** captura 960×540 tras el cambio → **0 px** de
  geometría en las dos bandas y **0 px distintos** dentro de la zona lógica
  respecto a la captura anterior. El encuadre de referencia (512×384) no
  cambia por construcción (el rectángulo es todo el destino).

**5. Color por vértice: intercambio R/B. Queda como incógnita, sin cambiar.**

- Media global (R−B) sin menú: original `+22,12` frente a port `−25,97`; con
  intercambio, `+25,97`. La correlación por píxel es solo `+0,254` y las
  pruebas por regiones se contradicen.
- **Medición limpia (suelo, textura 265 gris):** en `(341,341)` el port da
  `(11,19,38)` con el intercambio actual del vertex shader y `(38,19,11)` si se
  quita; el original muestra `(55,36,21)`. Es decir, el original conserva el
  orden R>G>B del color de vértice (y el port queda ~35 % más oscuro por otro
  motivo), mientras que el intercambio lo invierte. La región del suelo lo
  confirma (`(330,350)-(440,375)`: original R−B `+19,1`, port actual `−5,3`,
  sin intercambio `+5,3`).
- **Pero** la pared prefiere lo contrario (región `(400,200)-(470,280)`:
  original R−B `+12,2`, port actual `+5,7`, sin intercambio `−5,7`). No hay una
  regla única demostrada; el ganador del original en esos píxeles no está
  identificado, así que el signo no se puede atribuir al orden de canales.
  **No se toca el shader**: haría falta un fotograma de control con un polígono
  y una textura conocidos (§ 23.6).

**6. Recuento y descarte de polígonos: sin regresión.**

- Con la cámara: **249 hojas / 2 820 polígonos** (`draw=764`, `subdivide=466`,
  `backface=983`, `depth-clip=62`, `offscreen=545`). Todas las hojas: 1 483 /
  16 292. El `depth-clip` del original está verificado (`0x46A1D0` compara con
  `[0x6474E8]` y `0xFFFF`, marca `0x40000` y el llamador `0x4015e3` descarta
  con máscara `0x7E07E000`) y el port hace lo mismo.
- La diferencia de ~1 517 polígonos/frame citada en la documentación anterior
  **no es comparable**: se midió en AZTEC16 (`docs/reports/scene/S2_BSP_TRAVERSAL.md` § 8), no en
  MAP7.

**Validación.**

- Suite completa (`port\build.ps1 test`): **0 fallos**; `test_d3d11_pipeline`
  pasa de 343 a **409** comprobaciones, `test_scene_level` de 12 335 a
  **14 106** y `test_menu` de 193 a **223**.
- `run_sanitizers.ps1`: **40/40 OK** (O0/O2/ASan/UBSan) con los cambios de
  `menu.c` y `scene_level.c`.
- Captura real con GPU hardware a 960×540: `samples=428 finished=1
  pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1742` con `--menu` y
  `1722` sin él; bandas limpias y panel oculto tras el nivel.
- Captura 512×384 de referencia: el panel ya no tapa el suelo y los rótulos
  siguen a ±1 px del original, con su color.

### S-5: fidelidad de las texturas de MAP7 (2026-11-16)

Detalle completo en `docs/D3D11_FIRST_SCENE_PLAN.md` § 22 y
`docs/VFX_TEXTURE_FORMAT.md` § 9.2.

**Causa principal demostrada: la escala de la UV, no el atlas ni el filtrado.**

- **El original escribe `s = byte`.** La ruta BSP `0x4661A6..0x4661B8` hace
  `fildl (float)byte` → `fmuls 1.0f` (`0x54c188`) → `fdivs 16.0f`
  (`0x54c18c`) → `fstps 0x6475a4` (`sow`), y `0x4684EF` escribe
  `0x3D800000 = 1/16` en `base+0x20` (`oow`). El hardware de Glide divide
  `sow/oow`, así que la coordenada efectiva es **`s = byte`** (0..255).
- **El espacio de coordenadas es `256 = lado MAYOR` de la textura, con escala
  uniforme en ambos ejes.** Confirmado en el SDK de Glide: `test17.c` y
  `qatest00.c` usan `255.0f * oow` para recorrer la textura entera, y
  `gsplash.c` documenta "texture coords in [0..255.0f]". La ruta de fuentes
  `0x432BE2` usa `*256/16` con `oow = 1.0` sobre una rejilla de 16 columnas ×
  4 filas de celdas de 8×8 texels en una textura de 128×32: 256 unidades = 128
  texels (lado mayor), 1 unidad = 0,5 texel.
- **Medición de MAP7** (`uvprobe`, 16 292 polígonos, 288 texturas, 652
  registros VFX): el rango UV de cada textura es **siempre 0..255 en el lado
  mayor y 0..(256·menor/mayor) en el menor**. Ejemplos medidos:
  `64×32 → u 0..255 / v 0..127`, `16×32 → 0..127 / 0..255`,
  `4×4 → 0..255 / 0..255`, `128×32 → 0..255 / 0..63`,
  `8×64 → 0..31 / 0..255`. Ninguna textura recorre su rango UV más de una vez.
- **El port usaba `texels = uv * 256`**, que repetía cada textura
  `256/lado` veces (32→8×, 64→4×, 16→16×): era el origen de los **mosaicos**
  (paredes, tronco, columna del fondo) y de la **pantalla del televisor en
  cuatro partes**. No era un problema del atlas, del sampler WRAP ni del
  filtrado lineal.
- **Corrección:** el shader en modo texel pasa a
  `texels = uv * max(size.x, size.y)` (escala uniforme = lado mayor) y se
  retira el `/2` que `menu.c` aplicaba a los rótulos. Equivalencia exacta para
  los rótulos: antes `(byte/2)/256*256 = byte/2`; ahora
  `byte/256*128 = byte/2`, con divisiones por potencias de dos y sin error de
  redondeo → **los rótulos no cambian, demostrado, no solo observado**.

**Atlas: ampliado con medición, no a ciegas.**

- El fotograma final del vuelo usa **65 índices distintos** y el menú añade los
  ocho `600..607`, es decir hacen falta **73**. Con el límite anterior (64) se
  quedaba fuera el **2,4 % de los vértices** del encuadre del menú (97,6 % de
  cobertura); sin menú, el 99,87 % (se perdía la textura 99, de 16×8).
- `GEX_D3D11_TEXTURE_MAX_ENTRIES` pasa de **64 a 128**; el constant buffer
  resultante mide **4 KiB** (HLSL `float4 gex_tex_entries[256]`, dos `float4`
  por entrada). Tras el cambio: **73 texturas decodificadas, 100,0 % de
  cobertura**, atlas 4026×130.

**Defecto independiente, no UV: el logo de la pantalla inferior.**

- La pantalla inferior del televisor tiene **dos juegos de quads coplanares**:
  el logo GEX (textura `368`, 64×64, opaca, con su viñeta) y el "cristal"
  (textura `311`, 64×64, negra con viñeta, también opaca). Comparten `z`
  (574/572/570/540/538/536) y sus `seq` son 137–145 (`368`) frente a 115–122
  (`311`). La regla LIFO del bucket dibuja primero el `seq` mayor, así que el
  **cristal 311 tapa el logo 368**. El original muestra el logo.
- **Clasificación:** visibilidad/orden de emisión y estado de material, **no**
  interpretación UV. No se toca el orden de emisión sin demostrar antes qué
  modelo/actor posee cada quad y si el cristal pertenece a un estado que el
  original no dibuja en este fotograma. Queda como pendiente real (S-6).

**Hipótesis descartadas en esta tanda.**

- "Dividir la UV entre 2 en el pipeline": solo valía para los rótulos; era una
  compensación del `uv*256` erróneo. Refutada como regla general.
- "La repetición es intencionada en el original": refutada; ninguna textura
  recorre su UV más de una vez y el WRAP solo existe como valor por defecto del
  sampler.
- "Normalizar por las dimensiones reales de cada eje": refutada; el eje menor
  nunca llega a 255 y la escala es uniforme sobre el lado mayor.
- "El atlas pequeño causa los mosaicos": refutada; los mosaicos aparecían con
  las 64 texturas cargadas; eran escala UV.

**Validación.**

- Suite completa (`port\build.ps1 test`): **0 fallos**; `test_d3d11_pipeline`
  **343 comprobaciones**, incluida la nueva `test_texture_uv_scale` con una
  textura 64×32 (byte `(128,64)` → texel `(32,16)`; `(255,127)` → `(63,31)`).
- Prueba de regresión **real**: con la fórmula antigua (`uv*256`) la prueba
  falla; restaurada la corrección, pasa (verificado revirtiendo y restaurando).
- `run_sanitizers.ps1`: **40/40 OK** (O0/O2/ASan/UBSan).
- Aplicación compilada (`build.ps1 loop`) y **captura real** en ventana Win32
  con GPU hardware: 960×540, `textures: 65 distinctas ... se piden 73 ...
  cubren el 100.0%`, atlas 4026×130, `samples=428 finished=1
  pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1742`.
- Comparación visual con el original: mosaicos eliminados (paredes, tronco,
  columna del fondo con una sola copia), pantalla del televisor ya no está en
  cuatro partes, rótulos START/LOAD/OPTIONS/QUIT correctos en orden y posición.

### Menú del televisor en el port: actores medidos (2026-11-15)

Detalle completo en `docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md` § 11.

- **El menú es geometría de actor, no overlay.** Ruta medida en el binario:
  `0x471552(actor, matriz de cámara, out, modo)` transforma las columnas del
  registro con `0x4698B0`, traslada con `+0x14/+0x18/+0x1C`, proyecta con
  `0x469B02` (focal 320, centro 256,192, near 160) y llama al renderer
  virtual. `arg3 == 0` → rama de **panel** `0x4718CF`; `arg3 != 0` → rama
  **texturizada** `0x470F96` (billboard `0x470C7B`).
- **Formato del registro de animación (medido, 0x20 B):** `+0x00` 9 × int16
  base ortonormal Q12 **por columnas**, `+0x12` relleno, `+0x14/0x18/0x1C`
  int32 posición de mundo. Verificado con los cinco registros del menú.
- **Registros del menú:** panel `tvmenu__` base `(-3977,976,0)/(-976,-3977,0)/(0,0,4096)`
  en `(2900,-84,-528)`; rótulos en `(2758,412,198/170/143/115)` =
  START/LOAD/OPTIONS/QUIT con base común `(663,-4041,0)/(4041,663,0)/(0,0,4096)`.
  **Corrección de S-6 (2026-11-17):** con la cámara validada
  (`pos=(2243,487,196)`, `euler=(-29,0,2842)`) el panel **sí** entra en el
  encuadre: se proyecta en `(310,305)-(741,848)` del espacio lógico, es decir
  ocupa el tercio inferior derecho de la pantalla (14 612 px de los 196 608 de
  la zona lógica). La afirmación anterior —"se proyecta **fuera** del
  encuadre, arriba-derecha"— era **falsa**; ver `docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`
  § 11.2 y § 11.7.
- **En el `.DFX`:** `tvmenu__` clase `0x0DFE68`, 1 modelo, `field_0x10 = 0`,
  caja de 8 vértices/12 polígonos, radio 552, **sin textura**
  (`uv_ptr = 0x20800080`); `tvbutn__` clase `0x0DC538`, 20 modelos, y los
  modelos 2 y 3 son el mismo quad de 4 vértices/2 triángulos con textura
  `600` y `604`.
- **Texturas `600..607` (128×32, ARGB_1555, LOD 1) decodificadas:**
  `600` START, `601` QUIT, `602` OPTIONS, `603` LOAD (lavanda) y `604..607` las
  mismas en **rojo** (resaltado, regla `+4` medida en el par START).
- **Implementado:** módulos `gex/actor` (lectura de clase/modelo/vértice/
  polígono/subparte/UV) y `gex/menu` (escena medida), `gex_emit_output_push`,
  `gex_scene_level_add_menu` y `--menu` en `gexloop.exe`; `test_actor` con
  **80 comprobaciones** contra MAP7.DFX y `test_menu` con **193** que fijan
  las constantes medidas de la escena.
- **Validación:** suite completa en verde, sanitizers O0/O2/ASan/UBSan 40/40,
  y captura real con GPU hardware: los cuatro rótulos caen a **1 px** de los
  del original, con las mismas palabras y colores. El fondo sigue siendo la
  limitación conocida de visibilidad del BSP (no es regresión de esta tanda).

### Aparición del menú: estado medido y captura real (2026-11-14)

Detalle completo en `docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md` § 10.

- **El menú no aparece al terminar los 428 frames.** Traza con breakpoints de
  hardware sobre `0x52754F` (update de `tvmenu__`) y `0x527432`
  (mostrar/ocultar): `0x52754F` corre **2413 veces** (una por frame) y
  `0x527432` **una sola vez**, en la carga, tomando la rama de **ocultar**.
  `[entity+0xF4]` pasa de `0` a **`2`** en `t=28586 ms` (~150 ms tras la
  carga) y se queda en `2` durante el vuelo y después; con `count=4`,
  `idx=1`, `b13=0`. Cámara y menú son independientes.
- **Dos "menús" distintos.** La tabla de `.rdata` con `MAIN MENU...` /
  `LEVEL SELECT MENU...` / `QUIT GAME` (`0x54E1E0`, acciones `0x423A8D`,
  `0x4238E2`, `0x423930`) es el **menú de pausa/debug in-game**. El menú
  principal real es el actor `tvmenu__` del nivel MAP7: `0x463340` carga
  `\gex.dfx`, `map7.dfx`, `map7.vfx` y `map7.tad`; la tabla de actores
  `0x553204` asocia `('tvmenu__','map_____') -> 0x527432, 0x52754F` por
  **nombre** (el `.DFX` no lleva punteros de código).
- **Captura de fotograma en el port.** `--screenshot PATH` /
  `--screenshot-frame N`: el renderer copia el backbuffer ya dibujado a un
  PPM (P6) antes del `Present`. Ejecución real con GPU hardware: el vuelo
  termina en `pos=(2243, 487, 196)`, `euler=(-29, 0, 2842)` y la captura
  muestra la estatua de Gex y un **muro BSP de cuatro pantallas**.
- **La pantalla salía sin textura por la selección del atlas**, no por un
  material roto: el port pide las 64 texturas más usadas del vuelo y la del
  fotograma final queda fuera. Medido: el fotograma final usa **65** índices;
  `--textures-final` pide los 64 más usados de ese fotograma (descarta el
  índice 99, 3 vértices) y el muro sale texturizado, sin ampliar el atlas.
- **Lo que falta para ver el menú:** las opciones no son BSP; las dibuja el
  actor `tvmenu__` (estado 2, 4 entradas). El port solo dibuja BSP, así que el
  siguiente paso real es el render de actores, no otra corrección de
  materiales.

### Secuencia de cámara del menú: la orientación integrada (2026-11-13)

Detalle completo en `docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md` § 6.4 y § 8.

- **Refutada la premisa de matrices.** `0x40A6F2` **no** es una rutina de
  matrices sino un **muelle/limitador sobre puntos** (3 × int16) con cinco
  modos (tabla de saltos en `0x40AD98`: `0x40A740`, `0x40A834`, `0x40AD6A`
  no-op, `0x40A989`, `0x40AA7D`). Firma real:
  `0x40A6F2(mode, pA, pB, prev, dst, limit)`; modo 0:
  `d = pB - pA; dst = (d >> 2) - prev; prev += dst; pA += prev`.
  `ctrl+0x4C` y `ctrl+0x26C` son **puntos**, no matrices: la mira suavizada
  del modo *attract* y la de la segunda cadena.
- **En el vuelo no hay transformación:** con `ctrl+0x484 != 0` (retorno
  `0x411D0C`) el *look-at* usa el **sample crudo** de la spline de mira y
  `cam+0x00` es el sample crudo de posición. Por eso la referencia se genera
  desde el `.DFX`, sin valores capturados ya transformados.
- **Constantes leídas del ejecutable:** `0x54C178` = double
  `0x1.921fb54524550p+2` = **6.283185308** (no el `2π` de la libm) y
  `0x54C180` = **4096.0**; `0x540950` trunca hacia cero (`fistpll`). Luego
  `atan = trunc(atan2(y,x) / 6.283185308 * 4096.0)` y `atan2(1,1) = 511`
  (con `2π` daría 512). `0x40534F` se transcribe exacto:
  `len = (isqrt_frac((d0²+d1²)<<4, 4) + 8) >> 4`, con `0x4647EB` completo
  (bit más alto, `sh >>= 1`, `cl = sh + frac/2`, refinado), sin `sqrt()`.
- **Port:** `gex_cam_length_2d`, `gex_cam_atan2_q12` y `gex_cam_look_at`
  (`gex/camera.h`); `gex_dfx_load_camera_path_slot()` +
  `GEX_DFX_SLOT_CAMERA_LOOKAT` leen la mira (`0x961C` → `0xC374` → `0xC394` →
  `0xC39C`, 26 registros, suma 428); la escena avanza **dos nodos
  independientes** y en cada update calcula el *look-at*, reconstruye las
  matrices derivadas con el pipeline existente y re-emite.
- **Validación:** `test_camera` 995 (matemática del *look-at* con valores
  conocidos y el caso `atan2(1,1)=511`), `test_camera_path_scene` 2701
  (extracción de las dos trayectorias, primer/último Euler, mira y matriz de
  emisión), `test_camera_path_tsv` 5735 (**428/428 posiciones, 428/428 miras
  y 428/428 Euler** contra los dos TSV leídos en ejecución, sin cambios tras
  el centinela) y `test_camera_path_render` 26 (la matriz de emisión y el
  buffer de la GPU cambian). Suite completa **0 fallos**; sanitizers
  **32/32**.
- **Ejecución real** (ventana Win32, GPU hardware): 428 muestras,
  `finished=1`, `pos=(2243, 487, 196)`, `euler=(-29, 0, 2842)`, 1722
  triángulos, salida limpia sin errores de frame.
- **Texturas medidas de nuevo** con la orientación real: **231** distintas,
  las 64 más usadas cubren el **82,2 %** de los vértices.

### Comparativa PS1 PAL vs PC europeo (2026-11-12)

- Observaciones manuales registradas en `docs/PS1_PC_BEHAVIOR_COMPARISON.md`: attract/demo mode por inactividad solo observado en el menú principal PS1; loop musical continuo en PS1 frente a pistas que terminan en PC; PS1 omite la cinemática de Ubisoft que sí aparece en PC.
- Son diferencias observadas, no causas técnicas demostradas. La lista exacta de demos y el origen de la diferencia de cinemáticas siguen pendientes.
- Investigación de loop pendiente antes de implementar. S-02 (`_inmm.dll`) y F-10 (handler musical externo) son pistas comunitarias/documentales, no fixes verificados para PC EU.
- PS1 continúa como referencia secundaria. No cambiar el baseline PC silenciosamente; el loop estilo PS1 debe evaluarse como opción/mejora explícita.


### Secuencia de cámara del menú: el algoritmo de posición, cerrado (2026-11-13)

- **Quién avanza el nodo (medido):** `0x53E98C` llama a `0x53F252` en
  `0x53E997` (**avanza**) y a `0x53EF00` en `0x53E9B0` (**evalúa** en
  `0x005AC608`). `0x53E98C` se ejecuta **una vez por frame** desde
  `0x411B94` (bloque `0x411B8F` del update de cámara): 607 llamadas, 607 desde
  `0x411B94`; **428** llegan a evaluar = los 428 frames del vuelo.
- **El avance:** `frac = ((nodo[2]>>1)&0x7FFF) + 1` por llamada; si
  `frac >= D`, `nodo[0]++` y `frac = 0`. `D` es el `int16` de
  `array[idx*32 + 0]`: la **duración en frames** del segmento. Duraciones
  medidas: `20,13,10,10,15,10,15,14,25,39,24,26,23,17,15,18,14,13,14,15,15,
  15,15,15,18` → **suma exacta 428**.
- **El registro es de 32 B** (corrección: la interpretación anterior decía
  20 B): `+0` `D`; `+2/+4/+6` punto (int16); `+8/+0xC/+0x10` tangente de salida
  (int32); `+0x14/+0x18/+0x1C` tangente de entrada (int32). El array está
  **incrustado en el objeto** (`obj[+0]` → `obj+8`). `obj[+6] == 1` selecciona
  la otra variante, de 10 B (rotación, cuaternios).
- **La fórmula (verificada):** `t = (frac15 << 15) / D` (Q15) y
  **Hermite cúbica** con aritmética entera: `h00 = 2t³-3t²+32768`,
  `h01 = 3t²-2t³`, `h10 = t³-2t²+t`, `h11 = t³-t²` (en Q15), y
  `out[k] = (int16)((P_a·h00 + P_b·h01 + T_a·h10 + T_b·h11) >> 15)`.
  `S = [0x0054C1B0] = 15`, medido en runtime.
- **Verificación:** reimplementada en Python con enteros exactos y comparada
  con las 428 muestras de `analysis/menu_camera_map7.tsv`: **428/428
  coincidencias exactas** en los tres ejes. También coincide la primera
  muestra viva de `0x005AC608` (`(2341, 4071, 3074)` = frame 0).
- **Resultado negativo medido:** el contador `0x0064711E`
  (`0x006466D8+0x46`) **no** gobierna el nodo: coincide con la fracción en
  **4 de 607** escrituras, no coincide nunca con el índice, llega a 50 y se
  reinicia de forma irregular.
- **Trazador (aditivo):** nuevas opciones `watchdyn:` (watchpoint en un
  puntero del heap resuelto en el primer impacto), `probe:` (dword por
  impacto, para correlacionar) y `dumpindraw:` (bloque tras desreferenciar un
  argumento). Corregido el ruido de `SIN REGISTRO LIBRE` (una sola línea por
  dirección). Los breakpoints y opciones existentes no cambian.
- **Sigue abierto:** el criterio con que se calcularon las tangentes del
  registro y el estado de menú. **Superado:** la frase "la ruta de rotación
  (10 B → cuaternio → Euler)" describía la pregunta equivocada; la orientación
  real es un *look-at* entre dos trayectorias de 32 B y ya está integrada
  (sección anterior). No se ha tocado el pipeline D3D11.

### Secuencia de cámara del menú: la orientación, cerrada (2026-11-13)

Detalle completo en `docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md` § 8.

- **Los 428 ángulos NO salen de un cuaternio.** El controlador de cámara del
  menú (`0x65CD80`) tiene **dos** trayectorias de **32 B** en el `.DFX`:
  `0xC034` (posición) y `0xC39C` (mira, el actor "hermano" del slot 1), con
  las mismas duraciones (suma 428). La orientación sale de un **look-at**
  (`0x406515` → `0x40AE51`): `d = cam - mira`, `euler_x = -atan2(d.z, len)`,
  `euler_y = 0`, `euler_z = atan2(d.y, d.x) + 0x400`.
- **Aritmética exacta:** `len = (isqrt_frac((d0²+d1²)<<4, 4) + 8) >> 4`
  (`0x40534F`, con `0x4647EB` = raíz **entera**, no la de la CRT; `isqrt_frac(n,4) = floor(√n·4)`);
  `atan2` (`0x464181`) es el de la CRT en doble precisión, convertido a
  `int16` en **Q12 de media vuelta** (`2048 = π`) y **truncado**
  (`0x540950`, `fistpll` con redondeo hacia cero). Constantes medidas:
  `0x54C178` = **6.283185308** (double `0x1.921fb54524550p+2`, no el `2π` de
  la libm), `0x54C180` = **4096.0**. El `+0x400` son 90°.
- **Verificación:** la fórmula reproduce los 428 ángulos publicados
  **428/428** con enteros, desde el `.DFX`
  (`analysis/gen_menu_camera_rotation_ref.py`), y **425/425** contra la
  captura directa del ejecutable original
  (`analysis/capture_menu_camera_rotation.py`, breakpoint `0x406515`).
  Referencia: `analysis/menu_camera_rotation_map7.tsv`.
- **La trayectoria de 10 B existe pero no es la del menú (resultado
  negativo).** La variante 1 (`obj[+6] == 1`) está en `0xD118` / `0xD120`:
  18 registros de 10 B = `D` (int16) + cuaternión (4 × int16, Q12), con el
  centinela en el registro 17 y 305 frames de segmento. Se evalúa con
  `0x53EF00` → **`0x43158D`** (SLERP entero), con `0x431430` (producto escalar
  de 4 componentes, `sar 11`) y `0x431036` (decodificador de cuaternión
  comprimido). En 16 289 impactos medidos sobre el menú **su array nunca se
  evalúa**: pertenece a otro actor del nivel.
- **Pendiente en aquella tanda (superado):** integrar la orientación en el
  port e identificar las "matrices" `ctrl+0x4C` / `ctrl+0x26C` de `0x40A6F2`.
  Hoy está integrada (sección anterior) y se sabe que esos campos son
  **puntos** de un muelle, no matrices. Sigue pendiente el criterio de las
  tangentes del exportador.

### Validación dinámica de S-2 contra el ejecutable original (2026-11-11)

- **Método:** copia de trabajo aislada del juego (el `GEX3D.EXE` original +
  `glide2x` real + `LEVEL`/`AUDIO`); `C:\GEX_REZ` intacto y solo lectura.
  Trazador propio con puntos de interrupción de **hardware** y volcado de
  memoria de solo lectura (`tools/frame-trace`); sin parchear el ejecutable.
  AZTEC16 forzado como `LEVEL\MAP7.DFX` (copia fuera de `C:\GEX_REZ`) y guion
  de teclas hasta la ruta 3D.
- **Lo observado en el proceso vivo:** 1 recorrido BSP (`0x401C00`), 1 emisión
  (`0x4269C2`) y ~1517 polígonos dibujados por frame; **307** hojas visibles
  en el primer frame medido; cámara completa en `0x0065CD80` (posición,
  Euler, marco local, matrices A/B/M, a_cam/b_cam, base).
- **Tres defectos reales del port, corregidos y con regresión:**
  (a) los ángulos Euler se **niegan** (`0x46DE51/0x46DE67/0x46DE7D`);
  (b) `M2` se aplica a las **columnas** de la matriz de rotación, no a las
  filas (`0x46E038..0x46E11D`); (c) la tabla trigonométrica del original
  **trunca**, no redondea (`0x00646C20`: 1024/1024 coinciden con el truncado,
  502 difieren del redondeado).
- **Resultado:** tras la corrección el port reproduce **bit a bit** el marco
  local, M, A, B, a_cam y b_cam del original para esa cámara.
  Regresión en `port/tests/test_camera.c` (`test_dynamic_reference_camera`,
  `test_table_truncation`). Detalle en
  [`docs/reports/scene/S2_CAMERA_VISIBILITY.md`](docs/reports/scene/S2_CAMERA_VISIBILITY.md) § 14.
- **El nivel real (2026-11-11, 2.ª tanda):** el juego carga
  `C:\GEX_REZ\GEX2\level\map7.dfx` (ruta capturada en vivo en el cargador
  `0x461E0B`), **no** `AZTEC16.DFX`. La discrepancia «307 hojas frente a 0» era
  una comparación entre niveles distintos.
- **Resultado:** con el nivel correcto, el port reproduce **18/18 frames**
  consecutivos con el **conteo y la lista completa de hojas visibles**
  idénticos al original, y el `root_bsp` del port (`0x9CE94`) coincide
  exactamente con el nodo raíz que el original entrega al recorrido
  (`desc[0] = B + 0x9CE94`). Regresión en `port/tests/test_bsp.c` +
  `port/tests/ref_map7_frames.h`.
- **Emisión (2026-11-11, 3.ª y 4.ª tanda):** capturado el contexto real de
  emisión del original (`0x65CD60` = la `O` escalada por 1,6, traslación en
  `+0x14`, focal/cx/cy/near_z, LUT y umbrales de niebla) y reconstruida la
  rama de subdivisión. El port reproduce la emisión de nivel **triángulo a
  triángulo**: mismas 1123 capturas con idénticas profundidades (3429/3429),
  **mismo orden de dibujo** (1123/1123) y mismas fases de subdivisión (27
  polígonos, 25 abortos, 39 subtriángulos intentados).
- **Corrección de la 3.ª tanda:** la profundidad de referencia del original es
  la **máxima** de las tres (`0x426CC1..0x426D06`), no la mínima; la pasada
  anterior lo leyó al revés e introdujo una regresión en el orden de dibujo.
  Y en la subdivisión **solo `det2d >= 0` aborta**, y solo en los tres
  primeros subtriángulos.
- **Lo que sigue abierto:** el emisor lejano (`0x426588`), que en MAP7 no se
  usa nunca (`[0x65BF04] = 0xFFFF`) y cuya ruta (doble registro `0x34` +
  `0x24`) está implementada en el port pero **sin validación dinámica**; la
  comparación numérica de los colores con niebla; las ramas alternativas
  (`[0x551644+0xa0] & 1` y `& 0x1000`), que no se pueden forzar de forma no
  invasiva; y el detalle interno de la tabla de buckets (0xC00 entradas).
- **Materiales de MAP7 (2026-11-11):** el estado de material por
  polígono queda reconstruido y verificado contra el original en
  ejecución: el índice de textura (la mitad alta del **segundo** dword
  del registro UV, que el port leía del primero y por tanto
  seleccionaba **texturas equivocadas** — 4 en lugar de 62), el modo de
  mezcla por polígono (solo las texturas ARGB_4444 se mezclan con alfa;
  las demás son opacas), el color de niebla (el general del frame:
  B=0x14, G=0x14, R=0x5A) y la niebla antes de la textura. Con ello el
  port reproduce los **1123 colores por vértice** del original de
  forma **exacta** (la prueba exige la coincidencia exacta, no una
  coincidencia parcial).
- **Cierre de auditoría de materiales (2026-11-11, registro histórico superado
  el 2026-11-12):** la conclusión de que la ecuación seguía pendiente era
  correcta en esa fecha, pero quedó sustituida por la medición dinámica de
  nGlide 2.10 descrita a continuación. No debe leerse como estado actual.
- **Ecuación de mezcla alfa en nGlide 2.10 (2026-11-12):** el *harness* i686
  obtiene dinámicamente el programa de `grAlphaCombine(3,4,1,0,0)`:
  `r9.a = texel.a × v0.a`. La captura posterior de 6 000 vértices de MAP7
  demuestra que el vértice entregado a Glide lleva solo tres flotantes B/G/R,
  sin canal alfa; el alfa efectivo de la unidad de mezcla es constante 1.0.
  Por tanto, en MAP7 la salida es **`texel.a × 1.0 = texel.a`**. El juego
  empareja ARGB_4444 con `(1,5,4,0)` → **`SRC_ALPHA`/`INV_SRC_ALPHA`,
  alfa `ONE`/`ZERO`**. El renderer fue corregido para devolver el alfa del
  texel, sin multiplicarlo por el byte alto del opcode; la regresión añadida
  falla con el comportamiento anterior. No se afirma que nGlide sea el
  hardware SST-1 ni equivalencia píxel a píxel. Detalle en
  [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) § 19.8
  y § 19.11.
- **Modos de mezcla por comando y byte alto del color de vértice (2026-11-12):**
  dos puntos que quedaban abiertos de la auditoría de materiales, **cerrados
  con captura dinámica** del juego original en ejecución (trazador del repo con
  breakpoints de hardware, sobre una **copia de trabajo** del exe, md5
  verificado, sin tocar un byte):
  - **Modos de mezcla**: MAP7 usa **solo tres** de las seis cuádruplas
    posibles: `(1,5,4,0)` para la geometría del nivel, `(1,4,4,0)` para **6**
    triángulos (los de la textura 370) y `(4,0,0,0)` para las 128 primitivas
    2D. Los modos **aditivo** y **de borrado no aparecen nunca** (0 de 160 086
    llamadas). **Implementado en S-7 (2026-11-18):** el modo se elige por
    comando y se aplica por tramos contiguos de índices, con cinco estados
    D3D11; la regla completa está en `docs/D3D11_FIRST_SCENE_PLAN.md` § 19.12.
  - **Byte alto del color de vértice**: el vértice que el juego entrega a Glide
    **no tiene canal alfa** (el color viaja en tres flotantes B, G, R;
    6 000 vértices volcados en ejecución). El byte alto del color del comando
    (`0x34`/`0xB4`/`0x36`/`0xB6`) es el **opcode**, no un alfa. El alfa de la
    unidad de mezcla es una **constante 1.0**, y el port multiplicaba el
    alfa del texel por ese byte (0xB4 → 0,706): **corregido** (el alfa de
    salida es el del texel), con prueba de regresión que falla con el
    comportamiento anterior. Detalle en § 19.11.
  Queda **pendiente** la **escala del color**: los tres flotantes del
  vertice estan en el espacio 0..2 de Glide (2 x el byte) y el port
  normaliza a 0..1; no se ha medido si el driver compensa esa escala
  al final (docs/D3D11_FIRST_SCENE_PLAN.md 19.11).
- **Secuencia de cámara hasta el menú (2026-11-12):** investigada con
  captura dinámica del original (copia de trabajo, exe intacto, breakpoints de
  hardware y volcado de solo lectura). Resultado: sin teclas el juego **no
  llega nunca** a la ruta 3D (se queda en el bucle de cine S4, tres
  películas); al entrar en la ruta 3D la cámara **vuela sola** durante **428
  frames** (~17,1 s a ~25 fps) desde el encuadre por defecto del nivel
  `(2341, 4071, 3074)` hasta el encuadre del menú `(2243, 487, 196)`, en un
  arco largo (sube a `Y=6503`, baja a `Y=-8346`) y frena hasta el alto
  total. **No** es una cinemática de vídeo (el S4 corre antes, en su propio
  bucle bloqueante) ni una interpolación de dos puntos (el ajuste polinómico
  de grado 3 descarta un polinomio de bajo grado como descripción; la
  representación real se cerró después: **26 registros de control de 32 B** y
  **Hermite en Q15**, ver la entrada del 2026-11-13). El bloque `0x43B56B..0x43B5CC` realiza la **colocación inicial** copiando
  posición y orientación desde el nodo; no es la rutina de actualización de
  los 428 frames. El fichero y la representación de los datos se precisan en
  el apartado siguiente. En ese momento seguían pendientes el instante exacto
  de aparición de los elementos del menú y la temporización. Detalle en
  [`docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md).
- **Controlador de cámara del menú (2026-11-13):** el fichero de datos es
  **`level\map7.dfx`**, abierto por `0x461B90` (fopen/fseek/ftell/malloc/fread/
  fclose) en el **mismo instante** en que la cámara empieza a volar
  (25,766 s); `0x461E0B` devuelve su **imagen compactada** —la región que
  sigue a la tabla de relocalización, con `aligned = (count + 0x200) & ~0x1FF`—
  que es exactamente la región que **el parser del port ya extrae** (`gex_
  dfx_container.image`): no hace falta E/S nuevo para llegar a ella. El
  **encuadre final del menú `(2243, 487, 196)` es un literal de esa imagen**
  (offset `0xC356`, una sola ocurrencia) y la posición del nodo está en `+0x28`
  (int16 ×3). El **avance es por frame**: un contador int16 en `+0x46` del
  estado global `0x006466D8` suma 1 en cada frame ⟹ en el port la unidad son
  los **428 frames**, no los 17,1 s (a 60 fps serían ≈ 7,1 s). Se **corrige**
  lo publicado el 2026-11-12: `0x200` es la **alineación** de la imagen del
  `.DFX`, no un tamaño de registro de 0x200 B. Quedaban pendientes entonces la
  representación de la trayectoria y la rutina por frame que escribe la
  posición; ambas se cerraron en las dos entradas siguientes. Siguen pendientes
  el papel de `+0x10/+0x12/+0x14` y el estado de menú. Detalle en
  [`docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md).
- **Escritor de la cámara del menú (2026-11-13):** con **breakpoints de
  escritura** (watchpoints de 4 B, nueva opción `watch:<addr>` del trazador del
  repo) sobre `cam+0x00/+0x04/+0x30/+0x34` se identifica **qué instrucción
  escribe** cada campo durante el vuelo: la **posición** la escriben
  `0x411BBB`/`0x411BCC`/`0x411BDD` (427 escrituras = **una por frame**, del
  frame 1 al 428, y **dejan de escribirse** al terminar el vuelo) y la
  **orientación** `0x4122E8`/`0x4122F6`/`0x412304` (563 = una por frame
  siempre). El bloque de la posición **copia tres `int16`** desde un puntero que
  devuelve `0x53E98C` → `0x53EF00` → `0x53DEB0`, que rellena el buffer global
  `0x5AC608`. `0x53EF00` navega un **array de registros** (dentro de la imagen
  del `.DFX`) indexado por un **nodo** con el índice (`int16`) y la fracción de
  interpolación (15 bits), e interpola entre el registro actual y el
  siguiente. Quedaba pendiente quién avanza el nodo y la curva exacta; se
  cerraron en la entrada siguiente, y el contador de `+0x46` **no** gobierna la
  selección. Detalle en
  [`docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md) § 4.8-4.10.
- **Trayectoria del menú implementada y validada en el port (2026-11-13):**
  las tres rutinas medidas (`0x53F252` avance, `0x53EF00` evaluación, `0x53DEB0`
  Hermite Q15) están reproducidas con **aritmética entera** en
  `port/include/gex/camera_path.h` + `port/src/camera/camera_path.c`, sin coma
  flotante en ninguna parte. El módulo recibe los **26 registros ya validados**
  (32 B: `D`, punto y tangentes) y reproduce el avance `+1` de la fracción de
  15 bits, el cambio de segmento al llegar a `D`, el centinela y el truncado a
  `int16`. El origen de los registros se reconstruyó siguiendo la **cadena real
  de punteros** del `.DFX` (header `0x5FC` → actor `0x95EC` → `+0x28` →
  entidad `0xC00C` → objeto `0xC02C` → array `0xC034`), no por escaneo de
  bytes; los 832 B coinciden con el volcado runtime en `0x193E6F80`.
  **Validación exacta:** `port/tests/test_camera_path.c` → **1437
  comprobaciones, 0 fallos**, con las **428/428** posiciones medidas, la
  primera `(2341, 4071, 3074)`, la última `(2243, 487, 196)` y ninguna
  escritura posterior al centinela; `run_sanitizers.ps1` → O0/O2/asan/ubsan
  24/24. **No** se declara la cámara completa: faltan la rotación (registros de
  10 B / cuaternio / Euler) y el estado de menú. La conexión de la trayectoria
  de posición al renderer se cerró en la tanda siguiente. Detalle en
  [`docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md) § 4.5, § 6 y § 8.
- **Trayectoria del menú conectada al renderer D3D11 (2026-11-13):** la
  integración cierra el circuito completo. (a) **Lectura de los registros
  reales**: `gex_dfx_load_camera_path()` recorre la cadena de punteros dentro de
  la imagen compactada del `.DFX` (mismos offsets que la cadena documentada) y
  **valida** (variante, cantidad, límites, centinela); AZTEC16 y CIRCUIT0 se
  rechazan, no se falsea una trayectoria. (b) **Escena**:
  `gex_scene_level_load_camera_path()` deja el nodo en el estado original y
  `gex_scene_level_camera_path_step()` hace por frame el paso de trayectoria,
  escribe **solo la posición** y **re-emite** el nivel con la cámara nueva
  (mismo BSP, misma emisión, misma geometría: 0,50 ms por frame medido).
  (c) **Renderer**: `gex_d3d11_mesh_update()` sustituye el contenido de los
  buffers; la app engancha el paso al **update lógico** (`--camera-path`) sin
  tocar pipeline, shaders, atlas, *blending*, niebla ni orden de dibujo.
  **Validación:** tres suites nuevas y exactas — `test_camera_path_scene`
  (2567 comprobaciones: cadena, 26 registros, 428 posiciones, centinela,
  niveles ajenos), `test_camera_path_tsv` (1728: las 428 posiciones contra el
  **TSV leído en tiempo de ejecución**) y `test_camera_path_render` (25: el
  **buffer de vértices leído de vuelta de la GPU cambia** al mover la cámara) —
  `build.ps1 test` sin fallos y `run_sanitizers.ps1` **32/32**. **Ejecución
  real** (ventana Win32, GPU hardware): la cámara recorre la escena durante los
  428 updates (los triángulos visibles cambian de 1123 a 41 y a 362 según el
  punto de vista) y **termina en `(2243, 487, 196)`**, el encuadre del menú.
  **Límites declarados:** la **orientación no se interpola** (la ruta de
  rotación de 10 B sigue sin decodificar, así que la parte rotacional de la
  matriz no cambia: solo la traslación), y el atlas de texturas (64 entradas)
  cubre el **91,3 %** de los vértices del vuelo, que tocan 166 texturas
  distintas (con el atlas del frame 0 sería el 65,4 %). Detalle en
  [`docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md`](docs/reports/scene/S3_MENU_CAMERA_SEQUENCE.md) § 6.4.
- **Auditoría YIQ_422 (2026-11-11):** la decodificación en CPU del port
  coincide con la **referencia software del SDK** ( disposición de bits,
  coeficientes `Y+A+B`, croma de 9 bits con signo, saturación, alfa 255, un
  byte por texel) y el empaquetado de las 7 723 tablas NCC de los 37 `.VFX`
  originales coincide byte a byte. **No se afirma equivalencia píxel a
  píxel** con el silicio del Voodoo: eso exigiría capturar el framebuffer
  del juego, que no es accesible con las herramientas disponibles.
- **Auditoría correctiva (2026-11-11):** la hipótesis del
  «tinte de niebla por polígono» del módulo anterior **era
  incorrecta**: la variación de color entre polígonos la produce el
  **factor** de niebla (función de la profundidad), no el color destino.
  Medido sobre las 3476 mezclas del frame 0 de MAP7, el color destino es
  constante y las mezclas con color negro tienen factor 0 (sin efecto
  visible). Queda abierto solo el caso de un nivel con colores de
  niebla distintos por objeto, que MAP7 no tiene.
  el proceso vivo), recorre el BSP con la prueba de esfera original y usa
  la proyección del juego (focal 320, centro 256/192, plano cercano 160).
  Con `map7.dfx` el port reproduce las 307 hojas visibles (mismo orden), la
  matriz de emisión bit a bit y los 1123 triángulos en el mismo orden de
  dibujo. Ejecutado con GPU hardware y ventana Win32 real. El modo
  diagnóstico (matriz sintética + encuadre automático) se conserva con
  `--diagnostic-view`.
- **Estado de S-2:** la ruta de emisión de nivel **ejercitada por MAP7**
  (recorrido BSP, visibilidad y emisión con el emisor cercano) queda
  **demostrada equivalente al original fase a fase**, no solo por el recuento:
  profundidades bit a bit en los 3429 polígonos, mismo conjunto de 1123
  triángulos, **mismo orden de dibujo** y mismas fases de subdivisión. La
  ruta del emisor lejano sigue abierta. Detalle en
  [`docs/reports/scene/S2_BSP_TRAVERSAL.md`](docs/reports/scene/S2_BSP_TRAVERSAL.md) § 9.5.

### Auditoría: carga y relocalización `.DFX` (2026-11-08)

- **Documento:** [`docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md`](docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md), referencia técnica principal de la mecánica del contenedor.
- **Método:** lectura estática del desensamblado + verificación byte a byte de `AZTEC16.DFX` y `GEX.DFX`. Sin ejecución, sin modificar `C:\GEX_REZ` ni el port.
- **Hechos fijados:**
  - `aligned = (count + 0x200) & ~0x1FF` en DWORDs; imagen en `4*aligned`; relleno intermedio a cero.
  - `0x004735C0(container*, imageBase, delta)` hace `*(u32*)(imageBase + off) += delta`.
  - La llamada real usa `imageBase = B + 4*aligned` y **`delta = B`**.
  - Compactación de `4*(roundUp4(tamaño)/4 − aligned)` bytes desde `B + 4*aligned` hasta **`B`**; libera `4*aligned` y devuelve `B`.
- **Cifras verificadas:** AZTEC16 `count` 16 082, imagen en `0x10000`, 479 050 B (copia 479 052 B); GEX `count` 322, imagen en `0x800`, 143 960 B.
- **Corrección de transcripción:** `0x00461E62` recarga `ECX = aligned`; el cálculo de `imageBase` nunca dependió de `count`.
- **Pendientes:** thunks de E/S, generalización de `[0x647FAC]`, llamadas
  calculadas (variante `0x00461ECA` ya analizada: `dfx_load_at(path, dest)`,
  sin llamadores estáticos) y direcciones absolutas en ejecución.
- **S-1 (parser DFX):** implementado y documentado en `port/` ([`docs/reports/scene/S1_DFX_PARSER.md`](docs/reports/scene/S1_DFX_PARSER.md)); validado con AZTEC16 y GEX.DFX. No se declara S-1 completo mientras no se cierre la integración del primer escenario.
- **S-2 (recorrido BSP + visibilidad de cámara):** implementado y documentado en `port/` ([`docs/reports/scene/S2_BSP_TRAVERSAL.md`](docs/reports/scene/S2_BSP_TRAVERSAL.md)); auditado (7.ª–18.ª pasada; la 11.ª solo documental, la 13.ª corrige el código de la 12.ª, la 14.ª la aritmética de 32 bits y la 18.ª la emisión): **37 comprobaciones de BSP, 889 de cámara y 38 855 de emisión, 0 fallos**, ASan/UBSan limpios, AZTEC16 = exactamente 815 hojas. La cadena de orientación (`0x46DD40` → `0x46E643` → `0x405C41`, rotaciones Euler Z→Y→X con los ángulos **negados** (como en el original), `M = transpose(O)` con `M2` aplicado a las columnas) y la prueba de esfera contra seis semiplanos de `0x401C00` están implementadas en `port/src/camera/camera.c` ([`docs/reports/scene/S2_CAMERA_VISIBILITY.md`](docs/reports/scene/S2_CAMERA_VISIBILITY.md)) e integradas en `gex_bsp_walk` mediante `cam_ctx` opcional. Toda la aritmética de 32 bits reproduce el wrap de x86 sin desbordamiento con signo ni conversiones de implementación definida (acumuladores `uint32_t`, `sar 12` sobre los bits del registro, copias de bits para los campos crudos). `test_camera` y `test_bsp` están integrados en `build.ps1 test` y en `make test`. Limitaciones declaradas: la tabla trigonométrica retail ya está **verificada bit a bit** (truncado, 2026-11-11) y la cadena de cámara **validada dinámicamente**; siguen pendientes B fila 2 (`cam+0xB4..0xB8`), preservada por decisión del port, y el **espacio de datos del nivel**, que impide reproducir el recuento de hojas visibles del original (307 frente a 0). La **emisión de polígonos está implementada en código** (2026-11-10/11, 17.ª–18.ª pasadas): módulo puro `port/src/emit/emit.c` + [`port/include/gex/emit.h`](port/include/gex/emit.h) con `gex_level_emit` y sus fases separadas (`collect`, `project`, `classify`, `subdivide`, `sort`), reproduciendo la proyección exacta de `0x46A1D0`, la niebla `0x64FEA8`/`0x461895`, los umbrales `0x65BF80`/`0x65BF04`, el determinante de `0x46B6B5`, el reparto de color entre `0x426256` y `0x426588` (segunda pasada de niebla), la prioridad de la subdivisión (cuatro principales + hasta tres *slivers*, sin niebla), el gate completo de los emisores y la ordenación por `(maxz >> 2) + 4*layer` con desempate LIFO. La 18.ª pasada corrige los seis defectos detectados (x/y sin inicializar, aritmética con wrap x86, offsets comprobados, mezcla de color real, subdivisión/emisores/orden verificados y AZTEC16 estructural) y deja `test_level_emit` en **38 855 comprobaciones**, 0 fallos, limpio en Clang `-O0`/`-O2` y ASan/UBSan. S-2 **no** se declara completo: la integración con el renderizador ya está hecha (Módulo 3, 5A, 5B y 4C), pero **falta la validación dinámica contra el ejecutable original**. El contrato revisado está en [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) §11.
- **Módulo 3 (2026-11-11): implementado en dos mitades.** La conversión
  portable `gex_emit_output → gex_geometry` vive en
  [`port/include/gex/geometry.h`](port/include/gex/geometry.h) +
  [`port/src/geometry/geometry.c`](port/src/geometry/geometry.c) y no depende de
  Windows ni de D3D11; la creación de `ID3D11Buffer` de vértices e índices vive
  en [`port/include/gex/render/d3d11_mesh.h`](port/include/gex/render/d3d11_mesh.h)
  + [`port/src/render/d3d11_mesh.c`](port/src/render/d3d11_mesh.c) y es
  Windows-only. Vértice de 28 B con posición, profundidad, color por vértice,
  UV, textura, capa y flags; deduplicación exacta y determinista; triángulos
  clipeados por profundidad descartados y contados; índices `R16_UINT` o
  `R32_UINT` según el conteo de vértices. Pruebas: `test_geometry` **6 963
  comprobaciones, 0 fallos** (Clang `-O0`/`-O2` y ASan/UBSan) y
  `test_d3d11_mesh` **108 comprobaciones, 0 fallos** con WARP y con hardware
  (feature level 11_1), incluida lectura de vuelta de ambos buffers y
  AZTEC16 real (2 242 triángulos, 3 918 vértices, 6 726 índices, 109 704 B +
  13 452 B). No hay shaders, ni `ID3D11InputLayout`, ni texturas, ni
  `DrawIndexed`: **los buffers existen y son verificables, pero no hay
  renderizado visible**. Detalle en
  [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) §12 y §13.
- **Módulo 5A (2026-11-11): pipeline de dibujo D3D11.** Implementado en
  [`port/include/gex/render/d3d11_pipeline.h`](port/include/gex/render/d3d11_pipeline.h)
  + [`port/src/render/d3d11_pipeline.c`](port/src/render/d3d11_pipeline.c)
  (Windows-only): vertex shader y pixel shader mínimos de color por vértice
  compilados **en ejecución** con `d3dcompiler_47.dll` (componente de Windows;
  no hay `fxc.exe` en el entorno y no se instala nada), `ID3D11InputLayout` que
  refleja los 28 B y los offsets publicados de `gex_vertex`, estados de
  rasterizado/blending/profundidad, viewport, constant buffer y `DrawIndexed`.
  El renderer R-3 acepta una geometría opcional
  (`gex_d3d11_renderer_set_geometry`, punteros prestados) y la dibuja entre el
  `ClearRenderTargetView` y el `Present`; sin geometría su comportamiento es
  el de siempre. La geometría de prueba es un cubo 3D
  ([`port/include/gex/geometry_shapes.h`](port/include/gex/geometry_shapes.h),
  portable) que la aplicación (`gexloop`) muestra en la ventana. Pruebas:
  `test_d3d11_pipeline` **137 comprobaciones, 0 fallos** (offscreen con WARP,
  sin ventanas) y `test_geometry_shapes` **355 comprobaciones, 0 fallos**
  (portable, con ASan/UBSan). Dos hallazgos documentados: el enlazador D3D11
  exige que el pixel shader reciba la **misma estructura** que el vertex shader
  declara como salida (con un parámetro suelto recibía SV_POSITION), y
  `D3D11_INPUT_ELEMENT_DESC` no tiene campo `Offset` (el byte offset va en
  `AlignedByteOffset`). Detalle en
  [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) §14.
- **Auditoría del Módulo 5A y primera ejecución real (2026-11-11):** se auditó
  el recorrido completo desde la inicialización hasta el cierre y **se corrigió
  la liberación parcial**: la limpieza estaba atada a una bandera
  (`geometry_ready`) y, si la malla fallaba después de crear el pipeline, se
  perdían los shaders, el input layout, los estados, el constant buffer, el
  handle de `d3dcompiler_47.dll` y los triángulos del cubo. Ahora cada recurso
  se libera según su propio estado y el cierre es completo aunque cualquier
  etapa intermedia falle. Además: el mensaje de error del pipeline **se perdía
  al limpiar** (el `memset` de la limpieza borraba el texto del compilador
  HLSL justo cuando el llamador iba a leerlo) — ahora se conserva; los
  errores de dibujo **se diagnostican** (`last_draw_status` y
  `last_draw_hresult` en el renderer, impresos por la aplicación); y el
  sombreado del cubo usaba una **normal sin normalizar**, que quemaba las
  caras a 255 (encontrado al mirar la ventana real, no en las pruebas
  offscreen) — corregido.
- **Evidencia, por categorías (separada):**
  - **Pipeline validado offscreen:** `test_d3d11_pipeline` 137 comprobaciones
    (287 con la inyección de fallos por etapa que se añadió en esta
    auditoría), 0 fallos, WARP y render target propio, sin ventanas.
  - **Aplicación compilada:** `gexloop.exe` enlaza device, swapchain, renderer,
    pipeline, malla y geometría; compila sin warnings propios.
  - **Ejecución real con ventana:** sí, en sesión de escritorio interactiva
    (sesión 1), con GPU real (dispositivo *hardware*, no WARP): 30 frames
    presentados, 0 errores de frame, salida limpia.
  - **Evidencia visual:** sí. La ventana se capturó con `PrintWindow` y se
    analizaron los píxeles: 105 959 de 470 000 (22,5 %) distintos del color de
    limpieza, con la caja del cubo centrada y los tres colores de sus caras
    visibles ((206,59,206), (91,26,26), (147,147,42)). La captura es una
    evidencia local y **no se publica en el repositorio**.
- **Módulo 5B (2026-11-11): primera geometría real de AZTEC16.DFX en la
  ventana.** Nuevo módulo portable
  [`port/include/gex/scene_level.h`](port/include/gex/scene_level.h) +
  [`port/src/scene/scene_level.c`](port/src/scene/scene_level.c) que encadena
  los módulos que ya existían (`gex_dfx_load` → `gex_dfx_load_level` →
  `gex_bsp_walk` → `gex_level_emit` → `gex_geometry_build`) sin duplicar
  ninguno. La aplicación acepta `--level <ruta>`: con ella dibuja la geometría
  real del nivel; sin ella, el cubo de prueba sigue disponible. Si la carga
  falla, se informa del error y **no se dibuja geometría inventada**: la
  aplicación sigue limpiando y presentando y cierra con normalidad.
  Estadísticas de AZTEC16: 16 082 entradas, 3 882 vértices y 9 609 polígonos en
  el descriptor, 815 hojas del BSP, **2 854 triángulos emitidos** (1 427
  pasadas de niebla), 0 descartados por profundidad, **4 914 vértices y 8 562
  índices** de geometría. La vista es **diagnóstica** (matriz de emisión
  sintética, niebla generada con 0x461895 y encuadre automático). Desde el
  2026-11-11 el módulo tiene además `gex_scene_level_load_camera()`, que
  carga el nivel con la **cámara original** (matriz de emisión `cam+0xE0`,
  prueba de esfera del BSP y la misma proyección) y reproduce las 307 hojas,
  la matriz de emisión bit a bit y los 1123 triángulos del original en el
  mismo orden de dibujo. Pruebas: `test_scene_level`
  **8 627 comprobaciones, 0 fallos** (portable, `-O0`/`-O2`/ASan+UBSan) y
  `test_level_emit` sube a **38 855**. Detalle en
  [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) §16.
- **Módulo 4A (2026-11-11): el contenedor de texturas `.VFX`.** REA estática del
  ejecutable original (`0x00461C32` construye la tabla global `0x006488F4`
  desde el `.VFX`: `count` en `+0x00`, registros con cabecera de `0x8C` B,
  tamaño del bloque en `+0x84`, datos en `+0x8C`; el puntero de `+0x10` lo
  escribe el juego y en el fichero es un valor de relleno que hay que
  ignorar). El recorrido así descrito termina exactamente en el EOF de los 37
  `.VFX` de `E2_A_ORIGINAL` (36 niveles + `GEX.VFX`). El formato de la textura está en `+0x0C` (1, 11, 12 en
  los originales); solo el formato 1 sube una paleta desde `+0x14` y el
  formato 12 activa el blending alfa. Implementado en
  [`port/include/gex/vfx.h`](port/include/gex/vfx.h) +
  [`port/src/asset/vfx.c`](port/src/asset/vfx.c) (portable): parser con
  validación estricta de offsets, tamaños, conteos y desbordamientos, tabla de
  entradas y bloques de datos crudos. **Auditoría correctiva (2026-11-11):** el recorrido tiene que
  terminar **exactamente en el EOF** (si sobran bytes, `GEX_VFX_ERR_FORMAT`) y
  la tabla **NCC** (`GuNccTable`) **solo se publica para el formato `YIQ_422`** (para 11 y 12,
  `palette = NULL` y `palette_size = 0`). Pruebas: `test_vfx` **1 668
  comprobaciones, 0 fallos** (`-O0`, `-O2` y ASan/UBSan), incluida la
  correspondencia DFX→VFX. **No se implementan decodificadores de píxel**: el
  formato de píxel, las dimensiones y la paleta completa **no están
  demostrados** (el juego entrega los bytes tal cual a Glide) y no se inventa
  nada. Detalle en
  [`docs/VFX_TEXTURE_FORMAT.md`](docs/VFX_TEXTURE_FORMAT.md).
- **Módulo 4B (2026-11-11) y auditoría correctiva:** el **formato de píxel, las
  dimensiones y el contenido de la tabla quedan DEMOSTRADOS**. El registro VFX
  es un **`GrTexInfo` de Glide 2.x** (`smallLod`, `largeLod`, `aspectRatio`,
  `format`, `data`): el `GrTexInfo` de la fuente que el juego construye en
  `0x0065BFA0` (`0x00432AB7..0x00432AE2`) tiene esa misma disposición y el
  cargador de `.VFX` (`0x00461C32`) rellena `+0x10` con `registro+0x8C`. Los
  identificadores de `+0x0C` son los de la enumeración `GrTextureFormat_t` de
  Glide 2.x: **1 = `GR_TEXFMT_YIQ_422`, 11 = `GR_TEXFMT_ARGB_1555`,
  12 = `GR_TEXFMT_ARGB_4444`**. El bloque de 112 B de `+0x14` es una
  **`GuNccTable`** y **no** una paleta (la paleta de Glide son 1 024 B, y el
  `type = 0` de `grTexDownloadTable` en `0x0046614A` es `GR_TEXTABLE_NCC0`);
  el `packed_data` de todas las tablas de los originales coincide byte a byte
  con el que calcula el SDK. Las **dimensiones** salen del LOD (`256 >> lod`)
  y del aspecto (`8x1`…`1x8`): el tamaño del bloque coincide con el esperado
  en **15 251 de 15 251 registros** de los 37 `.VFX` originales, todos con un
  único nivel. API nueva en `gex/vfx.h`: `gex_vfx_format_info_get`,
  `gex_vfx_ncc_table_twin`, `gex_vfx_ncc_table_parse/pack`,
  `gex_vfx_texture_info_get` y los decodificadores
  `gex_vfx_decode_argb1555/argb4444/yiq422/level` (salida RGBA8, alfa recto)
  en `port/src/asset/vfx_decode.c`. `test_vfx`: **2 968 comprobaciones, 0
  fallos** (`-O0`, `-O2` y ASan/UBSan). Detalle en
  [`docs/VFX_TEXTURE_FORMAT.md`](docs/VFX_TEXTURE_FORMAT.md) §4 y §6.
- **Módulo 4C (2026-11-11): las texturas del `.VFX` en D3D11.** El nivel
  deja de verse como una maqueta de color plano: el `.VFX` del nivel se carga,
  sus texturas se decodifican a RGBA8 (portable, `gex/vfx_texture.h`) y se
  suben a la GPU en un **atlas** 2D con un texel de borde replicado por
  textura (`gex/render/d3d11_texture.h`, Windows-only), con un sampler
  **lineal + WRAP** (los valores por defecto de Glide 2.x, que el juego nunca
  cambia) y **sin mipmaps** (los 15 251 registros medidos tienen un solo
  nivel). El vertex shader transporta la UV y el índice de textura
  (`nointerpolation uint`, por polígono) y el pixel shader muestrea el atlas y
  modula el color por vértice con el texel. La **UV se normaliza dividiendo
  entre 256** (no 255): el byte 255 del `.DFX` es el último texel, y con 255
  el sampler WRAP devolvía el primer texel (costura en el borde de cada
  polígono). La coordenada del original es `byte / 16.0f` (`0x0046619D`), con
  un divisor constante: el byte está en un espacio independiente de la
  resolución, y el port lo interpreta como coordenada en **texels** (la textura
  se repite cada `w x h` texels), que es lo que mantiene la densidad de texels
  constante entre texturas de distinta resolución. **Verificado en ejecución
  real** (GPU hardware, ventana Win32, 960×540): el nivel de AZTEC16 sale
  texturizado (3 101 colores distintos en la captura de la ventana, frente a
  la maqueta plana anterior). `test_vfx`: **3 010 comprobaciones, 0 fallos**
  (`-O0`, `-O2` y ASan/UBSan); `test_d3d11_pipeline`: **324** (WARP); suite
   completa **16/16**. **Límites:** la niebla se aplica antes de la
   textura (el original la aplica después) y el blending alfa se aplica a todo
   el dibujo (el original, por polígono). La cámara real del juego ya está
   integrada en el renderer (§15 de `docs/reports/scene/S2_CAMERA_VISIBILITY.md`); de esa ruta
  [`docs/VFX_TEXTURE_FORMAT.md`](docs/VFX_TEXTURE_FORMAT.md) §9 y
  [`docs/D3D11_FIRST_SCENE_PLAN.md`](docs/D3D11_FIRST_SCENE_PLAN.md) §18.
- **Pendiente de integración:** los **materiales de producción** (el shader
  actual modula el color por vértice con el texel, pero no hay materiales
  NCC con iluminación), el ***depth buffer***, el **blending por polígono**
  del original, la **niebla aplicada después de la textura** (ahora se
  aplica antes, dentro del color por vértice), la **cámara real del juego**,
  el *resize* de la ventana y la animación. MAP7 ya se renderiza con la
  trayectoria de posición real conectada al renderer D3D11: 428 updates,
  re-emisión de la escena y buffers GPU actualizados, con ejecución Win32
  verificada. La orientación todavía no se interpola y el estado del menú
  sigue sin aislarse. También sigue pendiente la validación dinámica completa
  de S-2 contra el ejecutable original. `PROJECT_STATUS.svg` no cambia
  (MAIN 40 %).

### Planificación: Primer Escenario Original en Direct3D 11 (2026-11-07)

- **Objetivo:** Determinar el camino mínimo para transformar geometría BSP de niveles en datos renderizables por el port D3D11.
- **Nivel de prueba:** AZTEC16.DFX (el más completo y mejor documentado).
- **Arquitectura propuesta:** 5 módulos (Parser DFX, Recorrido BSP, Generador de Buffers, Cargador de Texturas, Integración Renderer).
- **Hitos definidos:**
  1. Parser DFX Operativo - leer AZTEC16.DFX y extraer descriptor
  2. Recorrido BSP Funcional - implementar algoritmo de `0x401C00`
  3. Buffers D3D11 Generados - convertir geometría a buffers D3D11
  4. Texturas Cargadas - cargar .VFX y crear texturas D3D11
  5. Primer Renderizado Completo - renderizar AZTEC16 con D3D11
- **Bloqueos reales:** Shaders (no documentados en U-1), formato NCC (conversión a D3D11), sistema de coordenadas.
- **Estado de los hitos (2026-11-11):** Hito 1 (parser DFX) implementado y validado; Hito 2 (recorrido BSP) con recorrido estructural, visibilidad original de cámara y **emisión de polígonos** implementados y auditados (889 comprobaciones de cámara + 37 de BSP + 38 855 de emisión, 0 fallos); Hito 3 (buffers D3D11) **implementado**: conversión portable (`gex_geometry`) y creación real de vertex/index buffers (`gex_d3d11_mesh`) con WARP y hardware, 6 963 + 108 comprobaciones, 0 fallos; Hito 5 **parcial**: el Módulo 5A añade el pipeline de dibujo real (shaders, input layout, estados, `DrawIndexed`) y una geometría 3D de prueba visible en la ventana, 137 + 355 comprobaciones, 0 fallos. El **Hito 4 (texturas) está cerrado** (Módulo 4C: las texturas del `.VFX` se decodifican y se muestrean en D3D11, verificado en ejecución real con GPU hardware); quedan la validación dinámica de S-2 contra el ejecutable original y el resto del Hito 5 (materiales de producción, *depth buffer*, blending por polígono, niebla después de la textura y la cámara real). La mecánica de carga está documentada en `docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md`.
- **Evidencia clave:** `docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md` (carga/relocalización verificada), `docs/reports/u1/U1_CONSOLIDACION.md` (geometría BSP demostrada), código R-1 a R-4 (renderer base), AZTEC16.DFX (caso de prueba completo).

### Avances recientes (U-1 - Geometría Original)

> **Corrección de fondo (U-1f, 2026-11-05).** Las conclusiones de U-1a…U-1e sobre
> «stride de 12 bytes», «cálculo de w» y «`0x00432DD1` = ruta 3D» eran
> **incorrectas** y quedan retiradas. Hechos corregidos:
> `0x00432BBD` es un **glifo de texto 2D** (índice de glifo → celda 16×16 de
> `FONT.3DF`, quad 8×8, stride de vértice 0x3C); `0x00432DD1` es un **rectángulo
> 2D sólido** (`x=arg1&0xFF`, `y=(arg1>>8)+3`, `w=(arg2&0xFF)<<4`,
> `h=(arg2>>8)*12`, sin textura). La **geometría 3D real** está en `0x0046558A`
> (17 068 B): flujo de comandos con opcode en `byte[+0xB]`, índice de 14 bits
> (`& 0x3FFF`) hacia la tabla de texturas `0x006488F4` y vértices *inline*.
> Evidencia completa: [`docs/reports/u1/U1F_RESULTADOS.md`](docs/reports/u1/U1F_RESULTADOS.md).

- **U-1a (stride y campos):** CORREGIDO en U-1f — no hay struct de 12 B; los
  argumentos de `0x00432DD1` son bytes empaquetados `x|(y<<8)` y `w|(h<<8)`.
- **U-1b (cálculo de w):** CORREGIDO en U-1f — el `1.0f` se escribe en
  `vértice+0x20` (campo no verificado) y el `+8` es el tamaño del quad de glifo;
  no hay cálculo de `w`.
- **U-1c (geometría completa):** CORREGIDO en U-1f — se construyen quads 2D
  (glifo 8×8 y rectángulo), no geometría 3D.
- **U-1d (recuperación de índices):** CORREGIDO en U-1f — el primer argumento de
  `0x00432BBD` es un índice de glifo (`(char-0x20)&0x3F`); los registros vienen
  de la lista de 6 B en `0x0065BFC0` (contador `0x0065CBE0`, emisor
  `0x00432852`).
- **U-1e (relación geometría-índices):** CORREGIDO en U-1f — no hay secuencia de
  índices; las hipótesis H1 y H6 quedan retiradas.
- **U-1f (relación índices-recursos):** COMPLETADO (2026-11-05) — `FONT.3DF`
  cargado por `0x004329EF` y referenciado por `[0x0057B5EC]`; `.VFX` construye la
  tabla `0x006488F4` (`0x00461C32`); `.DFX` alimenta el flujo 3D (`0x00461E0B`,
  relocalización `0x004735C0`); orquestador `0x0043B11D`.
- **U-1g (relación con DFX/VFX):** COMPLETADO (2026-11-06) — flujo de comandos
  de `0x0046558A` (un comando por llamada; lista enlazada de registros de 8 B de
  cabecera; opcode en `byte[+0xB]`; prefijo `0xE1`; vértices *inline*), pool
  `0x64FF00 + 0x6000*level[+0x14]` con doble buffer, índice de 14 bits
  (`word[+0x1A] & 0x3FFF`) → `0x006488F4`, y formatos `.DFX` (`{count,
  offsets[]}` + imagen relocalizable) y `.VFX` (`count` + registros
  `0x8C+[+0x84]`) validados con `GEX.DFX`/`GEX.VFX`. Evidencia completa:
  [`docs/reports/u1/U1G_RESULTADOS.md`](docs/reports/u1/U1G_RESULTADOS.md).

- **U-1h (interpretación final):** COMPLETADO y AUDITADO (2026-11-06;
  auditoría final 2026-11-07) — contenedor `.DFX`
  (`count` + offsets + imagen en `4*((count+0x200)&~0x1FF)`) y descriptor de
  nivel con encadenado exacto de regiones; nodo BSP `0x20` B (unión interno/hoja,
  tipo `+0x12` = 1/2); polígono `0x14` B, vértice 12 B, normal 6 B y auxiliar UV
  12 B (índice de textura en `word[+6]`); recorrido de dibujo `0x401C00` →
  `[0x64FEA4]` → `0x4269C2` → `0x426256`/`0x426588` → `0x469836` → `0x46558A`;
  colisión segmento–BSP `0x41A203`; tabla de despacho corregida (11 handlers);
  anomalías de U-1g resueltas y `0x64FB40` identificado como rectángulo de fondo
  `0xF0`. La consulta `0x4024B9` + `0x5015A9` marca polígonos `0x20`; su uso como
  *pickups*/triggers es **hipótesis** (no hay polígonos `0x20` en los tres
  niveles). `GEX.DFX` es un modelo/personaje, no un nivel. Evidencia completa:
  [`docs/reports/u1/U1H_RESULTADOS.md`](docs/reports/u1/U1H_RESULTADOS.md) (§18: auditoría final).

- **Consolidación documental (2026-11-07):** `docs/reports/u1/U1_CONSOLIDACION.md` fija el
  estado campo a campo del descriptor (10 demostrados, 1 hipótesis,
  3 sin identificar, 2 parciales), separa geometría BSP de nivel /
  geometría de modelos / formatos de comandos y registra los pendientes
  expresos: `GEX.DFX` sin descodificar, emisor del opcode `0x2C`, layout de
  `grDrawPlanarPolygonVertexList` para `0x28` y propósito del segundo
  registro de `0x426588`.

- **Ruta de emisión de polígonos (2026-11-10, solo documentación):**
  `docs/reports/scene/S2_BSP_TRAVERSAL.md` §5 reconstruye con evidencia estática el tramo
  `0x43DC3A` → `0x43DED0` → `0x4269C2` → `0x426256`/`0x426588` → buckets →
  `0x469836` → `0x46558A`: cinco argumentos de llamada, contrato de retorno
  (cursor final), buffer de comandos frente a bucket array, formatos de
  polígono/vértice/UV/comando, proyección a píxeles de 10 bits, subdivisión
  en cuatro triángulos, niebla, *culling* 2D por determinante y orden de
  buckets `(z>>2) + 4*capa`. Se corrige que la capacidad se reserva por
  polígono (`0x34` B), no por comando. **Estado posterior (2026-11-11):** esa
  ruta ya está implementada en `gex_level_emit` y consumida por el Módulo 3; lo
  que sigue faltando es la validación dinámica contra el ejecutable. Detalle en
  `docs/reports/u1/U1H_RESULTADOS.md` §20 y en `docs/D3D11_FIRST_SCENE_PLAN.md` §11–§13.

### Pendientes

- **Sin bloques de U-1:** Subfase C cerrada documentalmente. Quedan campos
  y ramas marcados como abiertos en U-1h §13.3/§14 y en
  `docs/reports/u1/U1_CONSOLIDACION.md` §6: consumidores de `desc+0x10/+0x14`, `desc+0x30`,
  `desc+0x34` y `desc+0x3C`; estado de `desc+0x38` (hipótesis); bits de
  flags sin consumidor; emisor del opcode `0x2C`; layout de `0x28`;
  propósito del segundo registro de `0x426588` y formato del modelo
  `GEX.DFX`. Su cierre, si se autoriza ejecución, exige instrumentación
  dinámica.
- **Semántica de juego de la consulta esférica:** `0x4024B9` + `0x5015A9` está
  demostrada, pero no hay polígonos `0x20` en `AZTEC16`, `CIRCUIT0` ni `REZOP2`;
  confirmar si son *pickups*/triggers exige un nivel con esos polígonos o una
  traza en ejecución.
- **Abiertas de U-1f:** `0x004338D7` (rama `estilo & 0x80`), layout del vértice de
  rectángulo 2D y layout del vértice de `grDrawPlanarPolygonVertexList`
  (resuelto el consumidor, no el layout completo).
- **Carga `.DFX` (auditoría 2026-11-08):** la variante `0x00461ECA` ya está
  analizada (firma `dfx_load_at(path, dest)`, sin llamadores estáticos en este
  build, copia truncada). Quedan abiertas la identidad exacta de los thunks de
  E/S, la generalización de `[0x647FAC]` fuera de esta ruta, el propósito de la
  variante y la constante `0x801FC000`, y las direcciones absolutas reales en
  ejecución. Detalle en
  [`docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md`](docs/reports/u1/U1_DFX_RELOCATION_AUDIT.md) §F y §H.

## Estado vigente del port gráfico (R-1 a R-5)

R-3, R-4 y R-5 están **COMPLETADOS**: implementación básica del renderer D3D11 con device, swapchain, Present, clear y render target view. Pruebas verificadas en modo WARP con 145 checks (15 en una sesión sin escritorio, donde la parte de swapchain se omite), 0 fallos. **Geometría (Módulo 3, 2026-11-11):** existen ya vertex/index buffers reales —`gex_geometry` + `gex_d3d11_mesh`— con vértices de 28 B (posición, profundidad, color, UV, textura, capa, flags), creados con WARP y con hardware y verificados por lectura de vuelta. **Dibujo (Módulo 5A, 2026-11-11):** el renderer dibuja esa geometría con un vertex/pixel shader propios, `ID3D11InputLayout`, estados y `DrawIndexed`; la aplicación muestra un cubo 3D de prueba. Lo que sigue sin existir es el material de producción: *depth buffer*, blending por polígono del original y materiales con iluminación; las **texturas ya están** (Módulo 4C) y la carga del nivel real también, así que **la geometría visible es la del juego, pero con el encuadre diagnóstico y sin materiales**.