# S-30 — Captura dinámica de la iluminación del anfitrión `tuxgex2_`

**Sesión:** S-30 (2026-12-15)
**Tipo:** investigación de captura **en ejecución**. El ejecutable original y el
port se leen, no se modifican: no se toca código, tests, assets, `.DFX`/`.VFX`,
renderer, cámara, geometría, pose, escala, BSP, cielo ni orden de dibujo. No se
toca D1 (tinte de S-28) ni D4/D5/D6. No se implementa el sombreado.
**Punto de partida:** `dev/gex` = `origin/dev/gex` =
`786c497ee25254dbf92c0af7c6b90aefaf83ad11` (S-29 publicada).
`origin/main` = `3783939c2a6931bb07a74a87cc07d0e5d6ec1d25`.
**Fuentes de referencia (solo lectura):** `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE`
(MD5 `692B12825003417CC4A5A9D4DB13EEBE`) ejecutado desde la copia de trabajo
`C:\GEX_REZ\SMOKE_H4A` (mismo ejecutable, `LEVEL` idéntico), y
`C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX` (MD5
`6417B898D14944FF0B874E085798A914`).

---

## 0. Veredicto

**Veredicto A: el valor dinámico que faltaba en S-29 está capturado.**

En una misma sesión del ejecutable original se observa el objeto del anfitrión
(posición `(2850,175,22)`, índice de luz `+0x4F = 0`) recibir su juego de luces
en `0x45FAE0` y, a continuación, el sombreado por triángulo de su piel
(`0x46ACD0`) usando **exactamente ese** juego de luces. Los valores reales son:

| Magnitud | Global | Valor capturado |
| --- | --- | --- |
| Luces rotadas al objeto | `0x646860` | `L0=(-2263, 3029, 1570)`, `L1=(-1567, -3449, -1555)`, `L2=(1472, -2718, 2913)` |
| Matriz de color 3×3 | `0x646880` | `M0=(4096, 1381, 4080)`, `M1=(2377, 1108, 1968)`, `M2=(1525, 2746, 688)` |
| Ambiente | `0x646BC0/0x647568/0x64755C` | `(80, 80, 80)` |
| Atmósfera del paso de actores | `0x6468A0/0x647574/0x647560` | `(8, 6, 36)` |
| `fade` en el sombreado | `0x646854` | `0` |

No son estimaciones: son lecturas de esos globales en los puntos de parada,
más la escritura del motor en `0x43DE0C` (atmósfera) y `0x460696` (ambiente).
La fórmula de S-29, alimentada con estos valores, reproduce **exactamente** la
salida del motor: 506 844 de 506 844 sombreados de vértice (89 379 de ellos con
color base distinto de cero) en 764 fotogramas de una sesión independiente.

Del mismo modo quedan corregidos dos valores estáticos de S-29: el ambiente real
es `(80,80,80)` (no `(1856,1760,0)`) y la atmósfera que ve el actor es
`(8,6,36)` (no `(20,20,90)`). El detalle está en §4.

---

## 1. Qué se ha capturado y con qué

### 1.1 Herramienta

`tools/frame-trace/tracer.exe` (x64, .NET Framework 4) lanza la copia de
trabajo del ejecutable EU y usa **breakpoints de hardware** `Dr0`–`Dr3`. No
parchea ni escribe en el proceso: solo `ReadProcessMemory` y
`Wow64GetThreadContext`. Es la misma herramienta ya publicada en
`docs/FRAME_STEP_TRACE.md`; no se ha añadido ninguna dependencia al port.

Cada punto de parada puede volcar dwords de la pila (`dump:`), de una dirección
absoluta (`dumpabs:`) o del puntero guardado en un argumento (`dumpind:`), y los
watchpoints de escritura registran la instrucción que escribe, el valor anterior
y el nuevo (`watch:`). El log es TSV con líneas `BP`, `MEM`, `ABS`, `IND`,
`WATCH` y `#` (metadatos).

### 1.2 Sesiones

Todas con el ejecutable EU y las teclas `1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D`
(sembradas desde los 8 s, una cada 2 s), que llevan del arranque al menú de
MAP7 con el anfitrión en escena.

