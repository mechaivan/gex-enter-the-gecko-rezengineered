# S-24 — Matriz del nodo del actor, descriptor de comandos y medición de la ruta de color

**Fecha:** 2026-12-11
**Sesión:** S-24 (investigación estática; sin cambios de renderer)
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `21ad32ce5d6d0793cba66a234391e1e212a5729f`
(cierre de S-23); `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU), solo
lectura. Base `0x400000`; `.data` inicializada hasta `0x57B600`, resto BSS.
**Datos del nivel:** `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (imagen descomprimida
926 400 B = `0xE22C0`, con la imagen empezando en el fichero en `0x19800`) y
`MAP7.VFX`.

---

## 1. Objetivo y criterio de cierre

S-24 debía cerrar cuatro frentes dejados abiertos por S-22 y S-23:

1. **A.** Localizar el escritor de la matriz del actor (`[obj+8]+0xE0`) y del
   descriptor `obj+0x24`, distinguiendo matriz, escalar y puntero, y sin
   atribuir por proximidad de offsets.
2. **B.** Encontrar una vía alternativa de medición dinámica ante el
   `access_denied` de `rea execute-rizin-command`, o demostrar que no existe, y
   evaluar si la iluminación puede derivarse del registro de luz del nivel sin
   modificar el ejecutable ni los assets.
3. **C.** Investigar sin asumir (1) la mezcla alfa del byte `0x30` y (2) un
   posible remapeo de material o ruta alternativa del color base.
4. **D.** Si hay cambio visual, capturas DX11 reales y su equivalente original
   con el mismo encuadre y fotograma, comparativa lado a lado y recortes.

Criterio de la sesión: **si la ruta de color no queda cerrada, no se toca el
renderer**; se documenta exactamente qué falta y cuál es el siguiente paso. La
aceptación visual final la da el usuario.

## 2. Resultado en una frase

Se demuestra que `[obj+8]+0xE0` es un **puntero** a una única matriz estática
`3×3 int16` en `0x65CD60`, instalada por `FUN_004046CC` y rellenada por
`FUN_0046DD40`, y que `obj+0x24` es el descriptor de comandos del slot de doble
búfer escrito en `0x424B7F`. Se demuestra también que los 506 polígonos no
texturizados del actor (`flags & 7 == 5`) **no usan el comando plano op 5**, sino
el comando **op 7 suave de tres colores por vértice** (`FUN_0046ACD0`), con el
`payload` como color base y luz/niebla por canal. El byte `0x30` **no** es una
mezcla alfa y **no** existe remapeo de material en los emisores. El color del
grupo `0x301FBAE1` sigue abierto, pero queda acotado a un único punto: el color
base efectivo en tiempo de ejecución, que la evidencia estática no permite
resolver y la dinámica no está disponible. **No se modifica el renderer.**

---

## 3. Método y herramientas

1. Auditoría de arranque: `PROJECT_STATE.md`, `ROADMAP.md`, `CHANGELOG.md`,
   `docs/PROJECT_STATUS.md`, índice técnico e informes S-19–S-23.
2. Desensamblado estático completo de `full.txt` (400 574 líneas) con el
   script `%TEMP%\s24\range.py` (imprime instrucciones por rango y filtra por
   regex) y el mapa `analysis/EU/functions.tsv` + `analysis/EU/calls.tsv`.
3. Volcado de bytes del `.DFX` con `%TEMP%\s24\pe.py` y scripts `python3` bajo
   WSL (no hay Python nativo en Windows; `objdump` de Windows es un stub).
4. Sondas C compiladas contra la librería del port (`clang -Iinclude`):
   `flags.exe` (distribución real de `p[7] & 7`), `verts.exe` (registros de
   vértice), `models.exe` (modelos de la clase), `normtab.exe`. Fuente en
   `%TEMP%\s24\*.c`.
5. Estado de REA comprobado en esta máquina (ver §5).

---

## 4. Objetivo A — matriz del nodo y descriptor de comandos

### 4.1 `[obj+8]+0xE0` es un puntero a una matriz estática

El constructor de nodo `FUN_004046CC` (2417 B; llamado desde `0x43B11D` y
`0x453329`) hace, tras `memset(arg, 0, 0x9A8)`:

