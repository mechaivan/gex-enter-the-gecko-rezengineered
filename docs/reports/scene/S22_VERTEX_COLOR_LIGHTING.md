# S-22 — Constructor de triángulos y color por vértice de los actores de MAP7

**Fecha:** 2026-12-09
**Sesión:** S-22 (investigación del constructor de triángulos expandidos y de la
fórmula de color/`shade`; sin cambios de renderer al no cerrarse el productor).
**Punto de partida:** `dev/gex` = `origin/dev/gex` = `5a5a42e` (cierre de S-21).
**Ejecutable de referencia:** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE` (EU), solo
lectura.
**Datos del nivel:** `C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (imagen descomprimida
926 400 B = `0xE22C0`) y `MAP7.VFX` (2 020 004 B).

---

## 1. Objetivo y criterio de cierre

S-21 dejó abierto *dónde* se resuelve el color del actor: la tabla `0x555158` es
solo el LUT de brillo float `min(2i,255)` del emisor Glide, y el color se resuelve
aguas arriba. S-22 debía localizar el constructor de los triángulos expandidos
(ruta `instancia+8 → +0xE0`) y reconstruir con evidencia cómo calcula los colores
finales y cómo entra el `shade` por vértice.

Criterio explícito de la sesión: **si no se reconstruye, no se toca el renderer**;
se documenta exactamente qué falta y se propone la siguiente investigación. Este
informe cierra en ese segundo caso, pero con el mecanismo de color ya demostrado
y con el `shade` identificado sin ambigüedad.

## 2. Qué se ha hecho (método)

Auditoría estática del ejecutable, sin ejecutarlo y sin escribir en `.DFX`/`.VFX`:

1. Se siguió la ruta del actor `FUN_00471E5F → FUN_00471552 → FUN_00470F96` y su
   salida (`0x469E70`), para separar proyección de color.
2. Se volcó la rutina que el driver de escena `FUN_0043DC3A` instala en
   `ctx+0x4C98..0x4CA4` (`0x4258BD`, `0x425010`, `0x4269C2`, `0x40172B`) y se
   desensambló completa `FUN_004258BD` (`0x30` B de código por polígono).
3. Se desensamblaron los dos evaluadores de luz que consume: `FUN_0046AA14`
   (un vértice) y `FUN_0046ACD0` (tres vértices, 2 533 B).
4. Se localizaron los escritores de todos los parámetros de luz: `FUN_00460678`
   (ambiente), `FUN_0046056C` (matriz de color), `FUN_004338D7`/`0x434D86`
   (direcciones) y `FUN_0043DC3A` (atmósfera).
5. Se volcó desde el ejecutable la tabla de normales `0x558800` (sección `.data`,
   VA `0x558800`) y se verificó que son vectores unitarios Q12.
6. Se volcaron con sondas C (compiladas contra la librería del port, imagen ya
   descomprimida) los registros de vértice, polígono y UV del modelo
   `tuxgex2_`, y la distribución de índices de normal.

## 3. La ruta de dibujo del actor no calcula color

`FUN_00470F96` recorre polígonos de **24 B** del runtime y, por cada uno:

- proyecta los tres vértices con `0x4698B0` (transformación lineal de una
  coordenada) y `0x469B02` (dos coordenadas + flags de clipping);
- llama a **`0x469E70`**, que transforma el vector de `0x646820..0x646824` por la
  matriz `0x646BE0..0x646BF0`, lo traslada con `0x646BB4/B8/BC` y lo acota a
  `[−1024,1023]` escribiendo `0x6474F0/F4/F8` y flags en `0x647578`.

Es decir, `0x469E70` es una **proyección de un vector** (normal/desplazamiento),
no un cálculo de iluminación. `FUN_00470F96` copia además los tres dwords de
color ya presentes en el polígono de 24 B a los offsets `+0x14/+0x18/+0x1C` del
registro de salida de 0x20 B.

