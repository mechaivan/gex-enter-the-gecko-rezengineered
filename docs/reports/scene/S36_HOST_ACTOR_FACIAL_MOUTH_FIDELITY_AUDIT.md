# S-36 — Auditoría de fidelidad facial del anfitrión `tuxgex2_` de MAP7 en DX11: boca, hocico y causa del pico rojo

**Fecha:** 2026-12-23  
**Rama:** `dev/gex`  
**Naturaleza:** investigación y diagnóstico de solo lectura, con recaptura real del juego original y capturas DX11 reales del port; **sin cambios de código, geometría, texturas, UV, materiales, iluminación, animación, culling/buckets ni porcentajes**.  
**Alcance:** fidelidad facial del anfitrión `tuxgex2_` de MAP7 en el port DX11 frente al original, en concreto la boca (línea oscura fina con pequeño punto rojo en el original) y el contorno del hocico. No se tocan otros actores, escenarios ni el pipeline D3D11. La fidelidad visual **no se declara aceptada** hasta revisión del usuario; cualquier corrección propuesta queda **pendiente de aprobación** y no se implementa en S-36.

---

## 1. Resumen ejecutivo y veredicto

1. **La causa principal de la «cuña roja grande» era la pose de comparación, no un defecto del port.** La referencia histórica `orig_ref.png`, tomada como pose 1458 en S-32/S-33/S-35, es **píxel a píxel el fotograma real n=307** de la repetición del menú, y ese instante corresponde a la **pose trazada 1456**, no a 1458. La diferencia de dos fotogramas trazados cae en el giro rápido de la cabeza: en 1458 la mandíbula ya giró y expone una cuña roja que en 1456 queda casi oculta por los labios y la línea oscura.
2. **En la pose correcta 1456 la emisión D de S-35 reproduce la boca y el hocico del original**: línea oscura violácea fina, pequeño tramo rojo brillante (~8 px a 512×384 frente a 5 del original) y contorno del hocico alineado. La comparación a 512×384 da `acc 0,884` e IoU de máscara naranja `0,608` en 1456, frente a `acc 0,791` e IoU `0,565` en 1458; el rojo brillante baja de 23 px (1458) a 8 px (1456) y el rojo de transición de 35 a 19 px.
3. **Geometría, texturas, UV, materiales, iluminación y animación de la boca están íntegros y no explican la diferencia.** La boca son polígonos planos `0x05FF` sin textura ni UV (20 rojos `(172,0,0)`, 9 rojo oscuro `(190,54,54)`, 8 rosa `(187,95,95)`). La textura y el filtrado no intervienen en la boca; las 6 texturas del anfitrión pertenecen a ojos, camisa, cuello, pajarita y cabeza.
4. **El residuo que queda tras corregir la pose es de presentación/captura y de rasterizado fino, acotado a 1–2 px en el borde del rojo.** El original se grabó a 1024×768 con nGlide, coherente con un render interno 512×384 reescalado ×2 bilineal y cuantizado a 16 bits con dithering; el port renderiza nativamente a 960×540 y se normaliza por vecino más cercano. Al comparar a 512×384 —o al emular el degradado del original— la diferencia de la boca se reduce a unos pocos píxeles de borde. **No se demuestra ningún defecto de código en la emisión D de S-35.**
5. **Corrección mínima propuesta, sin implementar:** ninguna en el renderer, geometría, texturas, UV, materiales, iluminación, animación o buckets. La corrección es de **referencia y método de comparación**: usar la pose **1456** (o el entorno 1454–1456, ver §3.4) como referencia facial en lugar de 1458, y comparar a 512×384 o aplicar el mismo degradado a ambas imágenes. Queda **pendiente de aprobación del usuario** antes de tocar documentación normativa, pruebas o cualquier opción de captura.

---

## 2. Punto de partida y alcance

Se parte de lo ya demostrado en S-32, S-33, S-34 y S-35, sin repetirlo:

- **S-32/S-33:** el anfitrión está íntegro, con materiales texturizados corregidos (base real `0x808080` + tabla `min(2c,255)`), escala 1,0 y animación original por subpartes; `orig_ref.png` se venía asociando al segmento 1440–1468 con mejor ajuste 1458.
- **S-34:** la geometría del original (334 vértices, 615 polígonos = 506 planos + 109 texturados, 40 subpartes, 18 registros UV, 6 texturas) coincide con la del port; los defectos de S-32/S-33 eran de emisión (falta de descarte de traseras y de orden por buckets), no de geometría.
- **S-35:** se implementó en el anfitrión el descarte `det2d < 0` emite / `det2d >= 0` descarta y el orden por buckets `(z0+z1+z2)/12 + layer*2` (tabla `0xC00`, LIFO, lejos→cerca), con variantes A–D (`--actor-host-mode`, por defecto D). El pipeline D3D11 no cambió (`CULL_NONE`, sin depth buffer). La pose 1458 con cámara congelada 429 emite 315 polígonos, descarta 300 (290 traseras + 10 degeneradas), buckets `[153..207]`, `actor_triangles=771`.

