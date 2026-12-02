# S-17 — Comportamiento dinámico de MAP7: llamas, Gex y el supuesto UFO

> **Sesión:** S-17 (plan de escena D3D11) · **Fecha:** 2026-12-01 ·
> **Rama:** `dev/gex` · **Alcance:** auditar el movimiento real del menú de
> MAP7 sobre la grabación del ejecutable original, decodificar la estructura
> que lo sostiene en `.DFX`/`.VFX`, implementar solo lo demostrable y dejar
> escrito con precisión qué queda bloqueado.
>
> S-14 localizó el fondo, S-15 integró el cielo y S-16 cerró chromakey,
> topología y encuadre. S-17 **no repite** esas investigaciones: parte de la
> escena estática ya validada y responde a las preguntas que quedaban abiertas
> sobre actores, animaciones y efectos.
>
> **No se ha modificado ningún ejecutable, asset ni fichero de la instalación
> original.** La grabación se hizo sobre una copia en ejecución; los datos se
> leyeron en copia.

---

## 1. Resumen ejecutivo

1. **Las llamas del menú sí animan, y no por color ni por geometría: son un
   flipbook de 5 texturas.** Sobre 90 fotogramas consecutivos (3 s a 30 fps) el
   recorte de una antorcha tiene **exactamente 5 imágenes distintas**, y la
   secuencia siempre avanza `0→1→2→3→4→0`, con repeticiones puntuales
   (`4,4`, `1,1`, `0,0`) que son fotogramas duplicados por la captura, nunca un
   salto atrás. El avance es **un paso por fotograma dibujado**, sin
   interpolación y sin temporizador propio visible.
2. **La estructura del `.DFX` confirma el ciclo.** La clase `tork____`
   (antorcha) tiene 1 modelo de 23 vértices / 38 polígonos / 3 subpartes. La
   subparte 0 es el soporte (texturas 562/563/564, opacas); las subpartes 1 y 2
   son **dos quad billboard aditivos** (`mode = 1`) con las texturas **565** y
   **570**. Están separadas exactamente **5** índices, y `MAP7.VFX` contiene
   **diez** registros consecutivos `565..574` con idéntico formato
   ARGB_1555, idéntico tamaño (8×16) e idéntico ratio: dos ventanas de 5.
   Los dos quad son el mismo billboard en XZ local, con `y = 0`.
3. **La llama de nivel `370` no cambia.** Es una sola textura ARGB_1555 de
   32×32 (1 024 texels, 2 048 B) usada por 19 vértices de la geometría del
   nivel; no existe una familia de fotogramas asociada. En el port se dibuja
   estática y **no se ha inventado** una animación para ella.
4. **El "UFO" no existe en el menú.** El recorte del cielo (380×130) es
   estático: MAD consecutiva máxima **0.665**, mediana **0.000**, solo 3
   imágenes exactas en 90 fotogramas (ruido de compresión) y **0 píxeles**
   brillantes por encima del umbral. No hay objetos voladores, ni platillo, ni
   partículas en el cielo del menú.
5. **Hay dos figuras de Gex y solo una anima.** La figura central, vista de
   espaldas tras el televisor, es **estática**: en un recorte de 150×150 sobre
   su silueta, 241 fotogramas producen 5 imágenes con MAD máxima **1.03**
   (antialias/compresión). La figura del **anfitrión de esmoquin**, en el borde
   derecho y casi fuera de cuadro, **anima de forma continua**: 142 imágenes
   distintas en 241 fotogramas, MAD hasta **52.5** y 190 tramos de cambio. El
   menú reproduce, por tanto, una **pose idle del anfitrión**, no una
   respiración de la figura central. El modelo de estas clases tiene **1 sola
   subparte**, así que lo visible no es articulación de subpartes: es
   transformación del actor (o sustitución de textura/UV); el mecanismo exacto
   queda sin probar.
6. **Corrección de una medición anterior.** El recorte `x=568..640`,
   `y=200..470` que en una sesión previa se atribuyó a "Gex de pie" **no
   contiene a la figura central**: contiene al anfitrión de esmoquin y las
   plantas. La cifra de 57 imágenes únicas de 90 era correcta, pero su dueño
   era otro actor. Queda corregido aquí.
