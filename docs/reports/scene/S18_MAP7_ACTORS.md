# S-18 — Actores dinámicos de MAP7 en el port DX11: el Gex de esmoquin y el OVNI

> **Sesión:** S-18 (plan de escena D3D11) · **Fecha:** 2026-12-05 ·
> **Rama:** `dev/gex` · **Alcance:** reabrir la conclusión de S-17 sobre el
> OVNI, identificar con evidencia al Gex animado del menú, medir su colocación
> y su pose, medir la órbita del OVNI, y dibujar esos actores en el port DX11
> sin tocar la cámara, la geometría, el cielo ni las texturas ya validados.
>
> S-17 concluyó que «el UFO no existe» y que todas las clases de personaje
> tenían **1 subparte**. S-18 corrige ambas conclusiones con medidas nuevas y
> las sustituye por datos reproducibles. No se ha modificado ningún ejecutable,
> asset ni fichero de la instalación original: las lecturas se hicieron en copia
> y el trazado en una instancia en ejecución.

---

## 1. Resumen ejecutivo

1. **El OVNI sí existe y es un actor de nivel.** Su clase es `dork____`
   (`MAP7.DFX`, clase `0xD0834`, modelo `0xD0884`): **96 vértices, 186
   polígonos, 1 subparte, radio 715**, caja local
   `[-559,-611,-280]..[560,612,417]`. Su registro de objeto (`0x988C`) está en
   `(8692,-11413,-398)` con `yaw = -2048`.
2. **La órbita está medida, no inventada.** El trazador devolvió **280 muestras
   únicas** entre 32 848 y 59 980 ms (25 Hz, paso 40 ms). La primera muestra
   dibujada cae en el **fotograma lógico 414** (el trazado de actores empieza en
   25 939 ms = fotograma 0 a 60 Hz). Entre las muestras 120 y 121 hay un
   **hueco de dibujo** de 37 649→52 215 ms (**14,57 s**) que el port reproduce.
3. **El Gex animado es `tuxgex2_`, no la escultura central.** La escultura
   `gex_____` de `(2850,175,22)` es estática y ya se dibujaba. El anfitrión de
   esmoquin es `tuxgex2_` (`0xCD068`/`0xCD0CC`): **334 vértices, 615 polígonos,
   40 subpartes**, radio 298, con las texturas `319/441/444/446/463/465` y los
   colores planos del payload. **S-17 se equivocó al afirmar que las clases de
   personaje tenían 1 subparte.**
4. **La pose del anfitrión está medida.** El volcado en ejecución devuelve
   **40 registros de 32 B** (base 3×3 Q12 por columnas + 3×`int32` de posición
   de mundo) del actor `gex_____` en `(2850,175,22)`. `tuxgex2_` comparte
   esqueleto, así que la pose se aplica a sus vértices locales. El port usa una
   **pose idle medida** (una instantánea), no una animación inventada.
5. **La colocación del anfitrión es una reconstrucción documentada, no una
   medida de runtime.** El anfitrión no está en la tabla de objetos (lo coloca
   el código del jugador). Su ancla se obtiene retroproyectando el apoyo de los
   pies de la referencia —`(480,364)` en 512×384— sobre el plano `z=0` con la
   cámara medida del fotograma 428: **(2641,99,0)** a profundidad 515. Se
   documenta como reconstrucción (ancla medida + cámara medida + plano).
6. **Farolas y antorchas salen de la tabla de objetos.** Cuatro `slim____` en
   `(4276,-1094,97)`, `(5766,3325,-290)`, `(6272,2599,-290)` y
   `(3640,1270,97)`; dos `tork____` en `(4098,585,384)` (`yaw = -11`) y
   `(4098,-284,384)` (`yaw = -2042`). La lectura de S-17 que llamó «Gex de pie»
   a `slim____` queda cerrada: `slim____` es una **farola**.
7. **Ya se dibuja en DX11.** En el fotograma 428 el port emite el nivel y el
   menú (1 822 triángulos) y añade **1 257 triángulos de actor**: 615 del
   anfitrión, 380 de las cuatro farolas (95 cada una), 76 de las dos antorchas
   (38 cada una) y 186 del OVNI. En el fotograma 704 el OVNI entra en el hueco
   medido y quedan **1 071** triángulos.