| Sesión | Puntos de parada | Fin | Fotogramas | Papel |
| --- | --- | --- | --- | --- |
| A | `43e1ba, 45fae0, 4721fc` | 95 s | 1 847 | identidad + luces del anfitrión |
| B | `43e1ba, 46aa14, 46accc` | 60 s | 627 | fórmula monovértice (descartada para actores) |
| C | `43e1ba, 46acd0` | 55 s | 427 | colores base reales por material |
| D | `43e1ba, 46acd0, 46b6b1` | 80 s | 764 | **verificación** de la fórmula y colores finales |
| E | `43e1ba, 460678` + watch en ambiente/atmósfera | 45 s | — | quién escribe ambiente y atmósfera |
| F | `43e1ba, 460678` | 35 s | — | estructura de entorno en ejecución |
| G | `43e1ba, 45fae0, 46acd0` | 80 s | 995 | **anfitrión y sombreado en la misma sesión** |

El ancla `0x43E1BA` se ejecuta una vez por fotograma: es el denominador de la
tabla anterior.

---

## 2. Identidad del anfitrión (sesión G)

`0x45FAE0` recibe el nodo en `arg0`. Sus bytes relevantes son `+0x48/+0x4A` (x,y),
`+0x4C` (z), `+0x4E` (flags), `+0x4F` (índice de luz). En la sesión G aparece
**154 veces** el nodo con `(x,y,z) = (2850,175,22)` — el ancla del anfitrión de
S-19/S-27 — con `+0x4F = 0`.

En la **entrada** de `0x45FAE0` los globales `0x646860`/`0x646880` todavía
contienen la luz del nodo anterior: los escribe la propia función. Leyendo el
siguiente punto de parada (el valor ya escrito) resultan **5 variantes**, y 143
de las 154 son la misma:

```
L = (-2263, 3029, 1570, -1567, -3449, -1555, 1472, -2718, 2913)
M = ( 4096, 1381, 4080,  2377,  1108,  1968,  1525,  2746,   688)
amb = (80,80,80)   atm = (8,6,36)   fade = 0
```

Las otras 11 son lecturas tomadas después del paso de nivel (atmósfera
`(20,20,90)` y `fade` alto) o en fotogramas de transición en los que el nodo aún
no tenía su matriz aplicada (`L2=(1991,3339,1281)`, `M` con `3148/1349/2586`).
No son luces distintas: es el mismo par de globales leído en otra fase del
fotograma (ver §4.2).

En la **misma sesión G**, las llamadas de sombreado con color base de piel
`0x301FBAE1` son **19 557** y usan **un único** juego de luces, que coincide
exactamente con el del anfitrión (`L` y `M` de arriba). El nodo inmediatamente
anterior a cada una de esas llamadas es el de `(2850,175,22)`: el anfitrión es
quien fija la luz que sombrea su propia piel.

---

## 3. Dónde se sombrea: `0x46ACD0`, no `0x46AA14`

S-29 documentó la fórmula en `0x46AA14` (un vértice). Los actores usan además
`0x46ACD0`, la variante de **triángulo**: lee **tres** normales
(`0x646820`, `0x646828`, `0x646830`), un solo color base (`0x6474C4..6`) y
escribe **tres** colores finales ya iluminados y mezclados con la atmósfera:

| Salida | Normal de entrada |
| --- | --- |
| `0x6474C4/5/6` | `0x646820` |
| `0x6474C0/1/2` | `0x646828` |
| `0x6474C8/9/A` | `0x646830` |

El mapeo se confirmó con el desensamblado y, de forma independiente, porque con
él la fórmula reproduce el 100 % de las salidas (§5). Es el contrato que el port
necesitará para D2/D3: **un color por polígono y tres colores por vértice**, no
un color plano por material.

---

## 4. Correcciones a los valores estáticos de S-29

### 4.1 Ambiente: `(80,80,80)`, no `(1856,1760,0)`

`FUN_00460678` (`0x460678`) escribe el ambiente como `(byte>>1)<<4` por canal,
pero **no** lee `imagen+0x00`. Lee `*(arg0+4)`:

```
0x46067c  mov 0x8(%ebp),%eax     ; arg0 = estructura de entorno
0x46067f  mov 0x4(%eax),%ecx     ; puntero a la estructura de luz
0x46068a  mov (%edx),%al         ; byte 0
```

Capturado en ejecución (sesión F): `arg0 = 0x1981FF4C`,
`[arg0+4] = 0x19820688`, y en `0x19820688` los bytes son `0x0A 0x0A 0x0A`.

```
ambiente = ((0x0A>>1)<<4, (0x0A>>1)<<4, (0x0A>>1)<<4) = (80,80,80)
```

El watchpoint de escritura de la sesión E lo confirma: una sola escritura en
toda la sesión, `eip=0x00460696`, `new=0x00000050` en `0x646BC0`.

El `0xE8 0xDD 0x00` de `imagen+0x00` que S-29 interpretó como ambiente no es la
fuente: en ejecución `arg0` es una estructura de entorno construida por el
cargador, con `+4` apuntando a la estructura de luz. El valor estático
`(1856,1760,0)` queda **refutado** por la captura.

### 4.2 Atmósfera: el actor ve `(8,6,36)`, no `(20,20,90)`

`MAP7.DFX` lleva **dos** atmósferas en la cabecera de imagen:

```
imagen+0x40 = 14 14 5A  → (20,20,90)
imagen+0x44 = 08 06 24  → ( 8, 6,36)
imagen+0x48 = 08 06 24  → ( 8, 6,36)
```

En cada fotograma, `0x43DE0C` copia a `0x6468A0/0x647574/0x647560` los bytes de
`+0x48` **antes** de llamar a `0x471E5F` (el paso de actores, que incluye
`0x45FAE0` y el sombreado), y `0x43DE4A` copia los de `+0x40` **después**
(paso de nivel):

```
0x43de0c  mov 0x48(%edx),%al → 0x6468a0      ; antes de 0x471e5f
0x43de3d  call 0x471e5f
0x43de4a  mov 0x40(%ecx),%dl → 0x6468a0      ; después
```

Por eso la atmósfera correcta para el actor es **(8,6,36)** y la de S-29
`(20,20,90)` corresponde al paso de nivel. Quien lea el global en un punto
arbitrario puede atribuirle el valor equivocado; ese es el motivo de que la
captura se hiciera en la propia llamada de sombreado.

### 4.3 `fade`: `0` en el sombreado

En las 2077 llamadas de piel de la sesión D y en las 19 557 de la sesión G el
`fade` es `0`: el anfitrión no recibe niebla, como ya concluyó S-29. En la
sesión A, leído justo tras `0x45FAE0`, aparecía `0x11` (17): es el valor de otra
fase del fotograma. La diferencia es menor que una unidad de color
(`100*17/4096 < 1`), pero se documenta para que no se confunda con dos luces
distintas.

---

## 5. Verificación de la fórmula contra el motor

La sesión D captura, para **cada** llamada a `0x46ACD0`, el color base, las tres
normales, `L`, `M`, ambiente, atmósfera y `fade`; y en `0x46B6B1` (epílogo, antes
de `ret`) los tres colores escritos en `0x6474C0/0x6474C4/0x6474C8`.

Aplicando la fórmula de S-29 tal cual:

```
d_k   = max(0, (L_k · n) >> 12)
i_c   = min(0x1000, amb_c + ((Σ M[c][k]·d_k) >> 12))
lit_c = (base_c · i_c) >> 12
out_c = lit_c + (((atm_c - lit_c) * fade) >> 12)      (recorte 0..255)
```

| Medida | Resultado |
| --- | --- |
| Sombreados de vértice comparados | 506 844 |
| Coincidencias exactas (byte a byte) | **506 844 (100,00 %)** |
| Sombreados con color base ≠ 0 | 89 379 |
| Coincidencias exactas con base ≠ 0 | **89 379 (100,00 %)** |
| Fotogramas cubiertos | 764 |
| Materiales distintos | 8 con color base + el relleno `0` |

