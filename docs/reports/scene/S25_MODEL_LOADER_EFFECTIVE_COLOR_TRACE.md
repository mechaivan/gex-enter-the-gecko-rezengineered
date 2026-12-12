# S-25 — Cargador y expansor del modelo `tuxgex2_`: origen del color base efectivo

**Fecha:** 2026-12-12
**Sesión:** S-25 (investigación estática; sin cambios de renderer)
**Punto de partida:** `dev/gex` = `origin/dev/gex` =
`7036e5b938a4f39e3effec9bcd4e64ccaa416e80` (cierre de S-24);
`origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU, MD5
`692b12825003417cc4a5a9d4db13eebe`), solo lectura. Base `0x400000`.
**Datos del nivel:** `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (1 030 848 B; contenedor
con `count = 25 620` y la imagen en el fichero en `0x19800`).

---

## 1. Objetivo y criterio de cierre

S-25 debía localizar el **origen del color base efectivo** del grupo
`0x301FBAE1` (255 polígonos que el port pinta cian y el original naranja),
auditando el cargador y el expansor del modelo y sin presuponer que el
`payload` cambia. El encargo tenía cinco exigencias:

1. demostrar o descartar que el `payload` se modifica al cargar o preparar el
   modelo, con evidencia y no por suposición;
2. reconstruir la ruta completa archivo → modelo cargado → modelo preparado →
   emisión → `FUN_00425010`/`FUN_004258BD` → `FUN_0046ACD0`;
3. comparar los tres grupos principales (`0x301FBAE1`, `0x309B6800`,
   `0x301F9000`) buscando diferencias **estructurales**, no solo de color;
4. separar cinco magnitudes: valor en archivo, valor en memoria, valor
   entregado al emisor, color base de iluminación y color final;
5. no tocar `actor_scene.c`, `geometry.c`, cámara, BSP, cielo, menú, actores ni
   gameplay; no aplicar conversiones de color aproximadas ni cambiar los tintes
   de S-19.

La sesión es **solo auditoría**: el arreglo del canal no se aplica en S-25. Sin
cambio visual no se generan capturas nuevas; la captura de S-24 sigue siendo la
línea base.

## 2. Resultado en una frase

El `payload` **no cambia** en carga ni en preparación: el motor lo usa como
dword `0x00BBGGRR` con `byte0 = R`, `byte1 = G`, `byte2 = B`; el port lo
decodifica como `0x00RRGGBB` y por eso intercambia R y B. `0x301FBAE1` es
naranja `(225,186,31)` en el motor, no cian `(31,186,225)`: el cian del port es
exactamente el resultado de ese intercambio.

## 3. Método y herramientas

1. Auditoría de arranque: `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`,
   `docs/PROJECT_STATUS.md`, índice técnico e informes S-19–S-24.
2. Desensamblado estático de `GEX3D.EXE` con `%TEMP%\s24\range.py` sobre el
   volcado completo `%TEMP%\s21\full.txt` (400 574 líneas), más los mapas
   `analysis/EU/functions.tsv` y `analysis/EU/calls.tsv`.
3. Volcado del `.DFX` y de la tabla de relocalización con scripts `python3` bajo
   WSL (`%TEMP%\s25\reloc.py`, `dfx.py`, `modeldump4.py`, `groups_full.py`,
   `subdump2.py`, `components.py`, `winding.py`). No hay Python nativo en
   Windows y `objdump` de Windows es un stub.
4. Lectura de la tabla de 256 entradas `0x555158` desde el fichero con
   `%TEMP%\s25\pe.py` y resolución de los thunks Glide con `thunkmap.py`
   (`grConstantColorValue4` = `0x540538`, `grDrawTriangle` = `0x54051A`).
5. Sin traza dinámica: se mantiene el bloqueo de S-24 (`rea doctor` no encuentra
   Hopper/Ghidra/IDA; `rea execute-rizin-command` responde
   `ERR_REA_WINDOWS_NATIVE`; `rea debug-with-rizin` exige Linux). La conclusión
   de esta sesión **no depende** de ella.