La pregunta de S-36 era por qué en la ampliación facial de 1458 el port mostraba una cuña roja grande frente a la línea oscura fina con un pequeño punto rojo del original. S-36 **no modifica** nada de lo anterior: audita dónde están los polígonos de boca/hocico, qué textura/UV/color usan, si la pose/captura explica la diferencia y qué residuo queda.

---

## 3. Metodología: recaptura real del original y correspondencia de pose

### 3.1 Recaptura del original sin pérdidas

Se ejecutó el original `C:\GEX_REZ\GEX2\GEX3D.EXE` (MD5 `3198350EB398DB9A64771842D7781B4B`) con nGlide 2.10 y se grabó el escritorio con `ffmpeg -f gdigrab` a 15 fps, recorte 1024×768 en (0,0) de un escritorio 1920×1080. El lanzamiento y las pulsaciones se hicieron con `tools/frame-trace/tracer.exe` y las claves `1B×4, 0D, 0D, 28, 0D, 0D, 20, 0D` (el menú con el anfitrión aparece ~35–37 s tras el arranque; el ciclo de animación dura ≈14,4 s).

Sesiones grabadas:

| Sesión | Duración | Formato | Fotogramas | Uso |
|---|---:|---|---:|---|
| `desktop.mp4` | 38 s | H.264 | — | comprobación inicial de arranque/menú |
| `menu.mkv` | 13 s | FFV1 (sin pérdida) | 195 | primera captura del menú y del baile completo |
| `menu2.mkv` | 45 s | FFV1 (sin pérdida) | 675 | **fuente principal**: ciclo completo, 3 repeticiones del gesto de oler la flor |

De `menu2.mkv` se extrajeron los fotogramas `n_299.png`..`n_317.png` (1024×768) y se comprobó que el gesto de oler la flor se repite idéntico en los fotogramas **n=307, 523 y 656** (bucle ≈14,4 s). Las imágenes no se retocaron.

### 3.2 `orig_ref.png` es el fotograma real n=307

Comparación directa entre `orig_ref.png` (evidencia histórica de S-33) y `menu2.mkv` n=307:

| Región | Píxeles distintos | MAE | Observación |
|---|---:|---:|---|
| Cara `(660,200)–(760,290)` | **0** | **0,00** | idénticos píxel a píxel |
| Cabeza `(540,140)–(820,340)` | 744 | 0,25 | solo la llama de antorcha `x540..570` y la esquina `x810..819, y320..339` |
| Imagen completa 1024×768 | 47 002 | 0,89 | fondo/antorchas/menú, fuera de la cara |

El rojo brillante de la cara (`r>=150, g<40, b<40`) ocupa **10 px** en ambas imágenes, con la misma caja `(703,243)–(709,245)`. Por tanto `orig_ref.png` no es una pose sintética ni una captura de 1458: es exactamente el instante real n=307.

### 3.3 Correspondencia fotograma real ↔ pose trazada

Emparejando la máscara naranja del anfitrión a 512×384 (IoU con desplazamiento óptimo) entre los fotogramas reales n=299..317 y las 29 poses trazadas 1440..1468:

| Fotograma real | Pose trazada (mejor IoU naranja) | IoU naranja | Lectura |
|---:|---:|---:|---|
| n=303 | 1444 | 0,584 | inicio del giro hacia la flor |
| n=304 | 1447 | 0,662 | giro |
| n=305 | 1450 | 0,690 | tres cuartos |
| n=306 | 1454 | 0,663 | transición |
| **n=307** | **1456** | **0,687** | **`orig_ref.png`, boca casi cerrada** |
| n=308 | 1459 | 0,628 | empieza a abrirse el gesto |
| n=309 | 1462 | 0,629 | cabeza de perfil |
| n=310 | 1465 | 0,516 | cabeza hacia atrás/arriba |
| n=311 | 1468 / 1440 | 0,504 | cierre del bucle |

El paso es consistente: **≈+3 fotogramas del juego (~45 Hz) por cada fotograma capturado a 15 fps**. La correspondencia es robusta en la zona de interés n=303–309; en n=310–311 la máscara naranja pierde robustez porque la cabeza gira y queda menos piel visible.

### 3.4 Barrido de las 245 poses distintas frente a `orig_ref.png`

Barrido de las 245 poses distintas (239..3224) renderizadas con la emisión D simulada y la cámara de la captura, comparadas con `orig_ref.png` a 512×384 en la caja de boca `x334..365, y113..126` (máscara naranja para alinear; error de clases de color + error absoluto medio):