8. **El flipbook de las antorchas se reproduce.** La capa usa las ventanas
   `565..569` y `570..574` y avanza un fotograma por actualización desde el
   fotograma 414. Con la cámara mirando a la antorcha, el 414 usa `565`/`570` y
   el 415 usa `566`/`571`.
9. **Verificación.** `test_actor_scene` añade **741 comprobaciones** (recuentos,
   puerta del reloj, ancla del anfitrión, hueco del OVNI y flipbook) y la suite
   completa queda en verde. Capturas DX11 reales en 414, 428, 600, 704 y 1 620.
10. **Alcance.** No se toca la cámara, la geometría, el cielo, las texturas ni
    la composición validados. MAP7 sigue en **10/15 (67 %)** y la barra
    principal en **10 % (1/10)**: los actores entran dentro del entregable 8 ya
    contado y el encuadre exacto del menú (entregable 13) sigue abierto.

---

## 2. Método y cobertura real de las grabaciones

| Fuente | Qué cubre | Resolución / ritmo | Uso en S-18 |
|---|---|---|---|
| Trayectoria de cámara (S-3) | 428 muestras, del fotograma 0 al 428 (7,1 s) | 60 Hz | Reloj de actores: fotograma 0 = inicio de la trayectoria; menú = 428. |
| Grabación del menú (S-17) | 241 fotogramas tras el menú detenido | 640×480, 30 fps | Confirmó que el anfitrión anima y la figura central no. |
| Traza del OVNI (S-18) | 280 muestras únicas, 32 848–59 980 ms | 25 Hz (40 ms) | Órbita, hueco de 14,57 s y reaparición. |
| Volcado de pose (S-18) | 1 instantánea de 40 subpartes | — | Pose del anfitrión en el fotograma 428. |
| Referencia del menú | Fotograma 428 detenido | 640×480 (×1,25 sobre 512×384) | Ancla de los pies del anfitrión y comparación visual. |

**Cobertura del intervalo.** El vuelo queda cubierto por las 428 muestras de
cámara. El menú detenido se cubre con el reloj de 60 Hz del port y con la
grabación de 241 fotogramas de S-17. El OVNI se cubre con la traza de 25 Hz
hasta 59 980 ms; **no** hay muestras entre 37 649 y 52 215 ms porque el actor
no se dibujó en ese tramo, y esa ausencia se usa como dato (hueco), no se
rellena. El fotograma 1 620 cae en el segundo tramo y se verificó por captura.

**Regla de evidencia.** Ninguna posición, trayectoria ni pose se ha estimado a
ojo: o sale de la tabla de objetos del `.DFX`, o sale de la traza, o es una
retroproyección declarada como tal. Lo que no se pudo medir queda en la sección
de pendientes.

---

## 3. Inventario y correcciones a S-17

La tabla de objetos de `MAP7.DFX` tiene **151 registros de 48 B** en
`0x7CCC + i·48`:

| Offset | Campo |
|---:|---|
| `+0x00` | puntero a la clase (offset en la imagen) |
| `+0x04` | offset auxiliar |
| `+0x0C` | `int16` de orientación (4096 = 360°) |
| `+0x10` | `3 × int16` de posición de mundo |

Registros usados por S-18 (todos verificados en el `.DFX`):

| Registro | Clase | Posición | Yaw |
|---|---:|---|---:|
| `0x8F2C` | `tork____` | `(4098, 585, 384)` | `-11` |
| `0x8F5C` | `tork____` | `(4098, -284, 384)` | `-2042` |
| `0x979C` | `slim____` | `(4276, -1094, 97)` | — |
| `0x97CC` | `slim____` | `(5766, 3325, -290)` | — |
| `0x97FC` | `slim____` | `(6272, 2599, -290)` | — |
| `0x982C` | `slim____` | `(3640, 1270, 97)` | — |
| `0x988C` | `dork____` | `(8692, -11413, -398)` | `-2048` |
| 57 | `tvmenu__` | `(2900, -84, -528)` | — |
| 61–64 | rótulos | `(2758, 412, 115/143/170/198)` | — |