## 4. Cargador: del fichero a la imagen en memoria

### 4.1 Contenedor y relocalización

El `.DFX` es un contenedor `{u32 count; u32 offsets[count]; relleno; imagen}`.
Para MAP7:

| Magnitud | Valor |
|---|---|
| `count` de relocalizaciones | 25 620 |
| `aligned = (count + 0x200) & ~0x1FF` (dwords) | 26 112 |
| Inicio de imagen en el fichero (`4*aligned`) | `0x19800` (104 448) |
| Longitud de imagen | 926 400 B (`0xE22C0`) |
| Tamaño de fichero | 1 030 848 B |

El cargador es `FUN_00461E0B`; el relocalizador es `FUN_004735C0`
(`*(u32*)(imageBase + off) += delta`). La llamada real usa
`imageBase = B + 4*aligned` y `delta = B`, y después compacta la imagen a `B`
(offset 0), de modo que las direcciones imagen-relativas del volcado
(`0xCD0CC`, `0xCE4E8`, …) se convierten en `B + dirección` en ejecución.

### 4.2 Qué relocaliza y qué no

De las 25 620 entradas, **109 caen exactamente en `polígono + 8`**. Esos 109
polígonos son justamente los texturados (`flags = 0x07`): su `payload` no es un
color, sino un puntero a un registro UV; 92 apuntan al registro constante
`0x000D01BC` (cuyo `+0xC` es el gris `0x34808080`) y 17 a registros UV
distintos. Que se relocalicen como punteros es lo esperado.

Los **506 polígonos no texturados** (`flags = 0x05`) tienen el color literal en
`+8` y **ninguna de sus 506 posiciones aparece en la tabla de relocalización**.
La compactación copia bytes sin interpretarlos. Consecuencia demostrada:

> tras la carga, los 506 `payload` de color son **byte a byte idénticos** a los
> del fichero.

### 4.3 Descriptor del modelo

Dentro de la imagen, el modelo 0 de la clase `tuxgex2_` está en `0xCD0CC`:

| Campo | Offset | Valor |
|---|---|---|
| vértices | `+0x00` | 334 |
| tabla de vértices | `+0x04` | `0xCD540` |
| polígonos | `+0x10` | 615 |
| tabla de polígonos | `+0x14` | `0xCE4E8` |
| subpartes | `+0x18` | 40 |
| tabla de subpartes | `+0x1C` | `0xCD0FC` |
| campos auxiliares | `+0x20` / `+0x24` | `0xD045C` / 298 (no usados en esta traza) |

La tabla de polígonos (615 × 12 B) termina exactamente en `0xD01BC`, donde
empieza la tabla de registros UV. El registro de polígono es
`{s16 v0, v1, v2; u8 +6; u8 flags; u32 payload}`, y el de vértice
`{s16 x, y, z; u8 +6 = índice de normal; u8 +7}`.

## 5. Expansor: de la imagen al comando

### 5.1 Quién recorre el modelo

`FUN_00471552` obtiene el modelo de `[obj+0x18] → +0xC → [obj+0xC2]`, carga la
tabla de polígonos de `modelo+0x14` y, para cada polígono, llama al emisor. El
camino por defecto del anfitrión es `call *0x4C9C` = **`FUN_00425010`**
(`0x4718BB`); `FUN_004258BD` (`*0x4C98`) es la variante gemela y conserva la
misma secuencia de color. Ambas escriben una **lista de comandos** en el
descriptor `obj+0x24`, no una malla directa.

### 5.2 Ramas del emisor