| Pose | acc | MAE | IoU naranja | R | r | d | o | other |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **1456** | **0,882** | **5,9** | **0,663** | **11** | **5** | **25** | **150** | **257** |
| 1450 | 0,862 | 9,5 | 0,621 | 31 | 0 | 0 | 150 | 267 |
| 1452 | 0,846 | 9,3 | 0,595 | 15 | 3 | 9 | 161 | 260 |
| 1454 | 0,842 | 7,3 | 0,616 | 7 | 5 | 25 | 156 | 255 |
| 1453 | 0,842 | 8,1 | 0,606 | 12 | 6 | 20 | 158 | 252 |
| 1457 | 0,828 | 7,4 | 0,632 | 16 | 6 | 30 | 150 | 246 |
| 1455 | 0,821 | 9,2 | 0,634 | 7 | 6 | 27 | 161 | 247 |
| 1459 | 0,786 | 10,9 | 0,523 | 39 | 0 | 17 | 147 | 245 |
| **1458** | **0,766** | **10,7** | **0,594** | **24** | **3** | **30** | **168** | **223** |
| 1446 | 0,656 | 39,9 | 0,185 | 7 | 0 | 0 | 147 | 294 |

El resto de poses queda en `acc <= 0,66` y `MAE >= 39`. La pose 1456 es la mejor en `acc`, `MAE` e IoU; **1458 no es la referencia correcta**. El ajuste subpíxel (offset de muestreo dentro del píxel) mejora aún más a 1456 (`ox=0,25, oy=0,25`: `acc 0,908`), y 1454 con desplazamiento horizontal también se acerca (`acc 0,896`, `R=5`), lo que indica que el instante real cae en el entorno 1454–1456 y que 1458 queda ya dos pasos trazados después del giro. La conclusión operativa es usar **1456** como referencia; 1458 sobreestima la apertura roja.

---

## 4. Geometría, superficies y materiales de boca y hocico

### 4.1 Modelo y subpartes

El anfitrión es el modelo íntegro de S-34: 334 vértices, 615 polígonos (506 planos `0x05FF` + 109 texturados `0x07FF`), 40 subpartes con partición exacta. Las subpartes faciales son 10–21 (bajo la cabeza, subparte 1):

- **Subpartes 10–13:** cuello/cabeza y base de la mandíbula.
- **Subpartes 14–19:** **mandíbula rígida** (cadena 14→15/16→17→18→19; 14 es pivote, 15–19 hijos). En la ventana 1452–1462 el ángulo relativo de sub14 frente a sub13 es constante **16,3°** (rango global del clip 0,70°–77,71°); el cierre de la mandíbula es un giro rígido común a 14–19.
- **Subparte 20–21:** interior/labios, ojos y piezas asociadas (20 incluye los polígonos oscuros/rosas de la boca y las texturas de ojos; 21 es hijo de 20).

La animación no cambia topología ni UV: en 1456 y 1458 los mismos polígonos están presentes. La diferencia visual entre ambas poses es la rotación de la mandíbula rígida y el consiguiente cambio de proyección/oclusión de los planos de boca.

### 4.2 Polígonos de boca: planos, sin textura ni UV

Los polígonos de boca/labios/interior son **todos planos** (`flags 0x05FF`, `layer=0`, sin registro UV ni textura). Sus grupos de color (payload crudo `0x00BBGGRR`, tras iluminación Q12 y sin tabla ×2 porque son planos) son:

| Grupo | Payload crudo | Color base `(R,G,B)` | Polígonos | Subpartes | Función visual |
|---|---|---|---|---|---|
| **RED** | `0x300000AC` | `(172,0,0)` | 351–354, 548–559, 573–576 (20) | 13/14/16/17/18/19 | interior/labios rojos; **575, 573, 552** son el tramo rojo visible |
| **darkred** | `0x303636BE` | `(190,54,54)` | 347, 561, 564–568, 571, 572 (9) | 13/14/20 | línea oscura (sombreada a violáceo/marrón) |
| **pink** | `0x305F5FBB` | `(187,95,95)` | 110, 111, 348–350, 560, 569, 570 (8) | 13/14/15/20 | labios/encía; sombreados a violáceo oscuro |

Ejemplos de color final tras Q12 en 1456 (`final` por vértice):

- `575` RED: `[(117,0,0), (172,0,0), (172,0,0)]` → rojo brillante.
- `561` darkred: `[(40,6,6), (28,6,15), (78,16,31)]` → línea oscura violácea.
- `349` pink: `[(42,17,41), (77,28,54), (28,11,26)]` → línea oscura violácea.
- `347` darkred: `[(78,16,31), (141,24,22), (40,6,6)]`.
- `560` pink: `[(42,17,41), (28,11,26), (27,11,26)]`.
- `348` pink: `[(27,11,26), (28,11,26), (39,11,11)]`.

