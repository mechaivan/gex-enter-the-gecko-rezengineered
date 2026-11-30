# S-16 — Fidelidad visual de MAP7: chromakey, topología y límites demostrables

> **Sesión:** S-16 (plan de escena D3D11) · **Fecha:** 2026-11-30 ·
> **Rama:** `dev/gex` · **Alcance:** investigación con evidencia, implementación
> de lo demostrable en DX11 y documentación de lo que **no** se puede
> reconstruir con los datos disponibles.
>
> S-14 localizó el fondo del menú; S-15 lo integró y validó en GPU. S-16 parte
> de ese contrato cerrado y responde a las preguntas que quedaron abiertas:
> estrellas, guirnalda de luces, topología de los 7 paneles especiales,
> chromakey y encuadre. **No se ha modificado ningún ejecutable, asset ni
> fichero de la instalación original**: todo se ha leído en copia.

---

## 1. Resumen ejecutivo

1. **Chromakey: mecanismo resuelto e implementado, con un único cambio
   de 3 píxeles en MAP7.** El original fija `grChromakeyMode(1)` + `grChromakeyValue(0)` al
   arrancar el menú y el emisor por polígono lo conserva para todo formato que
   no sea ARGB_4444. La clave 0 descarta el texel **totalmente transparente**
   (alfa 0 y RGB 0), no cualquier negro. En MAP7 eso no recorta los rótulos del
   menú (todos sus texeles llevan el bit de alfa a 1) y sí marca el fondo de
   cinco sprites; en la captura final solo cambian **3 píxeles de 518 400**
   (el borde de una hoja del decorado, donde el original también recorta), sin
   ninguna otra diferencia. El port queda alineado con el original sin
   introducir regresiones.
2. **Topología de los 7 paneles especiales: cerrada.** Los 48 triángulos de
   cada panel son 24 celdas de una rejilla 7×5. La columna inicial del banco
   va **al final** en el panel 3 y **al principio** en los paneles 10–15; el
   resto es fila-mayor. La emisión de S-15 ya era correcta; ahora hay una
   prueba que lo verifica sobre los 16 paneles reales.
3. **Estrellas: no son geometría propia.** La clase `starz___` existe en el
   banco pero no está colocada entre los 151 objetos del nivel. Las estrellas
   del menú están pintadas en los tiles del cielo (`325..365`), que S-15 ya
   emite. No hay código nuevo ni geometría inventada.
4. **Guirnalda de luces: no existe en MAP7.** Ninguna de las 19 clases del
   nivel es de luces; `tvmenu__` tiene un único modelo de 8 vértices (una
   caja) y `tvbutn__` 20 modelos de 4/8 vértices. Ni la captura original ni la
   del port muestran guirnalda. Se documenta como **no reproducible** con la
   evidencia disponible y no se implementa.
5. **Encuadre: intacto.** La cámara validada en S-15 no se toca; la
   comparación ampliada de la zona del televisor mantiene la composición.

---

## 2. Entorno y método

| Elemento | Estado |
|---|---|
| Compilador | Clang 22.1.8 (`build.ps1`, targets `test` y `loop`) |
| Renderer | Direct3D 11 en GPU real (sin WARP en las capturas) |
| Datos | `MAP7.DFX` / `MAP7.VFX` leídos **en copia**, sin modificar |
| Análisis estático | REA 6.7.0 + Ghidra 12.1.4 sobre copia de `GEX3D.EXE` (Glide) |
| Fecha | 2026-11-30 |

S-16 **no repite** las investigaciones de S-14 (formato del banco, cadena del
cielo) ni de S-15 (matriz de emisión, vértices absolutos, descarte). Se apoya
en sus conclusiones y solo abre las cinco preguntas pendientes. Cada una se
cierra por evidencia positiva (código o datos) o negativa (ausencia
demostrada), nunca por aproximación.

---

## 3. Chromakey

### 3.1 Qué hace el original

El arranque del menú (`FUN_004634f8`) deja el estado global en
`grChromakeyMode(1)` y `grChromakeyValue(0)`. Después, el emisor por polígono
(`FUN_004659da`, entrada `0x465BC0`) consulta el **formato** del registro de
textura en tiempo de ejecución (campo `+0x0C`):

| Formato | Valor | Chromakey |
|---|---|---|
| ARGB_4444 | `0x0C` | **OFF** (la textura trae su propio alfa) |
| formato 0 | `0` | **OFF** (opaco) |
| YIQ_422 | `1` | **ON** |
| ARGB_1555 | `0x0B` | **ON** |