| Rama | Condición | Qué hace |
|---|---|---|
| Directa | `flags & 8` | copia el `payload` a `cmd+8/+0x10/+0x18` sin luz ni niebla (`0x425E01–0x425E34`); comando de `0x20` B |
| Iluminada | `flags & 8 == 0` | lee tres normales, llama a `FUN_0046ACD0` y escribe tres colores; comando de `0x20` B (`0x42582D–0x42587F`) |
| Texturada | `flags & 2` | color base desde `[registro UV+0xC] = 0x34808080`; comando de `0x34` B |

La rama directa **no se ejecuta nunca** en `tuxgex2_`: los 615 polígonos son
`0x05` (506) o `0x07` (109), y la sonda de flags de S-24 ya lo confirmó. Por
tanto los 506 no texturados —y los 255 de `0x301FBAE1`— pasan siempre por
`FUN_0046ACD0`.

### 5.3 La secuencia exacta (camino del anfitrión)

```
0x425830  mov 0x8(%edx),%eax      ; eax = payload del polígono (color literal)
0x425833  mov %eax,0x6474C4       ; base cruda, sin reordenar
0x425838  mov 0x65CBF0,%ecx
0x42583E  mov %ecx,0x646854       ; factor de niebla del actor
0x425844  call 0x46ACD0           ; tres normales -> tres colores
0x42584C  mov 0x6474C4,%eax
0x425851  mov %eax,0x8(%edx)      ; cmd+8  (vértice 0)
0x425857  mov 0x6474C0,%edx
0x42585D  mov %edx,0x10(%ecx)     ; cmd+0x10 (vértice 1)
0x425863  mov 0x6474C8,%ecx
0x425869  mov %ecx,0x18(%eax)     ; cmd+0x18 (vértice 2)
0x42587F  movl $0x20,(%ecx)       ; tamaño del comando
```

`FUN_004258BD` repite la misma secuencia en `0x425F83–0x425FA1`. El dword se
copia **sin máscara, sin tabla y sin permutación**; el único cambio que sufre
es el que le hace `FUN_0046ACD0` por canal.

## 6. Orden de canales: prueba decisiva

### 6.1 `FUN_0046ACD0` trata `0x6474C4/C5/C6` como R/G/B

Por cada vértice y canal, el evaluador hace:

```
factor_R = min(0x1000, ambiente_R + (normal · matriz_R))
factor_G = min(0x1000, ambiente_G + (normal · matriz_G))
factor_B = min(0x1000, ambiente_B + (normal · matriz_B))
color_R  = (base_R * factor_R) >> 12
color_G  = (base_G * factor_G) >> 12
color_B  = (base_B * factor_B) >> 12
```

y las instrucciones no dejan lugar a duda:

```
0x46B1C0  mov 0x6474C4,%al        ; base R = byte 0 del payload
0x46B166  mov 0x646BC0,%ecx       ; ambiente R
0x46B1D3  mov 0x6474C5,%dl        ; base G = byte 1
0x46B175  mov 0x647568,%eax       ; ambiente G
0x46B1E7  mov 0x6474C6,%cl        ; base B = byte 2
0x46B183  mov 0x64755C,%edx       ; ambiente B
```

La mezcla de niebla usa, en el mismo orden, `0x6468A0` (R), `0x647574` (G) y
`0x647560` (B) —los tres canales que S-22 documentó como atmósfera—, y el
resultado se escribe de vuelta en `0x6474C4` (R), `0x6474C5` (G) y `0x6474C6`
(B), con recorte final a `0..255`. El byte `0x30` del payload queda intacto en
`0x6474C7` y no participa.

Por tanto:

```
payload  = 0x00BBGGRR     ; byte0 = R, byte1 = G, byte2 = B
```

no `0x00RRGGBB`. La lectura del port (`r = rgb >> 16`, `b = rgb & 0xFF`)
intercambia los canales rojo y azul.

### 6.2 Tabla de los grupos del actor

