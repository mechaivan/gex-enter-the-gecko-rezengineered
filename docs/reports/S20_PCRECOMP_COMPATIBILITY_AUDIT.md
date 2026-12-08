# S-20 — Auditoría de compatibilidad con pcrecomp (solo investigación)

> **Sesión:** S-20 (auditoría externa) · **Fecha:** 2026-12-08 ·
> **Rama:** `dev/gex` · **Base:** `18dcbcfc17a875a037d118acdb84f76e2c2790cc`
> (= `origin/dev/gex`, cierre de S-19)
> **Objeto auditado:** [`sp00nznet/pcrecomp`](https://github.com/sp00nznet/pcrecomp),
> clon superficial en `%TEMP%\pcrecomp_audit`, HEAD
> `a23ba8b9f765946714590b475222050608df9bfa` (2026-12-07),
> «gpu3d/d3d6: IDirectDraw2 / IDirect3D2 / Device2 / Texture2, for a DirectX 5
> game (Recoil) (#267)».
>
> **Alcance:** decidir si algún componente de pcrecomp puede acelerar o mejorar
> el port DX11 de *Gex: Enter the Gecko* (PC, 1998). **Esta sesión es solo
> investigación.** No se ha integrado nada, no se ha compilado nada, no se ha
> modificado el renderer, la arquitectura, el ejecutable original ni los assets.
> No se ha añadido ninguna dependencia al port. Los pendientes de S-19 siguen
> abiertos y **no** se marcan como resueltos.

---

## 1. Resumen ejecutivo

**pcrecomp no acelera ni mejora el port de Gex.** No es una opinión: se midió
sobre el binario real y sobre el código del repositorio auditado.

1. **El ejecutable de Gex no usa Direct3D.** Censo de imports medido hoy con
   `tools/pe/pe_analyze.py` de pcrecomp sobre `GEX3D.EXE` (EU,
   SHA-256 `d0932549613f9c08fb895c5f8a6461ce044e1863b4cba42da4715c2b41e73886`):
   **132 funciones de 7 DLL**, y entre ellas **cero** de `DDRAW.dll`, `D3D*.dll`,
   `DDRAW`/`D3DIM`/`OPENGL32`. La única API 3D es **`glide2x.dll` (38
   funciones)**. Todo el aparato de pcrecomp para Direct3D —`gpu3d`,
   `d3d6.c`, `win32hle/d3d.c`, `win32hle/ddraw.c`— **no tiene a qué
   engancharse en este juego**.
2. **pcrecomp no implementa Glide en ninguna parte.** Búsqueda en los 385
   ficheros del clon (6,68 MB): `glide`, `Glide`, `3dfx`, `Voodoo` → **0
   coincidencias**. No hay shim, ni capa, ni nota. La ruta gráfica real de Gex
   es justo la que el proyecto no cubre.
3. **Lo reutilizable de pcrecomp ya lo tenemos, y lo que nos falta no está en
   pcrecomp.** `gpu3d` aporta un contrato de estados D3D fijos sobre D3D11
   (alpha test, fog de vértice, flat shading, culling, z-test/z-write, segunda
   etapa de textura). Gex **no usa** alpha test, ni flat shading, ni segunda
   etapa, ni fog de vértice de D3D: usa Glide con una LUT de niebla propia ya
   reproducida y medida en el port.
4. **Resultado positivo, pero pequeño: validación externa de nuestro mapa.**
   `tools/disasm/callgraph.py` de pcrecomp, alimentado con nuestras cotas
   `analysis/EU/functions.tsv`, reproduce **exactamente** nuestro grafo de
   llamadas a nivel de función: **5 090 aristas, 5 090 comunes, 0 exclusivas de
   cada lado**. No añade cobertura, pero confirma que `analysis/EU/` es
   reproducible con una implementación distinta.
5. **`tools/pe/debug_symbols.py` devuelve cero en este binario** (0 cadenas
   `__FILE__`, 0/2 655 funciones atribuidas): es una compilación release sin
   asserts. Herramienta correcta, binario sin nada que dar.
6. **Estrategia recomendada: A, y solo como referencia documental.** No
   integrar código. Usar `docs/GPU3D.md` como lista de comprobación de estados
   para el pendiente de *depth buffer* de S-19 y, si alguna vez importa la
   fidelidad de mipmaps, implementar la cadena de mips en
   `d3d11_texture.c` como trabajo propio (hoy `MipLevels = 1`).

**Veredicto:** no se integra pcrecomp. Se cita como validación externa y como
referencia de estados. Cero cambios en el renderer. Cero porcentaje ganado.

---

## 2. Método y jerarquía de evidencias

Se respetó la jerarquía del proyecto:

| Nivel | Fuente | Uso en este informe |
| ---: | --- | --- |
| 1 | **Ejecutable original en ejecución** | No fue necesario; la pregunta es de arquitectura, no de píxeles. Se usó el binario **estático** como evidencia dura. |
| 2 | **REA / mediciones del proyecto** | `analysis/EU/functions.tsv` y `calls.tsv`, `docs/FUNCTION_MAP.md`, `docs/BYTEMATCH.md`, `docs/VFX_TEXTURE_FORMAT.md`, S-19. |
| 3 | **Ports históricos** | No aplica en esta sesión. |
| 4 | **Documentación de pcrecomp** | `docs/GPU3D.md`, `docs/PIPELINE.md`, `docs/PROJECTS.md`, `README.md`. Se contrastó siempre con el código (`runtime/gpu3d/*.c`, `runtime/win32hle/*.c`). |

Reglas aplicadas:

- Todo dato de pcrecomp se leyó en el **código**, no solo en su documentación.
- Todo dato del ejecutable se midió **hoy** con `objdump` y con las propias
  herramientas de pcrecomp, y se contrastó con `docs/BYTEMATCH.md` §5.
- Los resultados negativos y las herramientas que **no** se pudieron ejecutar
  se registran en §9, no se omiten.

Entorno: Windows 11, `objdump` (MinGW), WSL2 Ubuntu con Python 3.14.4.
pcrecomp **no se compiló** (ver §9.3).

---

## 3. Estado del port al empezar S-20

Sin cambios respecto al cierre de S-19 (`18dcbcf`):

- **Renderer:** Win32 + Direct3D 11, C11 sin dependencias, dispositivo por
  hardware con caída a WARP (`port/src/render/d3d11_device.c`).
- **Cadena de datos:** `.DFX`/`.VFX` → lector de nivel → BSP → emisor Glide
  (`gex_emit_*`) → geometría → `d3d11_pipeline` → shader HLSL único con atlas.
- **Estados propios:** 5 modos de mezcla (`GEX_BLEND_ALPHA`, `ADDITIVE`,
  `OPAQUE`, `ERASE`, `ADDITIVE_ALPHA_OFF`), un estado de profundidad, un
  rasterizador `CULL_NONE`, muestreo lineal, `MipLevels = 1`.
- **Niebla:** LUT generada desde la tabla del original
  (`gex_emit_fog_generate`, `0x461895`), aplicada por vértice.
- **Chromakey:** horneado en el canal alfa al decodificar
  (`gex_vfx_format_uses_chromakey`), con la clave 0 por formato.
- **Texturas:** `ARGB_1555`, `ARGB_4444`, `YIQ_422` con tabla NCC.
- **Pendientes S-19 intactos:** tabla de color/luz de 256 entradas, pose propia
  de `tuxgex2_`, investigación de *depth buffer*.

El port **no emula Glide ni Direct3D**: parsea los datos del juego y emite
geometría directamente a DX11. Esa decisión (Opción A de
`docs/RENDERER_ARCHITECTURE_RESEARCH.md` §5.6) no cambia en S-20.

---

## 4. Qué es pcrecomp (lo que hay, medido)

| Dato | Valor |
| --- | --- |
| Licencia | **MIT** (`LICENSE`, «Copyright (c) 2026 sp00nz»); terceros con aviso propio en `LICENSES/` |
| Tamaño | 385 ficheros, 6 676 326 B, sin `.git` |
| Documentación | 14 documentos en `docs/`: `PIPELINE.md`, `GPU3D.md`, `PHILOSOPHY.md`, `PROJECTS.md`, `PORTS.md`, `PRESENT.md`, `CONSOLIDATION.md`, `HYBRID.md`, `PUBLISHING.md`, `DOS32.md`, `DISASM64.md`… |
| Pipeline | `PE analyze → disasm32 (Capstone) → classify → lift32 (x86-32 → C) → shims win32hle → build → difftest` |
| Runtime gráfico | `runtime/gpu3d/` (`gpu3d.c` 48 599 B, `gpu3d.h` 8 141 B, `d3d6.c` 75 761 B, `d3d6.h` 4 319 B, `gpu3d_selftest.c` 10 637 B) |
| Shims Win32 | `runtime/win32hle/`, **55 ficheros**: `d3d.c` (IDirect3D3 / DirectX 6), `d3d_raster.c`, `ddraw.c`, `dsound.c`, `dinput.c`, `gdi32.c`, `kernel32*.c`, `bink.c`, etc. |
| Dependencias de build | CMake; `cmake/pcrecomp_gpu3d.cmake` enlaza `d3d11 dxgi dxguid user32` |
| Dependencia de ejecución | `d3dcompiler_47.dll` cargada con `LoadLibraryA` en `make_device`/`compile` (`gpu3d.c:311`) |

La idea del proyecto es **recompilación estática**: levantar el x86 del
ejecutable a C y sustituir Win32/DirectX por shims modernos. No es un port
nativo reescrito, que es lo que hace este repositorio.

---

## 5. La API gráfica real de Gex (medido en el binario)

### 5.1 Censo de imports

`tools/pe/pe_analyze.py` sobre `C:\GEX_REZ\E2_A_ORIGINAL\GEX3D.EXE`:

| DLL | Funciones | Relevancia |
| --- | ---: | --- |
| `KERNEL32.dll` | 61 | ficheros, heap, tiempo |
| **`glide2x.dll`** | **38** | **todo el render** |
| `USER32.dll` | 20 | ventana, mensajes, entrada |
| `WINMM.dll` | 7 | joystick, `mciSendCommandA`, volumen aux |
| `ADVAPI32.dll` | 4 | registro |
| `DSOUND.dll` | 1 | `DirectSoundCreate` |
| `GDI32.dll` | 1 | `GetStockObject` |
| **Total** | **132** | |

**Cero** imports de `DDRAW.dll`, `D3DIM.dll`, `D3D8/9/11`, `OPENGL32.dll`,
`GLIDE3X.dll` o `GLIDE.dll`. Coincide con `docs/BYTEMATCH.md` §5 y con
`docs/RENDERER_ARCHITECTURE_RESEARCH.md` §2.1, y **cierra la pregunta de la
API**: Gex (EU) renderiza **exclusivamente con Glide 2.x**. No hay backend
Direct3D alternativo en el binario que pudiéramos «activar».

### 5.2 Superficie Glide que el port debe reproducir

Las 38 importaciones (`tools/glide-shim/gshim.def`, aridades cotejadas con el
SDK Glide 2.x) agrupadas por familia:

| Familia | N | Funciones |
| --- | ---: | --- |
| Inicialización / estado global | 6 | `grGlideInit`, `grGlideShutdown`, `grSstQueryHardware`, `grSstSelect`, `grSstWinOpen`, `grSstWinClose` |
| Estado de render | 4 | `grGlideGetState`, `grGlideSetState`, `grSstControl`, `grFogMode` |
| Presentación | 2 | `grBufferSwap`, `grBufferNumPending` |
| Geometría | 3 | `grDrawTriangle`, `grDrawLine`, `grDrawPlanarPolygonVertexList` |
| Color/alpha/chromakey/culling/depth | 9 | `guColorCombineFunction`, `grConstantColorValue4`, `grAlphaCombine`, `grAlphaBlendFunction`, `grChromakeyMode`, `grChromakeyValue`, `grCullMode`, `grDepthBufferMode`, `grDepthMask` |
| Texturas | 11 | `grTexSource`, `grTexDownloadMipMap`, `grTexDownloadMipMapLevelPartial`, `grTexDownloadTable`, `grTexMipMapMode`, `grTexFilterMode`, `grTexCombineFunction`, `grTexNCCTable`, `grTexMaxAddress`, `grTexMinAddress`, `grTexTextureMemRequired` |
| `.3df` | 2 | `gu3dfGetInfo`, `gu3dfLoad` |
| Framebuffer lineal | 1 | `grLfbWriteRegion` |

Dos ausencias son tan informativas como las presencias:

- **No hay `grAlphaTestFunction`** → Gex no usa alpha test. El «recorte» es
  chromakey y blending.
- **No hay `grShadeMode`/`guShadeModel`** → Gex no cambia el sombreado: todo
  va suave por defecto, y el aspecto plano de los polígonos de actor (S-19) se
  consigue escribiendo el mismo color en los tres vértices, no con flat shading
  de hardware.

### 5.3 Consecuencia directa

Cualquier pieza de pcrecomp que empiece en una llamada a `IDirect3D*`,
`IDirectDraw*` o en un `D3DTLVERTEX` recibido de un shim D3D **es inalcanzable
para este ejecutable**. No es una cuestión de esfuerzo de adaptación: no hay
punto de entrada.

---

## 6. Qué ofrece exactamente `runtime/gpu3d`

### 6.1 Contrato público (`gpu3d.h`)

```c
typedef struct { float sx, sy, sz, rhw; uint32_t color, specular; float tu, tv; } gpu3d_vertex;
int  gpu3d_open(void* hwnd, int w, int h);
void gpu3d_view(int w, int h, float wide);         /* Hor+ */
void gpu3d_texture(gpu3d_tex** t, uint32_t version, const gpu3d_image* img);
void gpu3d_begin(const gpu3d_image* under, int key);
void gpu3d_clear(int x0, int y0, int x1, int y1, int target, uint32_t rgb, int depth, float z);
void gpu3d_triangles(const gpu3d_vertex* v, int nv, const uint16_t* idx, int ni, const gpu3d_state* st);
void gpu3d_overlay(const gpu3d_image* img, int key);
void gpu3d_present(const gpu3d_image* over, int key);
```

`gpu3d_state` transporta estados **en valores de Direct3D** (`D3DBLEND_*`,
`D3DCMP_*`, `D3DTBLEND_*`, `D3DCULL_*`) porque su consumidor previsto es el shim
D3D del propio juego. Es un módulo de presentación + rasterizado de triángulos
en espacio de pantalla, **no** un renderer de un juego concreto.

Capacidades reales (código y `GPU3D.md` §«The picture», selftest de 27
comprobaciones offscreen):

- `D3DTLVERTEX` en espacio de pantalla; solo suma medio píxel, escala y divide
  por `rhw`. **No transforma ni ilumina.**
- Blend con factores libres, color key, alpha test (`afunc`/`aref`), z-test sin
  escritura si `ZENABLE` está off, flat/Gouraud, culling, fog de vértice por el
  alfa del especular, niebla de tabla convertida a niebla de vértice.
- Texturas 8/16/32 bpp con máscaras y paleta, mips, filtrado, MSAA.
- Composición `under` / 3D / `over` con clave, 2D entre dos tramos de 3D,
  Hor+, 5 filtros de presentación (sharp-bilinear, smooth, CRT, nearest,
  integer), captura a BMP, lectura de píxeles.
- Segunda etapa de textura **parcial** (`D3DTOP_*`, `COLORARG*`, lightmap).

### 6.2 Límites declarados

`GPU3D.md` §«Direct3D 6 over the real DirectDraw» lo dice sin ambigüedad:
`d3d6` **no responde** execute buffers, luces, vertex buffers ni vértices sin
transformar; lo registra una vez y falla. `SwapTextureHandles` tampoco.
`d3d6.c` cubre `IDirectDraw2`, `IDirect3D2`, `IDirect3DDevice2`,
`IDirect3DTexture2` (DirectX 5, piloto *Recoil*).

Es decir: **la pieza más cercana a «un juego de 1998»** de todo pcrecomp
necesita que el juego hable DirectX 5 y use vértices ya transformados. Gex
habla Glide y entrega triángulos ya proyectados, así que el **modelo de datos**
encaja conceptualmente… pero el **contrato de entrada** (COM de D3D) no existe
en el ejecutable.

---

## 7. Matriz de compatibilidad

Columnas: lo que **Gex pide** (superficie Glide medida) · lo que **pcrecomp
ofrece** · lo que el **port DX11 ya tiene** · **conclusión**.

| Necesidad de Gex | pcrecomp | Port hoy | Conclusión |
| --- | --- | --- | --- |
| Triángulos en espacio de pantalla (`grDrawTriangle`) | `gpu3d_vertex` + `gpu3d_triangles` | `gex_emit_triangle` → geometría → DX11 | Equivalente. Ninguno transforma; el port ya lo hace |
| Coordenadas de juego fijas + presentación | `gpu3d_view` + Hor+ + 5 filtros | swapchain propia y composición 2D propia | El port no necesita Hor+ (S-15/S-19 ya componen) |
| Texturas `ARGB_1555`, `ARGB_4444`, `YIQ_422` + NCC | 8/16/32 bpp genéricos con máscaras/paleta; **sin NCC ni YIQ** | Decodificador propio con NCC y reglas de chroma medidas | **pcrecomp no cubre el formato de Gex** |
| `grChromakeyMode`/`Value` (clave 0 según formato) | `colorkey` + rango `key_lo..key_hi` sobre la imagen | Horneado en alfa al decodificar, regla por formato | Equivalente en salida |
| `grAlphaBlendFunction` | `blend/src/dst` con `D3DBLEND_*` libres | 5 modos de comando medidos | El port cubre los observados; pcrecomp es más general pero innecesario |
| Alpha test | Implementado (`atest/afunc/aref`) | No implementado | **Gex no lo importa** → no aplica |
| `grFogMode` + LUT de niebla del original | Fog de vértice por alfa del especular | LUT generada desde `0x461895`, aplicada por vértice | Equivalente; el port reproduce la tabla del original, no un fog D3D |
| `grDepthBufferMode`/`Mask`, clear de z | `ztest/zwrite/zfunc` explícitos | Un estado de profundidad; actores por orden | **Referencia útil** para el pendiente de depth de S-19 |
| `grCullMode` | `cull` 1/2/3 | `D3D11_CULL_NONE` | Diferencia conocida; sin regresión visual por ahora |
| Sombreado suave por defecto | flat **y** Gouraud | Color por vértice; plano por repetición (S-19) | Equivalente para Gex |
| `grTexDownloadMipMap` + `grTexMipMapMode` + `grTexFilterMode` | Cadena de mips y selección LOD | `MipLevels = 1`, filtro lineal | **Única carencia real del port** que pcrecomp sí modela |
| Segunda etapa de textura | Parcial (`D3DTOP`, lightmap) | Una etapa | **Gex usa una sola** (`grTexCombineFunction`) |
| `grLfbWriteRegion`, `grBufferSwap` | `under/over` + present | Composición y present propias | No aplica |
| `.3df`, `grTexDownloadTable`, memoria de textura Glide | **Nada** | Lector `.3df`/`.VFX` propio | **pcrecomp no tiene equivalente** |
| `.DFX`/`.VFX`, BSP, actores, cámara, cielo, menú | **Nada** (es genérico de plataforma) | Implementado y medido | Todo el trabajo de Gex es nuestro |

Lectura de la matriz: **la intersección útil es una sola fila** (mips) y una
fila de referencia (estados de z). Todo lo demás o ya está, o no aplica, o
pcrecomp no lo tiene.

---

## 8. Estrategias evaluadas

### 8.1 Estrategia A — reutilizar piezas sin cambiar la arquitectura

**Qué se puede tomar sin código:**

1. `docs/GPU3D.md` como **lista de comprobación de estados** para el pendiente
   de *depth buffer* de S-19: distingue explícitamente «sin test y sin
   escritura» (`ZENABLE` off) de «test con escritura», y separa el clear de
   color del de z. Es exactamente el vocabulario que falta fijar en el port.
2. El **modelo de composición** `under` / 3D / `over` con clave como
   descripción de por qué el 2D del original puede ir antes, entre y después
   del 3D. El port ya lo resuelve, pero el documento lo nombra bien.
3. `gpu3d_selftest.c` como **catálogo de casos** (27 comprobaciones) si algún
   día se amplía la batería de tests del renderer.

**Coste:** horas de lectura. **Beneficio:** claridad documental y una lista de
comprobación para S-19. **Riesgo:** ninguno. **Regresión:** ninguna.

**Veredicto: adoptar.** Es lo único que aporta valor real.

### 8.2 Estrategia B — adaptar módulos al renderer actual

Candidatos: el HLSL de `gpu3d.c` (alpha test, fog, flat, mips), la tabla de
estados, el present con filtros.

- El shader de `gpu3d` está escrito para un `gpu3d_state` con ~25 campos y
  segunda etapa; nuestro shader es un atlas único con blend por comando.
  Portarlo significaría **sustituir** nuestra ruta de estados por otra más
  general que Gex no necesita.
- Alpha test, flat shading y segunda etapa: **no usados por Gex** (§5.2).
- Mips: el único punto con valor. Pero eso no es «adaptar gpu3d», es añadir una
  cadena de mips en `port/src/render/d3d11_texture.c` (`MipLevels = 1` hoy) y
  un sampler con LOD. Es trabajo propio de tamaño pequeño; gpu3d solo confirma
  el enfoque.

**Coste:** medio (segundo shader, segunda tabla de estados, mantener dos
modelos). **Beneficio:** bajo. **Riesgo:** regresión en la composición ya
validada de S-15/S-18/S-19.

**Veredicto: no.** Se puede hacer el trabajo de mips por nuestra cuenta si
llega a priorizarse.

### 8.3 Estrategia C — integrar el pipeline amplio (Glide → gpu3d)

Sería escribir un `glide2x` sobre `gpu3d`: 38 entry points con semántica Glide
2.x real (vértices 16.16, direcciones de memoria de textura, `grTexMinAddress`,
tablas NCC, `.3df`, `grLfbWriteRegion`, bloques de estado
`grGlideGetState`/`SetState`), y alimentar el juego **original** para que
renderice a través de él.

- **Contradice el diseño del port:** `docs/RENDERER_ARCHITECTURE_RESEARCH.md`
  §5.3 ya evaluó y **descartó** esta opción; el port no reutiliza el binario.
- **Duplica el renderer** en un segundo formato y hace depender el port del
  ejecutable original.
- pcrecomp **no aporta** las piezas Glide: habría que escribirlas todas, y
  además `gpu3d` tendría que aceptar triángulos Glide en lugar de
  `D3DTLVERTEX` (conversión de formato y de espacio de coordenadas incluida).

**Coste:** alto. **Beneficio:** comparación binaria A/B (ya cubierta por
nGlide fuera del port). **Riesgo:** alto, y rompe la regla de cero
dependencias y de no redistribuir el juego.

**Veredicto: rechazar.** No ha cambiado nada desde §5.3.

### 8.4 ¿Ahorra más trabajo del que genera?

**No.** La parte de pcrecomp que funciona (gestión de dispositivo D3D11,
estados fijos, presentación) es la que el port **ya tiene y ya probó** en R-1 y
en S-15/S-18/S-19. La parte que al port le falta (Glide, NCC, `.3df`, memoria
de textura Glide, LFB) **no existe en pcrecomp**. La intersección es
documental. Integrar código añadiría una segunda arquitectura de shader y de
estados para ganar, como mucho, mips.

---

## 9. Pruebas ejecutadas y resultados

Todas son reproducibles; los comandos van en §12.

### 9.1 Censo de imports (positivo, ya conocido, confirmado por herramienta externa)

`tools/pe/pe_analyze.py` sobre `GEX3D.EXE`: PE32 i386, 1 557 504 B, image base
`0x400000`, entry `0x541B20`, linker 5.00, timestamp 1998-05-18 21:07:58 UTC
(`0x3560A32E`), subsystem GUI, overlay 4 096 B, 5 secciones, **132 imports de 7
DLL**. Idéntico a `docs/BYTEMATCH.md`. Aporta una cosa: el censo se confirma
con una implementación independiente de la nuestra.

### 9.2 Grafo de llamadas (positivo y pequeño: validación externa)

| Medición | Valor |
| --- | --- |
| Aristas crudas `E8`/`E9` en `.text` (1 354 752 B) | **12 487** |
| Funciones de nuestras cotas (`analysis/EU/functions.tsv`) | **2 655** |
| Aristas a nivel de función (pcrecomp + nuestras cotas) | **5 090** |
| Aristas a nivel de función (nuestro `analysis/EU/calls.tsv` proyectado) | **5 090** |
| Comunes | **5 090** |
| Solo de pcrecomp | **0** |
| Solo nuestras | **0** |

Interpretación honesta: **no es una validación de método independiente**, porque
`callgraph.py` y `tools/gexmap` comparten familia de técnica (siembra `E8`/`E9`
+ prólógo). Es una validación de **reproducibilidad**: dos implementaciones
distintas llegan al mismo grafo. Cobertura nueva: **ninguna**.

### 9.3 Lifting (`lift32.py`) — no medido

`lift32.py` y `disasm32.py` dependen de **Capstone**. En esta máquina:

- Windows: Python no está en `PATH`.
- WSL2: Python 3.14.4 presente, `capstone` ausente; `pip3` no existe y
  `python3 -m venv` falla (`/tmp/pcvenv/bin/python3`: no such file).

No se instaló nada (regla de no añadir dependencias experimentales). **No se
puede afirmar nada sobre la calidad del lifting de Gex**, y el informe no lo
hace. Lo que sí se sabe por diseño: el lifting produce C con registros globales
y `MEM32`, es decir un **intérprete del binario**, no un port nativo — el
modelo contrario al de este proyecto. Un lifting de Gex sería, además, una obra
derivada del ejecutable original: no encaja ni técnica ni legalmente con un
repo público de un port limpio.

### 9.4 Recuperación de nombres de fichero fuente — negativo

`tools/pe/debug_symbols.py` con nuestras 2 655 cotas:

```
source-file strings in the image : 0  (0 occurrences)
attributed directly              : 0
filled by interpolation          : 0
total                            : 0 of 2,655  (0.0%)
```

Compilación release sin asserts. La herramienta funciona (lo dice su propio
mensaje); el binario no tiene nada que dar. **Resultado negativo registrado**,
no un fallo de la auditoría.

### 9.5 `gpu3d_selftest` — no ejecutado

Requiere `clang-cl` + Windows SDK + `d3dcompiler_47.dll` y compilar
`gpu3d.c`/`d3d6.c`. **No se compiló nada en esta sesión** por alcance. La
documentación declara 27 comprobaciones passing en RX 6700 y WARP; se cita como
dato de pcrecomp, no como medición nuestra.

---

## 10. Licencia y aspectos legales

- **pcrecomp es MIT** (c) 2026 sp00nz. Copiar código con atribución sería
  legalmente posible. Los ficheros de terceros tienen aviso propio en
  `LICENSES/` (no se han copiado).
- **El port no copia nada** en esta sesión: no hay obligación nueva de
  atribución.
- **El material del juego no se toca:** ni ejecutable, ni `.DFX`/`.VFX`, ni
  `.3df`. Las lecturas fueron en modo lectura sobre `C:\GEX_REZ\`.
- **El lifting no es una vía limpia:** el C generado a partir del ejecutable es
  obra derivada. Refuerza el rechazo de las Estrategias B/C basadas en el
  binario.

---

## 11. Recomendación y siguiente paso técnico

**Recomendación:** no integrar pcrecomp. Mantener la arquitectura DX11 actual.

**Siguiente paso técnico concreto (pequeño y propio):**

1. **Cerrar el vocabulario del pendiente de depth de S-19** usando
   `docs/GPU3D.md` como referencia: distinguir «sin test / sin escritura»,
   «test / sin escritura» y «test / escritura», y separar el clear de color del
   de z. Esto es documentación de diseño, no código de pcrecomp.
2. **Si la fidelidad de mipmaps pasa a prioridad:** añadir cadena de mips en
   `port/src/render/d3d11_texture.c` (`MipLevels = 1` hoy) y sampler con LOD;
   trabajo propio, con el modelo de `gpu3d` como confirmación de enfoque, sin
   copiar su shader.
3. **Nada más.** El resto de la matriz no tiene intersección útil.

**Lo que S-20 sí deja al proyecto:** una respuesta cerrada y medida a «¿nos
sirve pcrecomp?» (**no**), una validación externa del grafo de llamadas, y la
confirmación por herramienta de terceros de que Gex es Glide-only.

---

## 12. Evidencias y reproducibilidad

```powershell
# 1. Censo de imports (herramienta de pcrecomp, binario EU)
wsl -e bash -c "cd /mnt/c/Users/mechaivan/AppData/Local/Temp/pcrecomp_audit && \
  python3 tools/pe/pe_analyze.py '/mnt/c/GEX_REZ/E2_A_ORIGINAL/GEX3D.EXE'"

# 2. Grafo crudo y a nivel de función
wsl -e bash -c "cd /mnt/c/Users/mechaivan/AppData/Local/Temp/pcrecomp_audit && \
  python3 tools/disasm/callgraph.py '/mnt/c/GEX_REZ/E2_A_ORIGINAL/GEX3D.EXE' \
    --bounds /tmp/gex_bounds.csv"

# 3. Cotas desde nuestro mapa (functions.tsv -> start,end hex)
wsl -e bash -c "python3 - <<'PY'
rows=[]
for line in open('/mnt/c/Users/mechaivan/Documents/GitHub/GEX-REZengineered/analysis/EU/functions.tsv'):
    if line.startswith('#'): continue
    p=line.rstrip().split('\t')
    a=int(p[0],16); s=int(p[1]); rows.append((a,a+s))
rows.sort()
with open('/tmp/gex_bounds.csv','w') as o:
    for a,b in rows: o.write('0x%08X,0x%08X\n'%(a,b))
print(len(rows))
PY"

# 4. Nombres de fichero fuente (negativo)
wsl -e bash -c "cd /mnt/c/Users/mechaivan/AppData/Local/Temp/pcrecomp_audit && \
  python3 tools/pe/debug_symbols.py '/mnt/c/GEX_REZ/E2_A_ORIGINAL/GEX3D.EXE' \
    --functions /tmp/gex_funcs.json -o /tmp/gex_src.json"

# 5. Ausencia de Glide en pcrecomp
cd $env:TEMP\pcrecomp_audit
Select-String -Path (Get-ChildItem -Recurse -File | Where-Object { $_.FullName -notmatch '\\\.git\\' }) `
  -Pattern 'glide|3dfx|voodoo' -SimpleMatch:$false   # 0 coincidencias
```

Ficheros de pcrecomp leídos completos o en la parte citada:
`LICENSE`, `NOTICE`, `README.md`, `docs/GPU3D.md`, `docs/PIPELINE.md`,
`docs/PROJECTS.md`, `runtime/gpu3d/{gpu3d.h,gpu3d.c,d3d6.c,gpu3d_selftest.c}`,
`runtime/win32hle/{d3d.c,ddraw.c}`, `tools/disasm/{callgraph.py,disasm32.py}`,
`tools/lift/lift32.py`, `tools/pe/{pe_analyze.py,debug_symbols.py}`,
`cmake/pcrecomp_gpu3d.cmake`.

---

## 13. Preguntas abiertas

1. **¿Existe una edición US con backend Direct3D?** El binario EU es Glide-only.
   No se dispone de un ejecutable US para medir; queda como pregunta, no como
   hipótesis de trabajo. Si apareciera, la matriz cambiaría en la columna de
   entrada (habría `d3d6` como punto de enganche), pero seguiría sin resolver
   `.DFX`/`.VFX`/NCC.
2. **¿Por qué no se importa `grFogColorValue`?** El color de niebla del
   original parece venir de estado por defecto o de otra ruta. No afecta a S-20;
   el port genera la LUT desde la tabla medida. Anotado para REA.
3. **Fidelidad de mips:** sin medir el efecto visual de `MipLevels = 1` frente
   al original a distancia. Sería el único trabajo derivado de esta auditoría,
   y es propio.

---

## 14. Pendientes de S-19 (intactos)

S-20 **no** cierra, modifica ni reinterpreta:

- Tabla de color/luz de 256 entradas.
- Pose propia de `tuxgex2_`.
- Investigación de *depth buffer* (S-20 aporta vocabulario, no una respuesta).

Los porcentajes no cambian: **MAP7 10/15 = 67 %**, barra principal **10 %
(1/10)**.