El estado se cachea en una global: el emisor solo llama a `grChromakeyMode`
cuando el valor cambia. Es decir, el chromakey **no** es una propiedad de la
textura sino del estado de Glide, y el emisor lo conmuta por polígono según el
formato.

### 3.2 Qué compara la clave

`grChromakeyValue` recibe un color de 32 bits y Glide lo reduce a la palabra de
16 bits que compara el pipeline de textura; la clave 0 es `0x0000`. El texel
se compara **ya expandido**, con su alfa:

- ARGB_1555: solo coincide la palabra `0x0000` (alfa 0 **y** RGB 0). Un negro
  con el bit de alfa a 1 (`0x8000`) es opaco y **no** se descarta.
- YIQ_422: no tiene canal alfa; se expande opaco y ningún texel iguala la
  clave.
- ARGB_4444: el chromakey está apagado y manda su propio alfa.

Esta lectura explica la captura original: la pantalla del televisor y la
ventana del decorado se ven **negras y opacas**, no recortadas. El fondo negro
de los rótulos del menú es original, no un artefacto del port.

### 3.3 Medición en MAP7

`MAP7.VFX` tiene 652 texturas: 350 YIQ_422, 199 ARGB_1555 y 103 ARGB_4444.

- **Rótulos del menú** (`600..603`, variante resaltada `604..607`): ARGB_1555
  de 64×64 con 2 612–3 275 texeles negros, pero con el **bit de alfa a 1 en
  los 4 096 texeles**. No se recortan.
- **Sprites con fondo transparente**: solo cinco texturas ARGB_1555 tienen
  texeles de palabra `0x0000`:

  | Textura | Tamaño | Texeles palabra 0 |
  |---|---|---|
  | 5 | 64×64 (2 048 usados) | 975 |
  | 403 | 32×32 | 984 |
  | 417 | 64×64 | 976 |
  | 418 | 64×64 | 686 |
  | 419 | 64×64 | 1 094 |

  Esos sprites van en el decorado del estudio; donde se dibujan con mezcla
  aditiva el negro no aporta nada, pero en las hojas el recorte sí se ve: la
  captura de partida tenía 3 píxeles de borde negro opaco donde el original
  deja ver el fondo. Ese es el único cambio de imagen de toda la sesión.
- **Cielo** (`325..365`, YIQ_422): sin canal alfa y sin texeles que igualen la
  clave; el cielo no se altera.

### 3.4 Implementación

| Fichero | Cambio |
|---|---|
| `port/include/gex/vfx.h` · `port/src/asset/vfx.c` | `gex_vfx_format_uses_chromakey(format)`: 1 para YIQ_422 y ARGB_1555; 0 para ARGB_4444 y desconocidos. Es la puerta única del motor para esta decisión. |
| `port/include/gex/vfx_texture.h` · `port/src/asset/vfx_texture.c` | El banco deja el recorte en el canal alfa: ARGB_1555 con palabra `0x0000` → alfa 0; el resto → 255; YIQ_422 → 255; ARGB_4444 conserva el alfa decodificado. |
| `port/src/render/d3d11_texture.c` | El atlas usa el alfa muestreado también para los formatos con chromakey (antes solo ARGB_4444). |

No se ha tocado el modo de mezcla: se sigue eligiendo por comando y por la
lista de texturas con alfa real del nivel (S-7). El chromakey solo aporta el
canal alfa de los texeles que el original descarta.

---

## 4. Topología de la rejilla 7×5

Cada panel BG tiene **35 vértices** y **48 triángulos**: 24 celdas (quads) de
una rejilla de 7×5, cada una partida en dos triángulos. El orden de los
vértices no es uniforme:

| Paneles | Disposición de la columna 0 | Índices |
|---|---|---|
| 0, 1, 2, 4–9 | fila-mayor | `v = fila*5 + col` |
| 10–15 | columna 0 **primero** | `v0..v6`; el resto `v7..v34` |
| 3 | columna 0 **al final** | `v28..v34`; el resto `v0..v27` |

Se validó con dos comprobaciones independientes:

1. Un volcado en Python reconstruye las 24 celdas de los 16 paneles con las dos
   diagonales posibles y exige que los 48 triángulos reales se usen una sola
   vez. Solo una disposición encaja por panel, y coincide con la tabla.