```
0x404adc: mov 0x54d058,%ecx      ; 0x54D058 contiene 0x0065CD60
0x404ae2: mov %ecx,0xe0(%eax)    ; [nodo+0xE0] = 0x0065CD60
0x404aeb: mov 0x54d05c,%eax      ; 0x54D05C contiene 0x0057B508
0x404af1: mov %eax,0xe4(...)     ; [nodo+0xE4] = 0x0057B508
```

- `0x65CD60` está en BSS y **no aparece nunca como inmediato en código**: solo
  se carga desde `0x54D058` (inicializada en `.data`). Es una matriz `3×3` de
  `int16` compartida por todos los nodos, no una matriz por nodo.
- El contenido lo escribe `FUN_0046DD40(nodo)`: carga `[nodo+0xE0]` y deposita
  las 9 componentes `int16`, con escalado de aspecto (`shl 9 / idiv 0x140` y
  `imul 0x180 / idiv 0xF0`).
- `FUN_00405C41(nodo)` copia `[nodo+0xE8]` (otra matriz de 9 `int16`) a
  `0x646BE0` y calcula `+0xC8/+0xD0`.
- `FUN_00471E5F` pasa `[obj+8]+0xE0` como segundo argumento a
  `FUN_00471552`, el emisor del actor.

**Descartados explícitamente:** `FUN_0047C599` (5679 B, 0 llamadores) y
`FUN_00480E4C` (13 123 B, 0 llamadores) usan `+0xE0` como **escalar/contador**
en estructuras distintas (p. ej. `0x47C72B` escribe un `int16` con signo;
`0x480E99` acumula `[+0xE0] += [+0xD0]`). No son los escritores de la matriz
del nodo y no se atribuyen por coincidencia de offset.

Cadena de llamada confirmada:

```
FUN_00424A93  (380 B, driver de escena)
  -> FUN_0046DD40(g+8)          matriz del nodo
  -> FUN_0046E643(g+8+0xE4, g+8+0xE8)
  -> FUN_00405C41(g+8)          copia de la matriz de luz
  -> FUN_0043DC3A(g)            emisión
       -> FUN_00471E5F
            -> FUN_00471552
```

`FUN_00424A93` alterna `g+0x14 = 1 - g+0x14`, ajusta `g+0x4C10/+0x4C14`,
`g+0x6F7C/+0x6F80` y limpia `0xC00` entradas de la tabla de profundidad.

### 4.2 `obj+0x24` es el descriptor de comandos del slot

`FUN_00424A93` escribe el descriptor en `0x424B78–0x424B9A`:

```
0x424b72: mov 0x14(%eax),%ecx          ; slot de doble búfer
0x424b78: mov 0x64fee0(,%ecx,4),%eax   ; [0x64FEE0 + slot*4]
0x424b7f: mov %eax,0x24(%edx)          ; obj+0x24 = buffer del slot
0x424b88: add $0xc,%edx
0x424b91: mov %edx,0x4(%ecx)           ; cabecera+4 = base+0xC (cursor)
0x424b9a: movl $0x0,(%eax)             ; cabecera+0 = 0 (cuenta)
```

Los dos búferes los reserva `FUN_0043AFD0` con `FUN_00464FB3`; la cabecera es
`{+0 = 0, +4 = base+0xC, +8 = base + (size/2 & ~3) - 0x28}`. No es una matriz
ni un puntero a color: es el estado de la lista de comandos del slot
(`0x64FEE0`/`0x64FEE4`, BSS).

---

## 5. Objetivo B — vías de medición dinámica

### 5.1 Lo que hay y lo que no hay

| Comprobación | Resultado |
|---|---|
| `rea doctor` | `healthy: false`; `hopper`, `ghidra`, `ida-registration` = `missing_analysis_engine`; sin `GHIDRA_INSTALL_DIR` ni `REA_IDA_MCP_CONFIG`. |
| `rea providers` | Solo proveedores estáticos (`rea-artifact-graph`, `rea-dotnet-static`, `sqlite`, inspección de artefactos). Sin motor dinámico. |
| `rea execute-rizin-command GEX3D.EXE iI` | `capability_unavailable` / `unsupported_provider`, `reason: Unable to run configured command (ERR_REA_WINDOWS_NATIVE)`. |
| `rea debug-with-rizin GEX3D.EXE "?V" --inferior-tty NUL` | `capability_unavailable`: «Persistent Rizin debugger sessions require Linux /proc descriptor readback…». No hay `/proc` en Windows. |
| MCP REA conectado | No. |