**Conclusión:** en la ruta del actor el color llega **precalculado** en la tabla
de polígonos expandida (`obj[+8][+0xE0]`). El emisor solo lo transporta. Esto
confirma que el constructor de `obj[+8][+0xE0]` es el punto donde se resuelve el
color y donde, por tanto, debe aplicarse la luz.

## 4. El otro consumidor sí calcula el color por vértice (mecanismo demostrado)

El driver de escena `FUN_0043DC3A` instala `FUN_004258BD` como emisor de
polígonos del renderer de modelos. Esta función **sí** evalúa la luz por vértice
y es la referencia del cálculo. Su estructura:

| Entrada | Contenido |
|---|---|
| `arg0` | registro de subparte: `int16 +4` y `+6` = rango de polígonos |
| `arg1` | buffer de comandos Glide: `+0` contador, `+4` cursor, `+8` fin |
| `arg2` | malla: `+4` tabla de vértices (12 B), `+0x14` tabla de polígonos (12 B) |

Para cada polígono:

1. Lee `v0,v1,v2` (`int16` en `+0,+2,+4`) y copia sus posiciones a
   `0x646820..0x646834`; llama a `0x46A1D0`, que proyecta los tres vértices a
   pantalla (`0x647550/554/558`), calcula su profundidad (`0x647430/42C/4A0`) y
   el factor de niebla `0x646854`.
2. Toma la **base de color** del campo `+8` del polígono (rama sin textura) o de
   `[ptr+0xC]` del registro UV (rama texturizada).
3. Carga las **normales por vértice**: `normal = tabla[vertice[+6]]`, con
   `tabla = 0x558800` y entradas de **8 B** (`int16 x,y,z` + 2 B de relleno).
4. Llama a `FUN_0046ACD0` (tres colores) y escribe `0x6474C4`, `0x6474C0`,
   `0x6474C8` en los tres vértices del comando.

### 4.1 Fórmula demostrada (`FUN_0046AA14` / `FUN_0046ACD0`)

Para cada vértice, con `n` = normal unitaria Q12 y tres luces `L0,L1,L2`
(`int16` Q12):

```
d_k = (L_k · n) >> 12                     k = 0,1,2   (0x46AA14..0x46AA4F)
si d_k < 0:  d_k = 0                                 (0x46AAD4..0x46AAFE)

i_r = (M00*d0 + M01*d1 + M02*d2) >> 12     (0x46AAFE..0x46AB2F)
i_g = (M10*d0 + M11*d1 + M12*d2) >> 12     (0x46AB33..0x46AB64)
i_b = (M20*d0 + M21*d1 + M22*d2) >> 12     (0x46AB68..0x46AB99)

i_r = min(0x1000, amb_r + i_r)             (0x46AB9D..0x46ABD9)
i_g = min(0x1000, amb_g + i_g)
i_b = min(0x1000, amb_b + i_b)

c_r = (base_r * i_r) >> 12                 (0x46ABF9..0x46AC36)
c_g = (base_g * i_g) >> 12
c_b = (base_b * i_b) >> 12

c_r += ((atm_r - c_r) * fade) >> 12        (0x46AC3C..0x46AC67)
c_g += ((atm_g - c_g) * fade) >> 12        (0x46AC6C..0x46AC95)
c_b += ((atm_b - c_b) * fade) >> 12        (0x46AC9B..0x46ACC6)
```

Todo es punto fijo Q12 y **por canal**. Propiedades que se deducen de la propia
aritmética y que importan para el port:

- La luz **solo oscurece** (`i ≤ 0x1000`, `c = base*i/4096 ≤ base`).
- El término de atmósfera **sí puede aclarar y teñir** (mezcla lineal hacia
  `atm`), y es el único que puede subir un canal por encima de la base.
- No hay ninguna operación `color × shade / 255`. El `shade` **no** es un
  brillo.

### 4.2 Parámetros y quién los escribe

