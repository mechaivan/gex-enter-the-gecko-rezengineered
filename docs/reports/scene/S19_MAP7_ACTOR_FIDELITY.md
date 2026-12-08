# S-19 — Fidelidad visual de los actores dinámicos de MAP7 en el port DX11

> **Sesión:** S-19 (plan de escena D3D11) · **Fecha:** 2026-12-07/08 ·
> **Rama:** `dev/gex` · **Base:** `e269495` (= `origin/dev/gex`, cierre de S-18)
> **Alcance:** auditar y corregir la fidelidad visual del Gex de esmoquin
> (`tuxgex2_`), las antorchas (`tork____`), las farolas (`slim____`) y la
> oclusión de los actores del menú de MAP7 en el port DX11, sin tocar la
> cámara, la geometría BSP, el cielo ni la composición ya validados.
>
> La fuente de verdad es el **ejecutable original de PC** en ejecución. No se
> ha modificado ningún ejecutable, asset ni fichero de la instalación: las
> lecturas se hicieron siempre sobre `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` y
> `MAP7.VFX` en modo lectura.

---

## 1. Resumen ejecutivo

S-19 empezó como una revisión de cuatro defectos cosméticos y terminó con
**siete correcciones estructurales** en la cadena de dibujo de los actores,
tres de ellas invisibles hasta medir. Las conclusiones que cambian el estado del
port son:

1. **El moteado y las zonas casi negras del anfitrión no eran color: era una
   lectura de memoria de 12 bytes donde había 4.** `gex_emit_project` copia
   **tres** colores (uno por vértice) y `geometry.c` los aplica por esquina.
   `actor_scene.c` pasaba `&p->color`, con lo que los vértices 1 y 2 leían los
   dos dwords siguientes del registro (campos del polígono y del polígono
   vecino) y salían casi negros. Ahora se pasa un array de tres colores
   idénticos, como hace el original.
2. **El tono oscuro sobre la piel era una textura de piedra.** Los polígonos
   planos del actor se emitían con **textura 0**; el atlas del nivel contiene
   la textura 0 del `.VFX` (un muro gris) y el shader la multiplicaba sobre la
   piel verde. Se introdujo el centinela `GEX_ACTOR_NO_TEXTURE` (`0x3FFF`), que
   la aplicación excluye del atlas. Con las dos correcciones anteriores el
   anfitrión pasó de "manchas negras" a **traje negro sólido y piel verde**.
3. **El "smoking deformado" era el orden de dibujo.** Sin z-buffer, el orden
   decide qué cara tapa a cuál. Se probaron las tres variantes sobre el mismo
   fotograma y la misma cámara: bucket descendente (`maxz>>2 + 4*layer`),
   bucket ascendente y **orden del modelo**. Solo el orden del modelo deja
   hocico, cuello y manos por encima de las caras interiores, como el original.
4. **El ancla del anfitrión era una retroproyección equivocada.** S-18 la había
   sustituido por `(2641,99,0)`, que proyecta a `(480,364)` de 512×384 = la
   esquina inferior derecha de 1024×768, no los pies. S-19 restauró el origen
   de la pose medida `(2850,175,22)`, que proyecta a `(317,299)` de 512×384 =
   `(634,598)` de 1024×768, es decir **los pies**, como en la referencia.
5. **La pose trazada es la de la escultura `gex_____`, no la del esmoquin.** Su
   rig incluye la escala del objeto de la escultura, y por eso el anfitrión
   salía **1,35× grande** (206×450 px frente a 148×333 px de la referencia).
   Con la escala medida **3/4** aplicada sobre el ancla, el port dibuja
   **150×330 px**: coincide con el original dentro de 2 px. El mismo hallazgo
   explica la orientación: la escultura mira al público y el esmoquin mira al
   fondo del local; el port no puede acertar el giro sin trazar la pose del
   propio `tuxgex2_` (pendiente).
6. **Los polígonos texturados del actor no van en blanco.** La camisa
   (texturas `463`/`465`, blancas en el `.VFX`) sale **rosa** en la referencia:
   `(198,114,132)` medidos. Se aplica el factor medido `(0,78 / 0,45 / 0,52)`
   como tinte del anfitrión.