Conclusión de **B (medición dinámica): no existe vía disponible**. No hay
Hopper, Ghidra, IDA, Frida, rizin nativo ni sesión MCP; el único depurador que
ofrece REA exige Linux. Por tanto no se pueden leer en ejecución `L0..L2`, `M`,
`amb`, `fog`, `fade` ni el estado de mezcla del fotograma 428 del original.

### 5.2 Derivación estática del registro de luz (sí viable)

La imagen del nivel empieza en el fichero en `0x19800` (S-14/S-3). Sus primeros
bytes son la cabecera/registro de luz que consume el motor:

```
imagen+0x00: e8 dd 00 00 ...     ; ambiente B,G,R (FUN_00460678)
imagen+0x18: 03 00 00 00 94 06 ... ; matriz de luz (9 int16, a revisar)
imagen+0x40: 14 14 5a 00         ; atmósfera por defecto  (B,G,R)
imagen+0x44: 08 06 24 00         ; segunda atmósfera
imagen+0x48: 08 06 24 00         ; atmósfera de actor     (B,G,R)
imagen+0x4C: fc 21 9c 18         ; parámetros de niebla (escala/sesgo)
```

Verificado en esta sesión: `FUN_00460678` toma `[arg+4]` y aplica
`(byte>>1)<<4` a `+0 → 0x646BC0` (B), `+1 → 0x647568` (G), `+2 → 0x64755C` (R).

Con el orden de canales demostrado (`0x6468A0` = B, `0x647574` = G,
`0x647560` = R) y la fórmula de S-22:

- ambiente de nivel: `B = (0xE8>>1)<<4 = 1856`, `G = (0xDD>>1)<<4 = 1760`,
  `R = 0` (no hay ambiente rojo);
- atmósfera por defecto: `(R,G,B) = (0x5A,0x14,0x14) = (90,20,20)`;
- atmósfera que `FUN_0043DC3A` instala **solo mientras dibuja el actor**
  (`0x43DE0C–0x43DE2F`) y restaura después (`0x43DE45–0x43DE69`):
  `(R,G,B) = (0x24,0x06,0x08) = (36,6,8)`.

Esto permite **derivar los parámetros estáticos sin tocar el ejecutable ni los
assets** (que era la segunda mitad de B), pero **no** el `fade` por polígono ni
el estado real del fotograma: `0x646854` se calcula en `0x46A1D0` a partir de
la profundidad (`0x647570 + 0x647564/z`) y `0x65CBF0` se copia de `0x646854` al
final de `FUN_00470F96`. Sin traza no se conoce su valor en el fotograma 428.

---

## 6. Objetivo C — alfa `0x30`, remapeo y ruta real del color

### 6.1 Distribución real de flags (sonda `flags.exe`)

`tuxgex2_`, modelo 0 (único: `model_count = 1`): 615 polígonos.

| `p[7] & 7` | Polígonos | Lectura |
|---|---|---|
| `5` | 506 | no texturizado, `flags & 1` (suave) + `flags & 4` (profundidad media) |
| `7` | 109 | texturizado (`flags & 2`) + suave + profundidad media |

El grupo `0x301FBAE1` tiene **255 polígonos, todos con `p[7] & 7 == 5`**.

### 6.2 El emisor real del actor y su reparto de ramas

`FUN_00471552` elige emisor por bits de `arg+0x14`:

| Bit | Emisor | Argumentos de color |
|---|---|---|
| `0x80` | `FUN_0042D4D0` (`0x47183C`) | `g+0x4E70/71/72` |
| `0x100` | `FUN_0042D6D7` (`0x471895`) | `g+0x4E74/75/76` |
| resto | `[g+0x4C9C]` = `FUN_00425010` (`0x4717D1`, `0x4718BB`) | — |

El emisor por defecto es **`FUN_00425010`** (`0x425010–0x4258BC`), que ya era la
base de S-23. Por polígono:

```
0x425417: flags & 0x02
0x42541F: je 0x42567B                 ; no texturizado
0x425428: ... op 0xa texturizado, +0xB = 0x34, tamaño 0x2c
...
0x42567B: movl $0x7,(%ecx)            ; marca 7
0x425687: movb $0x30,0xb(%edx)        ; +0xB = 0x30
0x4256b3: flags & 0x08
0x4256BB: je  0x4256E6                ; sin flags&8 -> rama iluminada
```

La rama iluminada (`flags & 8 == 0`) es la de los 506 polígonos no texturizados:

```
; rama texturizada (flags & 2): base = [registro UV + 0xC]
0x4255D7: mov -0x30(%ebp),%eax
0x4255DA: mov 0xc(%eax),%ecx
0x4255DD: mov %ecx,0x6474c4
0x4255E3: mov 0x65cbf0,%edx
0x4255E9: mov %edx,0x646854           ; factor de niebla del actor
0x4255EF: call 0x46acd0               ; tres normales -> tres colores
...
; rama no texturizada (flags & 2 == 0): base = payload
0x42582D: mov 0x8(%edx),%eax
0x425833: mov %eax,0x6474c4
0x425838: mov 0x65cbf0,%ecx
0x42583E: mov %ecx,0x646854
0x425844: call 0x46acd0               ; tres normales -> tres colores
0x42584C: mov 0x6474c4,%eax
0x425851: mov %eax,0x8(%edx)          ; cmd+8, +0x14, +0x20
0x42564D: movl $0x2c,(%edx)           ; tamaño 0x2c
```

La rama `flags & 8 != 0` replica el mismo payload en `cmd+8/+0x10/+0x18` sin
luz ni niebla y cierra con tamaño `0x20` (`0x42587F`). La sonda `flagbyte.exe`
demuestra que **no hay ningún polígono con `flags & 8`**: los 615 registros son
`0x05` (506, no texturizados) o `0x07` (109, texturizados). Por tanto los 506
—y los 255 del grupo `0x301FBAE1`— toman siempre la rama iluminada con
`FUN_0046ACD0`.

`FUN_0042D6D7` (variante del bit `0x100`) tiene su propio reparto: `flags & 1`
→ `0x42DB18` (tamaño `0x24`, cabecera `0xE1000228`), y solo `flags & 1 == 0`
llega al plano op 5 (`0x42D9DE`, tamaño `0x18`, `+0xB = 0x20`) que usa
`FUN_0046AA14`. No es el camino por defecto del anfitrión, pero se documenta
porque comparte la misma resolución `payload → 0x6474C4`.

### 6.3 Qué hace `FUN_0046ACD0` (S-22; puntos de llamada confirmados aquí)

Por cada vértice, con `n` = normal Q12 del vértice (índice en `0x558800`):

```
i_r = min(0x1000, amb_r + ((M00*d0 + M01*d1 + M02*d2) >> 12))
...
c_r = (base_r * i_r) >> 12
c_r += ((atm_r - c_r) * fade) >> 12
```

Es **multiplicativa por canal** y la luz solo puede oscurecer. La única
operación que puede subir un canal es la mezcla de atmósfera, y su techo es el
color de atmósfera (`atm`).

### 6.4 Hipótesis (a): mezcla alfa del `0x30` — **descartada**

- El byte alto del `payload` (`0x30`) **no se lee** en la ruta del actor: la
  rama de tres colores escribe en `cmd+0xB` la constante `0x30`
  (`0x425687`; mismo patrón en `0x42dcbb`/`0x425dda`), no el byte del payload.
- `FUN_0046AA14`/`FUN_0046ACD0` solo escriben `0x6474C4..C6` (RGB); el cuarto
  byte no se toca.
- El comando op 5 (`0x42d9ee`) también fija `+0xB = 0x20`, otra constante.
- No hay estado de mezcla alfa asociado al `0x30` del payload.

### 6.5 Hipótesis (b): remapeo de material — **descartada en los emisores**

Los emisores tienen **solo dos** orígenes de color base:

1. no texturizado: `payload` en `+8` del polígono (`0x425d59`, `0x42582d`,
   `0x4253ab`, `0x425d...`);