| `payload` | n | Motor (byte0 = R) | Port (byte2 = R) |
|---|---:|---|---|
| `0x301FBAE1` | 255 | (225, 186, 31) naranja | (31, 186, 225) cian |
| `0x301F9000` | 146 | (0, 144, 31) verde | (31, 144, 0) verde |
| `0x309B6800` | 54 | (0, 104, 155) azul | (155, 104, 0) naranja |
| `0x300000AC` | 20 | (172, 0, 0) rojo | (0, 0, 172) azul |
| `0x3088004F` | 14 | (79, 0, 136) violeta | (136, 0, 79) magenta |
| `0x303636BE` | 9 | (190, 54, 54) rojo | (54, 54, 190) azul |
| `0x305F5FBB` | 8 | (187, 95, 95) rosa | (95, 95, 187) azul |

Los grupos con R y B pequeños (los verdes) apenas cambian de aspecto; por eso
el defecto solo era evidente en `0x301FBAE1` (naranja ↔ cian) y en
`0x309B6800` (azul ↔ naranja). Esto explica también el comentario de
`actor_scene.c` que llama «hocico/manos naranja» a `0x309B6800`: describe el
resultado ya permutado del port, no el valor del motor.

### 6.3 Confirmación con la medida del original

La mano del fotograma 428 medida en la captura original es `(161,80,11)`. Con
la base del motor:

```
R: 225 * 0.7156 = 161
G: 186 * 0.4301 =  80
B:  31 * 0.3548 =  11
```

Los tres factores son **≤ 1**, exactamente lo que permite la fórmula de S-22
(la luz solo oscurece). Con la base del port `(31,186,225)` el factor de R
tendría que ser `161/31 = 5.19`, imposible sin una rampa que sume luz; y el
máximo medido del original `(224,111,47)` tiene R = 224, **por debajo** de la
base 225. No hace falta ninguna tabla de brillo adicional.

## 7. Comparación estructural de los tres grupos

Los tres grupos comparten flags, emisor, comando y función de luz. No hay una
diferencia estructural que justifique un tratamiento distinto:

| Grupo | n | Flags | Subpartes (polígonos) | Winding hacia fuera | Componentes | Color motor |
|---|---:|---|---|---:|---|---|
| `0x301FBAE1` | 255 | `0x05` | 30 subpartes; 4 cuerpos de 7 polígonos separados | 140/255 (54 %) | 1 cuerpo + 4 extremidades | naranja (225,186,31) |
| `0x301F9000` | 146 | `0x05` | 20 subpartes; máxima concentración en la 20 (50) | 102/146 (69 %) | cuerpo | verde (0,144,31) |
| `0x309B6800` | 54 | `0x05` | 14 subpartes; 12 en las subpartes 12, 13 y 20 | 23/54 (42 %), dot medio −0,160 | cuerpo | azul (0,104,155) |

Hechos medidos que descartan una causa estructural:

- **Mismo camino de código:** los 506 no texturados tienen `flags = 0x05`, no
  llevan el bit `0x08` y usan el comando de `0x20` B con tres colores. No hay
  una rama especial para `0x301FBAE1`.
- **Los grupos no son regiones contiguas:** 388 de los 615 polígonos tienen
  vértices en más de una subparte; los grupos se reparten por muchas subpartes.
- **Las cuatro extremidades** (7 polígonos cada una, 6 vértices) son islas de
  vértices independientes y todas son `0x301FBAE1`; el cuerpo de 587 polígonos
  mezcla los cuatro grupos grandes. La pertenencia a subparte no determina el
  color.
- **La geometría y el winding no separan el grupo problemático:** `0x3088004F`
  es el único con 100 % de normales hacia fuera; `0x301FBAE1` está en la media
  (54 %) y `0x309B6800` por debajo (42 %). Ninguna de esas diferencias cambia el
  hecho de que el color se toma del `payload`.
- **Los 109 texturados** (`flags = 0x07`) sí tienen otra fuente de color (el
  registro UV), pero no pertenecen a ninguno de los tres grupos no texturados.

La única diferencia relevante entre los tres grupos es, por tanto, el **valor
numérico del `payload`** y el orden en que el port lo decodifica.