7. **La llama de las antorchas estaba a 187 unidades de su sitio y de canto.**
   Los cuatro triángulos de llama (`mode = 1`) son dos quads coplanares en el
   plano Y=0 local; el registro de subparte lleva en `+0x0C` un vector
   `(0,-17,187)` / `(0,-12,187)` que el port ignoraba, y el original los dibuja
   como billboard de cara a la cámara. Sin el vector la llama quedaba a la
   altura del poste y sin billboard se veía de canto (una astilla pálida). Con
   ambos, la llama sube sobre la boca y se ve entera: 534 y 440 px² de área
   proyectada en el fotograma 428.

Quedan **tres causas identificadas y no resueltas**, documentadas en §9 con
todas sus medidas: la tabla de color/luz del motor que resuelve los 7 colores
planos (uno de ellos, `0x301FBAE1`, sale cian donde el original es naranja), la
rama de luz por vértice que explica que los pies salgan más rojos que la media,
y el tono final de la llama y del cesto de la antorcha.

---

## 2. Punto de partida y método

| Elemento | Valor |
|---|---|
| `HEAD` al empezar | `e269495` (`dev/gex` = `origin/dev/gex`) |
| `origin/main` | `3783939` (`main` local no existe; no se toca) |
| Ficheros con cambios S-19 al empezar | `port/src/scene/actor_scene.c`, `port/src/scene/scene_level.c` |
| Referencia de verdad | `%TEMP%\s19_orig_02_win.png` (1024×768) |
| Captura del port | `gexloop.exe` (DX11), 960×540, escena 4:3 útil en x∈[120,840] |
| Comando de captura | `gexloop.exe --level C:/GEX_REZ/GEX2/LEVEL/MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 4 --screenshot <salida>.ppm --screenshot-frame 2 --actor-frame 428` |
| Normalización de la captura | `crop=720:540:120:0,scale=1024:768:flags=neighbor` |

La captura original se obtuvo ejecutando `C:\GEX_REZ\GEX2\GEX3D.EXE` con el
`glide2x.dll` del sistema (nGlide) y `ffmpeg -f gdigrab`, en ventana de
1024×768. El muestreo tiene **dithering de 16 bits** de Glide: por eso todas
las medidas de color de este informe son **medias de región**, nunca píxeles
sueltos.

### 2.1 Volcados usados

Todos en `%TEMP%`, compilados con
`clang -std=c11 -O2 -I port/include -o <exe> <fuente> port/src/asset/actor.c port/src/asset/dfx.c`:

| Volcado | Para qué |
|---|---|
| `s19_subparts.c` | polígonos y texturas por subparte de `tuxgex2_` |
| `s19_flags.c` | flags de polígono por grupo de color |
| `s19_uvcolor.c` | dword `+0xC` de los registros UV |
| `s19_models.c` | número de modelos por clase y tamaño de cada modelo |
| `s19_scale.c` | caja local de los modelos |
| `s19_subraw.c` | registro de subparte crudo (24 B) y descriptor de modelo |
| `s19_pivots.c` | vector `+0x0C` de las subpartes de las cuatro clases |
| `s19_tork.c` / `s19_torkverts.c` | polígonos y vértices de `tork____`/`slim____` |
| `s19_modes.c` | recuento de polígonos `mode` por clase (solo `tork____` tiene modo 1) |
| `s19_objraw.c` | registros de objeto completos (48 B) |
| `s19_ptrcheck.c` | ¿son punteros los payloads `0x30xxxxxx`? |
| `s19_texfmt.c` | formato y tamaño de cada textura del `.VFX` |

---

## 3. Defecto A — el anfitrión `tuxgex2_`

### 3.1. Geometría y materiales (medido)

`tuxgex2_` es la clase `0xCD068` (`model_count = 1`, `field_0x10 = 0`), modelo
`0xCD0CC`: **334 vértices, 615 polígonos, 40 subpartes, radio 298**, normales en
`0xD045C`. El registro de subparte mide **24 B** y no 12:

```
+0x00  6 B  ceros
+0x06  s16  último polígono (-1 = no se dibuja)
+0x08  s16  primer vértice
+0x0A  s16  último vértice
+0x0C  s16  } vector 3 x s16 (desplazamiento local de subparte,
+0x0E  s16  } aplicado por el port a los modelos sin pose; en el
+0x10  s16  } anfitrión la pose medida ya lo incluye)
+0x12  u16  índice (1,2,3,4…)
+0x14  u32  puntero
```

