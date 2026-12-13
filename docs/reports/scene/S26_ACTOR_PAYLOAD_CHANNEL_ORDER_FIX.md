# S-26 — Corrección del orden de canales del `payload` de los actores de MAP7

**Fecha:** 2026-12-13
**Sesión:** S-26 (corrección de renderer + pruebas + validación visual)
**Punto de partida:** `dev/gex` = `origin/dev/gex` =
`495ed6bfcc75951e151d3bc43d6ae851a345f74d` (cierre de S-25);
`origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU, MD5
`692b12825003417cc4a5a9d4db13eebe`), solo lectura.

---

## 1. Objetivo y criterio de cierre

S-25 demostró que el motor guarda el color de un polígono plano del actor como
`0x00BBGGRR` (`byte0 = R`, `byte1 = G`, `byte2 = B`) y que el port lo leía como
`0x00RRGGBB`, intercambiando rojo y azul. S-26 debía:

1. cambiar **solo** la extracción de canales en `actor_scene.c`;
2. conservar la división entre 2 y la compensación `min(2c,255)` de
   `geometry.c`, sin duplicarlas ni perderlas;
3. añadir regresiones de los siete `payload` del anfitrión en dos niveles
   (decodificación y pipeline completo), con límites y canales iguales o cero,
   capaces de detectar una futura inversión R/B;
4. validar visualmente con capturas DX11 reales del port corregido, el original
   equivalente y comparativas de manos, pies, vientre y smoking, reutilizando
   el encuadre de S-24 (fotograma 428, 960×540);
5. documentar y publicar en `dev/gex`, sin tocar `main`, sin datos personales,
   sin ejecutables originales y sin assets propietarios.

La **corrección técnica** queda cerrada si las pruebas pasan. La **aceptación
visual** queda pendiente de que el usuario revise las capturas.

---

## 2. Demostración previa: división entre 2 ↔ tabla `min(2c,255)`

Antes de editar se comprobó cómo encajan las dos piezas ya presentes:

- `actor_scene.c` entrega a `gex_emit_triangle.color` un `AARRGGBB` con cada
  canal **dividido entre 2**.
- `geometry.c::color_to_vertex` aplica la tabla del original `0x555158`,
  `tabla[c] = min(2*c, 255)`, a R/G/B de **todo** vértice, también a los
  actores. La compensación se aplica una sola vez, en esa fase.

Con el `payload` correcto `0x301FBAE1` = `(225,186,31)`:

| Etapa | R | G | B | Comentario |
|---|---:|---:|---:|---|
| payload del motor | 225 | 186 | 31 | valor de S-25 |
| emisión (mitad, truncada) | 112 | 93 | 15 | lo que entrega `actor_scene.c` |
| tabla `min(2c,255)` | 224 | 186 | 30 | lo que recibe el vértice |
| pantalla | 224 | 186 | 30 | error ≤ 1 en canales impares |

Por tanto:

- **Sin dividir**, la tabla satura: `min(2*225,255) = 255` y el actor sale
  neón (era el motivo documentado de la división).
- **Dividiendo dos veces**, se pierde la compensación: `(112,92,14)`.
- **Dividiendo una vez** y dejando la tabla intacta se recupera el valor del
  motor, con el truncamiento máximo de 1 por canal impar (225→224, 31→30).

Conclusión: el reordenamiento de canales no debe tocar ni la división ni la
tabla. Solo cambia de qué byte sale cada canal.

---

## 3. Cambio aplicado

### 3.1 `port/src/scene/actor_scene.c`

Se extrajo la decodificación a `actor_payload_color` (línea 94) para poder
probarla, con el contrato escrito al lado:

```c
static uint32_t actor_payload_color(uint32_t payload)
{
    uint32_t r = payload & 0xFFu;          /* byte0 = R (S-25) */
    uint32_t g = (payload >> 8) & 0xFFu;   /* byte1 = G */
    uint32_t b = (payload >> 16) & 0xFFu;  /* byte2 = B */

    r /= 2u;
    g /= 2u;
    b /= 2u;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}
