# S-23 — Constructor de la lista expandida de polígonos del actor (comandos, luz y payload)

**Fecha:** 2026-12-10
**Sesión:** S-23 (localización y demostración del constructor de la lista de
polígonos expandidos del actor y de la resolución `payload → color base`).
**Punto de partida:** `dev/gex` = `origin/dev/gex` =
`5cebbb815ec8b396f9b42744d3bfbe93466bf8d7` (cierre de S-22).
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU), solo
lectura, base `0x400000`.
**Datos del nivel:** `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` y `MAP7.VFX`.

---

## 1. Objetivo y criterio de cierre

S-22 demostró la fórmula de color por vértice (`0x46AA14`/`0x46ACD0`) pero dejó
abiertos dos puntos: **quién construye la lista expandida** que consume el emisor
y **de dónde sale el color base** (`payload`) de cada polígono. S-23 debía:

1. localizar el constructor de esa lista y demostrar quién la reserva, quién
   transforma los vértices y dónde se escriben los tres colores finales;
2. resolver `payload → color base` y el orden real de canales;
3. reconstruir el fotograma 428 con parámetros reales y comprobar la fórmula,
   en especial el grupo `0x301FBAE1`.

Criterio explícito: **solo se toca DX11 si la cadena queda completa**; si algún
eslabón no se puede medir, se documenta el bloqueo exacto y no se inventan
valores. S-23 cierra el primer y segundo punto y deja el tercero acotado a una
medición de ejecución (§8).

## 2. Método

Auditoría estática, sin ejecutar el original y sin escribir en `.DFX`/`.VFX`:

1. Se siguió el despacho de dibujo por objeto desde `FUN_0043DC3A` (instalador
   de métodos) hasta los emisores `0x4258BD` y `0x425010`.
2. Se desensambló completa `FUN_00471552` (2 317 B, `0x471552–0x471E5E`), que
   resultó ser el **recorrido por subparte y polígono**, no un consumidor de
   triángulos ya expandidos.
3. Se volvió a desensamblar `FUN_00471E5F` (1 258 B, `0x471E5F–0x472349`) para
   fijar de dónde salen la matriz de luz, el pivote, la matriz `[obj+8]+0xE0` y
   los cuatro argumentos de los emisores.
4. Se verificaron los argumentos reales de `FUN_004258BD` con la pila del
   llamador (`0x471DE9–0x471E4D`) y el epílogo (`0x42624F`, devuelve el cursor).
5. Se comprobó el orden de canales siguiendo el dword de color desde el payload
   hasta el comando (`mov 0x6474c4,%eax; mov %eax,0x8(cmd)`), sin ninguna
   permutación intermedia.
6. Se ejecutó la línea base del port (`port/build.ps1 test`).

## 3. Dónde se construye la lista: tres funciones y una tabla de profundidad

**`FUN_0043DC3A`** (`0x43DC3A`, 1 408 B) es el **despachador de dibujo del
objeto**. En su prólogo:

```
obj->0x14 * 0x6000 + 0x64FF00   -> tabla de orden por profundidad del objeto
```

Esa tabla mide exactamente `0x6000` B = `0xC00` entradas de 8 B, una por código de
profundidad; no es el almacén de comandos. A continuación instala los métodos:

| Offset del objeto | Función | Papel |
|---|---|---|
| `+0x4C98` | `0x4258BD` | emisor de polígonos (variante principal) |
| `+0x4C9C` | `0x425010` | emisor de polígonos (variante gemela) |
| `+0x4CA0` | `0x4269C2` | tercer emisor / ruta especial |
| `+0x4CA4` | `0x40172B` | rutina auxiliar de escena |

Esto explica por qué ambos emisores tienen **0 llamadores directos** en el mapa
de funciones: se invocan por puntero. Después fija el color de niebla por canal
desde el registro `[obj+4]+0x48/0x49/0x4A` a `0x6468A0/0x647574/0x647560`, llama
a `FUN_00471E5F(obj, tabla)` y restaura los canales desde `+0x40/+0x41/+0x42`.