Por tanto, la **línea oscura fina** del original no es una textura ni un contorno dibujado: es la superposición de polígonos darkred/pink sombreados (`561`, `349`, `347`, `560`, `348`) sobre los rojos (`575`, `573`, `552`). El **punto rojo pequeño** es la parte de los rojos que queda descubierta por los polígonos más cercanos en el orden de buckets.

### 4.3 Ganadores en la boca y solapes

En la pose 1456, en la caja de boca `x334..366, y112..128` (512×384), el render D simulado da estos ganadores rojos/rosados:

| Polígono | Color | Ganadores (px a 512) | Bucket en 1456 |
|---|---|---:|---:|
| 561 | darkred | 19 | 169 |
| 349 | pink | 17 | 164 |
| 575 | RED | 11 | 168 |
| 347 | darkred | 9 | 166 |
| 560 | pink | 6 | 168 |
| 348 | pink | 4 | 172 |

Solapes geométricos de `575` (triángulo rojo grande) a 512×384: con `561` **6,12 px²** (24,5 px² a 1024), con `349` 4,38 px², con `348` 7,18 px², con `573` 1,12 px², con `552` 0,38 px². El orden de buckets dibuja primero los buckets altos (lejanos) y después los bajos (cercanos): `349` (164), `347` (166), `575`/`560` (168), `561` (169), `348` (172) quedan repartidos de forma que `575` solo asoma como una cuña estrecha; `573` y `552` aportan el resto del tramo rojo. En 1458 la mandíbula ha girado y la proyección relativa de esos mismos planos cambia: `575` queda mucho más descubierto (23 px rojos brillantes a 512 y 35 px de transición roja frente a 5/6 del original).

Los polígonos naranjas del hocico y la mandíbula (p. ej. `563, 127, 128, 130, 100, 101, 124, 108, 109`, subpartes 13/14/15/20) tampoco tienen textura: son planos `(225,186,31)` sombreados. El contorno del hocico en 1456 coincide con el original en la comparación alineada (§6); en 1458 el giro de la mandíbula desplaza el labio inferior y el hocico lo justo para producir la «cuña» y el contorno más abierto.

**Conclusión de geometría/materiales:** no hay pérdida de polígonos, UV, color ni textura en la boca; no hay error de animación de mandíbula. La diferencia 1456/1458 es de **pose**, no de modelo.

---

## 5. Texturas, UV, filtrado y presentación

### 5.1 Texturas del anfitrión (ninguna en boca/hocico)

Las 6 texturas referenciadas por los 109 polígonos texturados del anfitrión, extraídas y decodificadas de `MAP7.VFX` (`dump_tex.exe`), son:

| Textura | Tamaño | Formato nominal Glide | Polígonos | Uso |
|---|---:|---|---:|---|
| T441 | 16×16 | 1 (YIQ_422) | 577, 578, 585, 586 | ojos (sub20) |
| T444 | 16×16 | 1 (YIQ_422) | 579, 580, 583, 584 | ojos (sub20) |
| T446 | 16×16 | 1 (YIQ_422) | 581, 582, 587, 588 | ojos (sub20) |
| T463 | 32×32 | 1 (YIQ_422) | 20, 21, 337 | camisa (sub10/11) |
| T465 | 32×32 | 12 (ARGB_4444) | 613, 614 | cuello/pajarita (sub1/10) |
| T319 | 4×4 | 12 (ARGB_4444) | 92 polígonos | cabeza/cuello y cuerpo (sub1/10/11/22/27) |

Todos los registros UV tienen `layer=0`, base `0x808080` y `bit15=0x34`; la lista completa está en `headtex_out.txt`. **Ningún polígono de boca, labios, interior ni hocico usa textura o UV**: son planos. Por tanto, ni el muestreo de textura, ni el filtrado de textura, ni el mipmapping, ni el formato/alfa de las texturas pueden explicar la diferencia de la boca. Las texturas solo afectan a ojos, camisa, cuello/pajarita y cabeza, fuera de la región de boca/hocico.

### 5.2 Presentación del original frente al port

La recaptura real muestra que el original sale a 1024×768 con un patrón compatible con:

- render interno de **512×384** reescalado **×2 bilineal** a 1024×768, y
- cuantización a **16 bits con dithering** (color efectivo de 5–6 bits por canal, con ruido ordenado en degradados).

El port DX11 renderiza nativamente a **960×540** y la captura se normaliza a 1024×768 recortando 720×540 y aplicando vecino más cercano. Comparar píxeles sueltos a 1024 entre una imagen bilineal+dithering y un render nativo normalizado por vecino más cercano **no es una comparación equivalente**: en rasgos de 1–2 px como el tramo rojo de la boca, el filtrado y la cuantización del original ensanchan/suavizan el borde y cambian el recuento de píxeles «rojo brillante»/«rojo de transición».