```

- El byte alto del `payload` (`0x30`) **no** es alfa: se fija `0xFF`, como ya
  hacía el código anterior.
- La función devuelve `AARRGGBB` con la mitad aplicada; `geometry.c` sigue
  aplicando `min(2c,255)` sin cambios.
- La rama texturada y el tinte `GEX_ACTOR_HOST_TINT` no se tocan.

El cargador de polígonos planos queda en una sola línea (línea 506):

```c
dst->texture = GEX_ACTOR_NO_TEXTURE;
dst->color = actor_payload_color(poly.uv_ptr);
```

Se añadió el gancho de pruebas `gex_actor_scene_test_payload_color` bajo
`GEX_ACTOR_SCENE_TEST` (mismo patrón que `GEX_GEOM_TEST_FAULT_INJECT`), para
verificar la decodificación exacta, incluidos valores que no existen en MAP7.

**No se modifica** nada más del renderer: ni luz Q12, ni normales, ni niebla, ni
matrices, ni texturas, ni geometría, ni vértices, ni subpartes, ni orden de
dibujo, ni cámara, ni BSP, ni cielo, ni televisión, ni menú, ni otros actores.

### 3.2 `port/tests/test_actor_scene.c`

Dos niveles de regresión, descritos en §4.

### 3.3 `port/build.ps1`

La compilación de `test_actor_scene.c` añade `-DGEX_ACTOR_SCENE_TEST` (línea
129). El resto de la suite no cambia.

---

## 4. Pruebas de regresión

### 4.1 Nivel de decodificación

`check_payload_decode` comprueba la función real del cargador contra valores
esperados escritos en la prueba:

- **Siete `payload` del anfitrión** (S-25):

| `payload` | motor | emisión esperada |
|---|---|---|
| `0x301FBAE1` | 225,186,31 | `0xFF705D0F` |
| `0x301F9000` | 0,144,31 | `0xFF00480F` |
| `0x309B6800` | 0,104,155 | `0xFF00344D` |
| `0x300000AC` | 172,0,0 | `0xFF560000` |
| `0x3088004F` | 79,0,136 | `0xFF270044` |
| `0x303636BE` | 190,54,54 | `0xFF5F1B1B` |
| `0x305F5FBB` | 187,95,95 | `0xFF5D2F2F` |

- **Límites y casos degenerados:** `0x00000000` → `0xFF000000`;
  `0x00FFFFFF` → `0xFF7F7F7F`; `0x00123456` → `0xFF2B1A09`;
  `0x00808080` (canales iguales) → `0xFF404040`.
- **Detectores directos de inversión:** `0x00FF0000` es **azul** en el motor
  (`R = 0`) y `0x000000FF` es **rojo** (`R = 127` tras la mitad). La lectura
  antigua fallaría ambas comprobaciones.

### 4.2 Nivel de pipeline completo

`check_host_color_pipeline` toma los 615 triángulos del anfitrión (sufijo de la
emisión del fotograma 428), comprueba:

1. que los 506 planos conservan el color plano en los tres vértices;
2. que los siete colores de emisión aparecen con sus recuentos (255, 146, 54,
   20, 14, 9 y 8 polígonos);
3. que `gex_geometry_build` produce al menos un vértice con el color de motor
   esperado para cada grupo;
4. que **ningún** vértice tiene el color permutado (la lectura R/B
   equivocada). Así una futura inversión falla por partida doble.

### 4.3 Resultado

```
test_actor_scene: 1313 comprobaciones, 0 fallos
```

La batería anterior tenía 768 comprobaciones: **+545** nuevas. La suite
completa de `port/build.ps1 test` termina con 0 fallos en todas las pruebas
(`69305`, `995`, `1437`, `2907`, `5735`, `26`, `669`, `42440`, `7043`, `355`,
`14902`, `564`, `3636`, `103`, `144`, `1313`, `223`, `148`, `60052`, `215`,
`410`, `826`, `117`, `1009`, `50`, `332`, `129`, `504`, `572` y `15` checks).

---

## 5. Validación visual

### 5.1 Capturas

Se reutiliza el encuadre y el fotograma de S-24, sin tocar cámara ni luz:

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX
  --camera-path --camera-path-freeze 429 --menu --textures-final
  --frames 6 --screenshot %TEMP%\s26\s26_fixed.ppm --screenshot-frame 2
  --actor-frame 428
```

El registro confirma `camera path: frozen at sample 428`, `actors: frame 428
(ovni visible)` y `capture: wrote ...s26_fixed.ppm (960x540)`.

Archivos locales (material de trabajo, **no publicado**):

| Archivo | Contenido |
|---|---|
| `%TEMP%\s26\s26_fixed.ppm` / `.png` | port corregido, 960×540, fotograma 428 |
| `%TEMP%\s24\s24_baseline.png` | port anterior (S-24), mismo encuadre |
| `%TEMP%\s19_orig_02_win.png` | original EU equivalente, 1024×768 |
| `%TEMP%\s26\s26_sbs_prefix_fix.png` | antes / después del port |
| `%TEMP%\s26\s26_sbs_orig_fixed_full.png` | original / port corregido |
| `%TEMP%\s26\s26_actor_sbs.png` | actor de cerca, original / corregido |
| `%TEMP%\s26\s26_pair_hands.png` | recorte de manos |
| `%TEMP%\s26\s26_pair_feet.png` | recorte de pies |
| `%TEMP%\s26\s26_pair_belly.png` | recorte de vientre |
| `%TEMP%\s26\s26_pair_smoking.png` | recorte de smoking |
| `%TEMP%\s26\gallery.html` | galería con las comparativas y la tabla |
| `%TEMP%\s26\s26_evidence.zip` | galería + capturas (material local) |