**Correcciones a S-17.**

- El «Gex de pie» de S-17 **no** era el anfitrión: `slim____` es una farola
  (cono azul, lámpara roja, poste naranja y base gris en el render offline).
- Las clases de personaje **no** tienen una subparte: `tuxgex2_` tiene 40.
- El OVNI **no** es un resultado negativo: existe, es `dork____`, y su
  movimiento está medido en la traza.
- La escultura central `gex_____` de `(2850,175,22)` es estática y no es el
  anfitrión animado.

---

## 4. El anfitrión: `tuxgex2_`

### 4.1 Identidad y geometría

| Dato | Valor |
|---|---|
| Clase en `MAP7.DFX` | `tuxgex2_`, offset `0xCD068` |
| Modelo | `0xCD0CC` |
| Vértices / polígonos | **334 / 615** |
| Subpartes | **40** (24 B cada una) |
| Radio | **298** |
| Texturas | `319` (92 pol.), `441` (4), `444` (4), `446` (4), `463` (3), `465` (2) |
| Color plano | 506 polígonos del payload |

Colores planos del payload (AARRGGBB) y recuento de polígonos:

| Color | Polígonos | Uso observado |
|---|---:|---|
| `0x301F9000` | 146 | piel verde |
| `0x301FBAE1` | 255 | vientre/zonas claras |
| `0x309B6800` | 54 | hocico/zonas azul-verdosas |
| `0x3088004F` | 14 | interior de boca/ojos |
| `0x305F5FBB` | 8 | detalle |
| `0x303636BE` | 9 | detalle |
| `0x300000AC` | 20 | detalle oscuro |

La cifra de 615 polígonos coincide con la del modelo de la escultura: ambos
comparten topología y esqueleto, y cambian materiales y texturas. Por eso la
pose medida sobre `gex_____` se puede aplicar a `tuxgex2_`.

### 4.2 Pose idle medida

El volcado en ejecución del array de subpartes devuelve **40 registros de
32 B**:

```
struct { int16_t m[9]; int32_t p[3]; }   /* 9 int16 Q12 por columnas + 3 int32 */
```

Cada registro transforma los vértices locales de su subparte:
`mundo = (m · v) >> 12 + p`. El registro 0 es la raíz en `(2850,175,22)`; las
subpartes suben en `z` hasta la cabeza (`20` y `21`, `z = 280/270`) y la cola
baja hasta `(2970,63,132)`. La pose se capturó al final del vuelo, que es la
pose que el menú mantiene como idle; **no se ha inventado** ningún fotograma
intermedio.

> **Límite.** S-17 midió que el anfitrión anima de forma continua (142
> imágenes distintas en 241 fotogramas). S-18 reproduce **una** pose medida, no
> el ciclo completo: harían falta volcados por fotograma. Queda documentado
> como pendiente y no se simula.

### 4.3 Colocación reconstruida

El anfitrión no está en la tabla de objetos: lo dibuja el código del jugador.
La única evidencia de su posición es la referencia del menú detenido. El
procedimiento, declarado como reconstrucción:

1. Ancla visual: los pies tocan el suelo en `(480,364)` de 512×384.
2. Cámara real del fotograma 428: `pos = (2243,487,196)`,
   `euler = (-29,0,2842)`, `focal = 320`, `cx = 192…256`.
3. Plano del suelo `z = 0`.
4. Retroproyección del rayo de `(480,364)` sobre `z = 0` → **(2641,99,0)**,
   profundidad 515.

La pose medida se traslada por `(-209,-76,-22)` desde su origen
`(2850,175,22)`. La caja resultante es `(2558,-29,-1)..(2775,160,281)` con los
pies en `z ≈ 0`. La orientación de la matriz raíz mira hacia `(+x,-y)`, que
desde el ancla apunta al televisor, como en la referencia; no se gira ni se
escala.

**Verificación en pantalla.** En el fotograma 428 los 615 triángulos del
anfitrión proyectan una silueta que cubre `x = [414..567]`, `y = [74..381]`; el
ancla `(480,364)` cae dentro y los pies quedan en el tercio inferior
(`max_y ≤ 400`). La captura DX11 muestra al Gex de esmoquin en el borde
derecho, con camisa blanca, chaqueta negra y cabeza verde, parcialmente oculto
por el barril y el arbusto, igual que en la referencia.