**`FUN_00471E5F`** (`0x471E5F`, 1 258 B) es el **dibujo por objeto**. En su
prólogo (verificado):

```
-0x14 = obj+0x18         descriptor de modelo
-0x18 = obj+0x20
-0x4  = obj+0x24         descriptor de comandos
-0xc  = [modelo+0x04]    descriptor de geometría
-0x8  = [obj+0x8]+0xE0   matriz 3×3 (9 int16) que consume FUN_00470F96
-0x10 = obj+0x8          nodo de escena
```

Carga los 9 `int16` de `nodo+0x88..+0x98` en `0x646BE0..0x646BF0` (matriz de
luz), el pivote de `[modelo+4]+0x48/4A/4C` en `0x646820..0x646824`, llama a
`FUN_0046999C` y hace el test de caja con `nodo+0xC8/CC/D0`. Después llama a
`FUN_00471552` con seis argumentos y recorre la lista de nodos (`obj = [obj+8]`
al final).

**`FUN_00471552`** (`0x471552`, 2 317 B) es el **recorrido por subparte**. Toma el
descriptor de geometría `[modelo+4]`, elige el registro `[modelo+0xC][obj+0xC2]`
(índice `int16` en `obj+0xC2`), recorre las subpartes (`[modelo+0x1C]`, registro
de 24 B con `+4` primer polígono y `+6` último) y, por cada polígono de 12 B de la
tabla `+0x14` del registro, llama al emisor **por el puntero del objeto**:

```
call *0x4c98(obj)   ; 0x471E0A  (y 0x471E47 en la segunda rama)
```

con cuatro argumentos: registro de subparte, descriptor de comandos `obj+0x24`,
registro `[modelo+0xC][obj+0xC2]` y tabla de buckets.

## 4. Estructura de la lista expandida

La "tabla de polígonos expandida" **no es una tabla de 24 B en memoria del
modelo**: es una **lista de comandos** que el emisor escribe en el buffer descrito
por `obj+0x24` (`{cuenta, cursor, fin}`, comandos desde `+0x0C`) y encadena por
profundidad en la tabla de `0x6000` B (`0x64FF00 + obj->0x14 * 0x6000`, `0xC00`
entradas de 8 B).

La ruta BSP ya documentada en U-1g/S2 usa un pool de comandos
`[0x64FEE0 + 4*slot]` con doble buffer, inicializado por `0x465530(pool, 0xC00)`.
El emisor del actor usa el mismo contrato `{cuenta, cursor, fin}` leído de
`obj+0x24`, pero **que ese campo apunte a la misma entrada del pool no está
demostrado en S-23**: solo se comprueba que el descriptor tiene ese formato y que
el emisor escribe los comandos a partir de `+0x0C`, como en la ruta BSP.

### 4.1 Descriptor de comandos (argumento 1 = `obj+0x24`)

```
+0  u32  cuenta de comandos emitidos
+4  u32  cursor (siguiente byte libre; el emisor lo devuelve en eax)
+8  u32  fin del buffer
```

El nodo `obj+8` aporta la matriz `+0x00..+0x10` y la traslación
`+0x14/+0x18/+0x1C` (a `0x646BB4/B8/BC`); el pivote `+0x48/+0x4A/+0x4C` que
`FUN_00471E5F` carga en `0x646820..0x646824` está en `[modelo+4]`, no en este
descriptor. El emisor escribe los comandos a partir de `+0x0C`, igual que el pool
del BSP.

Antes de emitir, el emisor comprueba `cursor > fin - 0x34` y aborta el polígono
si no cabe (`0x425912–0x425928`). El llamador guarda el valor devuelto en
`[descriptor+4]` (`0x471E16`).

### 4.2 Tabla de buckets (argumento 3 = tabla de `0x64FF00`)