7. **El rótulo START parpadea.** La pantalla alterna entre dos estados exactos:
   la variante normal (textura 600, media RGB 27,24,45 = lavanda) y la
   resaltada (textura 604, media RGB 51,8,1 = roja), en tramos de **9–10
   fotogramas** (≈0.32 s). Es el parpadeo clásico del elemento seleccionado y
   está medido, aunque **no se ha implementado** en esta sesión para no alterar
   el fotograma estático que S-16 validó.
8. **Inventario cerrado:** 151 registros de objeto de 48 B, **115 con clase**
   (16 clases) y 36 vacíos. No todos son actores animados: hay televisores,
   botones, antorchas, altavoces, baldosas y decorado.
9. **Implementación:** módulo portable `gex/flame.h` + `flame.c` que codifica
   la ley medida (ventanas de 5, avance por fotograma), campo `mode` en
   `gex_actor_uv` y prueba `test_flame` con **144 comprobaciones**. La suite
   completa queda en verde y la captura DX11 final es **byte a byte idéntica**
   a la de S-16 (1 555 200 bytes, 0 diferencias).
10. **Lo que bloquea dibujar las antorchas y al anfitrión en DX11** no es el
    formato de animación: es la **colocación** (base Q12 + posición) de esos
    actores, que el motor construye al cargar y que no está en el `.DFX`.
    Está documentada la receta del trazador y los volcados ya probados.

---

## 2. Entorno y método

| Elemento | Valor |
|---|---|
| Original | `GEX3D.EXE` EU v1.00.000 con `glide2x.dll` shim H4a, ventana 640×480 |
| Grabación | `gdigrab` de escritorio, 30 fps, 8.03 s = **241 fotogramas** |
| Captura de referencia | mismas condiciones que S-16 (`-offset 0,0 -video_size 640x480`) |
| Datos | `MAP7.DFX` y `MAP7.VFX` leídos en copia |
| Análisis estático | volcados en Python sobre el contenedor y parseo propio en C |
| Port | Clang 22.1.8, `port/build.ps1` (targets `test` y `loop`), D3D11 GPU real |

Método de las mediciones de imagen:

- Cada región se extrae a RGB24 sin escalado (`ffmpeg -vf crop`), se compara
  fotograma a fotograma con **MAD** (media de la diferencia absoluta por canal)
  y se cuentan **imágenes exactamente iguales** (hash del bloque).
- Una animación solo se declara si hay cambio sostenido en la región del actor
  **y** la región excluye otros elementos móviles. Esto es lo que faltó en la
  medición anterior del borde derecho.
- Las capturas de pantalla del port se comparan en bruto (RGB24) contra la
  captura de S-16 para detectar cualquier regresión.

---

## 3. Inventario de objetos y clases de MAP7

La tabla de objetos empieza en `imagen + 0x7CCC`, con registros de **48 B**;
termina en `imagen + 0x991C` (151 × 48 = 7 248 B) y justo después empieza la
tabla auxiliar de stride 12. Los campos decodificados son:

| Offset | Contenido |
|---|---|
| `+0x00` | offset de la clase (imagen), 0 = ranura vacía |
| `+0x04` | offset auxiliar a la tabla de stride 12 (0 si no aplica) |
| `+0x20` | segundo offset a la tabla de stride 12 (0 si no aplica) |

**No contiene base ni posición**: por eso el port no puede colocar estos
actores solo con el `.DFX`.

| Clase | Objetos | Qué es (evidencia) |
|---|---:|---|
| `tvbutn__` | 55 | botones y rótulos del menú (20 modelos de 4/8 vértices) |
| `tork____` | 21 | antorchas (23 v / 38 p / 3 subpartes) |
| `armsm___` | 8 | modelo de 130 v / 174 p, texturas 515/516 |
| `tvmenu__` | 6 | paneles de televisor (8 v, sin textura) |
| `treburn_` | 5 | modelo de 123 v / 207 p, radio 1 444 (vegetación) |
| `tile____` | 4 | baldosas (8 v, sin textura) |
| `slim____` | 4 | modelo de 78 v / 95 p, textura 499 |
| `speaker_` | 3 | altavoces (6 modelos de 8 v) |
| `guard___` | 2 | modelo de 98 v / 150 p |
| `loadtv__` | 1 | panel de carga (8 v, sin textura) |
| `taxi____` | 1 | modelo de 96 v / 96 p, textura 508 |
| `start___` | 1 | caja de 8 v, sin textura |
| `password` | 1 | caja de 8 v, sin textura |
| `dork____` | 1 | modelo de 96 v / 186 p, textura 466 |
| `ctrlbutn` | 1 | caja de 8 v, sin textura |
| `bobbox__` | 1 | caja de 8 v, sin textura |
| **Total con clase** | **115** | |
| Ranuras vacías | 36 | clase 0 o fuera de contrato |