---

## 5. El OVNI: `dork____`

| Dato | Valor |
|---|---|
| Clase | `dork____`, offset `0xD0834` |
| Modelo | `0xD0884` |
| Vértices / polígonos | **96 / 186** |
| Subpartes | **1** |
| Radio | **715** |
| Caja local | `[-559,-611,-280]..[560,612,417]` |
| Registro | `0x988C`, `(8692,-11413,-398)`, `yaw = -2048` |

### 5.1 Órbita medida y hueco

La traza contiene **280 muestras únicas**, de 32 848 a 59 980 ms, a 25 Hz
(paso 40 ms), con la posición en el registro de actor `+0x48`. La primera
muestra dibujada, 32 848 ms, se corresponde con el **fotograma lógico 414**
(25 939 ms = fotograma 0 a 60 Hz; `(32848-25939)/1000*60 ≈ 414`). El port
mapea los fotogramas a muestras con la relación **12/5** (60/25 Hz):

```
muestra = (frame - 414) * 5 / 12
```

La secuencia se divide en tres tramos, tal como los devolvió el trazador:

| Tramo | Muestras | Fotogramas a 60 Hz | Duración |
|---|---:|---:|---:|
| Primer pase | 121 (0–120) | 290 | 4,83 s |
| Hueco de dibujo | — | 874 | **14,57 s** |
| Segundo pase | 159 (121–279) | 381 | 6,35 s |
| **Periodo** | **280** | **1 545** | **25,75 s** |

El OVNI se dibuja en los fotogramas **414–703**, desaparece en **704–1577** y
vuelve en **1578–1958**; después repite. La comprobación estructural
`test_actor_scene` fija el hueco en el 704 (1 071 triángulos, sin los 186 del
OVNI) y una captura en el 1 620 lo muestra de nuevo.

### 5.2 Trayectoria en pantalla

La órbita cruza el cielo de derecha a izquierda. Con la cámara del menú, las
muestras del primer pase proyectan desde `x ≈ 820` (fuera de cuadro por la
derecha) hasta `x ≈ 68` (arriba a la izquierda), pasando por la parte alta del
encuadre. En la captura del 600 el OVNI está sobre la cabeza de la escultura;
en la del 1 620 asoma por el borde superior. **No se ha inventado** ninguna
posición para forzar el paso «tras el televisor»: el port dibuja el ancla
medida y, al no tener *depth buffer*, el platillo se pinta por delante. La
oclusión real detrás del televisor queda como pendiente del renderer.

---

## 6. Farolas y antorchas

- **Cuatro farolas `slim____`.** El modelo es una farola (poste, lámpara y
  base), no un Gex. Posiciones exactas de la tabla de objetos (sección 3).
  Aportan 95 triángulos cada una.
- **Dos antorchas `tork____`.** 23 vértices, 38 polígonos y 3 subpartes; la
  subparte 0 es el soporte y las subpartes 1 y 2 son los dos *quads* aditivos
  con las ventanas de flipbook `565..569` y `570..574`. Aportan 38 triángulos
  cada una. El port avanza una textura por actualización desde el fotograma
  414.

La antorcha de nivel `370` sigue estática, como en S-17: es una textura única y
no se le inventa animación.

---

## 7. Implementación en el port

### 7.1 Módulos nuevos

- `port/include/gex/actor_scene.h` y `port/src/scene/actor_scene.c`: capa de
  actores (crear/destruir, texturas, emitir, estadísticas). Contiene las mallas
  del anfitrión (pose medida), las cuatro farolas, las dos antorchas y el OVNI
  (órbita), el flipbook y la conversión de color del payload.
- `port/src/scene/actor_pose_gex.h`: 40 registros de pose generados desde el
  volcado `s18_gex_arr.bin`.
- `port/src/scene/actor_orbit_dork.h`: 280 muestras de órbita generadas desde
  `s18_tr13.tsv`.

### 7.2 Integración en la escena