La coincidencia del 100 % incluye los recortes (`i_c>0x1000`, `i_c<0` no existe,
`out_c<0`/`>255`) y la niebla, y valida de paso el mapeo de salidas de §3. La
fórmula de S-29 queda **confirmada en ejecución**, no solo sobre el papel.

---

## 6. Colores que el original produce para el anfitrión

Con la luz capturada, los vértices de piel del anfitrión (color base
`0x301FBAE1` → `(225,186,31)`, R en el byte bajo) salen así en la sesión D:

| Medida (vértices de piel) | Valor |
| --- | --- |
| Triángulos sombreados | 2 077 |
| Vértices (3 por triángulo) | 6 231 |
| Colores distintos | 98 |
| Media | **(126,9 · 61,9 · 10,5)** |
| `i` equivalente medio | `(2310, 1363, 1386)` de 4096 |
| Luminancia p10 / p50 / p90 | 9 / 84 / 132 |
| Luminancia media / desviación | 75,5 / 43,4 |
| Vértices con R < 202 | **73,0 %** |
| Vértice mínimo / máximo | `(4,3,0)` / `(225,114,16)` |

Comparación con las medidas de píxel de S-27 (captura 1024×768 del fotograma
428) y con el port actual:

| Fuente | Valor |
| --- | --- |
| Piel del original, media de píxel (S-27) | `(151,81,22)`, p10/p50/p90 de luminancia 69/92/126 |
| Vértice capturado más cercano a esa media | `(156,84,22)` — error 8 |
| Vértice capturado más cercano a `(162,86,22)` | `(163,85,21)` — error 3 |
| Port actual (color plano) | `(224,186,30)` |

El **rango** de colores de vértice del original cubre la media de píxel medida y
su p50 cae en el p50 de la captura (84 frente a 92). La media de vértice es más
oscura que la de píxel porque la malla dibuja también caras ocultas —el 10 % más
oscuro son vértices de caras que el pintor tapa después—, mientras que el píxel
solo promedia lo visible. No es una diferencia de luz: es qué vértices llegan a
verse.

Frente a los píxeles, el port sigue siendo **1,48× / 2,30× / 1,36×** más claro
en R/G/B usando la media de S-27, y **1,76× / 3,01× / 2,86×** frente a la media
de vértice. El canal G es el que más se desvía, porque el original lo modula con
`i_G ≈ 0,33` mientras el port lo deja en el valor base.

---

## 7. Por qué el ambiente estático de S-29 quedaba refutado

Con `amb = (1856,1760,0)` y la luz capturada, **ningún** vértice de piel podría
bajar de:

```
(225·1856)>>12 = 101     (186·1760)>>12 = 79     (31·0)>>12 = 0
luminancia mínima = 0,299·101 + 0,587·79 = 76,6
```

Pero S-27 mide que el **10 %** de los píxeles de piel tiene luminancia **< 69**
(p10 = 69). Es decir: al menos una décima parte de la piel visible es más oscura
que el suelo que imponía el ambiente estático. Con `amb = (80,80,80)` el suelo
es `(4,3,0)` (luminancia 3) y la captura muestra exactamente ese mínimo. La
captura dinámica no solo aporta el dato que faltaba: **descarta** el valor
estático anterior.

---

## 8. Consecuencias para D2/D3 (esta sesión no implementa nada)

1. El contrato necesario ya está completo: color base por polígono, normal por
   vértice (byte `+6` del vértice de 12 B), `L`, `M`, ambiente `(80,80,80)`,
   atmósfera `(8,6,36)` del paso de actores y `fade`.
2. La fórmula que el port debe implementar es la de §5, con **tres** colores por
   triángulo y sin la tabla `min(2c,255)` en los actores.
3. La luz capturada es un valor **de la escena** de MAP7 con el anfitrión en su
   pose de espera; no es una constante del motor. Cualquier implementación debe
   seguir calculándola (luz del registro del nodo rotada por la matriz del
   objeto), no fijarla a estos nueve números.
4. La atmósfera del actor no es la del nivel: usar `(8,6,36)` en el paso de
   actores es parte del resultado, no un detalle.

