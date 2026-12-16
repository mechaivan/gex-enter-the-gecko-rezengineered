# S-29 — Traza completa de la iluminación por vértice del anfitrión `tuxgex2_`

**Sesión:** S-29 (2026-12-14)
**Tipo:** investigación **solo lectura**. No se modifica código, tests, assets,
`.DFX`, `.VFX` ni dependencias. No se implementa iluminación aproximada, no se
inventan `fade`, matrices, normales ni constantes. No se toca cámara, geometría,
escala, pose, BSP, cielo ni orden de dibujo. No se toca D4/D5/D6. No se altera
la corrección D1 de S-28 (`0xFF633942`).
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `ee5da392cefc7f784f9843b1fbf7693f4bd420b7`
(S-28 publicada). `origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Fuentes de referencia (solo lectura):** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE`
(MD5 `692B12825003417CC4A5A9D4DB13EEBE`), `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX`
(MD5 `6417B898D14944FF0B874E085798A914`).

> **Nota de rectificación (S-30/S-31, 2026-12-15/16).** Este informe se conserva
> como registro histórico de S-29, sin borrar su texto original. S-30 capturó en
> ejecución el valor dinámico que faltaba y corrigió dos datos estáticos: el
> ambiente real es **`(80,80,80)`** (no `(1856,1760,0)`) y la atmósfera que ve el
> anfitrión es **`(8,6,36)`** desde `imagen+0x48` (no `(20,20,90)` de
> `imagen+0x40`, que es la de nivel). Valores medidos en el fotograma 428:
> `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`,
> `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, `amb=(80,80,80)`,
> `atm=(8,6,36)`, `fade=0`; la fórmula de §3 se verificó al 100 %
> (506 844/506 844 sombreados). Se confirma que la tabla `min(2c,255)` de
> `0x555158` no se aplica al actor. S-31 implementa D2/D3 en la ruta del
> anfitrión `tuxgex2_`. Informes: `S30_RUNTIME_LIGHTING_CAPTURE.md` y
> `S31_VERTEX_LIGHTING_IMPLEMENTATION.md`.

---

## 0. Veredicto

**Veredicto B: la ruta está demostrada instrucción a instrucción, pero falta un
parámetro dinámico concreto para poder implementarla con fidelidad.**

La cadena completa —normal, tabla de normales, luces del objeto, matriz de
color, ambiente, atmósfera, `fade` y orden de operaciones— está reconstruida y
verificada contra el binario; el generador de niebla del port reproduce la ruta
original. Lo que **no** se puede obtener estáticamente es el valor que el motor
tenía en `0x646860/0x646866/0x64686C` (las tres direcciones de luz ya rotadas) y
en `0x646880..0x646890` (la matriz de color 3×3) en el fotograma 428 para el
nodo del anfitrión. Ese valor depende del byte `nodo+0x4F` y, según se demostró
en esta sesión, también lo puede reescribir un sistema de luces dinámicas por
proximidad (`0x4B87xx`) en tiempo de ejecución.

Cómo obtenerlo: lectura de esos dos bloques de globales en el fotograma 428 con
el ejecutable original en marcha (punto de parada en `0x45FAE0` o lectura de
memoria tras `0x460120`), o bien traza de `0x45FAE0` con el índice `[ebp+8]+0x4F`.
Este entorno no dispone de traza dinámica (ver §10), así que la investigación
se detiene aquí y **no** declara D2/D3 resueltos.

Además se demuestra en §8 un hecho que cambia el planteamiento de D2 y que
**no** es iluminación: el actor del original **no** pasa por la tabla
`min(2c,255)` de `0x555158`, mientras que el port se la aplica a todos los
vértices. Eso convierte el residuo de brillo de las partes planas en un defecto
independiente de la luz y explica por qué "añadir luz" no bastará.

---

## 1. Alcance y método

- Auditoría estática del ejecutable original con el desensamblado completo
  (`%TEMP%\s21\full.txt`, generado con `objdump` en sesiones anteriores) y con
  los scripts de `%TEMP%\s29\` (`pe.py` para VA→offset, `callers.py` para
  flujos `call`/`jmp`, `s24/range.py` para volcar rangos).
- Lectura del `.DFX` con el contrato del port (`port/src/asset/actor.c`,
  `port/include/gex/actor.h`) y volcado de cabecera, tabla de objetos, clases,
  modelo y registros de luz.
- Medición de la captura original `%TEMP%\s28\orig_ref.png` (1024×768,
  fotograma 428, misma cámara que la captura del port).
- Comparación con el estado del port **sin modificarlo**: se leyeron
  `actor_scene.c`, `geometry.c`, `emit.c`, `scene_level.c` y `actor.c`.

Herramientas de REA disponibles en la sesión: `rea` responde a `doctor` con
`environment_healthy: false` y sin Hopper/Ghidra/IDA; `rea execute-rizin-command`
devuelve `ERR_REA_WINDOWS_NATIVE` y `rea debug-with-rizin` exige Linux. No hay
sesión MCP de depuración. Todo lo que sigue es, por tanto, estático; las
magnitudes que solo existen en ejecución se marcan como **no medidas**.

---

## 2. El vértice y la normal en el original

### 2.1 Vértice de 12 bytes

El modelo `tuxgex2_` tiene su clase en `0xCD068` y su descriptor de modelo en
`0xCD0CC`:

| Offset | Campo | Valor medido |
|---|---|---|
| `+0x00` | número de vértices | `334` (`0x14E`) |
| `+0x04` | puntero a la tabla de vértices | `0x0CD540` |
| `+0x10` | número de polígonos | `615` (`0x267`) |
| `+0x14` | puntero a la tabla de polígonos | `0x0CE4E8` |
| `+0x20` | puntero auxiliar (no es tabla de normales) | `0x0D045C` |

Cada vértice ocupa **12 bytes**: `int16 x`, `int16 y`, `int16 z`, y en `+6` el
byte de índice de normal (los bytes `+7..+11` son relleno). Es el mismo contrato
que declara `port/include/gex/actor.h` (`GEX_ACTOR_VERTEX_SIZE 12u`), salvo que
el port **no expone** el byte `+6`: `gex_actor_vertex()` (`actor.c:209-229`)
solo devuelve `xyz[3]`.

Consecuencia: hoy el port no puede iluminar porque el dato de entrada (el
índice de normal) se descarta en el cargador. Exponerlo no rompe ningún
contrato: el byte ya está en la estructura de 12 B y el lector lo salta.

### 2.2 Tabla de normales `0x558800`

- 244 entradas de **8 bytes**: `int16 x, y, z` + `uint16 pad = 0`.
- Verificado: `|n| ∈ [4094,5 ; 4096,0]` para las 244 (no hay entradas degeneradas).
- Sin duplicados; cubre la esfera completa.
- El campo `+0x20` del descriptor (`0x0D045C`) **no** es una tabla de normales:
  leído como `int16` da `1116, 13, 298…`, no vectores unitarios. La tabla válida
  es la global `0x558800`.
- `tuxgex2_` usa **166 índices distintos**, el mayor es 241; **0** fuera de rango.

La normal entra en la iluminación **sin transformar**: el motor lee el byte `+6`
del vértice y lo copia a `0x646820/0x646822/0x646824`, que es lo que consumen
`0x46AA14` y `0x46ACD0`. La función `0x46999C` sí calcula una normal de mundo en
`0x6474B0/B4/B8`, pero la iluminación **no lee ese buffer**; `0x46999C` se usa
solo para elegir la "luz del objeto" por dirección (`0x471E5F`, `0x47203E`).
Por tanto el espacio de la normal es el del objeto y las luces se rotan a ese
espacio antes de guardarse.

---

## 3. Fórmula de iluminación, instrucción a instrucción

### 3.1 `FUN_0046AA14` (`0x46AAD4`–`0x46ACCF`)

```
d_k  = max(0, (L_k · n) >> 12)                 k = 0,1,2
i_c  = min(0x1000, amb_c + ((M[c][0]*d0 + M[c][1]*d1 + M[c][2]*d2) >> 12))
c_c  = (base_c * i_c) >> 12
c_c += ((atm_c - c_c) * fade) >> 12            (mezcla de niebla)
```

con `n = (0x646820, 0x646822, 0x646824)` (Q12, normal cruda del vértice),
`L_k` = las tres direcciones de `0x646860/66/6C`, `M` = la matriz 3×3 de
`0x646880..0x646890`, `amb` = `(0x646BC0, 0x647568, 0x64755C)`, `atm` =
`(0x6468A0, 0x647574, 0x647560)` y `fade = 0x646854`.

Puntos que la lectura confirma y que conviene fijar:

- `d_k` es un producto escalar Q12 con **truncamiento aritmético** (`>> 12`
  sobre entero con signo) y **clamp a 0**: una normal que mira en contra de la
  luz no resta.
- `i_c` se satura a `0x1000` (1,0). **La iluminación solo oscurece**: nunca
  supera el color base.
- El resultado se escribe en **bytes** en `0x6474C4/0x6474C5/0x6474C6`
  (R, G, B). El port no tiene ningún global equivalente.
- La niebla se mezcla **después** de iluminar y sobre el byte crudo, no sobre
  el color ya pasado por la tabla de vértice.

### 3.2 `FUN_0046ACD0` (polígonos planos)

Es la variante de tres colores por vértice para los polígonos **no texturados**
(`flags 0x05`). En S-24 se demostró que los 506 polígonos planos del anfitrión
usan esta rama y que ninguno lleva el bit `0x08`. `0x46B1C0`, `0x46B1D3` y
`0x46B1E7` leen `0x6474C4/5/6` como **R, G y B**, lo que fija el orden del
payload: `0x00BBGGRR` (byte 0 = R, byte 1 = G, byte 2 = B), dato de S-25.

---

## 4. Los globales y quién los escribe

### 4.1 Registro de luz del objeto — `FUN_0046056C` (`0x46056C`)

Reconstrucción del contrato:

```
rec  = obj->[+4]->[+8]        ; registro de 64 B
L0   = rec[+0x00..0x04]       ; int16 x,y,z
L1   = rec[+0x06..0x0A]
L2   = rec[+0x0C..0x10]
M    = rec[+0x20..0x30]       ; 9 int16, filas R, G, B
```

`FUN_0046056C` copia el registro tal cual a `0x646860/66/6C` y `M` a
`0x646880..0x646890`. La ruta con matriz de nodo (`obj+0x10 & 1`, en
`0x45FAE0`) rota antes las tres luces con `0x4698B0` y la matriz
`0x646BE0..0x646BF0`, y escribe el resultado en los mismos globales
(`0x4600B6` → `0x460124`). El registro es de **color**: sus tres filas son los
coeficientes de R, G y B; las tres "luces" son direcciones (no colores).

### 4.2 Respaldo sin registro — `0x434B96` / `0x434C38`

Cuando el objeto no tiene registro de luz, el motor escribe un respaldo:

```
L0 = (2364, -2364, 2364)   L1 = (0,0,0)   L2 = (0,0,0)
M  = (4095, 2048, 4095) repetido en las tres filas
```

y lo copia a los globales en `0x434C38..0x434E56`.

### 4.3 Tabla de luces del nivel: **hallazgo nuevo de S-29**

La cadena estática es:

```
ctx      = [0x551644]
header   = ctx[+4]
mundo    = header[+4]          ; MAP7: imagen+0x73C
n_luces  = mundo[+4]           ; MAP7: 8
tabla    = mundo[+8]           ; MAP7: imagen+0x748
rec      = tabla + (obj[+0x4F] & 0xFF) * 64
```

En `MAP7.DFX` la tabla tiene **8 registros de 64 B** en `imagen+0x748`
(`0x748 + 8×64 = 0x948`; el dword siguiente es 0). Cada registro tiene la misma
estructura que describe §4.1. Cuatro registros tienen luz (0, 1, 5 y 7); los
otros cuatro (2, 3, 4 y 6) están a cero:

| # | L0 | L1 | L2 | M (filas R,G,B) |
|---|---|---|---|---|
| 0 | (3780,−127,1570) | (−1714,3379,−1555) | (1363,−3643,1281) | (4096,1381,3148) (2377,1108,1349) (1525,2746,2586) |
| 1 | (3780,−127,1570) | (1363,−3643,1281) | (−1714,3379,−1555) | (3758,2361,658) (1413,690,497) (257,1831,1461) |
| 2 | (0,0,0) | (0,0,0) | (0,0,0) | (0,0,0) ×3 |
| 3 | (0,0,0) | (0,0,0) | (0,0,0) | (0,0,0) ×3 |
| 4 | (0,0,0) | (0,0,0) | (0,0,0) | (0,0,0) ×3 |
| 5 | (3559,1281,1571) | (−2193,3085,−1564) | (−1628,−3566,1186) | (3485,1429,1895) (2843,1140,2746) (1815,2875,1750) |
| 6 | (0,0,0) | (0,0,0) | (0,0,0) | (0,0,0) ×3 |
| 7 | (−2984,−804,−2687) | (1898,−3477,1037) | (2186,2986,1755) | (1509,3148,2827) (1236,2859,2891) (2939,2634,2602) |

Los `|L|` son 4095–4096 en los cuatro registros con luz (Q12 unitario). Las
filas de `M` **no** suman lo mismo: 8625/4834/6857 en el registro 0,
6777/2600/3549 en el 1.
No son una matriz de rotación: son coeficientes de color por canal, y por eso
un registro puede dar más rojo que verde (registro 0) o al contrario.

**Corrección de un dato previo.** Las listas `imagen+0x694` (3 registros de
40 B) y `imagen+0x70C` (2 registros de 40 B) **no** son registros de luz: sus
valores no son Q12 unitarios y no tienen la estructura de §4.1. La lista de
`+0x70C` termina justo antes de `+0x73C`, donde empieza el contenedor
`mundo` (color `0x000A0A0A`, 8 luces, puntero `0x748`). Queda documentado como
resultado negativo: la tabla de luces es `+0x748`, no `+0x694`/`+0x70C`.

---

## 5. `fade`: reconstrucción y valor en el fotograma 428

`FUN_0046A1D0` (`0x46A159`–`0x46A1A7`):

```
fade = clamp(0x647570 + 0x647564 / z, 0, 0x1000)     z = 0x6474F8
       (z < 0 => 0)