### 5.2 Medición sobre las capturas

Se contaron los píxeles de cada color de motor (tolerancia ±2 por canal) en la
zona del actor (x 450–680, y 150–500). Los siete recuentos y las siete cajas
son **idénticos** antes y después; solo cambia el orden de los canales:

| `payload` | antes (R/B invertido) | después | píxeles | caja |
|---|---|---:|---:|---|
| `0x301FBAE1` | (30,186,224) cian | (224,186,30) | 2924 | (516,210)-(620,428) |
| `0x301F9000` | (30,144,0) | (0,144,30) | 2960 | (529,197)-(606,417) |
| `0x309B6800` | (154,104,0) naranja | (0,104,154) azul | 1631 | (553,204)-(601,376) |
| `0x300000AC` | (0,0,172) | (172,0,0) | 22 | (565,226)-(570,231) |
| `0x3088004F` | (136,0,78) | (78,0,136) | 174 | (547,198)-(587,362) |
| `0x303636BE` | (54,54,190) | (190,54,54) | 549 | (543,218)-(594,231) |
| `0x305F5FBB` | (94,94,186) | (186,94,94) | 73 | (543,226)-(593,231) |

Muestras por región (color dominante, antes → después):

| Región | Antes | Después |
|---|---|---|
| mano izquierda | (30,186,224) | (224,186,30) |
| mano derecha | (30,186,224) | (224,186,30) |
| pie izquierdo | (30,186,224) | (224,186,30) |
| pie derecho | (30,186,224) | (224,186,30) |
| vientre (grupo azul) | (154,104,0) | (0,104,154) |
| cabeza (cresta) | (54,54,190) | (190,54,54) |
| smoking | negro (sin cambio) | negro (sin cambio) |

### 5.3 Lectura de las comparativas

- Manos y pies pasan de **cian** a **naranja/amarillo del motor**; la cabeza
  recupera el **rojo** y el hocico/vientre el **azul**. El smoking no cambia.
- El naranja del port es plano `(224,186,30)`; el original lo muestra más
  oscuro, ≈`(161,80,11)`, porque aplica la luz por vértice que el port todavía
  no tiene. **Ese residuo no es de esta sesión** y ya está documentado en S-22
  y S-25.
- La pose frontal del port frente al perfil del original y la ausencia de
  z-buffer de actores son límites anteriores (S-19/S-18), no del canal.

### 5.4 Estado de aceptación

La **corrección técnica** está cerrada (pruebas y medición). La **aceptación
visual** queda **pendiente de revisión del usuario** sobre las capturas de
§5.1. S-26 no se declara visualmente aceptada hasta esa confirmación.

---

## 6. Archivos modificados

| Archivo | Cambio |
|---|---|
| `port/src/scene/actor_scene.c` | decodificación `0x00BBGGRR` y gancho de prueba |
| `port/tests/test_actor_scene.c` | 545 comprobaciones nuevas en dos niveles |
| `port/build.ps1` | `-DGEX_ACTOR_SCENE_TEST` para la batería de actores |
| `docs/reports/scene/S26_ACTOR_PAYLOAD_CHANNEL_ORDER_FIX.md` | este informe |
| `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md` | sincronización de estado |
| `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md` | sincronización |
| `README.md`, `README_ES.md` | el párrafo de estado deja de decir que el color base está sin resolver |

`docs/PROJECT_STATUS.svg` **no cambia**: la corrección no altera los
porcentajes (MAP7 10/15 = 67 %, barra principal 10 % = 1/10).

---

## 7. Correcciones y límites

1. **S-23 §4** afirmaba que el `payload` era `AARRGGBB`; S-25 lo rectificó y
   S-26 aplica la rectificación en el port.
2. El comentario antiguo de `actor_scene.c` llamaba «hocico/manos naranja» a
   `0x309B6800`; describía el resultado ya permutado del port. En el motor ese
   grupo es **azul** `(0,104,155)`.
3. Queda pendiente el sombreado suave completo (`FUN_0046ACD0` + tabla de
   normales `0x558800`), el residual `+4` de subparte y el z-buffer de actores.
   No se abordan aquí.
4. Las capturas son material local: no se publican ejecutables originales,
   assets propietarios ni imágenes dudosas.

---

## 8. Veredicto

El port decodifica ahora el `payload` en el mismo orden que el motor
(`0x00BBGGRR`), conservando la división entre 2 y la tabla `min(2c,255)` una
sola vez. Los siete grupos del anfitrión producen el color esperado en emisión
y tras el pipeline, con regresiones que detectan una futura inversión R/B.
Técnicamente cerrado; visualmente pendiente de la revisión del usuario.