2. `port/tests/test_sky.c` incorpora la misma validación en C
   (`test_map7_grid_topology`): 16 paneles × 24 celdas, 48 triángulos por panel
   y la disposición esperada. **No se modifica la emisión de S-15**: ya emitía
   los triángulos correctos; el orden solo afectaba a la validación.

---

## 5. Estrellas y guirnalda: resultados negativos

### 5.1 Estrellas

El banco de clases de MAP7 incluye `starz___`, pero **no está colocado**: los
151 registros de objeto del nivel no lo referencian. Las estrellas que se ven
en el menú están **pintadas en los tiles del cielo** (`325..365`), que S-15 ya
emite con sus texturas originales. No hay geometría de estrellas que añadir.

### 5.2 Guirnalda de luces

- Las **19 clases** del nivel no incluyen ninguna de luces.
- `tvmenu__` tiene **un solo modelo** de 8 vértices (una caja).
- `tvbutn__` tiene 20 modelos de 4/8 vértices: rótulos y teclados.
- `tork____` es una antorcha de 23 vértices.
- Los 55 objetos `tvbutn__` se reparten en cuatro rótulos (coincidentes con
  `menu.c`), una rejilla-teclado, una banda vertical y tres sueltos.
- Ni la captura original (`s16_sw_menu.png`) ni la del port muestran
  guirnalda.

Conclusión: **la guirnalda no existe como geometría en MAP7**. No se
implementa ni se aproxima con luces o sprites inventados.

---

## 6. Encuadre

La cámara del menú no se ha tocado: es la validada en S-15 (trayectoria,
orientación y pose final). La comparación ampliada de la zona del televisor
(`s16_tv_orig.png` frente a la captura del port) mantiene la composición y el
tamaño relativo de los elementos. Cualquier diferencia restante es de
materiales o de contenido, no de encuadre.

---

## 7. Verificación

### 7.1 Pruebas

| Prueba | Resultado |
|---|---|
| `build.ps1 test` completo | **verde, exit 0** |
| `test_sky` | **564 comprobaciones, 0 fallos** (incluye la rejilla 7×5) |
| `test_vfx` | **3 636 comprobaciones, 0 fallos** (incluye chromakey) |
| Resto de la batería | sin fallos |

El test de chromakey comprueba la regla de formato, que los rótulos `600..604`
quedan opacos, que el cielo `325/326` queda opaco, que los cinco sprites con
palabra 0 recortan exactamente ese fondo y que ARGB_4444 conserva sus niveles
intermedios de alfa.

### 7.2 Capturas en GPU real

Mismo comando antes y después del cambio:

```
gexloop.exe --level MAP7.DFX --camera-path --menu --frames 900
            --screenshot <ruta>.ppm --screenshot-frame 880
```

- Captura de partida (HEAD de S-15): `s16_before.ppm` (960×540).
- Captura final (S-16): `s16_after2.ppm` (960×540).
- **Diferencia: 3 píxeles de 518 400**, los tres en el borde de una hoja del
  decorado (coordenadas 481-483, 130-136), que pasan de negro opaco al fondo:
  son texeles de palabra `0x0000` que el original recorta. El resto del frame
  es idéntico y no hay regresión: la pantalla del televisor sigue negra y
  opaca, la ventana sigue negra, los rótulos siguen legibles y las flores
  quedan limpias.

---

## 8. Alcance, límites y ByteMatch

- **No se ha tocado** ningún ejecutable, asset ni fichero de la instalación
  original; solo se han leído copias.
- **No se ha inventado** geometría, luces ni texturas. Lo que no está
  demostrado (guirnalda) queda documentado como no reproducible.
- **ByteMatch** no registra correspondencias nuevas: `vfx_texture.c` y
  `d3d11_texture.c` son implementaciones portables, no código byte a byte del
  original. La regla de formato se deduce del comportamiento medido, no de una
  copia de instrucciones.
- **Pendiente que sigue abierto:** el `u16` auxiliar del registro UV, los
  campos de objeto `+0x0C` y `+0x1E/+0x20`, y la presentación del televisor
  (contenido de la pantalla). Nada de ello bloquea la fidelidad actual.
- **Porcentajes:** MAP7 se queda en **10/15 (67 %)** y la barra principal en
  **10 % (1/10)**. S-16 cierra preguntas con evidencia, pero no añade un
  elemento visual nuevo verificado; subir el porcentaje sin ese criterio sería
  inflar el estado.