```

El llamador del actor (`0x425295`) usa `0x65CBF0` (caché escrita en `0x471548`
y copiada a `0x646854` en `0x425838`). Los parámetros de niebla se calculan en
`0x403A50` a partir de `[0x551644][+4]`:

```
+0x4C = 8700 (near)     +0x4E = 6300 (far)
0x647564 = clamp(-(near*far)/(far-near), -0x8000, 0x7FFF) << 12   -> -93584512
0x647570 = (near << 12) / (far - near)                            -> 14848
```

Con los valores capturados en el port (`scene_level.c:382-390`, `a_q12 =
-93584512`, `b_q12 = 14848`):

| z | fade |
|---|---|
| 300 | 0 |
| **650 (actor)** | **0** |
| 2000 | 0 |
| 6302 | 0 |
| 7500 | 2371 |
| 8703 | 4095 |
| 8705 | 4096 |

Raíz en `z = 6302,8`; saturación en `z = 8703,9`. El actor está a `z ≈ 650`:
**no recibe niebla en el fotograma 428**. `b_q12 = 14848` coincide exactamente
con `8700*4096/2400`; `a_q12` difiere un 0,05 % de `-22837,5 << 12`, pendiente
de explicar por el redondeo del `idiv` (no afecta: `fade` sigue siendo 0 a la
profundidad del actor).

El generador del port (`gex_emit_fog_generate`, `emit.c:125-174`;
`gex_emit_fog_factor`, 176-195) reproduce la LUT de 3464 de `0x461895` y la
ruta analítica. **Sí es exacto** dentro de esa comparación; lo único que el port
no hace es aplicar niebla a los actores (no tiene ruta de iluminación para
ellos).

---

## 6. Ambiente y atmósfera: corrección de un dato previo

`FUN_00460678` (`0x460678`) escribe los tres canales del ambiente a partir de
`imagen+0x00`, con `(byte >> 1) << 4`:

| Global | Byte de origen | Valor |
|---|---|---|
| `0x646BC0` (R) | `+0 = 0xE8` | 1856 |
| `0x647568` (G) | `+1 = 0xDD` | 1760 |
| `0x64755C` (B) | `+2 = 0x00` | 0 |

**Ambiente = (1856, 1760, 0)**. El dato anterior `(0, 1760, 1856)` estaba
invertido y queda corregido aquí.

La atmósfera es `imagen+0x40 = 14 14 5A` = **(20, 20, 90)**, leída por
`0x46AC3C`–`0x46AC67` con el primer byte como canal R. El dato anterior
`(36, 6, 8)` (que leía `+0x48`) era el de otra estructura y también queda
corregido.

> **Nota de rectificación (S-30/S-31).** Ambas conclusiones quedan supersedidas:
> `FUN_00460678` lee `*(arg0+4)`, no `imagen+0x00`, y en ejecución esa
> estructura contiene `0A 0A 0A` (no `E8 DD 00`): el ambiente real es
> **`(80,80,80)`**. La atmósfera que ve el paso de actores es
> `imagen+0x48 = 08 06 24` = **`(8,6,36)`** (copiada en `0x43DE0C` antes de
> `0x471E5F`); `imagen+0x40 = (20,20,90)` es la atmósfera de nivel que
> `0x43DE4A` restaura para el paso de nivel. `fade = 0` en el sombreado del
> fotograma 428. Detalle en `S30_RUNTIME_LIGHTING_CAPTURE.md` §4 y en
> `S31_VERTEX_LIGHTING_IMPLEMENTATION.md`.

---

## 7. El actor: de dónde sale su luz (y por qué no se puede fijar)

1. El anfitrión **no está en la tabla de objetos del nivel**. Los 151 registros
   de `imagen+0x7CCC` (48 B) se recorrieron completos: **ninguno** apunta a la
   clase `0xCD068`. Tampoco hay ninguna cadena `tuxgex2_` fuera de la propia
   clase. Se instancia en tiempo de ejecución.
2. El constructor de nodo pone `nodo+0x4F = 0`
   (`0x4533D6`, `movb $0x0,0x4f(%eax)`); también lo ponen a 0 las rutas de
   limpieza `0x4A457F`, `0x4A86CF` y `0x454B10`.
3. Las **únicas** escrituras de un valor distinto de 0 son:
   - `0x4A3C02`: carga de un objeto de nivel, copia `[registro+8]` a `nodo+0x4F`;
   - `0x4A4360`: propagación del índice del nodo padre a los nodos hijos
     (usa `[estructura+0x22]`, que antes se rellenó en `0x4A3BCB` leyendo
     `nodo0+0x4F`);
   - `0x4B8973`: sistema de **luces dinámicas** por proximidad; compara
     distancias (`0x477C67`) y, si el nodo está dentro del radio, escribe el
     byte de la luz (`[edx]`) en `0x5555DC+0x4F`; si no, escribe 0.
4. En consecuencia, el índice del anfitrión en el fotograma 428 **puede ser 0**
   (constructor) **o el de una luz dinámica cercana** (punto 3c). No hay forma
   estática de decidirlo: el `.DFX` no contiene el dato y las luces dinámicas
   se calculan con la posición de la cámara/actor.

Esto es exactamente el parámetro que falta para el veredicto A.

---

## 8. Polígonos planos frente a texturados: la tabla `0x555158`

- Polígonos **planos** (506, `flags 0x05FF`): el color base es el byte crudo
  del payload (`0x00BBGGRR`); no tienen UV (`uv_ptr` fuera de imagen en los 506).
- Polígonos **texturados** (109, `flags 0x07FF`): color base = `[UV+0xC]` =
  `0x808080` (unidad) en los 109; textura y UV del registro.

El motor construye el vértice y aplica la tabla de `0x555158`,
`tabla[c] = min(2c, 255)`, según S-9. **Pero esa tabla no se aplica al actor.**
La prueba es una medición, no una hipótesis:

- Payload crudo de la piel: `(225, 186, 31)`.
- Con `i_c` igual al ambiente `(1856, 1760, 0)`, el byte de R sería
  `(225*1856)>>12 = 101` y, tras la tabla, `min(2*101,255) = 202`.
- En `orig_ref.png`, de los 24 344 píxeles de piel (criterio `R>120, G>55,
  B<60, R>G+45`), **20 964 (86,1 %) tienen R < 202**; el mínimo es 121 y la
  mediana 154. Ningún píxel baja de 101, que es el mínimo **sin** tabla.
- La media `(162, 86, 22)` exige `i_c = (2949, 1894, 2907)`, todos por encima
  del ambiente y por debajo de 4096: compatible con la iluminación y
  **incompatible** con la tabla.

> **Nota de rectificación (S-30/S-31).** La conclusión de que el original no
> aplica la tabla `min(2c,255)` al actor se mantiene y S-31 la materializa con
> el flag `GEX_EMIT_F_VERTEX_LIT`. Con el ambiente real `(80,80,80)` el mínimo
> teórico baja a `(4,3,0)` en lugar de `(101,79,0)`, lo que refuerza la prueba:
> la captura S-30 registra 73,0 % de vértices de piel con R < 202 y mínimo
> `(4,3,0)`. Las cifras de esta sección que usaban el ambiente `(1856,1760,0)`
> quedan como cálculo histórico de S-29.

Los colores del port y los del original, por tanto, no se comparan en el mismo
espacio:

| Grupo | payload crudo | port (`2*(payload//2)`) | con tabla | medido original |
|---|---|---|---|---|
| naranja (255 pol.) | (225,186,31) | (224,186,30) | (255,255,62) | (162,86,22) |
| verde (146) | (0,144,31) | (0,144,30) | (0,255,62) | — |
| azul (54) | (0,104,155) | (0,104,154) | (0,208,255) | — |
| rojo (20) | (172,0,0) | (172,0,0) | (255,0,0) | — |
| violeta (14) | (79,0,136) | (78,0,136) | (158,0,255) | — |
| rojo2 (9) | (190,54,54) | (190,54,54) | (255,108,108) | — |
| rosa (8) | (187,95,95) | (186,94,94) | (255,190,190) | — |

`actor_payload_color` (`actor_scene.c`) divide cada canal entre 2 y
`color_to_vertex` (`geometry.c`) lo vuelve a multiplicar por 2: el port pinta
`2*(payload//2)`, es decir, el payload truncado a par. El original pinta
`payload * i / 4096` con `i ≈ 0,72` en la piel. **El port es ~1,38× más claro
que el original en las partes planas**, y la luz (que solo oscurece) es
justamente el término que falta para bajar de 224 a 162.

En los **texturados** el port usa `dst->color = tint` (S-28, `0xFF633942`) y el
shader multiplica la textura; el original mide `(213,125,143)`. El residuo
(213 vs 198) es un 7 % **más claro** en el original, y la luz no puede
aclararlo: el color base/material de la camisa es un defecto independiente
(la camisa del original exige un base más claro que el que usa el port). Esto
corrige la atribución de S-28, que dejaba ese 8 % como "término de luz que
falta": la luz no puede aportarlo, porque solo oscurece. El tinte de S-28 no se
toca en esta sesión y no contamina otros materiales: la constante solo llega a
los 109 texturados del anfitrión (`actor_scene.c:603`), según la regresión de
S-28.

---

## 9. Colores esperados frente a medidos (reproducible)

`%TEMP%\s29\calc2.py` calcula, con las constantes corregidas:

- `fade` por profundidad (§5).
- El color por grupo con payload crudo, port y tabla (§8).
- El `i_c` que exige el color medido de la piel: `(2949, 1894, 2907)`.
- El error mínimo alcanzable con cada registro de luz del nivel y con el
  respaldo, sobre las **114 normales distintas** que usan los 255 polígonos de
  piel:

| Registro | Mejor error L1 frente a (162,86,22) | Normal |
|---|---|---|
| `rec0` | 34 | n[198] |
| `rec1` | 24 | n[163] |
| `rec5` | 40 | n[175] |
| `rec7` | 42 | n[192] |
| respaldo | 57 | n[138] |

Ninguno reproduce el color exacto. `rec1` es el mejor, pero la diferencia (24
sobre 765 posibles) sigue siendo demasiado grande para declarar que el
anfitrión usa `rec1`: puede ser otra normal (la media de una región incluye
varios vértices), otra luz dinámica o el redondeo de la interpolación. Este
resultado **no** se usa para elegir una luz; se publica como medición negativa.

> **Nota de rectificación (S-30/S-31).** S-30 capturó las luces reales del
> fotograma 428 (registro 0, luz adjunta presente) y el ambiente `(80,80,80)`;
> la fórmula de S-29 reprodujo el 100 % de los sombreados de D.log
> (506 844/506 844). S-31 reconstruye esos datos del `.DFX` y aplica la fórmula
> en la ruta del anfitrión; las tablas de error estático de esta sección quedan
> como registro del estado de S-29.

Prueba de que la luz solo puede oscurecer: con `rec0`, el máximo R alcanzable
sobre la piel es 225 (el propio base) y el mínimo 101 (ambiente). El medido,
162, cae dentro del rango. En la camisa, si el color base del original fuera el
mismo 198 que usa el port, la luz no podría producir los 213 medidos (solo
oscurece); luego el original usa un base más claro y el residuo de la camisa es
material, no iluminación.

---

## 10. REA, referencias históricas y limitaciones

- `rea doctor`: `environment_healthy: false`; sin Hopper, Ghidra ni IDA.
- `rea execute-rizin-command`: `ERR_REA_WINDOWS_NATIVE` (el binario es PE32 de
  Windows y rizin no ejecuta en este host).
- `rea debug-with-rizin`: exige Linux.
- Sin sesión MCP de depuración.
- Las referencias históricas de ports PC/3DFX se usaron **solo como
  orientación de nomenclatura**, nunca como prueba de identidad: no se asume
  que otro port tenga la misma tabla de luces, el mismo orden de canales ni el
  mismo `fade`. Todo lo afirmado arriba sale del binario y del `.DFX`
  indicados, o de mediciones sobre la captura original.
- La comprobación dinámica de `0x646860/0x646880` en el fotograma 428 queda
  **pendiente** y es la única vía para cerrar el veredicto B.

---

## 11. Tabla de trazabilidad

| # | Dato original | Dirección / estructura | Transformación | Equivalente en el port | Evidencia | Dudas |
|---|---|---|---|---|---|---|
| 1 | Índice de normal del vértice | vértice 12 B, byte `+6`; `0x646820` | copia sin rotar | **no existe**: `gex_actor_vertex()` solo devuelve `xyz` | `actor.c:209-229`, `actor.h` | ninguna |
| 2 | Tabla de normales | `0x558800`, 244×8 B `int16` | Q12, `|n|≈4096` | **no existe** | parseo + `normcheck.py` | ninguna |
| 3 | Luces del objeto | `rec = obj->[+4]->[+8]`, `+0x00/+0x06/+0x0C` | rotación `0x4698B0` con `0x646BE0..0x646BF0` | **no existe** | `FUN_0046056C`, `0x45FAE0` | valor del frame 428 |
| 4 | Matriz de color `M` | `rec+0x20..0x30`, 9 `int16` | filas R,G,B; `>>12` | **no existe** | `FUN_0046056C` | valor del frame 428 |
| 5 | Respaldo de luz | `0x434B96` → `0x434C38` | luces `(2364,-2364,2364)`, `M=(4095,2048,4095)` | **no existe** | volcado de instrucciones | ninguna |
| 6 | Tabla de luces del nivel | `header[+4][+4]`, `+0x748`, 8×64 B | índice `obj[+0x4F] & 0xFF` | **no existe** | §4.3 | cuál usa el actor |
| 7 | Ambiente | `imagen+0x00` → `0x646BC0/0x647568/0x64755C` | `(byte>>1)<<4` | **no existe** | `FUN_00460678` | ninguna |
| 8 | Atmósfera | `imagen+0x40` → `0x6468A0/0x647574/0x647560` | directa | `fog_rgb {0x14,0x14,0x5A}` | `0x46AC3C` | ninguna |
| 9 | `fade` | `0x647570 + 0x647564/z`, clamp | `0x46A1D0` | `gex_emit_fog_factor` | §5 | ninguna |
| 10 | Color base plano | payload `0x00BBGGRR` | iluminar → niebla | `actor_payload_color` (/2) + tabla ×2 | S-25, §8 | tabla no aplicada al actor |
| 11 | Color base texturado | `[UV+0xC] = 0x808080` | × textura | `tint` plano `0xFF633942` | S-28 | base del original |
| 12 | Tabla de vértice | `0x555158`, `min(2c,255)` | al construir el vértice | `color_to_vertex` | S-9 + §8 | no se aplica al actor |
| 13 | Niebla | LUT `0x461895` + analítica | `0x461895`, `0x403A50` | `gex_emit_fog_generate` | §5 | ninguna |
| 14 | Índice de luz del nodo | `nodo+0x4F` | constructor 0; carga; luces dinámicas | **no existe** | §7 | **parámetro que falta** |

---

## 12. Hipótesis descartadas

| Hipótesis | Por qué se descarta |
|---|---|
| "La normal se transforma a mundo antes de iluminar" | `0x46999C` escribe `0x6474B0`, pero `0x46AA14` lee `0x646820` (normal cruda). |
| "El ambiente es (0,1760,1856)" | `FUN_00460678` escribe R en `0x646BC0` desde `+0`, G en `0x647568` desde `+1`, B en `0x64755C` desde `+2`: `(1856,1760,0)`. |
| "La atmósfera es (36,6,8)" | `+0x40 = 14 14 5A` y `0x6468A0` es el canal R: `(20,20,90)`. |
| "Las listas `+0x694` y `+0x70C` son las luces del nivel" | No tienen estructura de 64 B ni luces Q12 unitarias; la tabla real es `+0x748` (8 registros). |
| "El anfitrión tiene registro de luz en el nivel" | Ninguno de los 151 registros apunta a la clase `0xCD068`; se instancia en runtime. |
| "La luz explica el residuo de la camisa" | La luz solo oscurece (`i ≤ 0x1000`); el original es más claro que el port y `fade = 0` a `z≈650`. |
| "El generador de niebla del port es aproximado" | Reproduce la LUT y la ruta analítica con los parámetros capturados. |
| "La tabla `min(2c,255)` se aplica al actor" | El 86,1 % de los píxeles de piel medidos tienen R < 202, el mínimo que impondría la tabla con el ambiente. |

> **Nota de rectificación (S-30/S-31) sobre esta tabla.** Las filas del ambiente
> `(1856,1760,0)` y de la atmósfera `(20,20,90)` se rectifican: el ambiente real
> es `(80,80,80)` y el actor usa `imagen+0x48 = (8,6,36)`, no la atmósfera de
> nivel de `+0x40`. El resto de hipótesis descartadas se mantiene. S-31 añade
> las suyas propias en `S31_VERTEX_LIGHTING_IMPLEMENTATION.md` §10.

---

## 13. Qué queda demostrado y qué queda pendiente

**Demostrado (estático, contra el binario y el `.DFX`):**

- La fórmula completa, el orden de operaciones y el espacio de la normal.
- La tabla `0x558800`, su formato y la cobertura de índices del anfitrión.
- La rotación de las luces a espacio de objeto y la separación entre la normal
  cruda (iluminación) y la normal de mundo (`0x46999C`, solo selección de luz).
- La tabla de luces del nivel (`+0x748`, 8 registros de 64 B) y el respaldo.
- El `fade` exacto y el hecho de que el actor no tiene niebla en el frame 428.
- El ambiente `(1856,1760,0)` y la atmósfera `(20,20,90)`.
- Que la tabla `0x555158` no se aplica al actor.
- Que el port no ilumina, que pinta `2*(payload//2)` y que eso es ~1,38× el
  original en la piel.

**Pendiente (dinámico):**

- El índice `nodo+0x4F` del anfitrión en el frame 428 y, con él, `L0..L2` y `M`.
- Confirmar si una luz dinámica de `0x4B87xx` interviene en ese frame.

> **Nota de rectificación (S-30/S-31).** El ambiente demostrado en S-30 es
> `(80,80,80)` y la atmósfera del actor `(8,6,36)`, no los valores listados
> arriba. El dato dinámico pendiente se capturó en S-30 (luces/matriz reales
> del fotograma 428 con el índice `nodo+0x4F = 0`; 100 % de coincidencia de la
> fórmula) y S-31 implementó D2/D3 en la ruta del anfitrión. Esta lista se
> conserva como estado de S-29.

---

## 14. Próximo paso técnico

1. Con el ejecutable original en marcha (hardware breakpoint en `0x45FAE0` o
   lectura de `0x646860`/`0x646880` en el frame 428), capturar los 9 `int16` de
   luces y los 9 de la matriz, y el byte `[ebp+8]+0x4F`. Ese es el único dato
   que falta para el veredicto A.
2. Decidir el contrato del port para ese dato: `gex_actor_vertex()` debe
   exponer el índice de normal (byte `+6`) sin romper `GEX_ACTOR_VERTEX_SIZE`.
3. Implementar la fórmula **tal cual** (§3.1), incluida la saturación a
   `0x1000` y el truncamiento `>>12`, y **no** aplicar la tabla `0x555158` a
   los actores, o compensarla de forma explícita y documentada.
4. Recién entonces, reajustar el tinte de S-28 al espacio correcto (si el actor
   deja de pasar por la tabla, `0xFF633942` ya no es el valor que produce
   `(198,114,132)`), y volver a medir la camisa.
5. D4/D5/D6 siguen fuera de alcance.

> **Nota de rectificación (S-30/S-31).** Los pasos 1–3 se ejecutaron en S-30
> (captura) y S-31 (implementación; la ruta iluminada deshace ×2 el tinte S-28
> a `(198,114,132)` sin aplicar la tabla). El paso 4 **no** se aplicó: la base
> real `[UV+0xC] = 0x808080` se lee y valida, pero la ruta visible conserva el
> tinte S-28 deshecho; queda documentado como limitación en
> `S31_VERTEX_LIGHTING_IMPLEMENTATION.md` §5.3 y §11.

---

## 15. Reproducibilidad

```
wsl python3 "$TEMP/s29/calc2.py"      # fórmula, fade, grupos, i_c, errores
wsl python3 "$TEMP/s29/pieldist.py"   # distribución de la piel en el original
wsl python3 "$TEMP/s29/fit.py"        # ajuste por registro de luz
wsl python3 "$TEMP/s29/lighttab.py"   # tabla de luces +0x748
wsl python3 "$TEMP/s29/dump_hdr2.py"  # listas +0x694 / +0x70C (negativo)
wsl python3 "$TEMP/s29/callers.py"    # flujos a las funciones de luz
```

Material local (no se publica): capturas `%TEMP%\s28\orig_ref.png` y
`port428_fixed.png`, volcado `%TEMP%\s21\full.txt`.

**Estado del repositorio en esta sesión:** `git status --porcelain` vacío al
empezar; `HEAD` = `ee5da39`; este informe no modifica código ni tests. Los
cinco documentos de estado se sincronizan a continuación.