Los 615 polígonos se reparten en **506 planos** (flags `0x05FF`) y **109
texturados** (flags `0x07FF`; el bit que distingue es el `0x0200`). Los
texturados usan las texturas **319** (92), **463** (3), **465** (2), **441**
(4), **444** (4) y **446** (4).

### 3.2. Los siete colores planos

| Payload | Pol. | Caja local / región observada |
|---|---|---|
| `0x301F9000` | 146 | piel verde: piernas, cola, cuello |
| `0x301FBAE1` | 255 | manos, pies y antebrazos (**cian en el port, naranja en el original**) |
| `0x309B6800` | 54 | hocico y mano de la cadera (naranja) |
| `0x3088004F` | 14 | detalle rosa del chaleco |
| `0x303636BE` | 9 | detalle azul (gafas) |
| `0x305F5FBB` | 8 | detalle azul claro |
| `0x300000AC` | 20 | detalle azul oscuro (zapato) |

Los siete llevan el byte alto `0x30`; **no son alfa útil** (se fuerza `0xFF`)
ni punteros: el `.DFX` mide 926 400 B (`0xE22C0`) y los 24 bits bajos de los
siete caen fuera del fichero (`s19_ptrcheck`). **Tampoco hay distinción por
flags**: los 7 grupos comparten `flags = 0x05FF` exactamente (`s19_flags`). Por
tanto el orden de bytes es el mismo para todos… y aun así dos grupos se
comportan de forma incompatible (§9.1).

### 3.3. Las tres correcciones del color

1. **Tres colores por triángulo.** Ver §1.1.
2. **Centinela de textura.** Ver §1.2.
3. **Semántica del color.** `geometry.c` aplica `min(2*c,255)` a **todo**
   vértice, también a los actores. S-18 entregaba `r/2` suponiendo que el
   pipeline no duplicaba; S-19 midió que el original muestra la piel en el
   valor **crudo** del payload (verde ≈ `(30,144,0)`) y mantiene la división
   entre 2, que es la que reproduce esa medida. Entregar el color crudo
   (probado, `fix3`) produce neón sobresaturado `(62,255,0)`: descartado.

### 3.4. El orden de dibujo

Sin z-buffer, el orden es la profundidad. Medido sobre el fotograma 428 con la
cámara congelada:

| Variante | Resultado |
|---|---|
| bucket descendente (`maxz>>2 + 4*layer`) | modelo sólido, pero cuello y manos **tapan** hocico y manos naranjas |
| bucket ascendente | igual, con el traje perforado |
| **orden del modelo** | hocico, cuello y manos **encima** y naranjas; traje negro; patas verdes |

Se conserva el **orden del modelo** (el del `.DFX`), que es además el que usa el
original para este actor: el anfitrión se dibuja como lista de subpartes, sin
reordenar. `scene_level.c` documenta la medida y ya no ordena el sufijo de
actores.

### 3.5. El ancla

```
pose[0].p = (2850,175,22)          origen del actor medido
proyección cámara 428             (317,299) de 512x384 = (634,598) de 1024x768
referencia original                pies en (640,600) de 1024x768
```

S-18 había sustituido ese origen por `(2641,99,0)`, una retroproyección de
`(480,364)` que caía en la esquina inferior derecha del encuadre. S-19 aplica la
pose **sin sesgo**: el ancla es su propio origen.

### 3.6. La escala (hallazgo nuevo)

La pose de 40 registros de 32 B se trazó en S-18 desde la ruta de dibujo de
actores sobre la **escultura `gex_____`** en `(2850,175,22)`. Sus pivotes
`p[3]` están en espacio de mundo **de la escultura**, es decir incluyen la
escala de su objeto. `tuxgex2_` tiene una caja local de solo **68×89×91**
(los vértices son locales a cada subparte), así que al aplicar esa pose el
esmoquin hereda el tamaño de la escultura:

| Medida (1024×768) | Antes | Después (3/4) | Original |
|---|---|---|---|
| Caja del anfitrión | 206×450 px | 150×330 px | 148×333 px |
| Caja en 512×384 | x=[268..371] y=[82..307] | x=[281..356] y=[140..305] | x=[284..358] y=[140..304] |

La escala se aplica **sobre el ancla** (el pie), de modo que los pies no se
mueven y todo lo demás baja. El valor `3/4` es la media de las dos medidas
independientes (alto `333/450 = 0,740`, ancho `148/206 = 0,718`), redondeada a
una fracción exacta para que sea reproducible y no un ajuste libre.