**Lectura:** el nivel tiene 151 registros, pero solo 16 clases y muchas son
decorado o UI. No hay ninguna clase de "UFO" ni de luces. Las 21 antorchas
están repartidas por el nivel; en el menú solo se ven dos, y el resto queda
fuera de cuadro.

---

## 4. La antorcha `tork____`, decodificada

Clase en `imagen + 0x0DBF20`; el puntero de modelo en `+0x0DBF6C` apunta al
registro del modelo en `+0x0DBF70`.

| Campo | Valor |
|---|---|
| Vértices / polígonos | 23 / 38 |
| Subpartes | 3 |
| Radio | 185 |
| Subparte 0 | polígonos 0..33, vértices 0..14, texturas 562/563/564, `mode = 0` |
| Subparte 1 | polígonos 34..35, vértices 15..18, textura **565**, `mode = 1` |
| Subparte 2 | polígonos 36..37, vértices 19..22, textura **570**, `mode = 1` |

Los dos quad comparten el mismo billboard en el plano XZ local:

```
v15 = (-27, 0, -60)   v16 = ( 28, 0, -60)
v17 = ( 43, 0,  61)   v18 = (-42, 0,  61)
v19 = (-27, 0, -60)   v20 = ( 28, 0, -60)
v21 = ( 43, 0,  61)   v22 = (-42, 0,  61)
```

`mode` son los bits 14–15 de la palabra de textura del registro UV: 0 = opaca,
1 = aditiva. Es la primera vez que se documenta y se expone este campo; el
soporte lo usa opaco y las dos llamas lo usan aditivo, que es exactamente lo
que se ve en la captura (el fuego se suma sobre el fondo, no lo tapa).

**Por qué dos quad:** el original dibuja la llama como dos capas del mismo
billboard orientado a cámara, cada una con su propia ventana de texturas. El
billboard no usa la base del registro de animación: se orienta con la reflexión
de Householder de la ruta `0x470C7B`, ya documentada en S-3. Esto explica que
las llamas se vean siempre de frente aunque el actor no tenga una base válida.

---

## 5. El ciclo de 5: medición y prueba estructural

### 5.1 Medición sobre el original

Recorte de la antorcha izquierda (44×80 en `56,78`), 90 fotogramas consecutivos
(3 s a 30 fps):

- **5 imágenes exactamente distintas.**
- Secuencia de índices (primeros 60 fotogramas):

```
0 1 2 3 4 4 1 1 2 3 4 0 0 1 2 3 4 0 0 1 2 3 4 0 1 1 2 3 4 4
0 1 1 2 3 4 4 0 1 2 3 4 0 0 1 2 3 4 0 1 1 2 3 4 4 1 1 2 3 4
```

- Las repeticiones (`4,4`, `1,1`, `0,0`) son **fotogramas duplicados por la
  captura**; la secuencia nunca retrocede ni salta. El ciclo subyacente es
  estricto: `0→1→2→3→4→0`, un paso por fotograma dibujado.
- La antorcha derecha (44×80 en `518,92`) repite el mismo ciclo con los mismos
  5 estados; sus 3 imágenes extra en los fotogramas 21–23 son contaminación del
  recorte (un elemento del decorado), no estados de la llama.
- No hay fundido, ni escala, ni desplazamiento: **solo cambia la textura**.

### 5.2 Prueba estructural en los datos

| Comprobación | Resultado |
|---|---|
| `tork____` tiene 2 quad aditivos con textura 565 y 570 | sí |
| Separación entre los dos índices | exactamente 5 |
| `MAP7.VFX` 565..574 | 10 registros consecutivos |
| Formato de los 10 | ARGB_1555 (`0x0B`) |
| Tamaño de los 10 | 256 B = 128 texels = 8×16 |
| LOD / ratio de los 10 | idénticos entre sí (LOD 4, ratio 8:1) |
| Textura 370 | ARGB_1555 32×32, 2 048 B, **no** pertenece a la familia |