- `gex_scene_level_enable_actors`, `gex_scene_level_actor_textures`,
  `gex_scene_level_add_actors` y `gex_scene_level_actors_tick`.
- La capa se añade **después** del nivel y del menú. Antes de re-emitir se
  retira el sufijo anterior (`scene_strip_actors`) y, al reconstruir la
  emisión, `actor_triangles` se pone a 0 para no recortar triángulos del nivel.
- El reloj de actores avanza en `gex_scene_level_camera_path_step`; el menú
  detenido lo incrementa en cada actualización y solo re-emite la capa de
  actores.
- La aplicación (`i4_main_win32.c`) prioriza las **43 texturas de actor** en el
  atlas, activa la capa con `--camera-path` y ofrece `--actor-frame N` para
  capturas reproducibles.

### 7.3 Comportamiento con y sin actores

Sin `gex_scene_level_enable_actors` la escena es exactamente la de S-17: el
vuelo y el menú no cambian. Con actores, antes del fotograma 414 no se emite
ningún triángulo de actor y el vuelo sigue idéntico; desde el 414 se añaden los
1 257 triángulos.

---

## 8. Verificación

### 8.1 Pruebas

`test_actor_scene` (**741 comprobaciones, 0 fallos**) comprueba contra
`MAP7.DFX` real:

1. Recuentos: 615 (anfitrión), 380 (4 farolas), 76 (2 antorchas), 186 (OVNI)
   y 280 muestras de órbita.
2. Texturas: al menos 30, con `319`, `565`, `570` y `466`.
3. Puerta del reloj: 413 fotogramas sin actores; en el 414 aparecen los 1 257.
4. Ancla del anfitrión: la silueta cubre `x = [414..567]`, `y = [74..381]`;
   `(480,364)` cae dentro y `max_y ≤ 400`.
5. Hueco: en el 704 el OVNI no se emite y quedan 1 071 triángulos.
6. Flipbook: el 414 usa `565`/`570` y el 415 usa `566`/`571`.

La suite completa (`port/build.ps1 test`) termina con **0 fallos** en todos los
binarios.

### 8.2 Capturas DX11 reales

| Captura | Reloj de cámara / actor | Qué demuestra |
|---|---|---|
| `s18_ufo_414` | cámara 414, actores 414 | Primera emisión de actores al final del vuelo. |
| `s18_port5` | cámara 428 + menú, actores 428 | Anfitrión, farolas y antorchas junto al televisor. |
| `s18_ufo_600` | 428 + menú, actores 600 | OVNI visible en el primer pase. |
| `s18_ufo_704` | 428 + menú, actores 704 | Hueco: sin OVNI (1 071 triángulos). |
| `s18_ufo_1620` | 428 + menú, actores 1 620 | Reaparición del OVNI en el segundo pase. |

La comparación con la referencia del menú confirma la posición del anfitrión y
su aspecto (Gex verde con esmoquin, camisa blanca y chaqueta negra). El
encuadre general del menú sigue siendo el de S-16: los rótulos están unos
(+82,+75) px desplazados y el televisor es algo más ancho; **no se ha tocado**
porque la cámara del vuelo está validada y el encuadre exacto es un pendiente
declarado.

---

## 9. Límites y pendientes

1. **Sin *depth buffer*.** Los actores se dibujan sobre el nivel y el menú: una
   farola puede tapar el barril y parte del anfitrión, y el OVNI no puede
   quedar oculto tras el televisor. Es una limitación del renderer actual, no
   de los datos.
2. **Pose idle única.** Solo se dispone de un volcado de 40 subpartes; el ciclo
   de animación del anfitrión (S-17: 142 imágenes distintas) no está
   reconstruido. No se simula movimiento.
3. **Ancla del anfitrión reconstruida.** `(2641,99,0)` depende del ancla de la
   referencia, de la cámara del 428 y del plano `z = 0`; no es una lectura del
   registro de actor (el anfitrión no está en la tabla).
4. **Fase del OVNI reconstruida.** El mapeo 12/5 y el inicio en el 414 salen de
   los timestamps del trazador; el hueco se reproduce como ausencia de dibujo.
5. **Encuadre del menú.** Sin cambios respecto a S-16.
6. **Pantalla inferior del televisor, guirnalda de luces y patrón de hierba.**
   Siguen en el entregable 14, sin cambios.