Prueba de emulación aproximada sobre la captura real del port 1456 (trabajar a 512, aplicar ×2 bilineal, cuantizar a RGB565 y volver a 512; no es una emulación exacta de nGlide, solo una comprobación de orden de magnitud):

| Imagen (512×384, caja boca `330..370 × 108..132`) | acc | R | r | d | o | other |
|---|---:|---:|---:|---:|---:|---:|
| Original real n=307 | — | 5 | 6 | 118 | 322 | 509 |
| Port D 1456 nativo a 512 | 0,884 | 8 | 19 | 107 | 305 | 521 |
| Port D 1456 512→bilineal ×2→RGB565→512 | 0,885 | 8 | 18 | 115 | 305 | 514 |

La emulación acerca `d` (107→115 frente a 118), `other` (521→514 frente a 509) y `r` (19→18), y deja el residuo concentrado en 3 px de rojo brillante (8 frente a 5) y ~12 px de transición roja (18 frente a 6) en el borde de `575`. Ese residuo es coherente con la fase exacta del gesto (el instante real cae entre 1454 y 1456), las reglas de rasterizado del original y la cuantización; **no hay evidencia de un error de emisión, material o textura**.

---

## 6. Comparación visual y cuantitativa

### 6.1 Capturas DX11 reales del port

Comando usado (960×540, 6 presents, captura en el fotograma 2, cámara congelada en la muestra 429, pose del anfitrión por `--actor-frame`, variante D salvo indicación):

```
gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path \
  --camera-path-freeze 429 --menu --textures-final --frames 6 \
  --screenshot <salida.ppm> --screenshot-frame 2 \
  --actor-frame <N> --actor-host-mode D
```

Se capturaron D en 1444, 1447, 1450, 1452, 1453, 1454, 1455, 1456, 1457, 1458, 1459, 1462, 1465 y 1468, y A/B/C/D en 1456. Las capturas se normalizaron a 1024×768 y se redujeron a 512×384 (promedio 2×2) para comparar con el original en su resolución efectiva.

### 6.2 Correspondencia real n ↔ port D a 512×384

Caja de boca `x330..370, y108..132` (960 px), alineación óptima por máscara naranja; `R/r/d/o/other` según `R>=120, g<40, b<40`; `r` 75–119; `d` 30–74; naranja `r>=150, g>=60, b<60, r>g`:

| Original | Port D | IoU naranja @desplazamiento | acc boca | Original R/r/d/o/other | Port R/r/d/o/other |
|---:|---:|---:|---:|---|---|
| n303 | 1444 | 0,553 @-1,-1 | 0,854 | 0/0/171/23/766 | 0/131/40/22/767 |
| n304 | 1447 | 0,582 @-1,-1 | 0,921 | 33/0/0/358/569 | 20/0/1/358/581 |
| n305 | 1450 | 0,622 @-1,-1 | 0,876 | 43/7/109/332/469 | 29/44/74/327/486 |
| n306 | 1453 | 0,583 @-1,-1 | 0,887 | 14/13/128/330/475 | 9/18/110/321/502 |
| **n307** | **1456** | **0,608 @-1,-1** | **0,884** | **5/6/118/322/509** | **8/19/107/305/521** |
| n308 | 1459 | 0,590 @-1,-1 | 0,839 | 37/5/192/221/505 | 25/84/102/208/541 |
| n309 | 1462 | 0,599 @-1,-1 | 0,626 | 19/2/442/26/471 | 23/306/150/47/434 |
| n310 | 1465 | 0,536 @-1,-1 | 0,333 | 1/2/721/24/212 | 7/597/116/22/218 |
| n311 | 1468 | 0,473 @-1,-1 | 0,305 | 3/2/745/27/183 | 8/634/109/24/185 |

La secuencia completa de gestos (n303–n311) está en `pose_pairs.png` (fila superior original real, fila inferior port D en las poses 1444–1468): reproduce el giro de cabeza, el hocico de perfil, el acercamiento a la flor y el cierre del bucle. En n309–n311 el anfitrión está de perfil/hacia atrás y la máscara naranja pierde solapamiento; la boca ya no es el rasgo dominante.

### 6.3 Contraste decisivo: `orig_ref` (n307) frente a las poses del port

| Port D | IoU naranja | acc boca | Port R | Port r | Port d |
|---:|---:|---:|---:|---:|---:|
| 1450 | 0,585 | 0,844 | 29 | 47 | 76 |
| 1453 | 0,569 | 0,883 | 9 | 18 | 110 |
| 1454 | 0,581 | 0,893 | 8 | 11 | 109 |
| 1455 | 0,584 | 0,863 | 5 | 20 | 116 |
| **1456** | **0,608** | **0,884** | **8** | **19** | **107** |
| 1457 | 0,587 | 0,864 | 13 | 13 | 112 |
| **1458** | **0,565** | **0,791** | **23** | **35** | **102** |
| 1459 | 0,494 | 0,794 | 25 | 24 | 89 |