## 8. Origen demostrado, paso a paso

```
MAP7.DFX
  ├─ contenedor: count=25620, imagen en 0x19800
  ├─ FUN_00461E0B + FUN_004735C0
  │    └─ 25620 dwords += B; 109 son polygon+8 de texturados
  │       los 506 colores NO se tocan
  ├─ imagen en B: descriptor 0xCD0CC, polígonos 0xCE4E8
  │    └─ payload literal 0x301FBAE1 (byte0=E1, byte1=BA, byte2=1F)
  ├─ FUN_00471552: modelo = [obj+0x18]→+0xC→[obj+0xC2]
  │    └─ por polígono: FUN_00425010 (o FUN_004258BD)
  ├─ FUN_00425010 / FUN_004258BD
  │    ├─ 0x425833: payload → 0x6474C4 (sin cambio)
  │    ├─ 0x425844: FUN_0046ACD0
  │    └─ 0x425851: 0x6474C4 → cmd+8 (sin cambio)
  └─ FUN_0046ACD0
       ├─ R = (byte0 * factor_R) >> 12; después niebla R
       ├─ G = (byte1 * factor_G) >> 12; después niebla G
       └─ B = (byte2 * factor_B) >> 12; después niebla B
```

El color final del original no es el `payload`, sino el `payload` multiplicado
por la luz y mezclado con la atmósfera. La mano medida `(161,80,11)` es
`(225,186,31)` oscurecido por canal, no un color distinto. El cian del port es
`(31,186,225)` pasado por la tabla `min(2c,255)`: `(30,186,224)`, que coincide
con el píxel medido en la captura de S-24.

## 9. Residual: el campo `+4` de la subparte en `tuxgex2_`

La auditoría del expansor dejó a la vista una inconsistencia que **no afecta al
color** y que se documenta para no perderla:

- Los 40 registros de subparte (24 B) tienen `+4 = 0` en el fichero.
- `+6` es un `s16`; vale `-1` en las subpartes 0, 19 y 39 (el emisor las salta
  en `0x47192D`) y entre 1 y 95 en las demás. La suma de `(+6 + 1)` sobre las
  37 no vacías es **617**, dos más que los 615 polígonos del modelo.
- Los rangos `+8/+0x0A` **particionan exactamente** los 334 vértices (0..333,
  sin huecos ni duplicados).
- El control `tork____` sí trae rangos acumulados en `+4/+6`
  (`(0,33)`, `(34,35)`, `(36,37)`), y sus pruebas lo comprueban. En `tuxgex2_`
  esos campos no describen rangos de polígono utilizables tal como están en el
  fichero.
- El port no usa `+4` ni `+6` para dibujar: asigna cada vértice a la subparte
  por `+8/+0x0A` y dibuja los 615 polígonos con su `payload`. Por eso la
  geometría y los colores por polígono coinciden aunque `+4` sea 0.

Queda abierto si el cargador parchea `+4` en memoria para este modelo o si el
campo tiene otra semántica cuando el modelo se instancia por código (recordemos
que `tuxgex2_` no está en la tabla de 151 objetos de MAP7). No es necesario para
S-25: el color se resuelve por polígono, no por subparte.

## 10. Correcciones a informes anteriores

1. **S-19 §9.1 — la «rampa de luz de 256 entradas» queda refutada.** La
   comparación que pedía un factor R de 1,44 era entre grupos distintos: el
   `(155,104,0)` del port es `0x309B6800` (que en el motor es azul) y el
   `(224,111,47)` del original es `0x301FBAE1` (base 225). Con la base correcta
   no hay ningún canal que supere su base; no hace falta rampa.
2. **S-23 §4 — el orden `AARRGGBB` es incorrecto.** El dword del `payload` es
   `0x00BBGGRR`. Glide no recibe un dword empaquetado, sino tres bytes/floats
   por vértice; el byte bajo es R. El resto de S-23 (lista de comandos,
   descriptor, `payload → color base`) sigue vigente.