### 3.7. El tinte de los texturados

El dword `+0xC` de los 109 registros UV es **constante** `0x34808080`
(`s19_uvcolor`): no hay color por polígono texturado en el `.DFX`. La camisa
`465` es blanca pura y `463` casi blanca, pero la referencia muestra el pecho
**rosa** `(198,114,132)`. El factor medido —color de pantalla dividido entre
color de textura— es `(0,78 / 0,45 / 0,52)`, que se aplica como
`GEX_ACTOR_HOST_TINT = 0xFF636942` (ya dividido entre 2 por la duplicación de
`geometry.c`) y **solo al anfitrión**: la misma constante sobre las lámparas o
el OVNI no está medida.

---

## 4. Defecto B — antorchas `tork____`

Registros de objeto verificados (`0x7CCC + 48·i`):

| Registro | Posición | yaw |
|---|---|---|
| `0x8F2C` (obj 98) | `(4098, 585, 384)` | `-11` |
| `0x8F5C` (obj 99) | `(4098, -284, 384)` | `-2042` |

El port dibuja las dos instancias con esas coordenadas y la base de rotación
medida. `tork____` es una clase con **un solo modelo**: 23 vértices, 38
polígonos, 3 subpartes, radio 185, caja local `(-50,-70,-60)..(51,73,181)`, con
flipbook de llama en las texturas **565** y **570** (verificado en
`test_actor_scene`). La colocación y la geometría son correctas; lo que no lo
era es **dónde y cómo se dibuja la llama**:

| Subparte | Polígonos | Textura | Textura/modo | Vector `+0x0C` |
|---|---|---|---|---|
| 0 | 0..33 | 562, 563, 564 | modo 0 | `(0,0,0)` |
| 1 | 34, 35 | 565 (flipbook 565..569) | **modo 1** | `(0,-17,187)` |
| 2 | 36, 37 | 570 (flipbook 570..574) | **modo 1** | `(0,-12,187)` |

Los vértices de las dos subpartes de llama son idénticos y coplanares
(`v15..v18 = v19..v22`, plano Y=0 local, extensión `x -42..43`, `z -60..61`).
Dos hechos, ambos medidos:

1. **El vector de subparte no se aplicaba.** Es un desplazamiento **local** que
   se suma antes de girar; sin él la llama queda a la altura del poste
   (`z -60..61` frente a una boca en `z 181`). Con el vector sube a
   `z 127..248`, es decir **por encima de la boca**, como en el original.
2. **Los quads son billboards.** Con el plano Y=0 fijo, la cámara del menú los
   ve casi de canto: la llama se reducía a una astilla pálida junto al cesto.
   Se proyectan los tres vértices de cada triángulo `mode = 1` sobre el plano
   de la cámara que pasa por su centroide (conserva tamaño y forma). Solo la
   antorcha usa `mode = 1` en MAP7: 4 de sus 38 polígonos; el anfitrión, el
   OVNI y las farolas tienen 0 (medido con `s19_modes`), así que el cambio no
   puede tocar a los demás actores.

Resultado medido en el fotograma 428 (recuadro de la antorcha izquierda,
`x 20..140`, `y 60..200` de 1024×768, píxeles rojizos):

| | píxeles | media | geometría |
|---|---|---|---|
| Original | 1432 | `(170,83,56)` rojo-naranja | llama sobre la boca |
| Port (antes) | 654 | `(188,142,56)` amarillo | astilla de canto |
| Port (ahora) | 2245 | `(183,136,66)` amarillo claro | llama sobre la boca |

Queda un **tono más claro y amarillo** que el original, del mismo origen que
§9.1: el cesto también sale pálido (`(171,138,67)` frente a `(110,74,42)`), lo
que apunta a la modulación de material/luz del motor y no a la geometría. Se
documenta como pendiente §9.3 en vez de ajustar el color a ojo.

## 5. Defecto C — farolas `slim____`

| Registro | Posición |
|---|---|
| `0x982C` (obj 146) | `(3640, 1270, 97)` |
| `0x979C` (obj 143) | `(4276, -1094, 97)` |
| `0x97CC` (obj 144) | `(5766, 3325, -290)` |
| `0x97FC` (obj 145) | `(6272, 2599, -290)` |

