# S-15 — El cielo original de MAP7, implementado y validado en el renderer DX11

> **Sesión:** S-15 (plan de escena D3D11) · **Fecha:** 2026-11-28 ·
> **Rama:** `dev/gex` · **Alcance:** implementación en el port nativo + validación
> con ejecución real en GPU.
>
> S-14 dejó el cielo **localizado y documentado**; esta sesión lo **integra** en
> `gex_scene_level` y lo dibuja con la ruta DX11 real. No se ha modificado ningún
> ejecutable, asset ni fichero de la instalación original: todo se ha leído en
> copia.

---

## 1. Resumen ejecutivo

1. **El «fondo 2D» ya no es una aproximación.** La escena carga la **lista BG**
   de la cabecera de nivel (`+0x20`/`+0x24`), proyecta sus **16 paneles** con la
   misma matriz de emisión que el nivel y los antepone a la emisión: el orden de
   dibujo queda `[fondo diagnóstico][cielo][nivel]`.
2. **Fidelidad de datos.** Se emiten los **48 triángulos exactos** de cada panel
   leídos del `.DFX` (768 en total), con sus **UV y texturas originales**
   (41 índices, `325..365`), el **color de comando medido** `0x25808080`, el
   `opcode 0x24` y **mezcla opaca** (el original fija alfa 255 y combinador 7).
3. **Sin inventar geometría.** No se reconstruyen quads donde la topología no
   está demostrada: los 7 paneles especiales (3, 10, 11, 12, 13, 14, 15) se
   dibujan con sus triángulos verificados. El orden de celdas sigue abierto.
4. **Validación real.** `gexloop.exe` dibuja MAP7 con DX11 en GPU: 20 triángulos
   de cielo en el fotograma 0, hasta **184** durante el vuelo, **80** en la pose
   final del menú. Las capturas muestran el cielo morado del atardecer con
   estrellas, sin huecos, y el sol emitido en su sitio (tapado por la sala en la
   pose final).
5. **Sin regresión.** `build.ps1 test` completo en verde (toda la batería de
   pruebas del port; `test_sky` aporta 530 comprobaciones nuevas) y el atlas sube
   a 512 entradas para cubrir 231 del vuelo + 41 del cielo + 8 del menú = 280.

---

## 2. Entorno y método

| Elemento | Estado |
|---|---|
| Compilador | Clang 22.1.8 (`build.ps1`, target `test` y `loop`) |
| Renderer | Direct3D 11 en GPU real (sin WARP en las capturas) |
| Datos | `MAP7.DFX` / `MAP7.VFX` leídos **en copia**, sin modificar |
| Análisis estático | REA 6.7.0 + Ghidra 12.1.4 sobre copia de `GEX3D.EXE` (SHA-256 `7a9b6851…3e8254`) |
| Fecha | 2026-11-28 |

El trabajo de S-14 se tomó como base cerrada: formato del banco, cadena
`FUN_0043DD7A → FUN_0040172B → FUN_004013A0 → FUN_004659DA` y bloque del sol.
S-15 **no re-investiga** esos puntos; solo resuelve lo que hacía falta para
emitir: la identidad de la matriz y la escala de la traslación.

### 2.1 La matriz de emisión, confirmada

`FUN_0040172B` llama a `FUN_004013A0(*(param_2 + 0x70), local_8, …)`. En el
descompilado, `param_2` es la cámara (`short *`) y `*(param_2 + 0x70)` es el
byte `0xE0`: **la misma matriz de emisión que usa el nivel** (`cam+0xE0`).
`FUN_004013A0` lee sus 9 `int16` y las traslaciones `+0x14/+0x18/+0x1C`, y las
guarda con `>>4` en sus propios globales (`0x646D34/38/3C`). Ese `>>4` opera
sobre la traslación Q16 almacenada y equivale a los `emit_t` del port, que ya
son el valor final. Por eso el cielo se proyecta con **la matriz del port tal
cual**, sin escalas extra.