3. **S-24 §6.6 — H1 y H2 quedan descartadas.** No hay reescritura del
   `payload` (H1) ni atmósfera cálida no documentada (H2). El argumento «el rojo
   no puede pasar de 90» partía de una base R = 31, que era el canal B real; con
   R = 225 el límite desaparece.
4. **`actor_scene.c` líneas 446–476 — comentario y decodificación.** El
   comentario «Payload 0xAARRGGBB» y la extracción `r = rgb >> 16` describen el
   orden equivocado. `0x309B6800` no es «hocico/manos naranja»: es azul. La
   corrección de código corresponde a S-26, no a esta sesión.
5. **S-22 — la fórmula se mantiene.** Los factores medidos para la mano
   `(0,716; 0,430; 0,355)` son coherentes con la matriz de luz por canal y con
   la regla «la luz solo oscurece». No se cambia ningún tinte de S-19.

## 11. Pruebas y evidencia

- Línea base de pruebas: `port/build.ps1 test` → **572 checks, 0 failures** y
  **15 checks, 0 failures** (sin cambios de código; no hay entregable nuevo que
  validar).
- Sin capturas nuevas: S-25 no cambia el renderer. La captura DX11 vigente
  sigue siendo `%TEMP%\s24\s24_baseline.ppm` / `.png` (960×540, fotograma 428),
  con los recortes `%TEMP%\s24\actor_orig.png` y `actor_port.png`.
- Renders de auditoría (solo locales, no se publican): `%TEMP%\s25\g_model.png`
  y `g_depth.png`, generados con el orden del motor; la paleta resultante
  (naranja/verde/rojo/azul/violeta) es coherente con el original y sirve para
  comprobar la traza, no como entrega.
- Las capturas y los volcados son material de trabajo local; **no se publican**
  (no son assets del repositorio).

## 12. Pendientes y siguiente paso

1. **S-26 (arreglo del canal):** en `actor_scene.c`, decodificar
   `r = rgb & 0xFF`, `g = (rgb >> 8) & 0xFF`, `b = (rgb >> 16) & 0xFF` (o
   equivalentemente, reordenar el dword antes de entregarlo). Mantener la
   división entre 2 y la tabla `min(2c,255)` de `geometry.c`, que son correctas
   y ya están compensadas. Añadir una prueba con los siete `payload` y sus
   colores esperados.
2. **Validación visual de S-26:** capturas DX11 reales con el mismo encuadre y
   fotograma que S-24, recorte equivalente del original y aceptación del
   usuario antes de cerrar. Sin esa aceptación no se considera terminado.
3. **Traza dinámica (sigue bloqueada):** ya no es necesaria para el color base,
   pero sigue pendiente para leer `0x646854`, `0x6468A0` y el estado de niebla
   del fotograma 428, y para confirmar si el cargador parchea `+4`.
4. **Sombreado suave:** la ruta de tres colores por vértice con
   `FUN_0046ACD0` y la tabla de 244 normales `0x558800` sigue sin implementarse;
   es un trabajo posterior al arreglo del canal, no parte de S-25.
5. **Niebla de nivel:** el `fog passes=0` del baseline merece su propia sesión.

## 13. Ficheros y estado

- Informe: `docs/reports/scene/S25_MODEL_LOADER_EFFECTIVE_COLOR_TRACE.md`.
- Sin cambios en `port/`, `assets/`, el ejecutable original ni los `.DFX`/`.VFX`.
- Documentos de estado sincronizados: `PROJECT_STATE.md`, `ROADMAP.md`,
  `CHANGELOG.md`, `docs/PROJECT_STATUS.md`,
  `docs/TECHNICAL_DOCUMENTATION_INDEX.md`.
- Sin cambios de porcentaje: MAP7 10/15 = 67 %, barra principal 10 % (1/10).
- Commit y SHA de cierre: se publica en `dev/gex`; `main` no se toca.
