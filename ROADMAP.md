# Hoja de ruta — Gex: Enter the Gecko REZengineered

Este documento presenta el plan del proyecto en lenguaje accesible. Los informes de investigación y resultados se encuentran organizados en el [índice de documentación técnica](docs/TECHNICAL_DOCUMENTATION_INDEX.md). El detalle técnico, los análisis históricos y las tareas de ingeniería inversa se conservan íntegros en el [archivo de la hoja de ruta técnica anterior](docs/archive/ROADMAP_TECHNICAL_2026-11-22.md), además de sus documentos especializados.

**Objetivo principal:** conseguir una primera versión nativa y jugable de *Gex: Enter the Gecko* para PC, basada en el comportamiento de la versión original y con un renderer Direct3D 11.

**Estado a 2026-12-20:** fundamentos nativos implementados; escenario MAP7 y menú en integración, ya con el **cielo original de 16 paneles dibujado en DX11** (S-15), el **chromakey del original modelado** (S-16), el **comportamiento dinámico auditado** (S-17), los **actores del menú dibujados en DX11** (S-18: anfitrión `tuxgex2_`, cuatro farolas, dos antorchas con flipbook y OVNI `dork____` con órbita medida) y su **fidelidad visual corregida** (S-19); gameplay todavía pendiente. S-20 audita `pcrecomp` como posible acelerador externo y concluye que **no se integra** (Gex es Glide-only y pcrecomp no implementa Glide); no cambia arquitectura ni porcentajes. S-21 audita la ruta de color de los actores (`0x471552`) y descarta la «tabla de color/luz de 256 entradas» de S-19 como paleta: la tabla `0x555158` es solo un LUT de brillo float `min(2i,255)` y el color se resuelve por vértice aguas arriba, así que tampoco cambia porcentajes. S-22 demuestra la fórmula de color por vértice de `FUN_0046AA14`/`FUN_0046ACD0` (tres luces Q12, matriz de color, ambiente y atmósfera) e identifica el `shade` como índice de la tabla estática de 244 normales `0x558800`. S-23 localiza el constructor real de la lista expandida: el objeto emite comandos por los métodos `+0x4C98`/`+0x4C9C` (`0x4258BD`/`0x425010`) y los encadena por profundidad en una tabla de `0x6000` B (`0x64FF00 + slot·0x6000`), y demuestra que el `payload` plano llega sin reordenar como `0xAARRGGBB` (corregido por S-25: el orden real es `0x00BBGGRR`, `byte0 = R`) mientras el texturado usa el gris `0x34808080` del registro UV; el grupo `0x301FBAE1` sigue abierto sin traza dinámica, así que no se toca el renderer ni cambian los porcentajes. S-24 localiza la matriz del nodo (`[obj+8]+0xE0` → `0x65CD60`, con `FUN_004046CC`/`FUN_0046DD40`) y el descriptor `obj+0x24`, demuestra que el byte `0x30` no mezcla alfa y acota el grupo `0x301FBAE1` al color base efectivo en ejecución (sin traza dinámica disponible), sin tocar el renderer. S-25 audita el cargador y el expansor de `tuxgex2_` y demuestra que el `payload` no cambia: el motor lo usa como `0x00BBGGRR` (`byte0 = R`) y el port como `0x00RRGGBB`, así que `0x301FBAE1` es naranja `(225,186,31)` en el original y cian `(31,186,225)` solo por el intercambio R/B; sin cambios de renderer ni de porcentajes. S-26 aplica la corrección en `actor_scene.c` (decodificación `0x00BBGGRR`, misma división entre 2 y misma tabla `min(2c,255)`), añade 545 comprobaciones de los siete grupos y deja la captura DX11 del fotograma 428 con los colores del motor; la corrección técnica está cerrada y la aceptación visual pendiente de revisión. S-27 audita la fidelidad visual del anfitrión con capturas reales y comparativas por región: demuestra que la camisa sale verde claro por una errata de un byte en el tinte (`0xFF636942` en lugar de `0xFF633942`) y que el resto de la diferencia es la falta de color por vértice (cada material del port tiene dispersión 0 frente a 11 761 colores de la piel en el original), separando lo que exige traza dinámica; es solo investigación, no toca código ni assets y no cambia porcentajes. S-28 aplica la corrección D1 de ese defecto: la constante pasa a `0xFF633942`, la camisa sale `(198,114,132)` y los 759 píxeles que cambian en la captura del fotograma 428 son exactamente la camisa, con los siete colores planos y el resto de actores idénticos; el tono queda a menos del 2 % del original y su luminancia un 8 % por debajo, diferencia que S-29 atribuye al color base/material y no a la luz (D2/D3). S-29 reconstruye, solo con lectura, la ruta completa de iluminación por vértice del anfitrión: fórmula Q12 de `0x46AA14`, tabla de normales `0x558800`, tabla de luces del nivel en `imagen+0x748` (8 registros de 64 B, hallazgo nuevo), ambiente real `(1856,1760,0)`, atmósfera `(20,20,90)`, `fade` nulo a la profundidad del actor y —dato que cambia el planteamiento de D2— la tabla `min(2c,255)` que el original **no** aplica al actor, mientras el port la aplica a todos los vértices y pinta `2*(payload//2)`, ~1,38× más claro en las partes planas. El veredicto es B: falta el valor dinámico de las luces y la matriz del fotograma 428 (índice `nodo+0x4F`), no obtenible sin traza; D2/D3 no se declaran resueltos y no se implementa nada. S-30 consigue por fin ese valor **dinámico**: con breakpoints de hardware sobre el original en marcha, en una misma sesión se traza el nodo del anfitrión (`0x45FAE0`, `(2850,175,22)`, `+0x4F = 0`) y el sombreado por triángulo (`0x46ACD0`), y se leen las luces y la matriz reales (`L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`), el ambiente `(80,80,80)`, la atmósfera del paso de actores `(8,6,36)` y `fade = 0`. La fórmula de S-29 reproduce el 100 % de la salida del motor (506 844/506 844 sombreados; 89 379/89 379 con color base distinto de cero) y corrige dos valores estáticos: el ambiente no es `(1856,1760,0)` y el actor no ve la atmósfera `(20,20,90)` del nivel sino `imagen+0x48 = (8,6,36)`. Veredicto A; el sombreado no se implementa en S-30. S-31 implementa por fin D2/D3 en la ruta del anfitrión `tuxgex2_`: Iluminación Q12 entera con la tabla de 244 normales `0x558800` (166 índices distintos en el anfitrión), registro de luz reconstruido de `imagen+0x748` con rotación por la pose 0 y luz adjunta, ambiente `(80,80,80)`, atmósfera del actor `(8,6,36)`, tres colores independientes por triángulo y bypass de `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT`; la suite completa queda en 31 bloques, 219 150 comprobaciones y 0 fallos, las capturas DX11 reales cambian solo el anfitrión (10 745 px frente a S-28) y farolas, antorchas, OVNI y nivel quedan intactos. La fidelidad visual sigue pendiente de revisión del usuario (el port queda más oscuro que el original; D4/D5/D6 y la base texturada S-28 frente a `0x808080` siguen abiertos) y los porcentajes no cambian. S-32 audita por fin, solo con lectura, las causas de esas diferencias: la pose estática del port (`actor_pose_gex.h`) coincide 40/40 con los fotogramas 410 y 443 del original y no con el 428; el original anima por subpartes (matriz raíz constante; bucle idle de 33 fotogramas con 32 poses; 245 poses distintas en 239..3224) y `orig_ref.png` corresponde al segmento 1440–1468 (mejor ajuste 1458); la escala 3/4 de `actor_scene.c:454-455` no está justificada (original ~433 px de alto, port 3/4 329 px, escala 1,0 449 px); la luz es constante (L/M de S-30, ambiente 80, atmósfera (8,6,36), fade=0) y la fórmula Q12 de S-31 es correcta. El brillo y el tono de camisa, cuello, pajarita y cabeza se explican por dos errores independientes en los texturados del anfitrión: base tinte S-28 `(198,114,132)` en lugar de la base real `[UV+0xC] = 0x808080`, y bypass de `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT` cuando el original aplica la tabla ×2 a los texturados (los planos ya son correctos). La reconstrucción controlada base × tabla da camisa brillante `(191,8 113,5 143,5)` con base real + tabla frente a `(193,2 113,5 140,0)` del original, y `(152,0 51,2 72,5)` con el tinte sin tabla de la ruta actual, que coincide con la captura DX11 real del port `(148,9 50,6 73,5)`; el tinte S-28 compensaba a medias la falta del ×2. Queda pendiente localizar la instrucción exacta del ×2 (traza propuesta) y se proponen correcciones P1–P4 sin implementar ni declarar resueltas hasta revisión y confirmación del usuario; sin cambios de código ni de porcentajes. S-33 implementa esas tres correcciones en la ruta del anfitrión `tuxgex2_`: (1) los 109 texturados usan la base real `[UV+0xC] = 0x808080` y conservan la tabla `min(2c,255)` tras Q12 (sin `GEX_EMIT_F_VERTEX_LIT`), los 506 planos mantienen payload crudo y bypass, y se retira el tinte S-28 de la ruta visible; captura DX11 real con camisa brillante `(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original; (2) se elimina la escala 3/4 y su ancla `kAnchor` (caja 446–451 px de alto, +3/+4 % sobre ~433 px del original); (3) nuevo reproductor por subpartes con datos reales de `MAP7.DFX` (`actor_anim_gex.h`: seno real `0x646c20`, 40 padres, 8 clips idle de 32/28/28/27/37/28/22/51 fotogramas, planificación BP 0–3224 y bucle idle del clip 0 extrapolado desde 3225), matemática Q12 con redondeo floor (`0x46fe16`/`0x46d6cc`/`0x4698b0`/`0x46999c`/`0x46d75f`), jerarquía `Mw`/`Pw` y raíz constante; el emulador con floor reproduce las 2 841 poses capturadas y aclara que 459–510 es el clip 7 (idle de 51 frames), no una T-pose. Pruebas: 31 bloques, 219 637 comprobaciones, 0 fallos (`test_actor_scene`: 3 163); capturas DX11 reales F1/F2 y 12 de F3 que cubren los 8 slots idle (443 idéntico a F2 428, 0 px; 428 vs 429 solo cambia el anfitrión y las llamas; 1458 reproduce la pose de `orig_ref.png` con residual de fondo/encuadre y de entonación sombreada). BP 410 no dibuja el anfitrión por la compuerta S-18 (<414), no modificada. La fidelidad visual **no se declara aceptada** hasta revisión del usuario y los porcentajes no cambian. El camino a la primera build jugable DX11 está en **10% (1/10 hitos completos)**; el criterio y la lista de hitos están en [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md).

## Estados

- ✓ **Implementado y verificado:** integrado y probado con evidencia.
- ◐ **Parcial / en desarrollo:** hay una parte funcional, pero faltan integración, cobertura o validación.
- ○ **Pendiente / planificado:** todavía no implementado.
- Ⅱ **Aplazado:** fuera del alcance activo por ahora.

## Etapas principales

### 1. Ingeniería inversa y documentación del original

**Estado: base de investigación establecida.**

Entender cómo funciona la versión original de PC: formatos, carga de niveles, cámara, renderizado, audio, entrada y lógica. Las conclusiones se documentan con su nivel de evidencia y se contrastan con el ejecutable original. Los ports antiguos de PC, incluidos los basados en 3DFX o desarrollados por el mismo estudio, se usan como referencias secundarias cuando ayudan a resolver dudas.

**Continuación:** cerrar las áreas que todavía requieren descompilación o validación dinámica con el entorno RE.

### 2. Fundamentos del port nativo

**Estado: implementados y probados.**

- Proceso y ventana nativos de Windows.
- Bucle de ejecución y reloj.
- Captura básica de teclado.
- Lectura, decodificación y streaming de audio, con salida DirectSound.
- Dispositivo, swapchain y pipeline de presentación Direct3D 11.

Esto es la infraestructura del port, no el juego completo.

### 3. Primer escenario: MAP7 y menú

**Estado: en integración.**

MAP7 es el escenario que aparece durante la presentación del menú original. Ya se han integrado y probado en GPU real:

- Carga de geometría y recorrido del escenario.
- Cámara original y trayectoria cinematográfica.
- Texturas, atlas, UV, color y mezcla.
- Modelos y rótulos principales del menú.
- Primitivas 2D reutilizables.
- Cielo original del nivel: 16 paneles, 768 triángulos, 41 texturas y sol, dibujado en DX11 (S-15).
- Topología 7×5 del cielo validada y chromakey del original modelado en la ruta de texturas (S-16).
- Comportamiento dinámico del menú auditado: llamas como flipbook de 5 texturas, cielo estático y pose idle del anfitrión (S-17).
- **Actores del menú dibujados en DX11 (S-18):** anfitrión `tuxgex2_` con su pose medida, cuatro farolas `slim____`, dos antorchas `tork____` con flipbook, y OVNI `dork____` con su órbita medida, su hueco de 14,57 s y su reaparición. `test_actor_scene` con 741 comprobaciones y capturas reales.
- **Fidelidad visual de los actores (S-19):** color plano en los tres vértices del triángulo, centinela de textura para los planos, orden del modelo en lugar de reordenar por bucket, ancla restaurada al origen de la pose, escala 3/4 (la pose trazada era la de la escultura), tinte medido de los texturados del anfitrión y llama de las antorchas con su pivote `+0x0C` y billboard de cara a la cámara. La caja del anfitrión queda en 150x330 px frente a 148x333 de la referencia; `test_actor_scene` con 768 comprobaciones y `test_actor` con 103. Sigue sin *depth buffer*: la oclusión se resuelve por orden.
- **Material, color e iluminación del actor (S-21, solo investigación):** se descarta que la tabla `0x555158` sea una paleta: es un LUT de brillo `min(2i,255)`. La interpretación inicial del campo `shade` quedó corregida por S-22; véase la rectificación del informe S-21. No se aplica una paleta aproximada: el color base sigue pendiente de reconstruir.
- **Fórmula de color por vértice y papel del `shade` (S-22, solo investigación):** se desensamblan `FUN_004258BD` y los evaluadores `FUN_0046AA14`/`FUN_0046ACD0` y se demuestra que el color es punto fijo Q12 por canal: `d_k=max(0,(L_k·n)>>12)`, `i_c=min(0x1000, amb_c+(Σ M[c][k]·d_k)>>12)`, `c_c=(base_c·i_c)>>12` y `c_c+=((atm_c−c_c)·fade)>>12`. La luz solo oscurece; la atmósfera es el único término que puede aclarar o teñir. El `shade` por vértice es un **índice de normal** sobre la esfera estática `0x558800` (244 vectores unitarios Q12), no un brillo. El constructor de los polígonos expandidos `instancia+8 → +0xE0` sigue sin localizar, así que no se implementa: el renderer queda intacto.
- **Constructor de la lista expandida y `payload → color base` (S-23, solo investigación):** se demuestra que la lista que consume el actor no es una tabla de 24 B en el modelo, sino una **lista de comandos** emitida por `FUN_004258BD`/`FUN_00425010` (métodos del objeto `+0x4C98`/`+0x4C9C`, instalados por `FUN_0043DC3A`) en el descriptor de comandos `obj+0x24` y encadenada por código de profundidad en una tabla de `0x6000` B (`0x64FF00 + obj->0x14·0x6000`, `0xC00` buckets). `FUN_00471E5F` carga la matriz de luz del nodo y el pivote, y `FUN_00471552` recorre subpartes y polígonos. El color base es el `payload` verbatim en los planos y el gris `0x34808080` del registro UV en los texturados; el orden de canales es `0xAARRGGBB` (sin permutación) y el byte alto `0x30`/`0x34` es alpha. El grupo `0x301FBAE1` no se explica con esa base multiplicativa, así que el renderer queda intacto.

- **Matriz del nodo y medición de la ruta de color (S-24, solo investigación):** `[obj+8]+0xE0` es un **puntero** a la matriz estática `3×3 int16` `0x65CD60`, instalada por `FUN_004046CC` y rellenada por `FUN_0046DD40`; `obj+0x24` es el descriptor de comandos del slot de doble búfer (`0x424B7F`). No hay medición dinámica disponible (REA sin Hopper/Ghidra/IDA; rizin solo Linux) y el byte `0x30` no activa mezcla alfa. El emisor por defecto es `FUN_00425010`, los 506 polígonos no texturizados usan tres colores por vértice con el `payload` como base y, con la atmósfera del nivel (`36,6,8` / `90,20,20`), el rojo no puede pasar de 90: el color base efectivo de `0x301FBAE1` no es el del fichero. El renderer queda intacto. **(Conclusión superada por S-25: el color base sí es el del fichero; la objeción del rojo ≤ 90 partía de canales intercambiados.)**

- **Cargador y expansor de `tuxgex2_` y origen del color base (S-25, solo investigación):** la tabla de relocalización de MAP7 (25 620 entradas) solo toca los 109 `polígono+8` de los texturados (punteros UV); los 506 colores no texturados llegan intactos a memoria y el emisor los copia verbatim a `0x6474C4` y a `cmd+8`. `FUN_0046ACD0` usa `0x6474C4/C5/C6` como R/G/B, así que el `payload` es `0x00BBGGRR` (`byte0 = R`): `0x301FBAE1` es naranja `(225,186,31)` en el motor y el cian `(31,186,225)` del port es el intercambio R/B. La mano original `(161,80,11)` es la base × `(0,716; 0,430; 0,355)`, factores ≤1, sin rampa de luz. No hay diferencia estructural entre los tres grupos. El renderer no cambia; el arreglo se propone como S-26.

- **Corrección del orden de canales del `payload` (S-26, renderer):** `actor_scene.c` decodifica ya `0x00BBGGRR` (`byte0 = R`, `byte1 = G`, `byte2 = B`) en `actor_payload_color`, conserva la división entre 2 y deja una sola compensación `min(2c,255)` en `geometry.c`. Los siete grupos del anfitrión recuperan el color del motor: `0x301FBAE1` pasa de cian a naranja, `0x309B6800` de naranja a azul y la cresta de azul a rojo. Regresiones: 545 comprobaciones nuevas (decodificación con límites y canales iguales o cero, pipeline completo y ausencia de los colores permutados); `port/build.ps1 test` con 0 fallos. Captura DX11 real a 960×540 en el fotograma 428 con el encuadre de S-24; aceptación visual pendiente de revisión del usuario. Sin cambios de porcentaje.

- **Traza de la iluminación por vértice del anfitrión (S-29, solo investigación):** ruta completa demostrada (`0x46AA14`: `d_k=max(0,(L_k·n)>>12)`, `i_c=min(0x1000, amb_c+(Σ M[c][k]·d_k)>>12)`, `c_c=(base_c·i_c)>>12`, mezcla de atmósfera por `fade`), normal cruda del vértice (`0x646820`) y no la de mundo de `0x46999C`, luces y matriz de color de un registro de 64 B (`FUN_0046056C`), tabla de luces del nivel en `imagen+0x748` (8 registros) y respaldo `(2364,-2364,2364)`/`(4095,2048,4095)`. Correcciones: ambiente `(1856,1760,0)` y atmósfera `(20,20,90)`. El anfitrión no está en la tabla de objetos y su índice `nodo+0x4F` es dinámico (constructor 0, luces por proximidad `0x4B87xx`). Además, el 86,1 % de los píxeles de piel medidos tienen R < 202, el mínimo que impondría `min(2c,255)`: el original no aplica esa tabla al actor. Veredicto B; sin tocar código ni porcentajes.

- **Captura dinámica de la iluminación del anfitrión (S-30, solo investigación):** con `tools/frame-trace/tracer.exe` (breakpoints de hardware, solo lectura) sobre el ejecutable EU, una sesión traza a la vez el nodo `(2850,175,22)` en `0x45FAE0` y el sombreado por triángulo `0x46ACD0`, y lee la luz real del fotograma: `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, ambiente `(80,80,80)`, atmósfera `(8,6,36)` y `fade = 0`. La piel recibe exactamente ese juego de luces y la fórmula de S-29 reproduce el motor en 506 844/506 844 sombreados (89 379/89 379 con base ≠ 0). Se documenta el contrato de `0x46ACD0` (un color por triángulo y tres normales → tres colores) y se corrigen dos valores estáticos: el ambiente real es `(80,80,80)` porque `FUN_00460678` lee `*(arg0+4)` (en ejecución `0A 0A 0A`), y el actor usa `imagen+0x48 = (8,6,36)`, no la atmósfera `(20,20,90)` de `+0x40` que restaura `0x43DE4A` para el paso de nivel. Veredicto A; no se toca código ni porcentajes y D2/D3 siguen pendientes de autorización.