`FUN_004013A0` usa `FUN_0046A620` (proyección de modelos) con globals propios
(`0x646D60`/`0x646D34`), distintos de la ruta BSP (`0x646BE0`/`0x646BB4`),
pero con la misma fórmula que ya reproduce `gex_emit_project`:

```
z = (m[6..8]·v >> 12) + t2          rechaza z < near_z o z > 0xFFFF
x = cx + (cam0 * focal) / z          división entera truncada
y = cy + (cam1 * focal) / z
```

### 2.2 Vértices absolutos, no relativos al panel

Los vértices del banco son **coordenadas absolutas del nivel** (x de −21 903 a
21 344, y de −21 515 a 21 612, z de −4 516 a 7 326). La posición del panel
(±16 000) y el radio son datos de **culling**, no un desplazamiento: sumarlos
duplicaría la distancia y sacaría el cielo de la escena. Se comprobó con la
proyección del fotograma 0: sin sumar, los paneles delante de la cámara caen en
pantalla; sumando, todos se van detrás del plano cercano.

---

## 3. Qué se ha implementado

### 3.1 Módulo nuevo `gex/sky` (portable, sin Windows)

| Fichero | Contenido |
|---|---|
| `port/include/gex/sky.h` | formato del banco, límites defensivos, API, documentación del descarte de pantalla |
| `port/src/scene/sky.c` | carga/validación del banco, emisión por triángulo, recogida de texturas |

API:

```c
gex_sky_status gex_sky_load(const uint8_t *image, size_t image_size, gex_sky *out);
gex_sky_status gex_sky_emit(const gex_sky *sky, const gex_emit_matrix *mat,
                            gex_emit_output *out);
size_t         gex_sky_textures(const gex_sky *sky, uint16_t *indices, size_t cap);
const char    *gex_sky_status_name(gex_sky_status status);
```

La carga **valida todo** antes de emitir: cabecera, cuenta ≤ 64 paneles, tabla
de paneles dentro de la imagen, `polygon_count`/`vertex_count` acotados, cada
índice de vértice y cada puntero UV. Un banco ausente (cuenta 0) es válido: el
nivel no tiene cielo propio (AZTEC16).

### 3.2 Emisión

- Un comando por triángulo, en **orden del banco** (panel 0 → 15, polígono
  0 → 47): el original también los encadena en ese orden.
- `gex_emit_project` con la matriz del fotograma; se descarta el triángulo si
  algún vértice lleva `GEX_EMIT_F_DEPTH_CLIPPED` (el original abandona el
  polígono entero si `FUN_0046A620` marca recorte por profundidad).
- **Descarte de pantalla** equivalente a la prueba empaquetada de
  `FUN_004013A0`: se descarta solo si los tres vértices quedan fuera por el
  mismo lado (`x < 0`, `y < 0`, `x > 0x200`, `y > 0x180`). Los triángulos que
  cruzan el borde se emiten y los recorta el rasterizador, como en Glide.
- `opcode = 0x24`, `blend = GEX_BLEND_OPAQUE`, color `0x25808080` en los tres
  vértices, UV de 8 bits y textura de 14 bits del registro UV.
- El **culling por panel** del original (esferas contra semiplanos) es una
  optimización: el port emite todos los paneles visibles y deja que la
  proyección descarte. El resultado visible es el mismo y no se pierde orden.

### 3.3 Integración en la escena

`gex_scene_level` gana un sistema de **capas**:

```
emit = [backdrop diagnóstico (opcional)] [cielo] [nivel ordenado] [rótulos]
```

- `scene_layer_prefix` / `scene_strip_layers` / `scene_apply_layers`
  reconstruyen el prefijo en cada re-emisión de cámara y en cada cambio de
  fondo, sin duplicar ni perder capas.
- `gex_scene_level_set_sky(scene, enabled)` activa o desactiva el cielo y
  reconstruye la geometría. `enabled != 0` falla si el nivel no tiene banco.
- Nuevos contadores en `gex_scene_stats`: `sky_triangles`, `sky_skipped`,
  `sky_panels`, `sky_textures`. **`triangles` sigue midiendo solo el nivel**
  para no invalidar las comparaciones con el original.