`0xC00` entradas de 8 B. Cada entrada es la **cabeza de una lista enlazada** de
comandos con el mismo código de profundidad:

```
+0  (reservado)
+4  puntero al último comando de ese código
```

La tabla se ubica por objeto en `0x64FF00 + obj->0x14 * 0x6000`; el índice es
el código de profundidad, de `0` a `0xBFF`.

El emisor lee la cabeza y la escribe en `comando+4` (prepend) y luego actualiza
la cabeza (`0x425CA2–0x425CC5`). El código de profundidad se calcula así:

```
si flags & 0x04:  d = (0x647430 + 0x64742C + 0x6474A0) / 12
si no:            d = max(0x647430, 0x64742C, 0x6474A0) >> 2
si flags & 0x02:  d += 2 * (int8) uv_registro[+0x0B]
si 0x57B5E8 != 0: d = 0
se rechaza el polígono si d < 0 o d >= 0xC00
```

`0x647430`, `0x64742C` y `0x6474A0` los escribe `FUN_0046A1D0` a partir de los
tres vértices ya transformados; `0x57B5E8` es un flag de depuración.

### 4.3 Comandos

Cabecera de 12 B seguida del bloque de vértices; el avance del cursor depende de
la rama (`0x18`, `0x20`, `0x24` o `0x2C`). Cabecera:

```
+0  u32  cabecera de tipo/tamaño (varía por rama: 5, 7, 8, 0x18, 0x20, 0x24, 0x2C)
+4  u32  siguiente de la lista de buckets
+8  u32  color0  (byte +0xB = alpha: 0x20, 0x24, 0x30 o 0x34)
```

El decodificador exacto de estos comandos pertenece al sumidero de la lista y no
es objeto de S-23; aquí se documenta solo lo que el emisor escribe y el tamaño
que avanza el cursor.

En la rama texturizada (verificada byte a byte, `0x425BC3–0x425CDB`):

| Offset | Contenido |
|---|---|
| `+0x0C` | UV/color del vértice 0 |
| `+0x10` | posición del vértice 0 |
| `+0x14` | UV/color del vértice 1 |
| `+0x18` | posición del vértice 1 |
| `+0x1C` | UV/color del vértice 2 |
| `+0x20` | posición del vértice 2 |

En la rama de tres colores sin textura, los tres colores van a
`+0x08/+0x10/+0x18` (`0x425E10–0x425E34`); la variante texturada de tres colores
(`0x425FFD–0x42624F`) intercala color y UV en `+0x08/+0x14/+0x20`, como ya
describió S-22 §5 y no se ha re-verificado byte a byte en S-23.
El color y la posición proceden de `0x6474C4` y de los vértices transformados
`0x646820..0x646824` / `0x6474F0/F4/F8`.

## 5. Quién hace cada cosa