`slim____` es una clase con **un solo modelo**: 78 vértices, 95 polígonos, una
subparte, radio 722, caja local `(-75,-74,0)..(76,73,722)` (un poste de 722
unidades de alto). El test confirma **380 triángulos** para las cuatro
instancias (4 × 95), así que se dibujan las cuatro completas.

La diferencia medida está en el **aspecto del poste**, no en la colocación: en
el recuadro `x 770..830`, `y 300..520` de 1024×768 el original tiene 10 858
píxeles oscuros de media `(40,46,28)` y el port 449 píxeles verdosos de media
`(55,141,103)`. Es decir, el original dibuja un poste **grueso y oscuro** y el
port uno **fino y verde**. La causa es la misma familia que §9.1 (resolución de
color/material del motor); la geometría y la posición no se tocan.

## 6. Defecto D — oclusión

El original **no usa z-buffer**: integra todos los polígonos (nivel, panel,
actores) en el mismo orden por bucket y confía en el pintor. El port reproduce
la ausencia de z-buffer, y esa es la razón de que el orden importe tanto (§3.4).
S-19 midió además que las caras "interiores" del actor (grupo `0x301FBAE1`, 255
polígonos) **son superficie real**: al omitirlas aparecen huecos en las
manos y los pies. Por tanto no se descartan: se dejan en el orden del modelo.

Descartar por winding (dos sentidos probados) no mejora el resultado: el modelo
pierde hombro y cadera. **No se introduce depth buffer** en S-19: cambiaría el
aspecto del nivel ya validado (el OVNI se oculta tras el televisor solo por
orden, y el panel del menú se dibuja en la misma cola). Queda como propuesta
para una sesión propia (§9.4).

---

## 7. Correcciones aplicadas

| # | Fichero | Cambio |
|---|---|---|
| 1 | `port/src/scene/actor_scene.c` | `flat_color[3]` con el mismo color en los tres vértices |
| 2 | `port/include/gex/actor_scene.h`, `actor_scene.c` | `GEX_ACTOR_NO_TEXTURE` (`0x3FFF`) para los planos del actor |
| 3 | `port/src/scene/actor_scene.c` | ancla = origen de la pose `(2850,175,22)`, sin retroproyección |
| 4 | `port/src/scene/actor_scene.c` | escala `3/4` sobre el ancla (pose de la escultura) |
| 5 | `port/src/scene/actor_scene.c` | tinte medido `0xFF636942` en los texturados del anfitrión |
| 6 | `port/src/scene/scene_level.c` | no reordena el sufijo de actores: orden del modelo |
| 7 | `port/include/gex/actor.h`, `port/src/asset/actor.c`, `actor_scene.c` | vector de subparte `+0x0C` leído y aplicado como desplazamiento local (llama de `tork____` +187 z) |
| 8 | `port/src/scene/actor_scene.c` | billboard de los triángulos `mode = 1`: se proyectan sobre el plano de la cámara por su centroide |

Nada de esto toca cámara, BSP, cielo, panel del menú, rótulos ni texturas del
nivel. El nivel sigue emitiendo **249 hojas, 2339 triángulos, 80 de cielo**,
idéntico a S-18.

## 8. Pruebas

- `port/build.ps1 test`: **verde** (toda la suite, incluidos `test_actor`,
  `test_actor_scene`, `test_scene_level`, `test_menu`, `test_geometry`,
  `test_vfx`, `test_d3d11_*`).
- `test_actor_scene`: **768 comprobaciones, 0 fallos**. Nuevas:
  - caja del anfitrión `x=[281..356] y=[140..305]` (512×384), pies en `y≈305`
    dentro de `[298..312]`;
  - **506 planos + 109 texturados** exactos;
  - los planos del actor tienen **los tres colores iguales** (`color_desigual=0`);
  - por cada antorcha: los 4 triángulos de llama con textura en `565..574`,
    `texture_mode = 1`, **flama sobre la boca** (`flame_top < body_top`, medido
    `boca_y=55 llama_y=[36..76]` y `73/[56..88]`) y área proyectada > 400 px²
    (medido 534 y 440).
  - Se retiraron las comprobaciones del ancla de S-18 (`(480,364)`,
    `max_y<=400`), que ya no describen el modelo.
- `test_actor`: **103 comprobaciones, 0 fallos**. Nuevas: el vector de pivote
  `+0x0C` de `tork____` (`(0,0,0)`, `(0,-17,187)`, `(0,-12,187)`) y el de
  `slim____`/`dork____` a cero.