- **Iluminación Q12 y color por vértice del anfitrión (S-31, renderer — D2/D3):** implementada en la ruta del anfitrión `tuxgex2_` con la fórmula de S-29/S-30, normales crudas de `0x558800` (244 entradas; 166 índices distintos en el anfitrión), luces y matriz reconstruidas de `imagen+0x748` (registro 0) con rotación por la traspuesta de la pose 0 y luz adjunta capturada, ambiente `(80,80,80)` y atmósfera `(8,6,36)`. El color base entra real (payload plano `0x00BBGGRR` o tinte S-28 deshecho `(198,114,132)`), se generan tres colores finales independientes por triángulo y `geometry.c` los copia sin `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT`; farolas, antorchas, OVNI y nivel no cambian (aislamiento de 642 triángulos ajenos). Suite completa: 31 bloques, 219 150 comprobaciones, 0 fallos. Capturas DX11 reales del fotograma 428/429 en 960×540, galería, ZIP, mapas de diferencias y recortes locales en `%TEMP%\s31\`; solo el anfitrión cambia frente a S-28 (10 745 px). La fidelidad visual **no se declara aceptada** hasta revisión del usuario; persisten D4/D5/D6, el encuadre/menú y la base texturada `0x808080` frente al tinte S-28. Sin cambios de porcentaje.

- **Animación original por subpartes del anfitrión `tuxgex2_` y cierre de materiales y escala (S-33, renderer):** implementación en la ruta del anfitrión de las tres correcciones demostradas por S-32. Fase 1: base real `[UV+0xC] = 0x808080` en los 109 texturados y tabla `min(2c,255)` tras Q12 solo en ellos; los 506 planos conservan payload crudo y bypass; se retira el tinte S-28 de la ruta visible; camisa brillante en captura DX11 real `(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original. Fase 2: se elimina la escala 3/4 de S-19 y `kAnchor`; caja de 446–451 px de alto (+3/+4 % sobre ~433 px del original; 3/4 daba ~329 px). Fase 3: `actor_anim_gex.h` generado de `MAP7.DFX` (seno real, 40 padres, 8 clips idle, planificación BP 0–3224) y reproductor `host_anim_*` con `Rx(e0)*Ry(e1)*Rz(e2)`, producto Q12 con `sar 12` y wrap int16, traslación `sar12(A*t)`, escala de columnas con redondeo floor, jerarquía `Mw[i]=mul(Mw[padre],L[i])`, `Pw[i]=Pw[padre]+sar12(Mw[padre]*t)` y raíz constante; BP≥3225 repite el bucle idle del clip 0 como extrapolación documentada; 459–510 es el clip 7, no una T-pose. Suite completa: 31 bloques, 219 637 comprobaciones, 0 fallos (`test_actor_scene`: 3 163). Capturas DX11 reales en `%TEMP%\s33\`: F1, F2 y 12 de F3 que cubren los 8 slots idle; F3 443 vs F2 428 = 0 px distintos; F3 428 vs F2 428 solo difiere en el anfitrión; 428 vs 429 cambia el anfitrión y las llamas del flipbook; 1458 alinea silueta y materiales con `orig_ref.png` con residual de fondo/encuadre y de entonación sombreada. Galería `%TEMP%\s33\galeria_s33.html` y ZIP `%TEMP%\s33_evidencias.zip` locales. La fidelidad visual **no se declara aceptada** hasta revisión del usuario; quedan la instrucción exacta del ×2, la ruta formal de redondeo x87, los overrides `obj+0xb8`, BP≥3225 y los slots 8–52. Sin cambios de porcentaje.

**Trabajo pendiente:**

- Reproducir la guirnalda de luces (no existe como geometría en MAP7; requiere evidencia nueva).
- Ajustar el encuadre con la cámara que usa el menú.
- Completar la presentación del televisor y otros elementos pendientes.
- Añadir *depth buffer* u oclusión para que los actores no tapen el nivel y el OVNI pueda pasar tras el televisor.
- Implementar navegación y selección funcional de las opciones.

El desglose técnico está en [D3D11_FIRST_SCENE_PLAN.md](docs/D3D11_FIRST_SCENE_PLAN.md), especialmente en sus últimas secciones.

### 4. Integración de la jugabilidad

**Estado: pendiente.**

Recuperar e integrar los sistemas que convierten la escena en un juego:

- Movimiento y control del personaje.
- Animaciones y estados.
- Física, colisiones y detección de suelo.
- Enemigos, objetos e interacciones.
- Eventos, scripts y lógica de nivel.
- Progresión y estado de partida.

La prioridad es comprender los sistemas comunes y reutilizarlos. No se pretende reconstruir cada nivel desde cero.

### 5. Primera versión jugable

<badge color="warning">Pendiente</badge>

Integrar los sistemas anteriores en una experiencia que pueda jugarse de principio a fin, con carga de nivel, controles, cámara, audio, colisiones y progresión suficientemente estables para pruebas.

**Este es el hito principal del proyecto.** No equivale todavía a una edición comercial terminada ni autoriza por sí mismo una distribución pública.

### 6. Modernización y pulido

**Estado: planificado.**

Una vez consolidada la experiencia original, abordar mejoras opcionales:

- Resoluciones modernas, 16:9 y ultrawide.
- Mandos actuales, reasignación, zonas muertas y vibración.
- Opciones gráficas, cámara y modos Original / Modern.
- Mejoras de ventana, DPI y multimonitor.
- Recursos HD opcionales, localización y voces.
- Introducción omisible y ajustes de calidad de vida.

La lista íntegra y sus dependencias están en [MODERNIZATION_GOALS.md](MODERNIZATION_GOALS.md). Ninguna mejora se considera implementada por estar descrita aquí.

## Próximos trabajos técnicos

El siguiente foco continúa siendo cerrar MAP7 y el menú antes de ampliar el alcance:

1. **Localizar el constructor de polígonos expandidos de los actores** (`obj[+8][+0xE0]`): seguir sus escritores, reconstruir `payload → color base`, demostrar el orden de canales y medir los parámetros de luz/atmósfera del fotograma 428. La fórmula Q12 ya está reconstruida en S-22, pero no se conecta al renderer hasta cerrar esta cadena.
2. Reproducir la guirnalda de luces solo si aparece una referencia que la sostenga.
3. Medir el encuadre exacto de la presentación del menú.
4. Resolver los detalles gráficos pendientes con evidencia, sin introducir cambios especulativos.
5. Completar la interacción del menú (incluido el parpadeo de START ya medido) y preparar la transición al primer nivel jugable.

La pose propia del anfitrión y el *depth buffer*/oclusión siguen siendo pendientes independientes; no deben confundirse con la colocación inicial de los actores, que ya se integró en S-18.

## Criterios de avance

- Un análisis o una hipótesis no cuentan como funcionalidad implementada.
- Una compilación correcta no sustituye una prueba de ejecución.
- Las tareas gráficas se validan con capturas reales y comparaciones cuando existe una referencia adecuada.
- Los porcentajes y su inventario están en [docs/PROJECT_STATUS.md](docs/PROJECT_STATUS.md).
- El estado técnico cronológico y los hallazgos completos permanecen en [PROJECT_STATE.md](PROJECT_STATE.md) y en los documentos enlazados desde él.

## Historial técnico conservado

La hoja de ruta anterior, con todas sus tareas, IDs, notas, dependencias, pruebas y registros detallados, se conserva sin recortes en [docs/archive/ROADMAP_TECHNICAL_2026-11-22.md](docs/archive/ROADMAP_TECHNICAL_2026-11-22.md). No se ha descartado trabajo histórico.
