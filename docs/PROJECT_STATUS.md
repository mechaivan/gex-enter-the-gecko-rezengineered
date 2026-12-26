# Panel de progreso — metodología y datos

**Última revisión:** 2026-12-26  
**Rama de referencia:** `dev/gex`  
**Último hito incorporado:** S-36 (auditoría de solo lectura de la fidelidad facial del anfitrión `tuxgex2_` de MAP7 —boca y hocico— con recaptura real del original: `orig_ref.png` es píxel a píxel el fotograma real n=307, que corresponde a la pose 1456 y no a 1458; barrido de 245 poses con 1456 mejor (`acc 0,882`, MAE 5,9, IoU naranja 0,663) y 1458 en `acc 0,766`; boca = 37 polígonos planos sin textura ni UV (20 rojos, 9 rojo oscuro, 8 rosa) con línea oscura por superposición de darkred/pink sombreados; mandíbula = grupo rígido 14–19; 6 texturas ajenas a boca/hocico; capturas DX11 reales D 1456 `acc 0,884` (`R=8 r=19 d=107 o=305 other=521`) frente a original `R=5 r=6 d=118 o=322 other=509`, y 1458 `acc 0,791` (`R=23 r=35 d=102 o=276 other=524`); D/C/FIFO empatan y A/B/ascendente empeoran; emulación aproximada del degradado del original acerca `d` 107→115 y `other` 521→514; residuo de 3 px rojo brillante + ~12 px de transición atribuible a filtrado/cuantización/fase exacta/rasterizado, sin defecto de código demostrado; S-35 D correcta; corrección mínima propuesta sin implementar: referencia facial 1456 y comparación a 512×384 o con el mismo degradado; sin cambios de código ni porcentajes; ZIP íntegro de 184 archivos y comparativas principales revisados visualmente el 2026-12-26; la evidencia confirma que 1456 es la referencia facial adecuada y no demuestra un defecto de renderer; pendiente de aprobación final del usuario). S-35 (implementación en DX11 del descarte de caras traseras `det2d` —`<0` emite, `>=0` descarta— y del orden por buckets `(z0+z1+z2)/12 + layer*2` en tabla de `0xC00` LIFO lejos→cerca, solo para el anfitrión `tuxgex2_`, con variantes A–D y `--actor-host-mode`; sin z-buffer global ni cambios en nivel/menú/resto de actores/geometría/UV/materiales/iluminación/animación; pose 1458: 315 emitidos / 300 descartados, buckets `[153..207]`, `actor_triangles=771`; D frente a `orig_ref.png`: máscara rosa IoU 0,699 frente a 0,222 de A, 0,407 de B y 0,699 de C, región HOLE 100 % rosa (original 98,2 %), EXTRA 0 % rosa (original 1,9 %); B deja agujero oscuro en la camisa y C caras traseras de contorno; suite completa 31 bloques, 231 727 comprobaciones, 0 fallos; residuales de fondo/encuadre y tono de camisa/ojo heredados de S-33; sin cambios de porcentajes; avance visual aprobado por el usuario en las capturas revisadas; quedan pendientes la validación exhaustiva de más poses y la auditoría facial S-36; evidencias locales en `%TEMP%\s35\` y `%TEMP%\s35_evidencias.zip`). S-34 (auditoría de solo lectura de la integridad geométrica y la reconstrucción del modelo original del anfitrión `tuxgex2_`: geometría original íntegra y coincidente con el port (334 vértices, 615 polígonos = 506 planos + 109 texturados, 40 subpartes, 18 registros UV, 6 texturas, 0 índices inválidos; anomalías originales conservadas); los defectos visuales de S-32/S-33 son de render, no de geometría, UV, materiales ni animación: el emisor original `0x425010` descarta caras traseras (`det2d<0`) y ordena por buckets de profundidad en tabla de `0xC00` entradas LIFO, mientras el port emite los 615 polígonos en orden de modelo tras el sort del nivel y no tiene z-buffer; simulación A–F: D (culling + buckets descendentes) limpia con IoU 0,605 frente al original real, A (port) reproduce los defectos (0,159), B (solo culling) y E (buckets ascendentes) no bastan; 36,9 % de píxeles de silueta con ganador trasero en A; región HOLE 91,5 % rosa en el original real frente a 2,4 % rosa / 95,7 % oscuro en el port real; sin cambios de código ni porcentajes; diagnóstico pendiente de revisión/aprobación del usuario; evidencias locales en `%TEMP%\s34\` y `%TEMP%\s34_evidencias.zip`). S-33 (implementación en el anfitrión `tuxgex2_` de las tres correcciones de S-32: materiales texturizados originales con base real `[UV+0xC] = 0x808080` y tabla `min(2c,255)` tras Q12 solo en los 109 texturados —los 506 planos mantienen payload crudo y bypass—, camisa brillante en captura DX11 real `(191,5 113,4 140,1)` frente a `(193,2 113,5 140,0)` del original; escala 1,0 sin el 3/4 no justificado, caja 446–451 px de alto, +3/+4 %; animación original por subpartes con datos reales de `MAP7.DFX`: 8 clips idle, 40 padres, seno real, matemática Q12 con redondeo floor, jerarquía `Mw`/`Pw`, planificación BP 0–3224 y bucle idle del clip 0 extrapolado desde 3225; 443 idéntico a F2 428, 428 vs 429 solo cambia el anfitrión y las llamas, 1458 reproduce la pose de `orig_ref.png`; suite completa 31 bloques, 219 637 comprobaciones, 0 fallos; sin cambios de porcentaje; la fidelidad visual no se declara aceptada hasta revisión del usuario; evidencias locales en `%TEMP%\s33\`). S-28 (corrección D1 del tinte de la camisa del anfitrión: `GEX_ACTOR_HOST_TINT` pasa de `0xFF636942` a `0xFF633942` y la camisa sale `(198,114,132)` —rosa— en lugar de `(198,210,132)`; los 759 píxeles que cambian en la captura del fotograma 428 son exactamente la camisa, los siete colores planos conservan recuento y caja, y el tono queda a menos del 2 % del original. Código, 10 comprobaciones nuevas y suite en 0 fallos), publicado en `dev/gex` sin tocar `main`. S-29 publica la investigación, de solo lectura, de la iluminación por vértice del anfitrión: fórmula Q12, normales `0x558800`, luces del nivel en `+0x748`, ambiente `(1856,1760,0)`, atmósfera `(20,20,90)`, `fade` nulo en el fotograma 428 y prueba de que el original no aplica la tabla `min(2c,255)` al actor; veredicto B por falta del valor dinámico de las luces/matriz del fotograma. S-30 obtiene ese valor con el original en marcha: en una misma sesión, breakpoints de hardware en `0x45FAE0` (nodo `(2850,175,22)`) y `0x46ACD0` (sombreado) dan `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, ambiente `(80,80,80)`, atmósfera del paso de actores `(8,6,36)` y `fade = 0`; la fórmula de S-29 reproduce el 100 % de la salida del motor (506 844/506 844) y se corrigen el ambiente estático y la atmósfera del actor. Veredicto A. Sin cambios de porcentaje: MAP7 sigue en 10/15 = 67 % y la barra principal en 10 % = 1/10. S-31 implementa D2/D3 en la ruta del anfitrión `tuxgex2_`: iluminación Q12 entera con la tabla de 244 normales `0x558800` (byte `+6` del vértice; 166 índices distintos en el anfitrión), luces/matriz reconstruidas de `imagen+0x748` con rotación por la pose 0 y luz adjunta, ambiente `(80,80,80)`, atmósfera `(8,6,36)`, tres colores independientes por triángulo y bypass de `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT`; solo cambia el anfitrión y la suite completa queda en 31 bloques, 219 150 comprobaciones y 0 fallos. Sin cambios de porcentaje: MAP7 sigue en 10/15 = 67 % y la barra principal en 10 % = 1/10. La fidelidad visual de S-31 no se declara aceptada hasta revisión del usuario (el port queda más oscuro que el original; persisten D4/D5/D6, encuadre/menú y la base texturada `0x808080` frente al tinte S-28); el último hito de producto sigue siendo S-19 (fidelidad visual de los actores de MAP7). S-32 publica la auditoría de solo lectura que separa las causas: la pose estática del port (`actor_pose_gex.h`) coincide 40/40 con los fotogramas 410 y 443 del original y no con el 428, el original anima por subpartes (bucle idle de 33 fotogramas con 32 poses; 245 poses distintas en 239..3224) y `orig_ref.png` corresponde al segmento 1440–1468 (mejor ajuste 1458); la escala 3/4 de `actor_scene.c:454-455` no está justificada (original ~433 px de alto, port 3/4 329 px, escala 1,0 449 px); la luz es constante (L/M de S-30, ambiente 80, atmósfera (8,6,36), fade=0) y la fórmula Q12 de S-31 es correcta. El color texturado del anfitrión falla por dos errores independientes: base tinte S-28 `(198,114,132)` en lugar de la base real `[UV+0xC] = 0x808080`, y bypass de `min(2c,255)` con `GEX_EMIT_F_VERTEX_LIT` cuando el original aplica la tabla ×2 a los texturados (los planos ya son correctos); la reconstrucción controlada base × tabla da camisa brillante `(191,8 113,5 143,5)` frente a `(193,2 113,5 140,0)` del original y confirma que la captura real del port `(148,9 50,6 73,5)` sigue la ruta de tinte sin tabla. Sin cambios de código ni de porcentaje: MAP7 sigue en 10/15 = 67 % y la barra principal en 10 % = 1/10. Correcciones P1–P4 propuestas, no implementadas ni declaradas resueltas hasta revisión y confirmación del usuario; evidencias locales en `%TEMP%\s32\`.

Este documento es la fuente de verdad del panel [`PROJECT_STATUS.svg`](PROJECT_STATUS.svg). Los informes técnicos y auditorías se organizan por línea de trabajo en el [índice de documentación técnica](TECHNICAL_DOCUMENTATION_INDEX.md). Los porcentajes por subsistema describen **listas de entregables delimitadas**; la barra principal mide hitos completos hacia una primera build jugable DX11. Ninguna cifra representa tiempo invertido ni una predicción de fechas.

## Cómo leer el panel

- **Implementado y verificado:** el entregable está integrado y cuenta con pruebas o ejecución real documentada.
- **Parcial / en integración:** existe una parte funcional, pero queda validación, cobertura o integración necesaria.
- **Pendiente / planificado:** todavía no está implementado.
- **Aplazado:** fuera del alcance activo por decisión expresa.

Los colores del SVG acompañan al texto; el estado nunca depende solo del color.

## Porcentajes y fórmula

Cada área tiene un inventario cerrado de entregables de alcance comparable. Cada entregable cuenta una vez:

`porcentaje = 100 × entregables implementados y verificados / entregables definidos`

Se redondea al entero más próximo. Los elementos parciales se muestran por separado y **no suman** al numerador. Los elementos planificados permanecen en el denominador. No se suman las áreas para crear un porcentaje global: sus alcances son distintos y algunas capacidades sirven de base a más de un subsistema.

## Camino a la primera versión jugable DX11

<badge color="info">10% · 1/10 hitos completados</badge>

Esta es la barra principal del dashboard: mide el camino hasta una primera build que permita arrancar el port, entrar desde el menú a un nivel, controlar al personaje y jugar una sección funcional con colisiones y audio. **No mide cuánto renderer se ha programado ni el porcentaje de juego original reconstruido.**

Se usa un criterio conservador de hitos completos: cada hito cuenta 1 punto cuando está integrado y verificado; los hitos parciales no suman. El porcentaje es `hitos completados / 10 × 100`.

| # | Hito necesario para la primera build jugable | Estado |
|---:|---|---|
| 1 | Runtime nativo, ventana y presentación D3D11 en GPU real | ✓ Completado |
| 2 | Escena inicial y presentación del menú reconstruidas y verificadas | ◐ Parcial: MAP7, cámara, geometría, texturas y elementos de menú funcionan; faltan fidelidad visual y encuadre |
| 3 | Menú funcional: navegación, selección y transición a partida | ○ Pendiente |
| 4 | Carga y presentación del primer nivel de gameplay | ○ Pendiente |
| 5 | Control del personaje y movimiento jugable | ○ Pendiente |
| 6 | Animaciones y estados del personaje integrados | ○ Pendiente |
| 7 | Física, suelo y colisiones funcionales | ○ Pendiente |
| 8 | Enemigos, objetos e interacciones esenciales | ○ Pendiente |
| 9 | Lógica y eventos necesarios para completar una sección del nivel | ○ Pendiente |
| 10 | Audio integrado y prueba de principio a fin de la primera sección jugable | ○ Pendiente |

El 10% indica que está cerrado el primer hito de infraestructura; **quedan nueve hitos por cerrar**. El hito 2 está muy avanzado técnicamente, pero no se cuenta hasta completar sus criterios. Esta barra se actualizará solo al cerrar hitos, por lo que puede avanzar en saltos.

## Estado por áreas

| Área | Resultado | Desglose |
|---|---:|---|
| Fundamentos del port | **100% · 7/7** | Base nativa, audio base, bucle, ventana, dispositivo, swapchain y pipeline de presentación |
| Escenario y gráficos MAP7 | **67% · 10/15** | 10 completos, 2 parciales, 3 pendientes |
| Audio del juego | **75% · 3/4** | Lectura, decodificación/streaming y salida DirectSound; integración del contenido real en gameplay pendiente |
| Entrada y controles | **33% · 1/3** | Captura de teclado en Win32; mapeo de juego y mandos modernos pendientes |
| Sistemas de jugabilidad | **0% · 0/6** | Personaje, animaciones, físicas/colisiones, enemigos/objetos, lógica de niveles y progresión/guardado |
| Modernización de usuario | **0% · 0/26** | Objetivos M-01…M-26 (26 mejoras propuestas); ninguno declarado completado como función de usuario |

Estas cifras son una instantánea del alcance que se define debajo. Si cambia el inventario, se documentará el cambio y su efecto en los porcentajes. Los objetivos aplazados X-01/X-02 no forman parte del denominador de modernización.

## Inventario que respalda los porcentajes

### Fundamentos del port — 7/7

1. Lector del contenedor de audio SLAG.
2. Decodificador IMA ADPCM, streaming y reproductor con backend inyectable.
3. Salida de audio DirectSound.
4. Bucle nativo de frames y planificador.
5. Proceso Win32, ventana, reloj y captura de eventos de teclado.
6. Dispositivo Direct3D 11 y swapchain DXGI.
7. Pipeline D3D11 con presentación real en GPU.

El 100% se limita a estos fundamentos. No significa que el juego original esté integrado o sea jugable.

### Escenario y gráficos MAP7 — 10/15

**Implementados y verificados (10):**
1. Trayectoria y orientación de cámara original de MAP7.
2. Emisión de geometría del nivel y proyección reproducidas.
3. Lectura VFX y decodificación de los formatos de textura utilizados.
4. Conversión de geometría y recursos de malla para D3D11.
5. Atlas con cobertura de las texturas del vuelo, del cielo y del menú.
6. Escala UV, conversión de color y mezcla por comando corregidas.
7. Escena MAP7 dibujada en GPU real con la cámara del juego.
8. Actor del menú, modelos de botones y rótulos integrados; S-18 añade el
   anfitrión `tuxgex2_` con pose medida, cuatro farolas, dos antorchas con
   flipbook y el OVNI `dork____` con órbita medida. S-19 corrige su fidelidad
   visual: color plano en los tres vértices, centinela de textura, orden del
   modelo, ancla y escala 3/4 del anfitrión, tinte medido de sus texturados
   (caja 150x330 px frente a 148x333 de la referencia), y pivote y billboard de
   la llama de las antorchas.
9. Primitivas 2D reutilizables y capa de fondo conectada (S-13).
10. Cielo original de MAP7 integrado en DX11: 16 paneles, 768 triángulos,
    41 texturas y sol, con pruebas y capturas reales (S-15).

**Parciales (2; no suman al porcentaje):**
11. Parser DFX: ruta necesaria implementada, alcance global y validación completa aún abiertos.
12. Recorrido BSP: estructura, visibilidad y emisión integradas; queda cerrar la validación dinámica integral.

**Pendientes (3):**
13. Encuadre exacto de la cámara al presentar el menú.
14. Detalles visuales restantes: pantalla inferior del televisor, guirnalda de luces, patrón de hierba y polígono pendiente.
15. Navegación e interacción funcional del menú y selección de opciones.

S-16 cierra dos preguntas de las listas anteriores sin mover el recuento: el
**chromakey del original** queda modelado en la ruta de texturas (regla medida
sobre el ejecutable Glide y sin regresiones: solo el recorte esperado de 3
píxeles) y la **topología 7×5** de los paneles del cielo queda validada sobre
los 16 paneles reales. Las estrellas del menú proceden de los tiles del cielo
y la guirnalda de luces no existe como geometría en MAP7, así que el criterio
14 sigue pendiente por la pantalla del televisor y el resto de detalles, no
por la guirnalda.

S-17 tampoco mueve el recuento: audita el movimiento real del menú y añade un
**módulo portable de flipbook** probado (144 comprobaciones), pero no un
elemento visual nuevo verificado en pantalla. Quedan demostrados el ciclo de 5
de las antorchas, el cielo estático (sin UFO), la figura central inmóvil y la
pose idle del anfitrión; el dibujo de los actores sigue bloqueado por su
colocación, que el motor construye al cargar y no está en el `.DFX`.

S-18 **corrige** aquella lectura: el OVNI existe (`dork____`) y el anfitrión es
`tuxgex2_` con 40 subpartes. Los actores ya se dibujan en DX11 y la colocación
de farolas, antorchas y OVNI sale de la tabla de objetos del `.DFX`; solo el
ancla del anfitrión es una reconstrucción declarada. El recuento **no cambia**
(10/15): los actores entran en el entregable 8, que ya estaba contado, y el
encuadre exacto del menú (entregable 13) sigue abierto. Quedan pendientes el
ciclo completo del idle, el *depth buffer* y la navegación funcional.

S-21, S-22, S-23, S-24 y S-25 tampoco mueven el recuento: son investigación
sobre la ruta de color del actor. S-21 descarta la «tabla de color/luz de 256
entradas» como paleta (es un LUT de brillo `min(2i,255)`, ya reproducido en
`geometry.c`) y S-22 demuestra la fórmula real de color por vértice —tres luces
Q12, matriz de color, ambiente y atmósfera, todo punto fijo— e identifica el
`shade` como índice de la esfera de normales `0x558800`, no como brillo. S-23
localiza ese constructor (lista de comandos emitida por `+0x4C98`/`+0x4C9C` en
una tabla de orden por profundidad por objeto). S-24 demuestra que la matriz del
nodo es el puntero estático `0x65CD60` (`FUN_004046CC`/`FUN_0046DD40`), cierra
la vía de medición dinámica disponible y descarta la mezcla alfa del `0x30`.
S-25 audita el cargador y el expansor: la tabla de relocalización solo toca los
109 `polígono+8` texturados y los 506 colores no texturados llegan intactos a
memoria; el emisor copia el `payload` verbatim y `FUN_0046ACD0` lo usa como
R/G/B, así que el orden real es `0x00BBGGRR` (`byte0 = R`) y `0x301FBAE1` es
naranja `(225,186,31)`: el cian `(31,186,225)` del port es el intercambio R/B.
Con eso, el color base deja de estar pendiente y el arreglo del canal se aplica
en S-26: `actor_scene.c` decodifica `0x00BBGGRR`, conserva la división entre 2 y
la tabla `min(2c,255)` una sola vez; las capturas DX11 del fotograma 428
muestran los siete grupos en los colores del motor. La corrección técnica queda
cerrada; la aceptación visual sigue pendiente de revisión del usuario. S-27
audita la fidelidad visual con capturas reales y comparativas por región, y
separa por fin las tres causas: la camisa verde claro es una **errata de un byte**
en el tinte (`0xFF636942` en lugar de `0xFF633942`), el resto del color es la
**falta de color por vértice** (dispersión 0 por material frente a 11 761 colores
en la piel del original) y la escala 3/4 / el orden sin z-buffer son defectos
aparte ya documentados. S-28 aplica la corrección de material: la constante pasa
a `0xFF633942` y la camisa sale `(198,114,132)`, rosa, con 759 píxeles cambiados
en la captura del fotograma 428 que son exactamente la camisa y con el tono a
menos del 2 % del original; es el único cambio de la sesión, con 10
comprobaciones nuevas y la suite en 0 fallos. S-29 cierra la investigación de la
iluminación por vértice del anfitrión: fórmula Q12, normales `0x558800`, luces
del nivel en `imagen+0x748`, ambiente `(1856,1760,0)`, atmósfera `(20,20,90)` y
`fade` nulo en el fotograma 428; además demuestra que el original **no** aplica
la tabla `min(2c,255)` al actor, mientras el port la aplica a todo y pinta
`2*(payload//2)`, ~1,38× más claro en las partes planas. Veredicto B: falta el
valor dinámico de las luces y la matriz (índice `nodo+0x4F`), así que D2/D3
siguen pendientes y no se implementa nada. S-30 cierra ese dato con una captura en ejecución: en una misma sesión se traza el nodo del anfitrión (`0x45FAE0`, `(2850,175,22)`, `+0x4F = 0`) y su sombreado por triángulo (`0x46ACD0`), y se leen las luces `L=(-2263,3029,1570,-1567,-3449,-1555,1472,-2718,2913)`, la matriz `M=(4096,1381,4080,2377,1108,1968,1525,2746,688)`, el ambiente `(80,80,80)`, la atmósfera `(8,6,36)` y `fade = 0`. La fórmula de S-29 reproduce el 100 % de la salida del motor (506 844/506 844 sombreados; 89 379/89 379 con base ≠ 0), y la captura refuta dos valores estáticos: el ambiente real es `(80,80,80)` (`FUN_00460678` lee `*(arg0+4)`, no `imagen+0x00`) y el actor usa la atmósfera `imagen+0x48 = (8,6,36)`, no `(20,20,90)`. Veredicto A; el sombreado no se implementa en S-30. S-31 implementa por fin D2/D3 en la ruta del anfitrión `tuxgex2_`: fórmula Q12 entera (`d_k=max(0,sar12(L_k·n))`, `i_c=min(0x1000, amb_c+sar12(Σ M[c][k]·d_k))`, `lit_c=sar12(base_c·i_c)`, mezcla de atmósfera por `fade`), normal cruda del byte `+6` en la tabla de 244 entradas `0x558800` (166 índices distintos sobre 334 vértices, máximo 241), luces y matriz reconstruidas de `imagen+0x748` (registro 0) con la traspuesta de la pose 0 y la luz adjunta capturada (`(-3042,549,2913)`, escala 4096, color `(255,123,43)`; sin luz adjunta `L2`/`M3` quedan del registro), ambiente `(80,80,80)` y atmósfera `(8,6,36)` desde `imagen+0x48`, `fade=0`. El color base entra real: payload plano `0x00BBGGRR` sin dividir o tinte S-28 deshecho `(198,114,132)`; la base real `[UV+0xC]=0x808080` se valida pero no se usa como base visible (limitación declarada). Se generan tres colores finales independientes por triángulo y `geometry.c` los copia sin `min(2c,255)` con el nuevo flag `GEX_EMIT_F_VERTEX_LIT`; farolas, antorchas, OVNI y nivel no cambian (aislamiento de 642 triángulos ajenos). Suite completa: 31 bloques, 219 150 comprobaciones, 0 fallos. Capturas DX11 reales 960×540 del fotograma 428 y 429 (cámara congelada en la muestra 429), galería HTML, ZIP, mapas de diferencias, recortes y muestras RGB en `%TEMP%\s31\` (no publicados): solo el anfitrión cambia frente a S-28 (10 745 px, bbox `x[516..620] y[197..428]`, 0 fuera) y 429 vs 428 solo anima llamas/antorchas (642 px). La fidelidad visual **no se declara aceptada** hasta revisión del usuario: el port queda más oscuro que el original y persisten D4 (pose/escala), D5, D6, encuadre/menú y la base texturada S-28 frente a `0x808080`. No cambia el recuento de porcentajes.

### S-32 a S-36: anfitrión del menú — pose, materiales, geometría, render y auditoría facial (2026-12-17 a 2026-12-23)

- **S-32 (auditoría):** separó pose, escala, iluminación y materiales. La pose original se anima por subpartes; la escala 3/4 no tenía respaldo; la iluminación Q12 estaba bien y los 109 polígonos texturados necesitaban la base real `0x808080` y la tabla `min(2c,255)`.
- **S-33 (implementación):** aplicó esos hallazgos solo al anfitrión `tuxgex2_`: materiales texturados originales, escala 1,0 y animación por subpartes con datos de `MAP7.DFX`. Suite: 31 bloques, 219 637 comprobaciones, 0 fallos.
- **S-34 (auditoría geométrica):** confirmó que el modelo original y el port coinciden (334 vértices, 615 polígonos, 40 subpartes). La causa de los defectos restantes era el render: faltaban descarte de caras traseras y orden por buckets de profundidad.
- **S-35 (implementación DX11):** incorporó ambas operaciones solo en la emisión del anfitrión, con variantes A–D y D por defecto. En la pose 1458: 315 polígonos emitidos, 300 descartados; capturas DX11 en 10 poses; suite: 31 bloques, 231 727 comprobaciones, 0 fallos. No se activó z-buffer global ni se modificaron otros actores.
- **Revisión visual del usuario:** el avance del anfitrión mostrado por S-35 se considera aprobado; el personaje se percibe ya muy próximo al original. Esta aprobación cubre el resultado visible revisado, no certifica cada fotograma ni cierra todas las diferencias residuales. La auditoría facial de boca y hocico se completó como S-36 (2026-12-23, solo lectura, sin cambios de código); queda pendiente de revisión y aprobación. Se mantienen los porcentajes del proyecto: MAP7 10/15 (67 %) y progreso principal 1/10 (10 %).
- **S-36 (auditoría facial, solo lectura):** `orig_ref.png` es píxel a píxel el fotograma real n=307 de una recaptura del original (`menu2.mkv`, FFV1, 675 fotogramas), que corresponde a la pose 1456 y no a 1458 (mapeo n303..n311 → 1444..1468, paso ≈+3 fotogramas del juego por capturado; barrido de 245 poses: 1456 `acc 0,882`, MAE 5,9, IoU naranja 0,663; 1458 `acc 0,766`, MAE 10,7, IoU 0,594). Boca = 37 polígonos planos sin textura ni UV (20 rojos, 9 rojo oscuro, 8 rosa); línea oscura por darkred/pink sombreados superpuestos a los rojos; mandíbula rígida 14–19; 6 texturas ajenas a boca/hocico. Capturas DX11 reales D: 1456 `acc 0,884` (`R=8 r=19 d=107 o=305 other=521`) frente a original `R=5 r=6 d=118 o=322 other=509`; 1458 `acc 0,791` (`R=23 r=35 d=102 o=276 other=524`); D/C/FIFO empatan y A/B/ascendente empeoran. Emulación aproximada del degradado del original acerca `d` 107→115 y `other` 521→514; residuo de 3 px rojo brillante + ~12 px de transición en el borde de 575 atribuible a filtrado/cuantización/fase exacta/rasterizado, sin defecto de código demostrado. Corrección mínima propuesta (sin implementar): usar la pose 1456 como referencia facial y comparar a 512×384 o con el mismo degradado. Sin cambios de código, porcentajes ni SVG. Evidencias en `%TEMP%\s36\` (galería `galeria_s36.html`) y `%TEMP%\s36_evidencias.zip`.

### Audio — 3/4

1. Lector SLAG: implementado y probado.
2. Decodificación IMA ADPCM, streaming y reproductor: implementados y probados.
3. Backend DirectSound: implementado y probado con dispositivo real.
4. Integración de los bancos y eventos de audio del juego dentro de la experiencia jugable: pendiente.

### Entrada y controles — 1/3

1. Recepción de eventos de teclado y gestión de ventana/foco: implementada.
2. Mapeo completo de acciones originales de Gex a la lógica del juego: pendiente.
3. Compatibilidad moderna con mandos, reasignación y ajustes: planificada.

### Jugabilidad — 0/6

1. Movimiento y control del personaje.
2. Animaciones y estados del personaje.
3. Física, colisiones y detección de suelo.
4. Enemigos, objetos e interacciones.
5. Lógica y eventos de los niveles.
6. Progresión, estados de partida y guardado.

Los seis elementos representan los grandes sistemas necesarios para una primera versión jugable; no afirman que la investigación de esos sistemas esté completa.

### Modernización — 0/26

Los 26 objetivos M-01…M-26 siguen siendo propuestas en el documento de referencia. Incluyen configuración, resoluciones y pantalla, controles, cámara, frecuencia de refresco, experiencia en ventanas, modos Original/Modern, recursos visuales opcionales, localización, voces e introducción omisible. La existencia de infraestructura compartida no equivale a declarar una mejora de usuario terminada.

## Evidencias y documentos de referencia

- [PROJECT_STATE.md](../PROJECT_STATE.md): registro técnico cronológico y estado detallado.
- [ROADMAP.md](../ROADMAP.md): hoja de ruta pública y etapas.
- [MODERNIZATION_GOALS.md](../MODERNIZATION_GOALS.md): catálogo de objetivos de modernización.
- [D3D11_FIRST_SCENE_PLAN.md](D3D11_FIRST_SCENE_PLAN.md): plan técnico y evidencias del primer escenario.
- [CHANGELOG.md](../CHANGELOG.md): historial de cambios.
- [Archivo de metodología anterior v3.6](archive/PROJECT_STATUS_METHODOLOGY_v3.6_2026-10-11.md): conservación íntegra del sistema anterior.

## Procedimiento de actualización

1. Revisar el estado técnico y las evidencias del último trabajo.
2. Cambiar un entregable a «implementado y verificado» solo cuando cumpla su criterio y exista evidencia.
3. Recalcular la fracción de cada área con el inventario anterior.
4. Actualizar el SVG con exactamente los mismos valores, incluida la barra principal de hitos hacia la primera build jugable.
5. Actualizar README, ROADMAP y CHANGELOG cuando el cambio afecte a la presentación pública.
6. Comprobar enlaces, cifras y coherencia entre documentos.
7. No eliminar registros históricos ni cambiar el alcance para inflar porcentajes.

**Regla:** investigar no equivale a implementar; documentar no equivale a integrar; compilar no equivale a validar en ejecución; mostrar MAP7 no equivale a tener un juego jugable.