| Paso | Función / dirección | Evidencia |
|---|---|---|
| Reserva la tabla de buckets | `FUN_0043DC3A` `0x43DC40–0x43DC52` | `obj->0x14*0x6000 + 0x64FF00` |
| Descriptor de comandos | `obj+0x24` `{cuenta, cursor, fin}` | leído por el emisor en `0x4258C3` |
| Pool del BSP (referencia) | `0x465530(pool, 0xC00)` | U-1g/S2; la identidad con `obj+0x24` no se demuestra aquí |
| Instala el emisor | `FUN_0043DC3A` `0x43DC7E` | `+0x4C98 = 0x4258BD`, `+0x4C9C = 0x425010` |
| Elige niebla del objeto | `FUN_0043DC3A` `0x43DE0C–0x43DE2F` | `[obj+4]+0x48/49/4A` → `0x6468A0/0x647574/0x647560` |
| Carga la matriz de luz | `FUN_00471E5F` `0x471EFB–0x471F8B` | `nodo+0x88..+0x98` → `0x646BE0..F0` |
| Carga el pivote | `FUN_00471E5F` `0x471F91–0x471FB4` | `[modelo+4]+0x48/4A/4C` → `0x646820..24` |
| Transforma el pivote | `FUN_0046999C` | `0x646820 × 0x646BE0..F0` → `0x6474B0/B4/B8` |
| Recorre subpartes y polígonos | `FUN_00471552` | `[modelo+0x1C]` (24 B), `geometría+0x14` (12 B) |
| Transforma los 3 vértices | `FUN_0046A1D0` (llamado desde el emisor) | `0x646820..24`, `0x646BB4/B8/BC`, flags en `0x647578` |
| Calcula profundidad | `FUN_0046A1D0` `0x46A1DD–0x46A306` | `0x647430`, `0x64742C`, `0x6474A0` |
| Evalúa la luz (1 normal) | `FUN_0046AA14` | `0x646860..70`, `0x646880..90`, ambiente, niebla |
| Evalúa la luz (3 normales) | `FUN_0046ACD0` | escribe `0x6474C0/C4/C8` |
| Escribe los comandos | `FUN_004258BD` / `FUN_00425010` | buffer de comandos + buckets |

Los vértices absolutos salen de la matriz `0x646BE0..0x646BF0` (Q12) y la
traslación `0x646BB4/B8/BC`, ambas cargadas en `FUN_00471E5F` desde el nodo y el
registro `obj+0x24`; no hay ninguna transformación posterior en el emisor.

## 6. `payload → color base`

El emisor tiene dos orígenes de color base, y **solo dos**:

1. **Polígono no texturizado** (`flags & 0x02 == 0`): el dword `payload` del
   registro de 12 B se copia **tal cual** a `0x6474C4` (`FUN_004258BD`,
   `0x425D56–0x425D5C`):

   ```
   0x425D56: mov -0x10(%ebp),%edx   ; polígono actual
   0x425D59: mov 0x8(%edx),%eax     ; payload
   0x425D5C: mov %eax,0x6474c4
   ```

   No hay tabla de materiales, índice ni remapeo intermedio.

2. **Polígono texturizado** (`flags & 0x02`): el color base es el dword del
   **registro UV**, `+0xC`, constante `0x34808080` (gris `0x808080`, alpha
   `0x34`), que el emisor copia a `0x6474C4` (`FUN_00425010`,
   `0x42528A–0x425290`):

   ```
   0x42528A: mov -0x30(%ebp),%edx   ; registro UV del polígono
   0x42528D: mov 0xc(%edx),%eax     ; +0xC = color base
   0x425290: mov %eax,0x6474c4
   ```

   El color de la textura modula encima.

Con `flags & 0x08` el mismo `payload` se replica en los tres vértices; sin ese
bit, la rama de tres colores toma una normal por vértice (`vértice+6`) y llama a
`FUN_0046ACD0`, que escribe `0x6474C0/C1/C2`, `0x6474C4/C5/C6` y
`0x6474C8/C9/CA`.

### 6.1 Orden de canales: demostrado

El emisor **no reordena** el color. Copia el dword completo:

```
0x4252A9: mov 0x6474c4,%eax
0x4252AE: mov %eax,0x8(%edx)     ; comando +8
```

y `FUN_0046AA14` multiplica **solo** los bytes `c4`, `c5`, `c6` (deja intacto
`c7`). Glide define `grColor_t` como `0xAARRGGBB`, que en memoria little-endian
son los bytes `B, G, R, A`. Por tanto:

- **el payload es `0xAARRGGBB`** (byte 0 = azul, byte 1 = verde, byte 2 = rojo,
  byte 3 = alpha);
- la lectura del port `0x00RRGGBB` **es correcta** y no hay que permutar nada;
- el byte alto (`0x30` en los siete grupos planos, `0x34` en el registro UV) es
  el campo alpha del dword: `0x30 = 48/255 ≈ 19 %`, `0x34 = 52/255 ≈ 20 %`. El
  motor lo conserva en el comando; que el resultado se vea opaco depende de que
  la mezcla alfa esté desactivada para esos comandos, no de que el byte se
  descarte.

