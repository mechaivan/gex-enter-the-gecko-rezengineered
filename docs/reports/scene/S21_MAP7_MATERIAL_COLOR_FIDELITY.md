# S-21 — Fidelidad de material, color e iluminación de MAP7: la «tabla de color/luz» de 256 entradas

**Fecha:** 2026-12-08
**Sesión:** S-21 (solo investigación de la ruta de color del actor; sin cambios de
renderer)
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `d877db9` (cierre de S-20).
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU),
SHA-256 `d0932549…3886`, solo lectura.
**Datos del nivel:** `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (imagen descomprimida
926 400 B = `0xE22C0`) y `MAP7.VFX`.

---

## 1. Objetivo

S-19 dejó un único bloqueo de fidelidad del anfitrión: seis de los siete colores
planos del modelo `tuxgex2_` se leen como `0x00RRGGBB` y dan un color plausible,
pero el grupo `0x301FBAE1` (255 polígonos que cubren manos, pies y antebrazos) sale
**cian** `(31,186,225)` en el port cuando en la referencia original es **naranja**
(máximo medido `(224,111,47)`). S-19 formuló la hipótesis de que el motor resuelve
ese color por una **tabla de color/luz de 256 entradas** que vive en el ejecutable,
viva en la ruta de dibujo de actores `0x471552`, y que no está ni en el modelo ni en
la clase. S-21 tiene que localizarla, o demostrar que no existe y proponer una
alternativa medida.

## 2. Qué se ha hecho (método)

Auditoría estática del ejecutable, sin ejecutarlo y sin tocar `.DFX`/`.VFX`:

1. Volcado literal de la tabla enlazada en `0x555158` y comprobación de su
   contenido (S-9 la describió; se verifica su tipo real).
2. Desensamblado de la ruta de actores `FUN_00471552` (2 317 B) y de su
   llamador `FUN_00471E5F`, y de las funciones que consumen el color
   (`0x4698B0`, `0x469B02`, `0x470F96`, `0x472E7A`).
3. Volcado de la estructura de modelo de `tuxgex2_` (descriptor de `0x30` B en la
   imagen) y de sus campos no documentados.
4. Volcado de los seven colores planos con sus índices de vértice y el valor
   `shade` (int16 en `vértice + 6`) de cada vértice referenciado, mediante un
   sondeo C compilado contra la propia librería del port
   (`gex_dfx_load` → imagen descomprimida).

Todo el trabajo usa herramientas del sistema y del proyecto; no se añade ninguna
dependencia.

## 3. La tabla de `0x555158` es un LUT de brillo, no una paleta

Volcado del binario en la dirección virtual `0x555158` (fichero offset
`0x153958`, sección `.data`):

| i | valor (dword) | float | min(2i,255) |
|---:|---|---:|---:|
| 0 | `0x00000000` | 0,0 | 0 |
| 1 | `0x40000000` | 2,0 | 2 |
| 2 | `0x40800000` | 4,0 | 4 |
| 8 | `0x41800000` | 16,0 | 16 |
| 64 | `0x43000000` | 128,0 | 128 |
| 100 | `0x43480000` | 200,0 | 200 |
| 127 | `0x437E0000` | 254,0 | 254 |
| 128 | `0x437F0000` | 255,0 | 255 |
| 255 | `0x437F0000` | 255,0 | 255 |

Es decir, `tabla[i]` **es un `float` con valor `min(2*i,255)`**, exactamente como
`port/src/geometry/geometry.c` implementa en `color_byte_to_vertex()`. Es una
**rampa de brillo** (x2 con saturación), no una tabla de colores ni de luz: no
contiene ninguna información de tono. Confirma, por tanto, que:

- el uso de `min(2*c,255)` en `geometry.c` es fiel al original;
- la división entre 2 en `actor_scene.c` (que compensa esa duplicación para los
  actores) es coherente con el valor crudo del payload.

La tabla no distingue grupos ni materiales: aplicada a `0x301FBAE1` en orden RGB
da `(62,255,255)` (cian saturado) y en orden BGR `(255,255,62)` (amarillo
saturado); no produce el naranja medido. **No es la pieza que falta.**

## 4. La ruta `0x471552` no resuelve color: consume triángulos ya expandidos

`FUN_00471552` no lee el registro de polígono de 12 B del `.DFX` ni su `uv_ptr`.
Trabaja sobre un **registro de triángulo expandido** que le pasa el llamador
(`FUN_00471E5F`). La evidencia en el desensamblado (ruta de panel, `0x4718CF`,
transcrita de `objdump`):

```
471954:  mov 0xc(%ebp),%eax          ; arg1 = registro expandido
471957:  mov (%eax),%cx              ; +0x00  vértice 0.x (int16)
47195a:  mov %cx,0x646be0            ;   -> buffer temporal de vértice
...
4719a8:  mov 0xc(%eax),%cx           ; +0x0C  vértice 2.x
...
471ad1:  mov 0xc(%ebp),%eax
471ad4:  mov 0x14(%eax),%ecx         ; +0x14  dword 0  (color vértice 0)
471ad7:  mov %ecx,0x646bb4
471ae0:  mov 0x18(%edx),%eax         ; +0x18  dword 1  (color vértice 1)
471ae3:  mov %eax,0x646bb8
471aeb:  mov 0x1c(%ecx),%edx         ; +0x1C  dword 2  (color vértice 2)
471aee:  mov %edx,0x646bbc
471b1d:  call 0x469b02               ; proyecta/entrega el triángulo
```

El registro tiene, por tanto, la forma:

```
[3 x (int16 x, int16 y, int16 z)]  (18 B)  +  pad (2 B)
[u32 color0][u32 color1][u32 color2]       (12 B, +0x14/+0x18/+0x1C)
...
```

y la variante texturizada (`FUN_00470F96`, invocada desde `0x471552` cuando
`clase->+0x10 != 0`) trabaja sobre el mismo tipo de registro. La coordenadas son
**absolutas** (ya transformadas por la pose), no índices al `.DFX`. Las tres
posiciones se proyectan con `0x4698B0`/`0x469B02` (variante de panel) y el color
se toma **por vértice**, no como un único dword plano.

**Conclusión estructural:** el color final se resuelve **antes** de `0x471552`, en
la función que construye el buffer de triángulos expandidos. En `FUN_00471E5F`
ese buffer se toma de `instancia + 8 → +0xE0`:

```
471e8c:  mov 0x8(%edx),%eax
471e8f:  mov 0xe0(%eax),%ecx
471e95:  mov %ecx,-0x8(%ebp)         ; puntero al registro de triángulo
```

El constructor de `instancia+8 → +0xE0` (transformación de pose + resolución de
material/luz) **no se ha localizado** dentro del presupuesto de S-21; es el punto
donde vive la regla que S-19 llamaba «tabla color/luz». `0x471552` es consumidor,
no resolutor.

## 5. El descriptor de modelo de `tuxgex2_` no contiene paleta

Descriptor de modelo (0x30 B) volcado de la imagen descomprimida en
`0xCD0CC`:

```
4E 01 00 00  40 D5 0C 00  00 00 00 00  00 00 00 00
67 02 00 00  E8 E4 0C 00  28 00 00 00  FC D0 0C 00
5C 04 0D 00  2A 01 00 00  86 5B 01 00  00 00 00 00
```

| offset | campo | valor |
|---|---|---|
| +0x00 | vértices | `0x14E` = 334 |
| +0x04 | tabla de vértices | `0xCD540` |
| +0x08 | desconocido | **0** |
| +0x0C | desconocido | **0** |
| +0x10 | polígonos | `0x267` = 615 |
| +0x14 | tabla de polígonos | `0xCE4E8` |
| +0x18 | subpartes | `0x28` = 40 |
| +0x1C | tabla de subpartes | `0xCD0FC` |
| +0x20 | «normales» | `0xD045C` |
| +0x24 | radio | `0x12A` = 298 |
| +0x28 | desconocido | `0x15B86` |
| +0x2C | desconocido | **0** |

Comprobaciones:

- `+0x08`, `+0x0C` y `+0x2C` son **cero**: no hay tabla de color/paleta en el
  descriptor.
- La tabla `+0x20` (que el port llama «normales») **no son normales por vértice**:
  sus primeras entradas crecen linealmente en z (`(1,0,508)`, `(1,0,556)`,
  `(1,0,604)`…). No es una tabla de color ni una rampa utilizable como color.
- `+0x28 = 0x15B86` es un offset de imagen válido, pero su contenido son **más
  registros de geometría** (pares de índices de vértice y datos de polígono), no
  una paleta de 256 colores.

Por tanto, el modelo del actor **no lleva** la tabla de 256 colores que postulaba
S-19.

## 6. El `shade` por vértice: dato real que el port ignora

Cada vértice mide 12 B: `{ int16 x, y, z, shade, 0, 0 }`. El campo `shade`
(vértice + 6) es un valor de iluminación por vértice, **distinto dentro de un mismo
polígono**. Muestra por grupo (índices y `shade` de los tres vértices del primer
polígono de cada grupo):

| payload (uv_ptr) | n | índices | shade de los 3 vértices |
|---|---:|---|---|
| `0x309B6800` | 54 | 121,127,131 | 0, 132, 0 |
| `0x301F9000` | 146 | 332,333,331 | 240, 53, 145 |
| `0x301FBAE1` | 255 | 328,333,332 | 227, 53, 240 |
| `0x3088004F` | 14 | 121,119,117 | 0, 140, 143 |
| `0x305F5FBB` | 8 | 132,133,141 | 65, 7, 68 |
| `0x303636BE` | 9 | 205,206,208 | 188, 178, 42 |
| `0x300000AC` | 20 | 155,157,158 | 64, 184, 114 |

El histograma de `shade` sobre los 334 vértices está repartido de 0 a 241, con
pico en 178–190. Es **sombreado real, por vértice**, que el port no aplica: el port
dibuja cada polígono plano con un solo color (`flat_color[3]` = el mismo payload en
los tres vértices, S-19 §7). Esto explica la diferencia de **iluminación** entre
original y port, aunque no, por sí solo, un cambio de tono (multiplicar un cian no
lo vuelve naranja).

## 7. Veredicto sobre la hipótesis de S-19

La hipótesis «hay una tabla de color/luz de 256 entradas en la ruta `0x471552`» es
**incorrecta** con la evidencia actual:

1. La única tabla de 256 entradas de esa familia, `0x555158`, es un **LUT de brillo
   float** (`min(2i,255)`), sin información de tono, y ya está reproducida.
2. `0x471552` **no resuelve color**: consume triángulos ya expandidos con **tres
   colores por vértice**. La resolución de material/luz ocurre en el constructor de
   `instancia+8 → +0xE0`, que es el objetivo real de una sesión siguiente.
3. El modelo del actor **no lleva paleta** (descriptor sin tabla; `+0x20` y `+0x28`
   descartados por contenido).

Lo que S-19 midió como «un único factor no explica pies y camisa» es coherente con
una resolución **por vértice** (cada vértice con su `shade` y su normal/material),
no con un color plano por polígono.

## 8. Por qué ninguna permutación global arregla el grupo `0x301FBAE1`

Se re-verifica sobre los siete payloads el orden de bytes (S-19 §3.2, §9.1):

| payload | `0x00RRGGBB` | descripción original | ¿coincide RGB? |
|---|---|---|---|
| `0x301F9000` | (31,144,0) | piel verde | verde (sí) |
| `0x309B6800` | (155,104,0) | hocico/mano naranja | naranja (sí) |
| `0x3088004F` | (136,0,79) | detalle rosa | rosa (sí) |
| `0x303636BE` | (54,54,190) | azul (gafas) | azul (sí) |
| `0x305F5FBB` | (95,95,187) | azul claro | azul (sí) |
| `0x300000AC` | (0,0,172) | azul oscuro (zapato) | azul (sí) |
| `0x301FBAE1` | (31,186,225) | manos/pies **naranja** | **cian (no)** |

Leído como `0x00BBGGRR`, `0x309B6800` pasaría a azul `(0,104,155)` —rompe el
hocico— y `0x301FBAE1` da `(225,186,31)` dorado, cuyo rojo coincide con el máximo
medido `(224,111,47)`. Como los siete grupos comparten exactamente
`flags = 0x05FF` (S-19 §3.2) y el byte alto `0x30` no es alfa ni puntero, **no hay
un discriminador por grupo** y **ninguna permutación de bytes** produce el naranja
a la vez para `0x309B6800` y `0x301FBAE1`. La conclusión es que el port no debería
leer un color plano del `uv_ptr` para ese grupo: el original lo obtiene por la vía
por vértice (color de material resuelto aguas arriba), que S-21 no ha localizado.

## 9. Alternativa medida propuesta (aproximación; **no implementada**)

Como la causa exacta no se ha demostrado, **no se ha tocado el renderer** (ni
`.DFX`, ni cámara, ni BSP, ni cielo, ni panel, ni menú). Conforme al criterio de la
sesión («si no aparece la tabla, documentar y proponer una alternativa **medida**,
marcada como aproximación»), se propone para una sesión futura, y **solo si el
constructor `instancia+8 → +0xE0` sigue sin localizarse**:

1. Medir la **media de región** (no un píxel ni un máximo) de los siete grupos en
   la referencia original 1024×768 en el fotograma 428, con la misma cámara ya
   congelada de S-19.
2. Guardar esa paleta (7 entradas clave = payload crudo → RGB medido) como una
   **tabla de aproximación explícita**, aplicada únicamente a los polígonos planos
   del anfitrión y documentada como tal. No es una regla demostrada: es una paleta
   medida para acercar el resultado mientras se localiza la resolución real.
3. Mantener intacto el resto del camino (LUT `min(2c,255)` incluido) y verificar
   con captura DX11 que no se rompe el orden ni la geometría ya validados.

Dato medido ya disponible de S-19 para el grupo problemático: máximo de región
`(224,111,47)` (naranja). Una media de región está pendiente de capturar en la
sesión que implemente la tabla; **no se implementa a ojo en S-21**.

**No se propone** un factor multiplicativo único: S-19 midió que las razones de
rojo son incompatibles (`1,44` en los pies frente a `0,78` en la camisa), señal de
resolución por vértice y no de un factor global.

## 10. Pruebas

No hay cambios de código en S-21, así que no hay regresión de comportamiento que
medir. La batería `port/build.ps1 test` (compilada con el toolchain del sistema)
se ejecutó como línea base: **24 binarios de prueba, 0 fallos, código de salida
0** (incluye `test_d3d11_pipeline` 504 comprobaciones, `test_d3d11_renderer` 572
y el resumen final de 15, todos con 0 fallos). Los recuentos de S-19
(`test_actor_scene` 768, `test_actor` 103) se mantienen porque ni el emisor ni el
lector de actor se han modificado.

## 11. Límites y próximos pasos

- **Localizar el constructor `instancia+8 → +0xE0`** (transformación de pose +
  resolución de material/luz = la «tabla color/luz» real). Es el bloqueo de la
  fidelidad de tono del anfitrión y de la llama/cesto (§9.1, §9.3 de S-19).
- Aplicar el **`shade` por vértice** a los polígonos planos de actor (el port los
  dibuja planos) forma parte de esa misma resolución; hoy se desconoce la fórmula
  exacta (¿`color·shade/255`? ¿antes o después del LUT x2? ¿con ambiente?).
- Fuera de alcance de S-21 (heredado de S-19): pose propia de `tuxgex2_` (la
  aplicada es la de la escultura), *depth buffer* / oclusión, guirnalda de luces.

## 12. Reproducción (comandos usados)

```powershell
# Tabla 0x555158 (float min(2i,255)): volcado del PE con python (WSL)
python3 pe_tab.py            # seccion .data, VA 0x555158 -> offset 0x153958