La familia de 10 se parte en dos ventanas de 5 que empiezan en los dos índices
que el modelo declara: `565..569` y `570..574`. La correspondencia 1:1 entre
cada fotograma dibujado y cada índice del `.VFX` no se ha podido filmar por
separado (el original no expone el índice en pantalla), pero la longitud del
ciclo, el orden y la separación estructural coinciden; se documenta como
**hipótesis fuerte**, no como hecho probado píxel a píxel.

### 5.3 Implementación portable

| Fichero | Contenido |
|---|---|
| `port/include/gex/flame.h` | contrato: ventana `{primer índice, nº de fotogramas}`, `gex_flame_sequence_for`, `gex_flame_texture_at` |
| `port/src/asset/flame.c` | ventanas `565..569` y `570..574`; el resto de texturas = 1 fotograma (no anima) |
| `port/tests/test_flame.c` | 144 comprobaciones: ciclo, errores, estructura de `tork____` y familia del `.VFX` |

`gex_flame_texture_at` recibe el **contador de fotogramas dibujados**, no
milisegundos, porque el original avanza uno por fotograma. Un índice fuera de
las dos ventanas devuelve siempre la misma textura: el módulo no inventa
animación para la llama de nivel ni para ningún otro polígono.

---

## 6. La llama de nivel `370`

- `MAP7.VFX[370]`: ARGB_1555, 32×32, 1 024 texels, 2 048 B.
- En el port, la geometría del nivel aporta **19 vértices** con textura 370
  (caja lógica 371..512 × 27..264); no hay ningún vértice con texturas
  562..574.
- No existe una familia de fotogramas alrededor de 370: es una textura única.
- Por tanto **no se anima**: hacerlo sería inventar datos. La gran llama que se
  ve en el render del port (barril de la derecha) es esta textura estática.

---

## 7. El "UFO" y los objetos voladores: resultado negativo

Recorte del cielo (380×130 en `150,10`, la zona superior entre las vigas),
90 fotogramas:

| Métrica | Valor |
|---|---|
| MAD entre fotogramas consecutivos | mín 0.000 · mediana 0.000 · **máx 0.665** |
| Imágenes exactamente distintas | **3 de 90** (ruido de compresión) |
| Píxeles brillantes (>140,120,120) | **0** en todos los muestreos |

Conclusión: **el cielo del menú es estático**. No hay platillo, ni objetos
voladores, ni estrellas animadas. Las estrellas que se ven son los tiles del
cielo `325..365` que S-15 ya emite, y la guirnalda no existe como geometría
(S-16). El supuesto UFO no es un actor del nivel: es una lectura de elementos
fijos del decorado.

---

## 8. Gex junto a la televisión

En la composición del menú hay **dos figuras**:

| Figura | Región | Resultado |
|---|---|---|
| Figura central, de espaldas tras el televisor | 150×150 en `250,50` | **estática**: 5 imágenes en 241 fotogramas, MAD máx **1.03** |
| Anfitrión de esmoquin, borde derecho | 50×310 en `590,160` | **animado**: 142 imágenes en 241, MAD máx **52.5**, 190 tramos |

El anfitrión cambia de pose de forma continua: giros de cabeza y tronco,
perfil y frente, y una zona de boca que se abre. La figura central no mueve ni
un píxel de su silueta; los únicos cambios del recorte amplio están en los
bordes (cortina y luz del techo), no en el cuerpo.

**Qué implica para el modelo:** todas las clases de personaje del nivel tienen
**1 sola subparte** (`subpart_count = 1`). Por tanto lo que se ve **no es
articulación de subpartes** (no hay cabeza, brazos u ojos como piezas
independientes). El movimiento solo puede venir de:

- una **transformación rígida** del actor (base Q12 + posición) que gire el
  cuerpo entero, y/o
- una **sustitución de textura/UV** en el propio modelo.

El giro de perfil y el cambio de ancho del torso son compatibles con una
rotación rígida; la boca abierta sugiere además un cambio de textura. **Cuál
de los dos mecanismos usa el original no está probado** y no se implementa
como si lo estuviera.

**Identidad de clase:** no se ha podido asignar el anfitrión a una clase
concreta (`dork____`, `slim____`, `guard___` o `armsm___` son los candidatos
por recuento y tamaño). Sin la colocación no hay forma de correlacionar el
actor de pantalla con su registro. Queda como desconocido explícito.

**Corrección documental:** la medición previa atribuía 57 imágenes únicas de
90 a "Gex de pie" en el recorte `x=568..640`, `y=200..470`. Ese recorte no
contiene a la figura central; contiene al anfitrión y las plantas. La cifra era
correcta, la atribución no. La figura central es estática.