| Global | Papel | Escritor | Origen |
|---|---|---|---|
| `0x646860/62/64` | `L0` (Q12) | `0x434D86` | luz del objeto rotada |
| `0x646866/68/6A` | `L1` (Q12) | `0x434DA6` | ídem |
| `0x64686C/6E/70` | `L2` (Q12) | `0x434DC6` | ídem |
| `0x646880..0x646890` | matriz de color 3×3 (Q12) | `0x434DE2`, `FUN_0046056C` | registro de luz `+0x18..+0x30` |
| `0x646BC0/0x647568/0x64755C` | ambiente por canal | `FUN_00460678` | registro de luz `+0..+2`, `(byte>>1)<<4` |
| `0x646854` | factor de niebla/atmósfera (Q12, 0..0x1000) | `0x46A1D0` | `0x647570 + 0x647564/profundidad`, acotado; escala y sesgo salen de `ctx[+4]+0x4C/+0x4E` (`FUN_00403A60`, `shl 12`) |
| `0x6468A0/0x647574/0x647560` | color de atmósfera | `FUN_0043DC3A` | `ctx[+4]+0x40/+0x41/+0x42` |

`FUN_004338D7` (y su tramo `0x434B96`) fija además un **respaldo por defecto**
cuando el objeto no trae registro de luz: matriz de luz `L0=(2364,−2364,2364)`,
`L1=L2=0`, y matriz de color `(4095,2048,4095)` repetida en las tres filas. Es
decir: una sola luz isométrica, en espacio de objeto, con intensidad 1.

## 5. El `shade` por vértice es un índice de normal, no un brillo

La tabla `0x558800` está **inicializada en `.data`** del ejecutable (VA
`0x558800`, fuera de `.text`): se volcó y son **vectores unitarios Q12**
(`|n| = 4095..4096`). Entradas verificadas:

```
n[  0] = (    0,     0,  4096)     |n| = 4096
n[  1] = (-1930, -3344, -1365)     |n| = 4095
n[ 14] = (  707,     0,  4034)     |n| = 4095
n[238] = ( -529,  -231,  -280)
n[241] = ( -559,  -432,   110)
```

La tabla es una **esfera de direcciones** de 244 entradas válidas (índices
`0..243`; a partir de ahí los datos ya no son vectores unitarios, `n[244]=(1,0,1)`).
El byte `+6` del vértice de 12 B indexa esa tabla:

- `tuxgex2_`: 334 vértices, **166 índices distintos**, máximo **241** → dentro
  del rango válido.
- En los polígonos el byte `+6` vale `0xFF` (255) en los 615, fuera de la tabla;
  es un centinela que no se usa porque la bandera `0x08` nunca está activa en
  este modelo (ver §6).

Por tanto, lo que el port llama `shade` (int16 en `vértice+6`, valores 0..241 y
`+8/+0xA` siempre 0) es el **índice de normal por vértice**. Que el port lo
ignore es exactamente la causa de que no reproduzca el sombreado.

## 6. Registros de polígono y payload

Registro de polígono de **12 B** (idéntico en `.DFX` y en la tabla que consume
`FUN_004258BD`):

```
+0x00 int16 v0      +0x06 u8  normal plana (0xFF = centinela)
+0x02 int16 v1      +0x07 u8  flags
+0x04 int16 v2      +0x08 u32 payload
```

Banderas observadas en `tuxgex2_`: `0x05` (506 polígonos) y `0x07` (109). Los
bits que usa el emisor:

| Bit | Efecto |
|---|---|
| `0x01` | comando de 3 vértices con normales por vértice |
| `0x02` | **texturizado**: el payload es un offset a un registro de UV |
| `0x04` | índice de profundidad por media en vez de por máximo |
| `0x08` | color plano (usa el payload tal cual para los 3 vértices) |

Payload según la bandera:

- **Sin `0x02`** (506): es un **dword de color**. `FUN_004258BD` lo copia tal cual a
  `0x6474C4` (bytes `c4/c5/c6`) y el emisor Glide lo pasa como color empaquetado
  leyendo los bytes `+8/+9/+0xA`. El byte `+0xB` es `0x30` en los siete grupos
  planos y no se usa como alfa (se fuerza opaco).