7. **Tono del anfitrión en DX11.** La captura real sale algo más oscura que el
   render offline con las mismas texturas (`319/441/444/446`). La diferencia se
   atribuye al muestreo de textura y al atlas del pipeline y **no se ha
   corregido** para no alterar el resto de la escena; el aspecto y la
   colocación sí coinciden.
8. **Navegación funcional del menú.** Fuera del alcance de S-18.

---

## 10. Respuestas directas

1. **¿Quién es el Gex animado?** El anfitrión de esmoquin del borde derecho:
   Gex vestido de esmoquin, con la cabeza verde, el hocico claro y la camisa
   blanca. No es la escultura central, que es estática.
2. **¿Qué clase y modelo usa?** `tuxgex2_` de `MAP7.DFX` (clase `0xCD068`,
   modelo `0xCD0CC`), 334 vértices, 615 polígonos, 40 subpartes, radio 298,
   con las texturas `319/441/444/446/463/465` y colores planos del payload.
3. **¿Qué idle reproduce?** Una **pose idle medida** de 40 subpartes, capturada
   al final del vuelo; el ciclo completo de la animación no está reconstruido.
4. **¿Existe el OVNI?** Sí: `dork____` (clase `0xD0834`, modelo `0xD0884`),
   96 vértices, 186 polígonos, 1 subparte, radio 715.
5. **¿Qué trayectoria sigue?** Una órbita medida de 280 muestras: primer pase
   de 121 muestras (290 fotogramas), hueco de dibujo de 14,57 s (874
   fotogramas) y segundo pase de 159 muestras (381 fotogramas); periodo 1 545
   fotogramas. Empieza en el fotograma 414.
6. **¿Cómo se colocan los actores?** Farolas, antorchas y OVNI salen de la tabla
   de objetos de 48 B (`+0x0C` yaw, `+0x10` posición). El anfitrión no está en
   la tabla: su ancla se reconstruye por retroproyección sobre `z = 0`
   (`(2641,99,0)`) y su pose sale del volcado de 40 subpartes.
7. **¿Qué actores se dibujan ya?** Anfitrión, cuatro farolas, dos antorchas con
   flipbook y OVNI. La escultura central y el resto de la escena siguen como en
   S-16.
8. **¿Qué queda pendiente?** *Depth buffer* para oclusiones, ciclo completo del
   idle, encuadre exacto del menú, pantalla inferior del televisor, guirnalda y
   navegación funcional.
9. **¿Qué pruebas lo respaldan?** `test_actor_scene` (741 comprobaciones), la
   suite completa en verde y cinco capturas DX11 reales (414, 428, 600, 704 y
   1 620).
10. **¿Dónde está documentado?** En este informe y en `PROJECT_STATE.md`,
    `CHANGELOG.md`, `ROADMAP.md`, `docs/PROJECT_STATUS.md`,
    `docs/D3D11_FIRST_SCENE_PLAN.md`, los índices, `README.md`, `README_ES.md`
    y `docs/PROJECT_STATUS.svg`.
11. **¿Qué se publicó?** Tres commits en `dev/gex` (código, documentación y límite del tono), sin
    *force-push*, sin ramas nuevas y sin tocar `main`; `HEAD` = `origin/dev/gex`
    y árbol limpio.

---

## 11. Referencias internas

- `port/src/scene/actor_scene.c`, `port/include/gex/actor_scene.h`
- `port/src/scene/actor_pose_gex.h`, `port/src/scene/actor_orbit_dork.h`
- `port/src/scene/scene_level.c`, `port/include/gex/scene_level.h`
- `port/src/app/i4_main_win32.c`, `port/build.ps1`
- `port/tests/test_actor_scene.c`
- [`S17_MAP7_DYNAMIC_ACTORS.md`](S17_MAP7_DYNAMIC_ACTORS.md)
- [`S16_MAP7_VISUAL_FIDELITY.md`](S16_MAP7_VISUAL_FIDELITY.md)
- [`S3_MENU_CAMERA_SEQUENCE.md`](S3_MENU_CAMERA_SEQUENCE.md)