Esto cierra la pregunta de S-22 §6: **no hay ambigüedad de canales**. Queda
descartado que el grupo `0x301FBAE1` se explique por un orden distinto.

### 6.2 Por qué el grupo `0x301FBAE1` sigue sin explicarse

Con el orden ya demostrado, `0x301FBAE1` es `A=0x30, R=0x1F, G=0xBA, B=0xE1`
= `(31,186,225)`, cian. La fórmula demostrada es multiplicativa por canal
(`c ≤ base`) y la niebla solo interpola hacia el color de niebla. Para llegar al
naranja medido `(224,111,47)` haría falta **subir el rojo de 31 a 224**, lo que
la fórmula no permite con ese color base. El mismo término de niebla cálida que
subiera el rojo de ese grupo subiría también el del grupo verde `0x301F9000`,
que en el original sigue verde. Por tanto el defecto **no está en la fórmula, ni
en el orden de canales, ni en la luz**: está en *qué color base* usa el original
para esos 255 polígonos. Quedan dos hipótesis, ambas medibles en ejecución:

- **(a)** el byte alpha `0x30` sí activa mezcla alfa (~19 %) y lo medido por
  S-19 es un compuesto sobre un fondo cálido;
- **(b)** esos polígonos resuelven el color base por una ruta distinta
  (material/remapa del cargador) que no es el `payload` crudo.

S-23 no puede decidir entre (a) y (b) sin traza dinámica (§8), y no se implementa
ninguna de las dos «a ojo».

## 7. Fotograma 428: qué se puede reconstruir y qué no

La cadena completa, con los parámetros tal como los usa el motor, es:

```
n_k   = normal[ vértice+6 ]                  (tabla 0x558800, 8 B, Q12)
d_k   = max(0, (L_k · n_k) >> 12)             L_k = 0x646860/64/68 (filas)
i_c   = min(0x1000, amb_c + (Σ_k M[c][k] · d_k) >> 12)
        amb_c = 0x646BC0 / 0x647568 / 0x64755C
        M     = 0x646880/84/88 (filas de color)
base  = payload  (plano)  |  uv_registro[+0xC]  (texturado)
c_c   = (base_c * i_c) >> 12
c_c  += ((fog_c - c_c) * fade) >> 12
        fog_c = 0x6468A0 / 0x647574 / 0x647560
        fade  = 0x646854 = [0x647570 + 0x647564 / profundidad], acotado [0,0x1000]
```

Lo que la estática **sí** fija: la estructura de la fórmula, el origen de cada
término, el color base de cada ruta y el orden de canales. Lo que **no** fija:
los valores concretos de `L`, `M`, `amb`, `fog` y `fade` para el objeto del
fotograma 428, porque se calculan en ejecución a partir del registro de luz del
nivel y de la profundidad de cámara. `fade` depende de la distancia de cada
vértice (no es una constante por subparte) y `amb`/`fog` cambian por objeto
(`FUN_0043DC3A` los reescribe antes de cada dibujo). Sin esos números, cualquier
"reconstrucción" sería una constante inventada; por eso el informe no la da.

## 8. Bloqueo exacto

1. **Quién escribe `[obj+8]+0xE0`**: la lectura está confirmada (`0x471E8C`) y
   su uso también: `FUN_00471552` lo pasa como matriz a `FUN_00470F96`
   (`0x4715BD`), que la carga en `0x646BE0..0x646BF0` antes de transformar las
   subpartes. Ningún escritor directo de ese campo del nodo se ha podido
   atribuir. Se revisaron los 20 escritores de `+0xE0` de S-22 §8; los de `FUN_0041497F`
   (`0x414E42`, `0x414FD7`) son **negaciones aritméticas** de un escalar
   (`neg` sobre `+0xE0`, `+0xD0`, `+0xD4`, `+0xDC`), no punteros, así que quedan
   descartados. Los candidatos reales son el constructor de objetos
   `FUN_0047C599`/`FUN_00480E4C` (0 llamadores directos, 5 679 y 13 123 B) y el
   inicializador de nodo; ninguno es alcanzable de forma estática desde el actor.