(Original en la misma caja: `R=5, r=6, d=118, o=322, other=509`.) 1456 es la mejor correspondencia en IoU y la que menos rojo añade; 1458 es claramente peor (`acc 0,791`, `R 23`, `r 35`) y explica la mayor parte de la «cuña roja» observada en S-35.

### 6.4 Variantes de emisión, orden y mandíbula: descartadas como causa

Simulación a 512×384 con la misma caja de boca (original `R=5 r=6 d=27 o=142 other=268` en la caja pequeña `x334..365, y113..126`):

| Pose | Variante | acc | IoU naranja | R | r |
|---:|---|---:|---:|---:|---:|
| 1456 | **D (normal)** | **0,882** | **0,663** | 11 | 5 |
| 1456 | D FIFO intra-bucket | 0,882 | 0,663 | 11 | 5 |
| 1456 | C (solo orden) | 0,882 | 0,663 | 11 | 5 |
| 1456 | D ascendente | 0,743 | 0,574 | 33 | 23 |
| 1456 | B (solo descarte) | 0,734 | 0,576 | 46 | 23 |
| 1456 | A (sin descarte/sin orden) | 0,531 | 0,384 | 66 | 16 |
| 1458 | D (normal) | 0,766 | 0,594 | 24 | 3 |
| 1458 | D FIFO | 0,763 | 0,593 | 23 | 3 |
| 1458 | C | 0,766 | 0,594 | 23 | 4 |
| 1458 | D ascendente | 0,721 | 0,573 | 30 | 10 |
| 1458 | B | 0,699 | 0,572 | 44 | 10 |
| 1458 | A | 0,665 | 0,415 | 57 | 13 |

En capturas DX11 reales a 1024×768 en 1456 (máscara rosa e IoU; rojo brillante en caja grande): A IoU rosa 0,195 / 157 px rojo; B 0,366 / 115; C 0,700 / 15; D 0,710 / 14. Es decir, **el descarte y el orden de S-35 (D) son necesarios y correctos**; ni FIFO ni otro orden mejoran D, y A/B empeoran. El barrido de cierre de mandíbula en 1458 tampoco rescata la pose: con ángulo relativo 0° la boca se cierra pero la pose global sigue mal (`acc 0,634`); con el ángulo completo se queda en `acc 0,812`, aún por debajo de 1456 (0,882). No se propone tocar buckets ni mandíbula.

### 6.5 Galería de comparación (evidencias)