2. texturizado: `+0xC` del registro UV (`0x42528d`), que en MAP7 es el gris
   constante `0x34808080` ya documentado en S-23.

No hay tabla de materiales intermedia, ni paleta, ni permutación de canales. El
`payload` es el color base literal. La única rama alternativa es `flags & 8`,
que copia el payload sin luz ni niebla; la sonda `flagbyte.exe` confirma que
**ningún** polígono del modelo lleva ese bit (bytes de flags `0x05` ×506 y
`0x07` ×109).

### 6.6 El problema que queda: el color base efectivo

Con `base = (31,186,225)` (canal R = `0x1F`), la fórmula de §6.3 no puede
producir el naranja medido en el original. Con el registro de luz estático:

- ambiente R = 0 (la luz no puede subir R por encima de 31);
- atmósfera del actor R = `0x24` (36); atmósfera por defecto R = `0x5A` (90);
- por tanto `R_final <= max(31 * i_R, atm_R) <= 90`.

El recorte real del actor original (`%TEMP%\s24\actor_orig.png`, 1024×768)
muestra manos y pies naranjas con valores en torno a `(161,80,10)`; el
`(224,111,47)` citado en S-19 **no aparece** en ninguna de las capturas
archivadas (`s19_orig_02_win.png` y `s19_orig_02_full.png`: cero píxeles
exactos). Aun con `(161,80,10)`, R = 161 > 90. **El color base del grupo
`0x301FBAE1` no puede ser `(31,186,225)` en tiempo de ejecución**, o la
atmósfera real del fotograma no es la del registro estático.

Hipótesis supervivientes, ambas fuera del alcance estático:

- **H1.** El cargador/expansor reescribe el `payload` de esos polígonos
  (color base resuelto por una tabla que no está en el polígono), de modo que
  el `0x301FBAE1` que lee el port no es el valor efectivo en ejecución.
- **H2.** La atmósfera que recibe el actor en el fotograma 428 es cálida y
  distinta de `imagen+0x40..4A` (por objeto/portal), y la luz por canal
  atenúa G y B hasta los valores medidos.

H2 exige además que `[g+4]` apunte en ejecución a un registro distinto del que
documentan S-22 y §5.2: `0x43DE0C–0x43DE2F` lee `[g+4]+0x48/49/4A` (36,6,8) y
`0x43DE45–0x43DE69` restaura desde `[g+4]+0x40/41/42` (90,20,20). Con esos
valores, `R_final ≤ max(base_R, atm_R) < 161` aunque `base_R` fuese 31 e
`intensidad = 0x1000`. Por tanto, con la evidencia actual la vía principal es
**H1**: el color base efectivo de los 255 polígonos no es el `payload` del
fichero. La traza dinámica (§5.1) decidiría entre H1 y una H2 que exigiría un
registro no documentado.

---

## 7. Qué hace el port y por qué no se cambia

`port/src/scene/actor_scene.c` (líneas 428–477) pinta **todos** los polígonos
no texturizados con un único color plano por polígono:

- toma `poly.uv_ptr` (el `payload`) como color;
- lo divide por 2 para compensar la tabla `min(2c,255)` de `geometry.c`;
- no aplica normales por vértice, ni luz Q12, ni niebla.

Consecuencias:

- el grupo `0x301F9000` (piel verde) y `0x309B6800` (vientre naranja) salen
  colores planos plausibles por coincidencia del payload;
- el grupo `0x301FBAE1` sale cian plano (30,186,224) en manos y pies, donde el
  original tiene superficies naranjas iluminadas;
- el sombreado suave del original (vientre claro, patas oscuras) no existe en
  el port.

Implementar la ruta correcta (tres colores por vértice con `FUN_0046ACD0`)
exigiría:

1. la tabla de 244 normales `0x558800`, que está en `.data` del ejecutable
   original (no en los assets);
2. las matrices `L0..L2` y `M`, que dependen de la cámara/objeto del fotograma;
3. el `fade` por polígono, que no se puede medir sin traza.

Ninguno de los tres está disponible con la evidencia actual. Sustituir el tinte
medido de S-19 por valores inventados violaría el límite de la sesión. Por eso
**no se toca `actor_scene.c` ni `geometry.c`**.