2. **Traza dinámica**: `rea execute-rizin-command` devuelve `access_denied` y la
   instrumentación del original (gdigrab/tracer/rexglide) sigue limitada. Sin
   ella no se pueden leer `L`, `M`, `amb`, `fog`, `fade` ni el estado de mezcla
   alfa del fotograma 428.
3. **Grupo `0x301FBAE1`**: depende de (1) y (2) para distinguir mezcla alfa de
   remapa de material.

## 9. Decisión de la sesión

**No se modifica el renderer.** La cadena de construcción y el orden de canales
quedan cerrados, pero el color base efectivo del grupo anómalo y los parámetros
del fotograma 428 no se pueden medir. Implementar ahora la iluminación Q12
cambiaría el aspecto de todos los actores sin poder validar el caso que motivó la
sesión, y sustituiría un tinte medido (S-19) por una fórmula con parámetros no
medidos. Se deja todo listo para conectar en cuanto se resuelva §8.

## 10. Cambios, pruebas y comparaciones

- **Código del port:** sin cambios. No se toca `actor_scene.c`, `geometry.c`,
  cámara, trayectoria, BSP, geometría, cielo, panel, televisión, rótulos ni menú.
- **Pruebas (línea base, no validación de un cambio):**
  `port/build.ps1 test` → `exit=0`; suites finales `572 checks, 0 failures` y
  `15 checks, 0 failures`, resto de binarios en 0 fallos. Al no haber cambios de
  código, estas pruebas confirman que el árbol sigue igual que en S-22; no
  validan ninguna corrección nueva.
- **Sin captura nueva:** no hay cambio de renderer que comparar. La referencia
  válida sigue siendo la de S-19/S-22 (`s19_port_final.ppm`).
- **Sondas:** ninguna nueva en el repo; los volcados de esta sesión
  (`actor_route.txt`, `dis_4258bd.txt`, `dis_acd0.txt`) son temporales y quedan
  fuera del repositorio.

## 11. Estado de publicación

- Rama `dev/gex`; commit de documentación de S-23 y sincronización de
  `PROJECT_STATE.md`, `CHANGELOG.md`, `ROADMAP.md`, `docs/PROJECT_STATUS.md` y
  `docs/TECHNICAL_DOCUMENTATION_INDEX.md`.
- Sin cambios de porcentaje: MAP7 sigue en **10/15 = 67 %** y la barra principal
  en **10 % (1/10)**. S-23 es investigación, no hito de producto.
- `README.md`, `README_ES.md` y `PROJECT_STATUS.svg` no cambian: el estado
  público no cambia.

## 12. Siguiente investigación propuesta

1. Atribuir el escritor de `[obj+8]+0xE0` (matriz 3×3) y del descriptor
   `obj+0x24` recorriendo `FUN_0047C599` y
   `FUN_00480E4C` desde su tabla de tipos, filtrando por el patrón
   `{cuenta, cursor, fin}` y por el tamaño `0x6000` de la tabla.
2. Medir en ejecución (o derivar del registro de luz del nivel) `L`, `M`, `amb`,
   `fog`, `fade` y el estado de mezcla alfa del fotograma 428; validar con una
   captura del original antes de tocar el port.
3. Decidir (a) frente a (b) para `0x301FBAE1` comparando el alfa del comando y el
   color base resuelto en el punto de emisión.
4. Solo entonces, aplicar en `actor_scene.c` los tres colores por vértice y la
   niebla por profundidad, sin tocar cámara, BSP, cielo, panel ni geometría.