- **Con `0x02`** (109): es un offset de la imagen (p. ej. `0x000D01BC`,
  `0x000D01CC`, `0x000D01DC`) a un **registro de 16 B** con tres UV empaquetados
  y, en `+0xC`, el color (mismo formato de dword). Se volcaron: los siete
  registros distintos tienen `+0xC = 0x34808080` constante (gris `0x808080`), lo
  que coincide con la medición de S-19 §5.1.

Siete grupos planos medidos (polígonos / valor / lectura que hace hoy el port,
`0x00RRGGBB`):

| Payload | Pol. | lectura del port `0x00RRGGBB` |
|---|---:|---|
| `0x309B6800` | 54 | `(155,104,0)` |
| `0x301F9000` | 146 | `(31,144,0)` |
| `0x301FBAE1` | 255 | `(31,186,225)` |
| `0x3088004F` | 14 | `(136,0,79)` |
| `0x305F5FBB` | 8 | `(95,95,187)` |
| `0x303636BE` | 9 | `(54,54,190)` |
| `0x300000AC` | 20 | `(0,0,172)` |

El **orden de canales de ese dword no queda demostrado** en esta sesión: el
motor lo trata como color empaquetado opaco y lo entrega al emisor Glide sin
reordenarlo, y el port lo interpreta como `0x00RRGGBB`. S-21 §8 comprobó que
ninguna permutación global de bytes hace coincidir a la vez los siete grupos con
los colores medidos en el original, así que la resolución
`payload → color base` pertenece al constructor que sigue sin localizarse (§8) y
no se da por cerrada.

## 7. Qué explica el mecanismo y qué no

**Explica:**

- Que el port no pueda reproducir el sombreado: ignora la luz y la normal, y
  aplica su propia rampa `min(2c,255)` en `geometry.c`.
- Que el `shade` no sirva como brillo: es un índice de normal (166 direcciones
  distintas en este modelo).
- Que el color del registro UV sea gris constante: es un color, no el UV.

**No explica todavía:**

- El caso `0x301FBAE1` (grupo de 255 polígonos). S-19 midió en el original un
  máximo `(224,111,47)` en la zona del hocico/manos, mientras el port entrega
  `(155,104,0)` para `0x309B6800`, y `(31,186,225)` (cian) para `0x301FBAE1`.
  La fórmula demostrada es **multiplicativa**: `c ≤ base` por canal. Por sí sola
  no puede convertir `(31,186,225)` en `(224,111,47)` (R tendría que subir de 31
  a 224). Solo pueden explicarlo:
  1. que el constructor **resuelva un color base distinto** al payload crudo, o
  2. el término de atmósfera (`(atm−c)·fade`), que sí puede subir canales.

  Con una atmósfera cálida `≈(224,111,47)` y `fade ≈ 0,9`, el mismo término
  llevaría `0x309B6800` a `≈(217,110,42)` y `0x301FBAE1` a `≈(205,119,65)`:
  ambos naranjas. Pero `0x646854` **no es un valor libre por subparte**: es un
  factor de niebla por profundidad (`0x647570 + 0x647564/profundidad`, acotado a
  `[0,0x1000]`) cuyos dos parámetros salen de `ctx[+4]+0x4C/+0x4E`. Para un actor
  tan cercano a la cámara el término debería ser pequeño, y con el mismo `fade`
  el grupo verde `0x301F9000` también saldría cálido cuando en el original la piel
  sigue verde. **No se ha medido** `atm`, `fade` ni la profundidad del fotograma
  428, así que esta vía queda como hipótesis débil, no como explicación.

## 8. Qué falta exactamente (bloqueo)

El constructor de `obj[+8][+0xE0]` —la tabla de polígonos expandida de 24 B con
los tres colores en `+0x14/+0x18/+0x1C`— **no se ha localizado**. Se revisaron
los 20 escritores de `+0xE0` (`0x404AE2`, `0x41467F`, `0x414E42`, `0x414FD7`,
`0x47C72B`, `0x47EE2F`, `0x47F93C`, `0x480E99`, `0x482736`, `0x4866A6`,
`0x4D133C`, `0x4D83AF`, `0x4DBBED`, `0x4E68EF`, `0x4E6DEB`, `0x4F29FB`,
`0x50324B`, `0x50398B`, `0x503ADF`, `0x503C03`) sin poder atribuir ninguno al
actor, y las funciones grandes candidatas (`FUN_005020E8`, 8 500 B;
`FUN_00480E4C`, 13 123 B) no se han recorrido enteras.