Observación adicional del baseline: la captura DX11 de este fotograma informa
`emitted: triangles=1123 (fog passes=0)`, es decir, el nivel tampoco está
aplicando la pasada de niebla en este encuadre. Es un dato para una sesión de
niebla, no un cambio de S-24.

---

## 8. Pruebas y evidencia

- Línea base de pruebas: `port/build.ps1 test` → **572 checks, 0 failures** y
  **15 checks, 0 failures** (sin cambios de código; no se distingue una
  validación nueva porque no hay entregable de renderer).
- Captura DX11 de referencia de esta sesión:
  `%TEMP%\s24\s24_baseline.ppm` (960×540) y `%TEMP%\s24\s24_baseline.png`,
  generada con
  `gexloop.exe --level MAP7.DFX --camera-path --camera-path-freeze 429 --menu --textures-final --frames 6 --screenshot … --screenshot-frame 2 --actor-frame 428`.
  Muestra el estado actual: manos y pies cian, vientre naranja, cabeza azul.
- Recorte del original: `%TEMP%\s24\actor_orig.png` (manos y pies naranjas,
  vientre rosado, patas verdes); recorte del port:
  `%TEMP%\s24\actor_port.png`.
- Comparativa lado a lado: `%TEMP%\s24\sbs_orig_port.png`.
- Las capturas son material de trabajo local; **no se publican** (no son
  assets del repo).

---

## 9. Correcciones a informes anteriores

1. **S-19/S-22/S-23:** «el `payload` plano se usa como color final» es cierto
   solo para el comando plano (op 5). Los 506 polígonos no texturizados de
   `tuxgex2_` (byte de flags `0x05`) toman la rama de **tres colores por
   vértice** de `FUN_00425010` (`FUN_0046ACD0`); el `payload` es el color
   **base**, no el color final. La variante `FUN_0042D6D7` solo usa op 5 con
   `flags & 1 == 0`.
2. **S-19:** el máximo `(224,111,47)` no es reproducible en las capturas
   archivadas; el naranja real del actor está en torno a `(161,80,10)`. Debe
   tratarse como aproximación y no como valor de referencia.
3. **S-23:** la hipótesis (a) «mezcla alfa `0x30`» queda descartada por código
   (§6.4); la (b) «remapeo de material» queda descartada **en los emisores**
   (§6.5). El problema se traslada al color base efectivo en ejecución.

---

## 10. Pendientes y siguiente bloqueo

1. **Traza dinámica** (bloqueo principal): sin Hopper/Ghidra/IDA/rizin nativo
   no se puede leer `0x6474C4`, `0x646854`, `0x6468A0`, `0x646BC0` en el
   fotograma 428. Alternativas: instalar un motor que REA reconozca
   (`rea setup` / `GHIDRA_INSTALL_DIR`), o instrumentar el ejecutable en una
   máquina Linux con rizin.
2. **H1/H2:** con la traza, decidir si el `payload` de los 255 polígonos vale
   `0x301FBAE1` en memoria o si el expansor lo reescribe, y si la atmósfera del
   actor es `(36,6,8)` o cálida.
3. **Tabla `0x558800`:** si se autoriza, decidir cómo incorporar las 244
   normales (dato del ejecutable) sin distribuir material propietario.
4. **Implementación:** solo después de (2) y (3), aplicar op 7 + `FUN_0046ACD0`
   en la ruta de actores, con capturas DX11 y comparativa contra el original.
5. **Nieve de nivel:** el `fog passes=0` observado en el baseline merece su
   propia sesión (no se toca aquí).

---

## 11. Ficheros y estado

- Informe: `docs/reports/scene/S24_ACTOR_NODE_MATRIX_AND_RUNTIME_MEASUREMENT.md`.
- Sin cambios en `port/`, `assets/` ni en el ejecutable original.
- Documentos de estado sincronizados: `PROJECT_STATE.md`, `ROADMAP.md`,
  `CHANGELOG.md`, `docs/PROJECT_STATUS.md`,
  `docs/TECHNICAL_DOCUMENTATION_INDEX.md`.
- Commit y SHA de cierre: ver el mensaje final de la sesión (se publica en
  `dev/gex`; `main` no se toca).