Todas las imágenes están en `%TEMP%\s36\` y empaquetadas en `%TEMP%\s36_evidencias.zip`; la galería navegable es `%TEMP%\s36\galeria_s36.html`.

- `pose_pairs.png` — original real n303..n311 (arriba) frente a port D 1444..1468 (abajo), 9 pares en el mismo recorte de cabeza.
- `zoom_orig_vs_port.png` — ampliación de boca/hocico: original | port D 1454 | 1455 | 1456 | 1457.
- `mouth_zoom10_1456.png` — zoom ×10 de la boca en 1456: original | port D 1456 | simulación D base | simulación con 561 encima (diagnóstico de orden).
- `orig_head_big.png` y `origcap/head_orig.png` — cabeza original ampliada (pose de oler la flor).
- `frame_panels.png`, `frames_grid.png` — paneles de la secuencia de boca del port y del original.
- `origcap/sheet_menu.png` — ciclo completo del menú original (frontal, tres cuartos, perfil, gesto de oler la flor).
- `origcap/sheet_head104.png` — rejilla de cabezas originales en múltiples ángulos (frontal, tres cuartos, perfil, giros).
- `origcap/n/n_303.png`..`n_311.png` — fotogramas reales completos.
- `portcaps/cap_D_<pose>_norm1024.png` — capturas DX11 reales normalizadas (1444..1468) y `cap_{A,B,C,D}_1456_norm1024.png`.
- `tex_sheet.png`, `tex_319.png`, `tex_441.png`, `tex_444.png`, `tex_446.png`, `tex_463.png`, `tex_465.png` — texturas del anfitrión extraídas de `MAP7.VFX`.

**Restricciones de la comparación visual:** el original se capturó en ejecución real del menú (cámara del menú en movimiento); el port con cámara congelada 429 y pose fija. Se comparó con la misma cámara/pose escalada y a 512×384 para neutralizar la diferencia de presentación; no se dispone de captura wireframe del original (el wireframe/polígonos se obtuvieron del modelo REA y de la simulación offline), y el fondo/encuadre y algunos elementos del menú (p. ej. el color de la flor) difieren por causas ajenas al anfitrión. Dentro de esas restricciones, el anfitrión en 1456 coincide en silueta de hocico, línea oscura y pequeño tramo rojo.

---

## 7. Hipótesis confirmadas y descartadas

| Hipótesis | Resultado | Evidencia |
|---|---|---|
| La referencia `orig_ref.png` era 1458 | **Descartada** | `orig_ref` = n307 exacto en la cara; n307 → pose 1456 (IoU 0,687); barrido de 245 poses: 1456 mejor (acc 0,882; 1458 0,766) |
| La «cuña roja» grande era un defecto de geometría/UV/textura de la boca | **Descartada** | boca = 37 planos sin textura (`R` 20, darkred 9, pink 8); geometría íntegra de S-34; sin UV en la boca |
| Error de materiales/iluminación en rojos/oscuros | **Descartada** | colores finales Q12 reproducen el rojo brillante (575) y la línea oscura (561/349/347/560/348); `final` coincide con la ruta de S-33/S-35 |
| Error de animación de mandíbula | **Descartada** | 14–19 es grupo rígido; ángulo 16,3° constante en 1452–1462; cerrar mandíbula en 1458 no mejora (acc 0,634) |
| Error de descarte de traseras u orden de buckets de S-35 | **Descartada** | D es la mejor variante (acc 0,882); C igual en 1456; A/B/ascendente/FIFO peor; D correcto también en capturas reales |
| Diferencia de pose 1456 vs 1458 | **Confirmada** | giro de mandíbula/oclusión de 575: 1458 expone 23 px rojos vs 8 en 1456 y 5 del original |
| Filtrado/upscale ×2 bilineal + dithering 16-bit del original y comparación a 1024 por vecino | **Confirmada como causa del residuo** | emulación 512→bilineal→565→512 acerca `d` 107→115 (orig 118) y `other` 521→514 (orig 509); residuo en borde de 1–2 px |
| Fase exacta del gesto / rasterizado del original | **Abierta, acotada** | subpíxel 1456 `acc 0,908`; 1454 desplazado `0,896`; residuo de 3–5 px rojo brillante sin causa de código demostrada |

---

## 8. Limitaciones

- **No se localizó el consumidor estático de la tabla de buckets `0xC00`** en `GEX3D.EXE` (limitación heredada de S-34/S-35); el orden implementado en S-35 se apoya en `0x425010` y en la validación visual/simulación D.
- **La resolución interna exacta y el filtro de nGlide no se extrajeron por RE**: la emulación 512×384→×2 bilineal→dithering 16 bits es una inferencia coherente con la captura, no una réplica exacta del estado Glide. La comparación cuantitativa principal se hace a 512×384 para reducir esa dependencia.
- **No hay wireframe capturado del original**: la identificación de polígonos y subpartes proviene de `MAP7.DFX`/REA y de la simulación D, contrastada con el port y las capturas reales.
- **El instante real n307 cae en el entorno 1454–1456**: el muestreo de 15 fps no garantiza que corresponda a un fotograma entero exacto de la traza; 1456 es la mejor correspondencia y 1458 queda descartada.
- **Capturas del original con cámara de menú en movimiento** y del port con cámara congelada 429; el fondo, la iluminación del escenario y otros elementos del menú (p. ej. la flor) no son idénticos y quedan fuera del alcance facial del anfitrión.
- **No se han realizado capturas nuevas de otras poses del original** fuera de las sesiones de menú grabadas; el barrido de 245 poses es offline sobre la traza de S-32/S-33.

---

## 9. Corrección mínima propuesta (sin implementar)

**No se propone ninguna corrección en código de render.** La emisión D de S-35, los materiales de S-33, la animación de subpartes, la geometría/UV y las texturas se mantienen sin cambios: la boca y el hocico en la pose 1456 ya reproducen al original dentro del residuo de presentación descrito.

La corrección mínima demostrada es de **referencia y método**:

1. **Referencia facial = pose 1456** (entorno 1454–1456), no 1458. En documentación, galerías y comparativas faciales debe usarse `--actor-frame 1456` y advertir que 1458 corresponde a un instante posterior del giro y no es la referencia de `orig_ref.png`.
2. **Comparar a 512×384** (o aplicar a ambas imágenes el mismo filtro ×2 bilineal + cuantización 16 bits) cuando se evalúen rasgos de 1–2 px como el punto rojo de la boca; a 1024×768 con vecino más cercano las diferencias de filtrado del original se amplifican y no deben interpretarse como defectos de geometría o material.
3. **No tocar** el orden de buckets ni la animación de mandíbula para «corregir» 1458: ninguna variante con respaldo REA mejora el resultado y D ya es la ruta correcta.

Queda **pendiente de aprobación del usuario** antes de modificar cualquier documento normativo, prueba o script de captura con esta referencia. Si el usuario desea una opción de captura o una nota en pruebas que fije 1456 como pose facial de referencia, se implementaría solo tras su visto bueno; S-36 no la implementa.

---

## 10. Archivos, reproducción y evidencias

**Cambios de S-36:** ninguno en `port/` ni en assets; solo documentación (informe S-36, `CHANGELOG.md`, `PROJECT_STATE.md`, `ROADMAP.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_DOCUMENTATION_INDEX.md`, `README.md`, `README_ES.md`). No se tocaron porcentajes ni `docs/PROJECT_STATUS.svg`. La suite de S-35 (31 bloques, 231 727 comprobaciones, 0 fallos) no se modificó ni se reejecutó en S-36 por no haber cambios de código.

**Reproducción de capturas del port:**

```
cd port
.\build.ps1 loop
build\gexloop.exe --level C:\GEX_REZ\GEX2\LEVEL\MAP7.DFX --camera-path ^
  --camera-path-freeze 429 --menu --textures-final --frames 6 ^
  --screenshot %TEMP%\s36\portcaps\cap_D_1456.ppm --screenshot-frame 2 ^
  --actor-frame 1456 --actor-host-mode D