No se ha tocado `actor_scene.c`, `actor.c`, `geometry.c` ni el renderer; no se
ha implementado el sombreado; D2/D3 **no** se declaran resueltos en esta sesión.

---

## 9. Lo que no se ha hecho

- No se ha modificado el ejecutable original, ni sus ficheros de nivel, ni la
  copia de trabajo más allá de ejecutarla.
- No se ha modificado el port: ni código, ni tests, ni assets, ni shaders,
  ni el tinte `0xFF633942` de S-28.
- No se han inventado valores: todos los de §0 salen de lecturas del proceso
  original en los puntos indicados; los colores de §6 son los que el propio
  motor escribió en `0x6474C0/0x6474C4/0x6474C8`.
- No se ha capturado un índice de fotograma: el trazador no lo expone. El
  vínculo con el fotograma 428 de S-27 es el ancla `(2850,175,22)` y la
  invariancia del juego de luces a lo largo de 2 600 fotogramas en tres
  sesiones distintas.
- No se ha grabado vídeo ni captura de pantalla en esta sesión; las capturas de
  referencia siguen siendo las de S-27/S-28.

---

## 10. Reproducibilidad

Material local (no se publica): `%TEMP%\s30\A.log` … `G.log` y los scripts de
análisis `parse.py`, `host.py`, `verify2.py`, `analyze_d.py`, `analyze_g*.py`,
`skin_stats.py`, `stats_d.py`, `material_stats.py`.

```bat
:: anfitrión + sombreado en la misma sesión
tracer.exe C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE C:\GEX_REZ\SMOKE_H4A %TEMP%\s30\G.log 80000 ^
  hw:43e1ba,45fae0,46acd0 1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D ^
  dump:0:0x48,0x4C ^
  dumpabs:6474C4:0;646860:0,2,4,6,8,A,C,E,10;646880:0,2,4,6,8,A,C,E,10;646BC0:0;647568:0;64755C:0;6468A0:0;647574:0;647560:0;646854:0 ^
  dumplimit:900000

:: verificación de la fórmula (salida en 0x46B6B1)
tracer.exe C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE C:\GEX_REZ\SMOKE_H4A %TEMP%\s30\D.log 80000 ^
  hw:43e1ba,46acd0,46b6b1 1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D ^
  dumpabs:6474C4:0;646820:0,2,4;646828:0,2,4;646830:0,2,4;646860:0,2,4,6,8,A,C,E,10;646880:0,2,4,6,8,A,C,E,10;646BC0:0;647568:0;64755C:0;6468A0:0;647574:0;647560:0;646854:0;6474C0:0;6474C8:0 ^
  dumplimit:900000

:: quién escribe ambiente y atmósfera
tracer.exe C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE C:\GEX_REZ\SMOKE_H4A %TEMP%\s30\E.log 45000 ^
  hw:43e1ba,460678 1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D ^
  watch:646BC0 watch:6468A0 dump:0:0 dumpind:0:4:0,4 dumplimit:6000

:: estructura de entorno (atmósferas +0x40/+0x44/+0x48)
tracer.exe C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE C:\GEX_REZ\SMOKE_H4A %TEMP%\s30\F.log 35000 ^
  hw:43e1ba,460678 1B,1B,1B,1B,0D,0D,28,0D,0D,20,0D ^
  dump:0:0,4,0x40,0x44,0x48,0x4C,0x4E dumpind:0:4:0,4 dumplimit:8000
```

```bash
wsl python3 "$TEMP/s30/verify2.py" "$TEMP/s30/D.log"   # 100 % de coincidencia
wsl python3 "$TEMP/s30/analyze_g.py"                   # anfitrión y piel, misma luz
wsl python3 "$TEMP/s30/stats_d.py"                     # colores por material
```

---

## 11. Estado del repositorio

`git status --porcelain` vacío al empezar; `HEAD` = `786c497ee25254dbf92c0af7c6b90aefaf83ad11`
(S-29). Esta sesión **solo** añade este informe y sincroniza los cinco
documentos de estado; no modifica código, tests ni assets. No cambia ningún
porcentaje público: MAP7 10/15 = 67 %, barra principal 10 % (1/10).