- Capturas DX11 reales del fotograma 428 con la cámara congelada y
  `--textures-final`: `%TEMP%\s19_port_s19_1024.png` (definitiva) y recortes
  `s19_cmp_final_s19.png` (encuadre completo original/port),
  `s19_cmp_pivot.png` (antorcha antes/después del pivote+billboard),
  `s19_cmp_torch2.png`, `s19_cmp_scale.png`, `s19_cmp_orders.png`.

## 9. Pendientes y límites (con medidas)

### 9.1. La tabla de color/luz del motor (bloqueante de la fidelidad del actor)

Los siete colores planos se leen como `0x00RRGGBB` y **cinco de siete** dan un
color plausible (piel verde, hocico naranja, detalles azules). Pero
`0x301FBAE1` = `(31,186,225)` **cian** cubre manos, pies y antebrazos, que en la
referencia son **naranja**. Evidencias acumuladas:

- interpretar el dword como `0xAABBGGRR` da `(225,186,31)` dorado —el rojo
  coincide con el máximo medido `(224,111,47)`— pero **rompe las patas**
  (las vuelve azules) y el hocico (azul): probado y descartado;
- ninguna permutación de bytes produce el naranja medido a la vez para los dos
  grupos;
- `0x30` no es alfa (se fuerza `0xFF`), no es un puntero (fuera del fichero) y
  no hay bit de flags que distinga los grupos (los siete son `0x05FF`);
- el registro UV tampoco lleva color (`+0xC` constante `0x34808080`).

**Hipótesis viva:** el motor resuelve el color de material por una tabla
(rampa de luz de 256 entradas) que no está ni en el modelo ni en la clase y que
vive en el ejecutable. La misma tabla explicaría que los pies salgan más
**rojos** que la media (`(155,104,0)` en el port frente a máximo `(224,111,47)`
del original) mientras el pecho blanco sale **rosa**: un único factor
multiplicativo no puede hacer las dos cosas (razón R `1,44` en los pies y
`0,78` en la camisa). **Trabajo siguiente:** localizar esa tabla en
`GEX3D.EXE` (ruta de dibujo de actor, `0x471552` y llamadas) o, si no aparece,
adoptar una paleta **medida** de los siete grupos y documentarla como
aproximación.

### 9.2. Pose del propio `tuxgex2_`

La pose aplicada es la de la escultura. Consecuencias visibles: el actor mira
al público (la escultura está orientada al público) y el original mira al fondo
del local, y la mano en la cadera no coincide. Se corrige con un trazado de la
pose del propio `tuxgex2_` en la ruta de actores, que además daría el vector
`+0x0C` del registro de subparte (§3.1) y eliminaría la necesidad de la escala
`3/4`.

### 9.3. Tono de la llama y del cesto de la antorcha

Geometría resuelta (§4); el tono no. Con la llama sobre la boca, el original
mide `(170,83,56)` rojo-naranja (1432 px) y el port `(183,136,66)` amarillo
claro (2245 px). Además el **cesto** sale pálido: `(171,138,67)` frente a
`(110,74,42)`. Ambas diferencias van en la dirección de "más claro y menos
saturado" y comparten familia con §9.1 (modulación de material/luz que vive en
el ejecutable). El fotograma del flipbook no parece la causa principal: los dos
quads dibujan el mismo fotograma `428 % 5 = 3` (texturas 568/573) y el doble
quad aditivo ya dobla el brillo. Pendiente de medir la fase exacta con el
trazador y de localizar la rampa.

### 9.4. Depth buffer

No se introduce en S-19. Cualquier solución debe preservar el orden ya
validado del panel y del cielo; propuesta: buffer de profundidad **solo para la
capa de actores**, con el mismo criterio de bucket que el nivel.

### 9.5. Fuera de alcance (observado)

- La pantalla inferior del televisor muestra un grafiti "GEX" naranja/púrpura en
  lugar del estático azul del original.
- El rótulo `START` sale en rojo (elemento seleccionado) mientras que la
  referencia mostraba los cuatro en blanco: es **estado de menú**, no un
  defecto de dibujo.

## 10. Porcentajes

Sin cambios: **MAP7 10/15 = 67 %** y **barra principal 10 % = 1/10**. S-19
corrige fidelidad dentro de un hito ya contado; no añade un entregable nuevo
verificado que justifique subir ninguno de los dos.