- `gex_scene_level_add_menu` ordena **solo el tramo del nivel**: el cielo y el
  fondo no entran en el `sort` (con `z = 0` quedarían los últimos, delante de
  la escena).

### 3.4 Aplicación

- `--no-sky` retira la capa (el cielo va **activado por defecto**).
- `--backdrop gradient` sigue existiendo como diagnóstico, pero queda **detrás**
  del cielo: el degradado ya no puede ocultar los paneles originales.
- La salida de estadísticas informa del cielo: paneles, texturas, triángulos y
  descartes.
- El atlas de texturas sube de 256 a **512 entradas** (16 392 B de constant
  buffer, muy por debajo del límite de 64 KiB de D3D11).

---

## 4. Validación de datos (MAP7)

Leído del `.DFX` en copia, con el contrato de S-14:

| Medida | Valor |
|---|---|
| Paneles | **16** |
| Polígonos por panel | 48 (768 en total) |
| Vértices por panel | 35 |
| `flags` | 0 en los 16 (ninguno oculto) |
| Radio de anclaje | 8 747 … 8 871 |
| Texturas distintas | **41** (`325..365`, todas usadas) |
| Posiciones de panel | ±16 000 (solo culling) |
| Rango de vértices | x ∈ [−21 903, 21 344]; y ∈ [−21 515, 21 612]; z ∈ [−4 516, 7 326] |
| Sol (`350..363`) | paneles **4** y **8** (miran a `+X`) |

Los 768 triángulos se emiten con sus UV y texturas exactas. No se ha añadido
ninguna celda, quad ni animación.

---

## 5. Pruebas automatizadas

| Binario | Comprobaciones | Resultado |
|---|---:|---|
| `test_sky` (nuevo) | 530 | 0 fallos |
| `test_scene_level` | 14 902 | 0 fallos |
| `test_camera_path_scene` | 2 907 | 0 fallos |
| `test_level_emit` | 42 440 | 0 fallos |
| Resto de la batería `build.ps1 test` | — | 0 fallos |

`test_sky` cubre:

- banco sintético (1 panel, 2 polígonos, uno sin UV), panel oculto, descarte por
  profundidad y por pantalla, errores de formato y de rango, nivel sin lista BG;
- banco real de MAP7: 16 paneles, 768 polígonos, 41 texturas, radios y conteos;
- emisión con la **matriz de referencia** del fotograma 0 (20 triángulos), todos
  `0x24` opacos, texturados y dentro de pantalla; determinismo;
- cámara sintética mirando al panel del sol: 168 triángulos, con texturas
  `350..363`;
- AZTEC16 sin lista BG.

`test_scene_level` y `test_camera_path_scene` se han adaptado al prefijo del
cielo: el tramo del nivel se compara con `REF_ORDER` **desplazado** por
`sky_triangles`, y la pose final pasa de 65 a **89** texturas distintas
(65 del nivel + 24 del cielo).

---

## 6. Ejecución real en DX11

Comandos (desde `port/`):

```
.\build\gexloop.exe --level "<MAP7.DFX>" --camera-path --camera-path-freeze N --frames 3 --screenshot out.ppm
.\build\gexloop.exe --level "<MAP7.DFX>" --camera-path --menu --frames 900 --screenshot out.ppm --screenshot-frame 880
```

| Pose | Hojas | Triángulos de nivel | Triángulos de cielo | Observación |
|---|---:|---:|---:|---|
| Fotograma 0 | 307 | 1 123 | 20 | asoma un trozo del anillo tras la habitación |
| Muestra 16 | 309 | 1 404 | 28 | sol emitido (2–4 triángulos), tapado por el nivel |
| Muestra 57 | 442 | 1 674 | **184** | cielo nocturno con estrellas en la parte alta |
| Muestra 200 | 40 | 299 | 46 | cielo morado del atardecer sobre la colina |
| Pose final (428) | 249 | 1 742 | 80 | menú del televisor; sol proyectado pero oculto por la sala |

Capturas revisadas (locales, fuera del repo):

- `s15_f200.png`: cielo morado con estrellas sobre el nivel; sin `--no-sky` el
  mismo encuadre deja el fondo en el color de clear.