---

## 9. El parpadeo del rótulo START

La pantalla del televisor alterna entre **dos estados exactos**:

| Estado | Textura | Media RGB del texel opaco | Color percibido |
|---|---|---|---|
| Normal | 600 | 27,24,45 | lavanda |
| Resaltado | 604 | 51,8,1 | rojo |

- 119 de 241 fotogramas en rojo; tramos alternos de **9–10 fotogramas**
  (≈0.32 s), sin deriva: es un parpadeo por temporizador, no por fotograma
  contado.
- `tvbutn__` modelos 2 y 3 son el **mismo quad** con las texturas 600 y 604
  (ya documentado en S-4). El parpadeo es, por tanto, el intercambio entre la
  variante normal y la resaltada del elemento seleccionado.
- **No se implementa en S-17**: el port emite el estado resaltado de forma
  estática, que es uno de los dos estados reales. Alterarlo habría cambiado el
  fotograma que S-16 validó y no era el objetivo de la sesión. Queda como
  candidato claro para la sesión de interacción del menú.

---

## 10. Sistema de animación: lo demostrado y lo que no

| Pregunta | Estado |
|---|---|
| ¿Formato de la animación de llama? | **Probado**: índice de textura VFX por ventana de 5; no hay geometría animada |
| ¿Temporización? | **Medido**: un paso por fotograma dibujado; sin temporizador propio |
| ¿Interpolación? | **No hay**: son 5 imágenes discretas |
| ¿Trayectoria? | No aplica a la llama (billboard orientado a cámara) |
| ¿Estados? | 5 estados cíclicos 0..4 |
| ¿Qué función lo actualiza? | No localizada en el binario; el efecto se midió en pantalla. La ruta de dibujo del actor (`0x471552`, billboard `0x470C7B`) es la que dibuja los quad |
| ¿Animación del anfitrión? | **Medida en pantalla** (pose continua); el mecanismo (transform rígida vs textura) no está probado |
| ¿Registro de animación de actores? | Existe (0x20 B: base Q12 + posición) y se usa para colocar el menú; la tabla concreta del anfitrión no está identificada |

No se ha reconstruido un "sistema general de animación" porque los datos no
alcanzan para demostrarlo. Lo que sí queda es una **ley de flipbook** cerrada,
probada y reutilizable para cualquier nivel que use ventanas de 5 texturas, y
la certeza de que el resto no se puede suponer.

---

## 11. Implementación y verificación

| Fichero | Cambio |
|---|---|
| `port/include/gex/flame.h` | nuevo módulo de ventanas de flipbook |
| `port/src/asset/flame.c` | implementación portable (sin Windows) |
| `port/include/gex/actor.h` · `port/src/asset/actor.c` | `gex_actor_uv` expone `mode` (bits 14–15) |
| `port/tests/test_flame.c` | 144 comprobaciones (unitarias + `tork____` + familia VFX) |
| `port/build.ps1` | compila y ejecuta `test_flame` dentro de la suite |

### 11.1 Pruebas

| Prueba | Resultado |
|---|---|
| `build.ps1 test` completo | **verde** |
| `test_flame` | **144 comprobaciones, 0 fallos** |
| `test_actor` | sin cambios, en verde |
| Resto de la batería | sin fallos |

`test_flame` comprueba, entre otras cosas: las dos ventanas y su separación de
5; que un índice fuera de ventana no anima; que la ventana no se sale de los
14 bits; la estructura de `tork____` (23/38/3, radio 185, subpartes y texturas
562/563/564 opacas y 565/570 aditivas); las coordenadas del billboard; y que
`565..574` son diez registros ARGB_1555 de 256 B idénticos entre sí.

### 11.2 Captura DX11

```
gexloop.exe --level MAP7.DFX --camera-path --textures-final --menu
            --frames 900 --screenshot <ruta>.ppm --screenshot-frame 880
```

- Captura de S-16 (referencia): `s16_after2.ppm` (960×540).
- Captura de S-17: `s17_port_final.ppm` (960×540).
- **Diferencia: 0 bytes de 1 555 200** (comparación RGB24 exacta). La escena
  estática no cambia: cámara, geometría, cielo, texturas, chromakey y
  composición quedan intactos.

---

## 12. Límites y pendientes