Sin ese constructor no se puede cerrar:

1. la resolución `payload .DFX → color base` (¿el payload es color, material o
   índice? ¿en qué orden de canales lo entrega el constructor?);
2. los valores reales de luz y atmósfera del fotograma 428 (el `ctx[+4]+0x40..42`
   y el registro de luz del objeto).

## 9. Decisión de la sesión

**No se modifica el renderer.** Implementar la fórmula con valores de luz y
atmósfera no medidos sería introducir constantes arbitrarias o una «paleta
aproximada», justo lo que la sesión prohíbe. La fórmula y el papel del `shade`
quedan documentados y listos para conectarse en cuanto se cierre §8.

## 10. Siguiente investigación propuesta

1. Localizar el constructor de `obj[+8][+0xE0]`: partir de los escritores de
   `+0xE0` que también escriban `+0x88/+0xE4/+0xE8`, y filtrar por los que
   generen registros de 24 B con `+0xA == −1` como centinela de «sin dibujo».
2. Confirmar si el campo `+8` del polígono de 12 B se copia tal cual al registro
   expandido o se resuelve; comparar el valor runtime con el `.DFX`.
3. Medir en ejecución (o derivar del registro de luz del nivel) `L0..L2`,
   `0x646880..0x646890`, ambiente y `0x646854` en el fotograma 428, y validar la
   fórmula con una captura del original antes de tocar el port.
4. Solo entonces, aplicar en `actor_scene.c` (tres colores por vértice) el
   resultado del constructor, sin tocar cámara, BSP, cielo, panel ni geometría.

## 11. Cambios, pruebas y comparaciones

- **Código del port:** sin cambios (decisión §9). No se toca `actor_scene.c`,
  `geometry.c`, cámara, BSP, cielo, panel ni menú.
- **Pruebas:** `port/build.ps1 test` → `exit=0`, **todo en 0 fallos**
  (69 305, 42 440, 14 902, 7 043, 5 735, 3 636, 2 907, 1 437, 1 009, 995, 826,
  768, 669, 572, 564, 504, 410, 355, 332, 223, 215, 148, 144, 129, 117, 103 y
  50 comprobaciones por binario según el log; resumen final `15 checks, 0
  failures`). Línea base S-21 respetada.
- **Captura DX11:** `gexloop.exe --level MAP7.DFX --camera-path
  --camera-path-freeze 429 --menu --textures-final --frames 4 --screenshot
  s22_port.ppm --screenshot-frame 2 --actor-frame 428` (960×540).
- **Comparación con la referencia del port de S-19** (`s19_port_final.ppm`):
  medias `(31,90, 32,57, 37,58)` frente a `(31,87, 32,56, 37,56)`; **967
  píxeles distintos de 518 400 (0,187 %)**, todos en el recuadro
  `x∈[168,513], y∈[51,192]` (franja del cielo animado). Cero diferencias en el
  actor: no hay regresión.
- **Sondas nuevas** (temporales, fuera del repo): volcado de la tabla de normales
  `0x558800`, de los registros de polígono/UV y del histograma de índices de
  normal. Los resultados están resumidos en §4–§6.

## 12. Estado de publicación

- Rama `dev/gex`; commit de documentación de S-22 y sincronización de
  `PROJECT_STATE.md`, `CHANGELOG.md`, `ROADMAP.md`, `docs/PROJECT_STATUS.md` y
  `docs/TECHNICAL_DOCUMENTATION_INDEX.md`.
- Sin cambios de porcentaje: MAP7 sigue en **10/15 = 67 %** y la barra principal
  en **10 % (1/10)**. S-22 es investigación, no hito de producto.
- `PROJECT_STATUS.svg` no cambia (el estado público no cambia).