- `s15_f200_bg.png`: con `--backdrop gradient` la imagen es **idéntica**: el
  cielo cubre todo el fondo y el degradado no asoma. No hay huecos.
- `s15_f057.png`: cielo nocturno continuo con puntos claros (estrellas).
- `s15_menu.png`: pose final con el menú; cielo morado arriba a la izquierda.
- `s15_f016.png` y `s15_f057.png`: el vuelo no cambia de aspecto por el cielo.

### 6.1 Medidas frente a estimaciones visuales

| Afirmación | Tipo | Evidencia |
|---|---|---|
| 16 paneles, 768 triángulos, 41 texturas | **medida** | banco del `.DFX` + `test_sky` |
| 20 / 184 / 80 triángulos de cielo por pose | **medida** | contadores de la escena y de la app |
| Sin huecos en el fondo | **medida** | captura con degradado detrás: no asoma |
| El sol se emite en 2–4 triángulos (máx. **16**) durante el vuelo y en **14** en la pose final | **medida** | recuento por fotograma de los triángulos `350..363` |
| El sol no se ve en la pose final | **estimación visual** | queda detrás de la geometría de la sala en `s15_menu.png` |
| «Se ve como el original» | **estimación visual** | comparación con el panorama de S-14 y la captura del menú; no hay diff de píxeles |

No se ha hecho una comparación píxel a píxel contra una captura del ejecutable
original en esta sesión: no hay una referencia del mismo encuadre en el
repositorio y las capturas del original no se publican. La comparación es
cualitativa y se limita a paleta, bandas y posición del sol.

---

## 7. ByteMatch

**No procede registrar correspondencias.** ByteMatch mide código reimplementado
que casa con el binario original (misma función, mismo ensamblador); `sky.c` es
una reimplementación portable en C11 de la lógica decompilada, no una
reconstrucción byte a byte. El informe sigue en **0,00 %** y no se ha añadido
ninguna entrada. Forzar una correspondencia sería una cifra falsa.

---

## 8. Limitaciones y lo que queda abierto

| Punto | Estado |
|---|---|
| Orden de celdas de los 7 paneles especiales (3, 10, 11, 12, 13, 14, 15) | **abierto**; se dibujan sus triángulos exactos, sin inventar quads |
| Origen de las estrellas | **abierto**; las estrellas visibles salen de los propios tiles (no se emite geometría aparte); `starz___` no está colocado |
| Guirnalda de luces del menú | **no implementada**; sigue pendiente |
| `u16` auxiliares del registro UV (`+0x02` = 3/4, `+0x0A` = 31) | **sin confirmar**; el rasterizador no los lee |
| Chromakey del original sobre texels del cielo | **sin confirmar**; el port no lo emula |
| Culling por panel de `FUN_0040172B` | **no emulado**; es optimización, no cambia lo visible |
| El sol en la pose de menú | **medido**: se proyecta detrás de la sala; no se ve |

---

## 9. Evidencia reproducible

| Artefacto | Ruta |
|---|---|
| Banco y emisión | `port/src/scene/sky.c`, `port/include/gex/sky.h` |
| Integración | `port/src/scene/scene_level.c`, `port/include/gex/scene_level.h` |
| CLI | `port/src/app/i4_main_win32.c` (`--no-sky`) |
| Prueba | `port/tests/test_sky.c` |
| Capturas | `s15_f200.png`, `s15_f200_nosky.png`, `s15_f200_bg.png`, `s15_f057.png`, `s15_f016.png`, `s15_menu.png` (locales, fuera del repositorio) |
| Informe previo | [`S14_MAP7_MENU_BACKGROUND.md`](S14_MAP7_MENU_BACKGROUND.md) |

---

## 10. Próximo paso

1. Cerrar el orden de celdas de los 7 paneles con topología distinta (comparar
   sus 35 vértices con los de un panel completo) y validarlo contra el original.
2. Resolver la guirnalda de luces y el resto de detalles visuales del menú.
3. Medir el encuadre exacto de la presentación del menú y ajustar la cámara.
4. Completar la navegación del menú.