```

**Evidencias locales (`%TEMP%\s36\` y `%TEMP%\s36_evidencias.zip`):**

- Capturas originales: `origcap/menu2.mkv` (675 fotogramas FFV1), `origcap/n/n_299.png`..`n_317.png`, `origcap/sheet_menu.png`, `origcap/sheet_head104.png`, `origcap/head_orig.png`.
- Capturas DX11 reales: `portcaps/cap_D_<pose>.ppm`, `portcaps/cap_D_<pose>_norm1024.png`, `portcaps/cap_{A,B,C,D}_1456_norm1024.png` y logs `run_*`.
- Paneles: `pose_pairs.png`, `zoom_orig_vs_port.png`, `mouth_zoom10_1456.png`, `orig_head_big.png`, `frame_panels.png`, `frames_grid.png`.
- Texturas: `tex_sheet.png`, `tex_319.png`, `tex_441.png`, `tex_444.png`, `tex_446.png`, `tex_463.png`, `tex_465.png`.
- Métricas y datos: `orangematch_out.txt`, `allposes_out.txt`, `lattice2_out.txt`, `w1456_out.txt`, `variants_out.txt`, `half_out.txt`, `portcmp_out.txt`, `modes1456_out.txt`, `subpix_out.txt`, `frames_out.txt`, `origframes_out.txt`, `mouthtab_out.txt`, `headtex_out.txt`, `pipe_out.txt`, `pairs_out.txt`.
- Scripts: `s36_orangematch.py`, `s36_allposes.py`, `s36_porthalf.py`, `s36_lattice2.py`, `s36_w1456.py`, `s36_variants.py`, `s36_modes1456.py`, `s36_subpix.py`, `s36_pipe.py`, `s36_pose_pairs.py`, `s36_verify307.py`, `s36_mouthtab.py`, `s36_order.py`, `s36_zoom10.py` (y `pngutil.py`, reutilizado de `%TEMP%\s35\`).
- Galería navegable: `galeria_s36.html`; ZIP: `%TEMP%\s36_evidencias.zip` (181 archivos, ~30 MB; excluye los vídeos de captura, `.ppm`, `.raw`/`.rgb` y `.pkl` pesados; verificado con `zipfile.testzip()` y comprobación de todas las referencias `src`/`href`).

Sin rutas personales ni archivos originales protegidos del juego en las evidencias: las capturas del original son fotogramas de la grabación de menú y las texturas ya usadas en S-34/S-35.

---

## 11. Estado y pendientes

- **S-36:** investigación completada y documentada; **pendiente de revisión del usuario y de aprobación** antes de cualquier cambio derivado. No se cierra visualmente.
- **S-35:** implementación D correcta y sin cambios; su comparación facial de 1458 queda corregida por S-36 (la referencia facial válida es 1456). El usuario ha aprobado el avance visual del anfitrión mostrado en las capturas revisadas de S-35; esa aprobación no equivale a validar todos los fotogramas ni cierra las diferencias residuales.
- **S-33:** avance visual aprobado por el usuario en las capturas revisadas; quedan documentados los residuales de tono de camisa/ojo y la validación de más poses.
- **Limitaciones abiertas:** consumidor estático de la tabla `0xC00` no localizado; filtro/resolución interna exactos del original no trazados por RE; sin wireframe del original; sin más poses del original fuera de las sesiones de menú.
- **Porcentajes sin cambios:** MAP7 10/15 = 67 %, barra principal 10 % = 1/10, fundamentos 100 % 7/7, audio 75 % 3/4, entrada 33 % 1/3, jugabilidad 0/6, modernización 0/26. `docs/PROJECT_STATUS.svg` no cambia.