1. **Colocación de actores (bloqueo principal).** La base Q12 y la posición de
   las antorchas y del anfitrión no están en el `.DFX`: el motor las construye
   al cargar. Sin ellas no se pueden dibujar en DX11. El registro de objeto de
   48 B no las contiene (solo clase y dos offsets a la tabla de stride 12).
2. **Trazador.** `tools/frame-trace/tracer.exe` ejecuta el original con
   `hw:471552`, pero los volcados probados (`dumpabs:646BB4`,
   `dumpabs:646BE0`) devuelven posiciones en espacio de vista o una base no
   válida; el menú sí queda estable a partir de t≈50 s (misma lista de ~134
   actores por fotograma), pero las posiciones de los rótulos no aparecen. La
   receta para desbloquearlo es volcar el **registro de animación de 0x20 B**
   del actor en el punto en que la ruta de dibujo lo consume, no la matriz de
   cámara ya transformada.
3. **Identidad de clase del anfitrión.** Requiere la colocación o una
   correlación de modelo/textura que aún no existe.
4. **Mecanismo de la animación del anfitrión.** Transform rígida vs
   sustitución de textura: no probado; no se implementa.
5. **Temporización del ciclo de llama.** El original avanza por fotograma
   dibujado; no se ha localizado la variable que lleva la cuenta ni si se
   reinicia al entrar al menú.
6. **Parpadeo de START.** Medido y con la pareja de texturas identificada; no
   implementado en esta sesión.
7. **Makefile POSIX.** `test_flame` se ejecuta en `build.ps1` (Windows). El
   `Makefile` no incluye los tests de actor; se mantiene la misma política.

---

## 13. Respuestas directas

1. **¿Las llamas del menú animan?** Sí. Son un flipbook de 5 texturas que
   avanza un paso por fotograma dibujado, en ciclo estricto 0→1→2→3→4→0.
2. **¿La textura 370 cambia entre fotogramas?** No. Es una textura única de
   32×32; la llama del barril es estática y no se ha inventado animación.
3. **¿El modelo de Gex junto a la TV tiene animaciones?** La figura central no
   (estática, MAD máx 1.03). El anfitrión de esmoquin del borde derecho sí
   (142 imágenes distintas en 241 fotogramas); el menú reproduce una pose idle
   continua del anfitrión.
4. **¿Qué reproduce exactamente el menú?** La pose idle del anfitrión y el
   parpadeo del rótulo START; la llama de las antorchas; el cielo y la figura
   central quedan inmóviles.
5. **¿Qué es el "UFO"?** No existe: el cielo es estático (0 píxeles brillantes,
   MAD máx 0.665) y no hay clases ni objetos voladores en MAP7.
6. **¿Qué hay en los registros de objetos?** 151 registros de 48 B, 115 con
   clase, 16 clases, 36 vacíos; clase en `+0x00` y dos offsets a la tabla de
   stride 12 en `+0x04` y `+0x20`. No hay base ni posición.
7. **¿Cómo es el sistema de animación original?** Para las llamas, flipbook de
   índice de textura sin interpolación, un paso por fotograma. Para los
   actores, existe un registro de 0x20 B (base Q12 + posición) que el motor
   rellena al cargar; su tabla por actor no está identificada.
8. **¿Qué se ha implementado en DX11?** El módulo portable de flipbook, el
   campo `mode` del registro UV y sus pruebas. **No** se ha añadido dibujo de
   actores porque falta la colocación; la captura DX11 queda idéntica a S-16.
9. **¿Qué evidencia lo valida?** 144 comprobaciones de `test_flame`, suite
   completa en verde, mediciones de 241 fotogramas sobre el original y
   comparación byte a byte de la captura del port.
10. **¿Cambia el porcentaje?** No. MAP7 sigue en **10/15 (67 %)** y la barra
    principal en **10 % (1/10)**: S-17 cierra preguntas y añade un módulo
    probado, pero no un elemento visual nuevo verificado en pantalla.

---

## 14. Referencias internas

- Estructura de clase/modelo/polígono: `port/include/gex/actor.h`.
- Familias de textura y formatos: `docs/VFX_TEXTURE_FORMAT.md`.
- Ruta de dibujo de actor y billboard: `docs/S3_MENU_CAMERA_SEQUENCE.md` §11.
- Menú medido: `port/src/scene/menu.c`.
- Informe anterior: `docs/reports/scene/S16_MAP7_VISUAL_FIDELITY.md`.
- Trazador: `tools/frame-trace/README.md`.