# Ruta de actores y llamador (Windows)
wsl -e bash -c "objdump -d --start-address=0x00471552 --stop-address=0x00471E60 \
  /mnt/c/GEX_REZ/E2_A_ORIGINAL/GEX3D.EXE"
wsl -e bash -c "objdump -d --start-address=0x00471E5F --stop-address=0x00472000 \
  /mnt/c/GEX_REZ/E2_A_ORIGINAL/GEX3D.EXE"

# Descriptor de modelo, grupos planos y shade por vértice (port library)
clang -std=c11 -O1 -I port/include s21_probe.c \
  port/src/asset/actor.c port/src/asset/dfx.c -o s21_probe.exe
./s21_probe.exe
```

Los ficheros de sondeo son temporales (`%TEMP%\s21\`) y no se suben: no contienen
assets propietarios, solo resultados numéricos derivados de `MAP7.DFX`.

## 13. Rectificación posterior basada en S-22 (2026-12-09)

Esta sección conserva intacta la investigación histórica de S-21 y corrige explícitamente las interpretaciones que S-22 ha demostrado incorrectas. El informe posterior es [`S22_VERTEX_COLOR_LIGHTING.md`](S22_VERTEX_COLOR_LIGHTING.md).

1. **El campo `shade` no es una intensidad ni un valor de brillo.** El byte `+6` de cada vértice de 12 B es un índice (0..243) de la tabla estática `0x558800`, que contiene 244 normales unitarias Q12. `tuxgex2_` utiliza 166 índices distintos, con máximo 241. Por tanto, las descripciones de §6 y §7 que lo llaman «valor de iluminación» o «sombreado real» deben leerse como una interpretación histórica superada.
2. **No existe la operación `color × shade / 255`.** S-22 desensambla `FUN_0046AA14` y `FUN_0046ACD0` y demuestra una iluminación por vértice Q12: producto de tres luces con la normal, matriz de color y ambiente, multiplicación por el color base y mezcla posterior hacia la atmósfera mediante el factor de niebla.
3. **La fórmula de iluminación no resuelve por sí sola el color cian/naranja.** El constructor de `obj[+8][+0xE0]` (tabla de polígonos expandidos que transporta los tres colores finales) sigue sin localizarse. También siguen pendientes la resolución `payload → color base`, el orden de canales y la medición de luz/atmósfera del fotograma 428.
4. La alternativa de una paleta de siete colores descrita en §9 **queda retirada como siguiente solución prevista**. No debe implementarse por defecto ni sustituir la reconstrucción del mecanismo original. Solo podría reconsiderarse como aproximación explícita tras una decisión técnica posterior y con mediciones independientes, nunca como resultado de S-21/S-22.

En consecuencia, el hallazgo de S-21 sobre la tabla `0x555158` como LUT `min(2i,255)` se mantiene; la interpretación de `shade` y la propuesta de `color·shade/255` quedan supersedidas por S-22. No hubo cambios de renderer en ninguna de las dos sesiones.
