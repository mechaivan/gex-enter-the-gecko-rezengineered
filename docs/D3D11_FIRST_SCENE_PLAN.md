# Planificación Técnica: Primer Escenario Original de GEX en Direct3D 11

**Fecha:** 2026-11-07  
**Objetivo:** Determinar el camino mínimo, verificable y seguro para transformar la geometría BSP de un nivel original en datos renderizables por nuestro port D3D11.

---

## 1. Revisión de Documentación y Arquitectura Existente

### 1.1 Componentes D3D11 Implementados

- **R-1: Dispositivo D3D11** (`gex_d3d11_device`) - ✅ COMPLETADO
  - Creación/destrucción del dispositivo en modo HARDWARE/WARP
  - Feature levels 11_1→9_1 registrados
  - Contexto inmediato y manejo de COM
  - 332 checks, 0 fallos

- **R-2: Swapchain DXGI** (`gex_d3d11_swapchain`) - ✅ COMPLETADO
  - Creación sobre HWND existente de I-4
  - 2 buffers R8G8B8A_UNORM con efecto DISCARD
  - Manejo de resize y liberación ordenada de recursos
  - 572 checks, 0 fallos

- **R-3: Renderer D3D11** (`gex_d3d11_renderer`) - ✅ COMPLETADO
  - Render target view desde backbuffer
  - Clear de color configurable y Present
  - Primer salida gráfica visible
  - 145 checks, 0 fallos

- **R-4: Diagnóstico y VSync** - ✅ COMPLETADO
  - VSync configurable, Debug Layer, diagnóstico de dispositivo
  - Medición de tiempo entre frames
  - 145 checks, 0 fallos

- **I-4: Aplicación nativa** (`gex_i4_app`) - ✅ COMPLETADO
  - Integración de ventana, entrada, frame loop y renderer
  - Soporte para D3D11 y null renderer
  - 1,009 checks, 0 fallos

### 1.2 Evidencia de Geometría BSP de Nivel (U-1)

La Subfase C (U-1a…U-1h) está cerrada documentalmente con consolidación final en `U1_CONSOLIDACION.md`. Hechos clave:

- **Contenedor .DFX:** `count` + offsets relativos + imagen relocalizable
- **Descriptor de nivel:** 16 campos con 10 demostrados, 1 hipótesis, 3 sin identificar, 2 parciales
- **Nodo BSP:** 32 bytes (centro, radio, normal, distancia, hijos, tipo)
- **Polígono:** 20 bytes (índices, flags, puntero a UV)
- **Vértice:** 12 bytes (x, y, z)
- **Normal:** 6 bytes (escala 4096)
- **Auxiliar UV:** 12 bytes (U, V, índice de textura de 14 bits)
- **Recorrido de dibujo:** `0x401C00` → `0x4269C2` → emisores → `0x46558A`
- **Opcodes demostrados:** 0x20 (triángulo sólido), 0x24 (triángulo texturizado), 0x28 (cuadrilátero planar), 0x30 (Gouraud sólido), 0x34 (Gouraud texturizado), 0x40/0x48/0x4C (líneas), 0xB4 (texturizado con bbox), 0xF0 (rectángulo de fondo)

> **Auditoría 2026-11-08.** La mecánica de lectura y relocalización del
> contenedor está verificada en
> [`U1_DFX_RELOCATION_AUDIT.md`](reports/u1/U1_DFX_RELOCATION_AUDIT.md): carga completa,
> `aligned = (count + 0x200) & ~0x1FF` dwords, relocalización
> `*(u32*)(B + 4*aligned + off) += B` y compactación a `B` (offset 0). La
> variante `0x00461ECA` también está analizada (audit §H): es una ruta alternativa
> **sin llamadores** en este build, así que S-1 sigue solo la ruta de
> `0x00461E0B`. Esto **documenta** la mecánica necesaria para S-1, que **sí está
> implementada** (ver §5.2 y [`S1_DFX_PARSER.md`](reports/scene/S1_DFX_PARSER.md)); S-2
> (recorrido BSP) también está implementado (ver [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md)).

---

## 2. Selección de Nivel de Prueba

**Nivel elegido: AZTEC16.DFX**

**Justificación:**
- **Complejidad:** Es el nivel más completo (544,586 B, 16,082 entradas, 3,882 vértices, 9,609 polígonos, 3,462 normales)
- **Documentación:** El más detallado en U-1h y U1_CONSOLIDACION.md
- **Representatividad:** Contiene una variedad de geometría BSP que representa mejor el juego completo
- **Evidencia:** Tiene la cadena de regiones más completa para validar el encadenado

**Alternativas consideradas:**
- **CIRCUIT0.DFX:** Más pequeño pero menos completo
- **REZOP2.DFX:** El más pequeño, con menos geometría para validar

---

## 3. Flujo Completo desde DFX hasta Renderizado D3D11

### 3.1 Pipeline de Procesamiento

```
DFX → Parser DFX → Descriptor → Recorrido BSP → Polígonos/Vértices → 
Buffers D3D11 → Shaders → Materiales → Renderizado D3D11
```

### 3.2 Etapas Detalladas

1. **Parser DFX**
   - Lectura del contenedor: `count` + offsets relativos + imagen
   - Relocalización de punteros internos (`0x004735C0`: `imageBase = B + 4*aligned`, `delta = B`)
   - Compactación de la imagen a `B` (offset 0) y descarte de la tabla
   - Extracción del descriptor (`image[0]`)
   - Ruta de referencia: la del cargador principal `0x00461E0B`; la variante
     `0x00461ECA` (audit §H) no se implementa: no tiene llamadores y su copia
     truncada produce punteros colgantes en AZTEC16
   - Referencia: [`U1_DFX_RELOCATION_AUDIT.md`](reports/u1/U1_DFX_RELOCATION_AUDIT.md)

2. **Recorrido BSP**
   - Algoritmo de `0x401C00`: recorre nodos y anexa hojas visibles
   - *Culling* de esfera contra el volumen de vista: **documentado, no
     implementado** ([`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md)).
     Es una prueba de esfera `(centro, radio)` contra 6 semiplanos (near, far y
     cuatro laterales) con tolerancia `-r`, usando dos matrices `int16` 3×3
     (`cam+0x88` = A, `cam+0xA8` = B) y `0x0046999C` (`(M·v) sar 12`). No es
     *clipping*: no recorta geometría.
   - Recorte por coordenadas proyectadas y emisión de la lista de polígonos
     visibles (`0x004269C2`): **implementado** en `port/src/emit/emit.c`
     (`gex_level_emit`, §11). Produce `gex_emit_output`, una lista de
     triángulos ya proyectados, clasificados, subdivididos, con niebla aplicada
     y ordenados. El recorrido y la visibilidad están validados dinámicamente
     (§ 4.3) y la emisión de nivel está validada contra el original
     (§ 18.8 y § 4.3).

3. **Generación de Buffers**
   - Conversión de `gex_emit_output` a vértices e índices: **implementada** en
     `port/src/geometry/geometry.c` (§12), portable y sin D3D11
   - Creación de vertex/index buffers en D3D11: **implementada** en
     `port/src/render/d3d11_mesh.c` (§13), Windows-only
   - El `D3D11_INPUT_ELEMENT_DESC` y el `ID3D11InputLayout` **no** se crean
     todavía: necesitan la firma de un shader (Módulo 5). El layout de 28 B está
     fijado con constantes `GEX_VERTEX_OFFSET_*` y `_Static_assert`

4. **Materiales y Texturas**
   - Carga de .VFX: tabla de texturas en `0x006488F4`
   - Conversión de formatos NCC → D3D11
   - Creación de texture views y samplers

5. **Renderizado D3D11**
   - Preparación del pipeline con shaders
   - Actualización de constant buffers
   - Dibujo mediante DrawIndexed

---

## 4. Formatos Demostrados vs. Pendientes de Validación

### 4.1 Suficientemente Demostrados

- **Contenedor .DFX:** Estructura completa validada en tres niveles
- **Descriptor de nivel:** Encadenado exacto demostrado
- **Nodo BSP:** Estructura y tipos validados
- **Polígono:** Formato completo con flags
- **Vértice/Normal/Auxiliar UV:** Tamaños y contenido confirmados
- **Opcodes:** Handlers demostrados para 0x20, 0x24, 0x28, 0x30, 0x34, 0x40/0x48/0x4C, 0xB4, 0xF0
- **Tabla de texturas:** Índice de 14 bits → .VFX

### 4.2 Necesitan Validación (estado a 2026-11-12)

- **Shaders:** **resuelto.** Los escriben los módulos 5A y 4C: vertex/pixel
  shader propios, compilados en ejecución con `d3dcompiler_47.dll`, con
  muestreo de textura y modulación por el color por vértice (§14 y §18).
- **Formato de texturas NCC:** **resuelto.** El bloque de 112 B de `+0x14` es
  una `GuNccTable` (no una paleta) y los formatos `YIQ_422`, `ARGB_1555` y
  `ARGB_4444` están decodificados en CPU con salida RGBA8 (§17 y §18).
- **Clipping:** El algoritmo BSP original (`0x401C00`) no incluye clipping
  explícito; sí hace *culling* de esfera contra 6 semiplanos, ya documentado en
  [`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md)
- **Alpha blending:** la ecuación básica está **resuelta y corregida** (2026-11-12).
  Para ARGB_4444, nGlide genera el programa `r9.a = texel.a × v0.a`, pero la
  captura de 6 000 vértices demuestra que el vértice de MAP7 no lleva canal alfa:
  el color llega en tres flotantes B/G/R y el alfa efectivo de la unidad de mezcla
  es constante `1.0`. Por tanto, en esta ruta la salida es `texel.a`; el port
  ya no multiplica el alfa del texel por el byte alto del opcode y la regresión
  correspondiente falla con el comportamiento anterior (§19.8 y §19.11).
  El modo `(1,5,4,0)` queda reproducido para la geometría ordinaria y la mezcla
  `(1,4,4,0)` de los seis triángulos de textura 370 se implementó en S-7
  (§19.12). Sigue abierta la escala RGB 0..2 frente a la normalización 0..1
  (§19.11).

---

### 4.3 Estado tras la validación dinámica de S-2 (2026-11-11)

- **Cadena de cámara: validada dinámicamente.** El port reproduce **bit a
  bit** M, A, B, `a_cam` y `b_cam` del ejecutable original para la cámara
  capturada en la ruta 3D de AZTEC16. Se corrigieron tres defectos reales (los
  ángulos Euler se niegan, `M2` se aplica por columnas y la tabla
  trigonométrica trunca). Detalle y valores en
  [`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md) § 14.
- **Nivel de referencia (2026-11-11, 2.ª tanda):** el juego carga
  `C:\GEX_REZ\GEX2\level\map7.dfx`, no `AZTEC16.DFX`. Con ese nivel, el
  recorrido del port reproduce **18/18 frames** con el conteo y la lista
  completa de hojas visibles idénticos al original (§ 9 de
  [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md)).
- **Contexto de emisión (2026-11-11, 3.ª y 4.ª tanda):** capturado el contexto
  real del original (`0x65CD60`: la `O` escalada por 1,6; traslación en
  `+0x14`; focal/cx/cy/near_z; LUT y umbrales de niebla) y reproducido **bit a
  bit** en el port, incluida la **proyección** (las profundidades capturadas en
  `[0x647430]`/`[0x64742C]`/`[0x6474A0]`). La profundidad de referencia del
  original es el **máximo** de las tres (`0x426CC1..0x426D06`); una pasada
  anterior la tomó erróneamente como mínimo y dejó una regresión en el orden
  de dibujo, ya corregida.
- **Cámara original integrada en el renderer (2026-11-11):** el escenario
  `map7.dfx` se dibuja con la cámara real del juego. El port reconstruye
  la matriz de emisión `cam+0xE0` desde el estado de cámara
  (`gex_cam_build_emit_matrix`), recorre el BSP con la prueba de esfera
  original y proyecta con los parámetros del juego (focal 320, centro
  256/192, plano cercano 160), sin matriz sintética ni encuadre automático.
  Resultado frente al original: mismas 307 hojas visibles (mismo orden),
  misma matriz de emisión bit a bit y los mismos 1123 triángulos **en el
  mismo orden de dibujo**. Verificado con GPU hardware (D3D11 11_1) y
  ventana Win32 de 960×540. El modo sintético se conserva con
  `--diagnostic-view`. Detalle en
  [`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md) § 15.
- **Contrato de emisión (§ 11): validado contra el original.** La emisión de
  nivel reproduce **triángulo a triángulo** el resultado del original: mismo
  conjunto (1123 en el frame de referencia, con las profundidades idénticas
  bit a bit en los 3429 polígonos), **mismo orden de dibujo** (1123/1123) y
  mismas fases de subdivisión (27 polígonos, 25 abortos por `det2d`, 39
  subtriángulos intentados, 0 emitidos). La aparente diferencia "1252 frente a
  1123" era un artefacto de medición: `0x46558A` cuenta comandos de todo tipo
  y 129 de ellos no son triángulos de nivel. Ver
  [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md) § 9.5.

## 5. Arquitectura Mínima por Módulos

### 5.1 Módulos Requeridos

#### Módulo 1: Parser DFX — implementado (`gex/asset/dfx.h`, `src/asset/dfx.c`)
- **Responsabilidades:**
  - Lectura y validación del contenedor .DFX
  - Relocalización de punteros internos
  - Extracción del descriptor de nivel
- **Estructuras de datos (implementadas):**
  ```c
  typedef struct gex_dfx_container {
      uint32_t count;
      uint32_t *offsets;
      uint8_t *image;
      size_t image_size;
      size_t data_size;
      uint32_t aligned;
  } gex_dfx_container;

  typedef struct gex_dfx_descriptor {
      uint32_t root_bsp;
      uint32_t field_0x04;      /* ... campos demostrados / sin identificar */
      /* vertex_count, polygon_count, normal_count, tablas, ... */
  } gex_dfx_descriptor;

  typedef struct gex_dfx_level {
      gex_dfx_descriptor descriptor;
      uint8_t *vertex_data;
      uint8_t *polygon_data;
      int16_t *normal_data;
  } gex_dfx_level;
  ```
- **Interfaz (implementada):**
  ```c
  gex_dfx_status gex_dfx_parse(const void *data, size_t size, gex_dfx_container *out);
  gex_dfx_status gex_dfx_load(const char *path, gex_dfx_container *out);
  gex_dfx_status gex_dfx_relocate(gex_dfx_container *container, uint32_t delta);
  gex_dfx_status gex_dfx_load_level(const gex_dfx_container *container,
                                    gex_dfx_level *out);
  void gex_dfx_release_container(gex_dfx_container *container);
  void gex_dfx_release_level(gex_dfx_level *level);
  ```

#### Módulo 2: Recorrido BSP — implementado (`gex/bsp.h`, `src/bsp/bsp.c`)
- **Responsabilidades:**
  - Recorrer el árbol BSP (`0x401C00`): **estructural, hecho**
  - Recorrer nodos y añadir hojas visibles: **hecho con predicado inyectado**
  - Aplicar la visibilidad original de cámara: **implementada y auditada**
    ([`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md)). Incluye la cadena
    de orientación (`0x46DD40` → `0x46E643` → `0x405C41`, §6 del documento
    citado) para construir `M = *[cam+0xE8]`, las matrices A/B y la prueba de
    esfera contra seis semiplanos. Se activa pasando `cam_ctx` a `gex_bsp_walk`.
    La integración con la emisión de polígonos **está hecha**: `gex_level_emit`
    consume el resultado del recorrido (§11).
  - Generar lista de polígonos visibles: **implementada** en
    `port/src/emit/emit.c` (`gex_level_emit`, §11), con contrato documentado en
    [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md) §5. La cadena original
    `0x43DC3A` → `0x43DED0` → `0x4269C2` → `0x426256`/`0x426588` → buckets →
    `0x469836` → `0x46558A` está reproducida en código; lo que **no** existe
    es la comparación cuantitativa de la emisión contra el ejecutable, así que S-2 sigue abierto.
  - Requisitos que el generador cubre (resumen de §5.12, ya implementados
    por `gex_level_emit` y consumidos tal cual por el Módulo 3):
    transformación con `M = *[cam+0xE0]`, *culling* 2D por determinante,
    subdivisión a cuatro triángulos si `maxz < 0x6A4`, color por vértice con
    niebla, UV de 8 bits + word de textura de 14 bits, orden por
    `(z>>2) + 4*capa` y respeto de los flags `0x8000` (oculto) y `0x0004`
    (forzar sólido). La capacidad se reserva **por triángulo emitido**, no por
    polígono: el original reserva `0x34` B por polígono y puede desbordar al
    subdividir.
- **Estructuras de datos (implementadas):**
  ```c
  typedef struct gex_bsp_walk_result {
      uint32_t *leaves;
      uint32_t count;
      uint32_t capacity;
  } gex_bsp_walk_result;

  typedef int (*gex_bsp_visible_fn)(const uint8_t *image, size_t image_size,
                                    uint32_t node_offset, void *ctx);
  ```
- **Interfaz (implementada):**
  ```c
  gex_bsp_status gex_bsp_walk(const uint8_t *image, size_t image_size,
                              uint32_t root_offset,
                              gex_bsp_visible_fn visible, void *ctx,
                              const void *cam_ctx,
                              gex_bsp_walk_result *out);
  void gex_bsp_walk_free(gex_bsp_walk_result *r);
  ```

#### Módulo 3: Generador de geometría y buffers D3D11 — IMPLEMENTADO (2026-11-11)

Se implementó en **dos módulos separados**, no en un `gex_buffer_builder.h/c`
único: la conversión es portable y la creación de recursos es Windows-only.
El diseño original de esta sección (que partía de `gex_visible_polygon_list`,
`vertices` y `normals` en crudo) quedó obsoleto cuando `gex_level_emit` pasó a
ser la entrada real: los triángulos ya llegan proyectados, con color por
vértice, UV, textura, capa, flags y niebla aplicada.

##### 3a. Conversión portable — `gex/geometry.h`, `src/geometry/geometry.c`

```c
typedef struct {
    float    x, y, z;   /* píxeles proyectados + profundidad de emisión */
    uint32_t color;     /* AARRGGBB por vértice (niebla ya aplicada)        */
    float    u, v;      /* UV normalizadas 0..1 desde bytes 0..255           */
    uint16_t texture;   /* índice de textura del registro UV (14 bits)       */
    int8_t   layer;     /* byte[uv+0x0B] con signo                           */
    uint8_t  flags;     /* GEX_EMIT_F_* del triángulo de origen              */
} gex_vertex;           /* 28 B, sin relleno                                 */

typedef struct {
    gex_vertex *vertices;
    uint32_t   *indices;
    size_t      vertex_count;
    size_t      index_count;      /* 3 * triangle_count */
    size_t      triangle_count;
    size_t      skipped_clipped;  /* GEX_EMIT_F_DEPTH_CLIPPED descartados */
} gex_geometry;

gex_geom_status gex_geometry_build(const gex_emit_output *emit,
                                   gex_geometry *out);
void gex_geometry_free(gex_geometry *geom);
const char *gex_geom_status_name(gex_geom_status status);
```

Estados: `GEX_GEOM_OK`, `GEX_GEOM_ERR_ARG`, `GEX_GEOM_ERR_RANGE`,
`GEX_GEOM_ERR_NOMEM`, `GEX_GEOM_ERR_OVERFLOW`.

##### 3b. Recursos D3D11 — `gex/render/d3d11_mesh.h`, `src/render/d3d11_mesh.c`

```c
typedef struct gex_d3d11_mesh {
    ID3D11Buffer *vertex_buffer;
    ID3D11Buffer *index_buffer;
    UINT          vertex_count, index_count;
    UINT          vertex_stride;   /* GEX_VERTEX_STRIDE = 28 */
    UINT          index_stride;    /* 2 o 4                  */
    DXGI_FORMAT   index_format;    /* R16_UINT o R32_UINT    */
    UINT          vertex_buffer_bytes, index_buffer_bytes;
    HRESULT       last_hresult;
    int           initialized;
} gex_d3d11_mesh;

gex_d3d11_mesh_status gex_d3d11_mesh_create(ID3D11Device *device,
                                            const gex_geometry *geom,
                                            gex_d3d11_mesh *mesh);
gex_d3d11_mesh_status gex_d3d11_mesh_create_from_emit(
    ID3D11Device *device, const gex_emit_output *emit, gex_d3d11_mesh *mesh);
void gex_d3d11_mesh_destroy(gex_d3d11_mesh *mesh);
const char *gex_d3d11_mesh_status_name(gex_d3d11_mesh_status status);
```

No se crea `D3D11_INPUT_ELEMENT_DESC` ni `ID3D11InputLayout`: requieren la firma
del shader, que pertenece al Módulo 5. El layout queda descrito por
`GEX_VERTEX_OFFSET_POSITION/COLOR/UV/TEXTURE/LAYER/FLAGS` y verificado con
`_Static_assert`. Detalles y decisiones: §12 y §13.

#### Módulo 4: Cargador de Texturas — PARCIAL (4A: el contenedor, 2026-11-11)

La interfaz que se había supuesto aquí (`gex_texture_loader.h/c` con
`gex_vfx_parse` y `gex_texture_table_build`) **no existe**: se ha sustituido por
la arquitectura real, la del **Módulo 4A**, que trabaja sobre el contenedor
`.VFX` ya demostrado contra el ejecutable original.

**4A. Contenedor `.VFX` — IMPLEMENTADO** (`gex/vfx.h`, `src/asset/vfx.c`, portable)

- **Responsabilidades (las que sí están demostradas):**
  - cargar el `.VFX` del nivel y construir su **tabla de texturas**, la misma
    que el original construye en `0x006488F4` desde `0x00461C32`;
  - exponer, por entrada, el formato (`+0x0C`), el bloque de datos
    (`+0x8C`, tamaño en `+0x84`) y la **tabla NCC** del formato `YIQ_422`
    (`+0x14`, 112 B; el nombre "paleta" era erróneo y se corrigió en el
    Módulo 4B, §17);
  - validar estrictamente ruta, cabecera, offsets, tamaños, conteos y
    multiplicaciones, liberando todo en error.
- **Interfaz real:**
  ```c
  gex_vfx_status gex_vfx_open(gex_vfx_file *file, const char *path);
  gex_vfx_status gex_vfx_parse(gex_vfx_file *file, const uint8_t *data,
                                size_t size);
  void          gex_vfx_close(gex_vfx_file *file);
  int           gex_vfx_find_index(const gex_vfx_file *file, uint32_t index14);
  ```
- **Correspondencia con la geometría:** el índice de textura de 14 bits del
  `.DFX` indexa **directamente** esta tabla (en AZTEC16: 9 609 polígonos usan
  los índices 0..3 sobre 260 entradas).
- **Lo que se implementó después (Módulo 4B):** el **decodificador de píxel**,
  con el formato de píxel, las dimensiones y la tabla NCC **demostrados**
  (ver §4B). Detalle, evidencia y límites:
  [`docs/VFX_TEXTURE_FORMAT.md`](VFX_TEXTURE_FORMAT.md).

**4B. Investigación del formato de píxel (2026-11-11) — CERRADO**

- El **Módulo 4B** (2026-11-11, con auditoría correctiva) cerró el **formato
  de píxel**, las **dimensiones** y la **tabla NCC**: los identificadores 1, 11
  y 12 son `GR_TEXFMT_YIQ_422`, `GR_TEXFMT_ARGB_1555` y `GR_TEXFMT_ARGB_4444`
  de Glide 2.x; el bloque de 112 B de `+0x14` es una `GuNccTable` (no una
  paleta) y las dimensiones salen del LOD (`256 >> lod`) y del aspecto
  (`8x1`…`1x8`), con el tamaño del bloque coincidiendo en **15 251 de 15 251
  registros** de los 37 `.VFX` originales.
- Hay **decodificadores CPU portables** (`port/src/asset/vfx_decode.c`:
  `gex_vfx_decode_argb1555`, `gex_vfx_decode_argb4444`,
  `gex_vfx_decode_yiq422`, `gex_vfx_decode_level`) con salida **RGBA8** y alfa
  recto, más `gex_vfx_texture_info_get` para las dimensiones. 2 968
  comprobaciones, 0 fallos.

**4C. Integración de texturas en D3D11 — CERRADO (2026-11-11)**

- **Banco de texturas portable** (`gex/vfx_texture.h`, `src/asset/vfx_texture.c`):
  carga el `.VFX` del nivel y decodifica a RGBA8 las entradas que la geometría
  usa de verdad, indexadas por el índice de 14 bits.
- **Atlas D3D11** (`gex/render/d3d11_texture.h`, `src/render/d3d11_texture.c`):
  una textura 2D con todas las del nivel dentro (cada una con un texel de
  borde replicado), su `ID3D11ShaderResourceView`, un sampler **lineal + WRAP**
  (los valores por defecto de Glide 2.x, que el juego nunca cambia) y la tabla
  constante que traduce el índice del `.VFX` en posición y tamaño.
- **Shader**: el vertex shader pasa la UV y el índice de textura
  (`nointerpolation uint`) y el pixel shader muestrea el atlas y modula el
  RGB por vértice con el texel. En MAP7 el vértice no aporta alfa: el alfa
  de salida procede del texel (1.0 para texturas opacas), según §19.8 y §19.11.
- **Aplicación**: con `--level` se deduce el `.VFX` del `.DFX`, se carga, se
  crea el atlas y se enlaza al pipeline. Sin `--level` (el cubo de prueba) no
  se toca nada.
- **Verificado en ejecución real** con GPU hardware y ventana Win32: el nivel
  de AZTEC16 sale **texturizado** (3 101 colores distintos en la captura de la
  ventana, antes era una maqueta de color plano). Detalle en §18.

- Crear `ID3D11Texture2D`/`ID3D11ShaderResourceView` a partir de las
  entradas decodificadas y atender el índice de 14 bits desde el shader.
- Ya no depende de cerrar el decodificador: el dato es real y está decodificado.
- Falta decidir el formato de recurso (`DXGI_FORMAT_R8G8B8A8_UNORM`), la
  cadena de mipmap y el modo de filtrado, y conectar el índice de 14 bits del
  `.DFX` con la textura en el shader.
#### Módulo 5: Integración con el renderer D3D11 — PARCIAL (5A implementado, 2026-11-11)

La interfaz original de esta sección (`gex_d3d11_scene.h/c` con
`gex_d3d11_scene_load` y `gex_d3d11_scene_render`) **no existe en el port** y
queda sustituida por la arquitectura real: el renderer R-3 (`gex_d3d11_renderer`)
consigue una geometría opcional y la dibuja antes de cada `Present`. No hay
un objeto "escena" porque todavía no hay materiales con iluminación (las
texturas del `.VFX` sí están, desde el Módulo 4C: §18).

**5A. Pipeline de dibujo — `gex/render/d3d11_pipeline.h`, `src/render/d3d11_pipeline.c`** (Windows-only)

```c
typedef struct gex_d3d11_pipeline {
    ID3D11Device *device;              /* prestado (R-1) */
    ID3D11DeviceContext *context;      /* prestado (R-1) */
    ID3D11VertexShader *vertex_shader;
    ID3D11PixelShader *pixel_shader;
    ID3D11InputLayout *input_layout;
    ID3D11RasterizerState *rasterizer;
    ID3D11BlendState *blend;
    ID3D11DepthStencilState *depth_stencil;
    ID3D11Buffer *constant_buffer;
    HMODULE       compiler_module;
    HRESULT       last_hresult;
    char          last_error[192];
    int           initialized;
    uint64_t      draw_calls;
    uint64_t      triangles_drawn;
} gex_d3d11_pipeline;

gex_d3d11_pipeline_status gex_d3d11_pipeline_init(gex_d3d11_pipeline *pipeline,
                                                   const gex_d3d11_device *device);
gex_d3d11_pipeline_status gex_d3d11_pipeline_set_target(
    gex_d3d11_pipeline *pipeline, ID3D11RenderTargetView *rtv,
    UINT width, UINT height, UINT ref_width, UINT ref_height);
gex_d3d11_pipeline_status gex_d3d11_pipeline_draw(gex_d3d11_pipeline *pipeline,
                                                   const gex_d3d11_mesh *mesh);
void gex_d3d11_pipeline_shutdown(gex_d3d11_pipeline *pipeline);
```

**5B. Integración en el renderer — `gex/render/d3d11_renderer.h`**

```c
gex_d3d11_renderer_status gex_d3d11_renderer_set_geometry(
    gex_d3d11_renderer *renderer,
    gex_d3d11_pipeline *pipeline,
    gex_d3d11_mesh *mesh,
    UINT ref_width, UINT ref_height);
```

El renderer guarda la geometría como **punteros prestados** y la dibuja entre
el `ClearRenderTargetView` y el `Present`. Si no hay geometría, el
comportamiento es exactamente el anterior (limpiar y presentar).

**Pendiente del Módulo 5 (estado a 2026-11-11):** materiales NCC con
iluminación, **estado de profundidad real** (*depth buffer*) y el
`D3D11InputLayout` definitivo cuando exista la firma del shader de
producción. Las **texturas del Módulo 4 ya están** (Módulo 4C, §18) y el
nivel real ya se carga (§16): lo que queda es el material y la profundidad.

### 5.2 Orden de Implementación

1. **Módulo 1: Parser DFX** - Base para todos los demás
2. **Módulo 2: Recorrido BSP** - Lógica de selección de geometría
3. **Módulo 3: Generador de Buffers** - Conexión con D3D11
4. **Módulo 4: Cargador de Texturas** - Recursos para renderizado
5. **Módulo 5: Integración** - Punto de entrada completo

**Estado real (2026-11-11):** el parser DFX (Módulo 1) está implementado en
`port/` ([`S1_DFX_PARSER.md`](reports/scene/S1_DFX_PARSER.md)); el recorrido BSP
estructural, la visibilidad de cámara y la emisión de polígonos (Módulo 2)
están implementados y auditados ([`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md),
[`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md)): 889 comprobaciones
de cámara + 37 de BSP + 38 855 de emisión, 0 fallos. La **emisión de polígonos**
también está implementada (`gex_level_emit`, §11) y auditada con 38 855
comprobaciones; la validación dinámica del recorrido y la visibilidad está hecha (§ 4.3), pero falta la comparación cuantitativa de la emisión contra el ejecutable
original, así que no se declara cerrada.

El **Módulo 3 está implementado en sus dos mitades**: la conversión portable
`gex_emit_output → gex_geometry` (§12) y la creación de vertex/index buffers
D3D11 (§13), con 6 963 y 108 comprobaciones respectivamente. El **Módulo 5A**
también: shaders, `ID3D11InputLayout`, estados y `DrawIndexed` (§14), con 137
comprobaciones offscreen con WARP. Lo que **no** existe todavía es el Módulo 4
(cargador de texturas) y el resto del Módulo 5 (materiales, profundidad real,
texturas). La investigación de la carga `.DFX` está cerrada
([`U1_DFX_RELOCATION_AUDIT.md`](reports/u1/U1_DFX_RELOCATION_AUDIT.md), incluida la
variante `0x00461ECA` en §H).

---

## 6. Pruebas Unitarias y de Integración

### 6.1 Pruebas Unitarias

- **Parser DFX:**
  - Validación de estructura .DFX (AZTEC16.DFX)
  - Corrección de relocalización de punteros
  - Extracción exacta del descriptor

- **Recorrido BSP:**
  - Recorrido completo del árbol BSP
  - Selección correcta de polígonos visibles
  - Validación con datos conocidos de AZTEC16

- **Generador de Buffers (implementado, §12 y §13):**
  - Conversión exacta de cada triángulo emitido a tres vértices de 28 B con
    posición, profundidad, color, UV, textura, capa y flags
  - Índices correctos para todos los triángulos, incluidas subdivisiones y
    pasadas de niebla
  - Deduplicación exacta y determinista por igualdad de los 28 B
  - Triángulos clipeados por profundidad descartados y contados
  - Creación real de `ID3D11Buffer` de vértices e índices con WARP y hardware
  - Errores: punteros nulos, conteos incoherentes, overflow, fallo de reserva,
    índice fuera de rango, doble creación y liberación repetida

- **Cargador de Texturas:**
  - Parseo correcto de .VFX
  - Creación de texturas D3D11
  - Resolución de índices de 14 bits

### 6.2 Pruebas de Integración

- **Carga completa de AZTEC16:**
  - Desde .DFX hasta buffers D3D11
  - Validación de conteos (vértices, polígonos, normales)
  - Verificación de integridad de datos

- **Renderizado básico (implementado el 2026-11-11, §14):**
  - Dibujo de geometría sin texturas: **hecho** (color por vértice); desde el
    Módulo 4C el pipeline además **muestrea la textura** del `.VFX` (§18)
  - Validación visual simple (siluetas): pendiente de una escena real; hoy se
    comprueba **pixel a pixel** en render offscreen con WARP (posición,
    colores e interpolación)
  - Sin ejecución del juego, solo renderizado: las pruebas son offscreen, sin
    ventanas ni demos interactivas

### 6.3 Herramientas de Prueba

- **Fixtures:** Datos de AZTEC16.DFX preprocesados para validación
- **Mock de D3D11:** Para pruebas sin dispositivo real
- **Comparación binaria:** Verificación exacta de estructuras de datos

---

## 7. Hitos Pequeños y Verificables

### Hito 1: Parser DFX Operativo
- **Estado:** ✅ IMPLEMENTADO (2026-11-08). El parser del contenedor (Módulo 1)
  está implementado en `port/` ([`S1_DFX_PARSER.md`](reports/scene/S1_DFX_PARSER.md)) y
  valida AZTEC16.DFX (16 082 entradas, 3 882 vértices, 9 609 polígonos). Esto no
  cierra el escenario completo: la integración sigue pendiente.
- **Objetivo:** Leer AZTEC16.DFX y extraer descriptor
- **Criterio de éxito:**
  - `gex_dfx_load` carga AZTEC16.DFX sin errores (hecho)
  - Descriptor extraído con conteos correctos (16 082 entradas, 3 882 vértices,
    9 609 polígonos)
  - Tests unitarios: cobertura de los casos documentados

### Hito 2: Recorrido BSP Funcional
- **Estado:** 🔄 PARCIAL (2026-11-11). Recorrido estructural, visibilidad de
  cámara **y emisión de polígonos** implementados y auditados en `port/`
  ([`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md),
  [`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md)); falta la
  **comparación cuantitativa de la emisión contra el ejecutable original**, por lo que el hito no
  se declara completo.
- **Objetivo:** Implementar algoritmo de `0x401C00` para recorrer nodos y generar
  lista de polígonos visibles.
- **Criterio de éxito:**
  - Recorrido completo del árbol BSP (estructural: hecho)
  - Lista de polígonos visibles generada (`gex_level_emit`, §11: hecho a nivel
    estático y estructural)
  - Validación con nodos conocidos de AZTEC (estructural: hecho; dinámica contra
    el ejecutable: pendiente)

**Estado 2026-11-11:** recorrido estructural implementado en `port/`
(`gex_bsp_walk`, `S2_BSP_TRAVERSAL.md`): AZTEC16 produce 815 hojas con predicado
NULL. La visibilidad original (cámara) está implementada en
[`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md) — prueba de esfera
contra 6 semiplanos con matrices A/B y orden de apilado — y auditada contra el
desensamblado: 889 comprobaciones de cámara + 37 de BSP, 0 fallos, integradas
en `build.ps1 test` y `make test`. `port/` sigue usando el predicado inyectado
cuando no se pasa `cam_ctx`.

**Emisión (implementada el 2026-11-11):** la ruta está descrita de extremo a
extremo en [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md) §5 (llamada,
descriptores, proyección a píxeles de 10 bits, subdivisión, niebla, emisores,
buckets, diferencias con modelos y con la primitiva 2D `0x4FF06F`) y se
implementa en `gex_level_emit` (§11), con 38 855 comprobaciones. Sigue
pendiente la comparación cuantitativa de la emisión contra el ejecutable: sin ella no se puede
afirmar que el port reproduce el orden y los colores reales de una escena.


### Hito 3: Buffers D3D11 Generados
- **Estado:** ✅ IMPLEMENTADO (2026-11-11) en lo que el hito pedía —conversión y
  creación de buffers—, con una corrección de criterio: el objetivo «3 882
  vértices» describía el **vertex buffer del nivel completo**, no lo que produce
  la emisión. `gex_level_emit` emite triángulos ya transformados, y la
  deduplicación exacta reduce 6 726 esquinas a 3 918 vértices en AZTEC16 con la
  cámara sintética de prueba. Las 3 882 entradas de la tabla de vértices DFX son
  otra cosa (la fuente sin proyectar) y no se usan como vértices de dibujo.
- **Objetivo:** Convertir geometría a buffers D3D11
- **Criterio de éxito:**
  - Vertex buffer creado con los vértices de la geometría emitida (hecho:
    3 918 en AZTEC16 con la cámara de prueba)
  - Index buffer creado con índices correctos (hecho: 6 726 índices, todos en
    rango, verificados también por lectura de vuelta desde la GPU)
  - Tests de conversión: exactitud bit a bit verificada (6 963 comprobaciones
    portables + 108 de D3D11, 0 fallos)
- **Lo que este hito no incluye:** shaders, `ID3D11InputLayout`, texturas y
  `DrawIndexed`. Los buffers existen y son verificables; **no hay renderizado
  visible**.

### Hito 4: Texturas Cargadas
- **Objetivo:** Cargar .VFX y crear texturas D3D11
- **Criterio de éxito:**
  - Tabla de texturas construida desde GEX.VFX
  - Texturas D3D11 creadas exitosamente
  - Resolución correcta de índices de 14 bits

### Hito 5: Primer Renderizado Completo
- **Estado:** 🔄 PARCIAL (actualizado 2026-11-12). El **Módulo 5A** ya tiene el pipeline de
  dibujo completo (§14): shaders, `ID3D11InputLayout`, estados, `DrawIndexed`.
  El **Módulo 5B** carga geometría real de niveles y el Módulo 4C aporta las
  texturas. Además, MAP7 ya se ejecuta en la ventana Win32 con GPU hardware:
  la trayectoria real de posición avanza durante 428 updates, re-emite la
  escena y actualiza los buffers D3D11, terminando en el encuadre del menú.
  **No es todavía la secuencia original completa**: falta interpolar la
  orientación y aislar el estado que activa los elementos del menú. También
  faltan materiales NCC con iluminación, *depth buffer*, blending por
  polígono del original, niebla después de la textura y `WM_SIZE`.
- **Objetivo:** Renderizar AZTEC16 con D3D11
- **Criterio de éxito:**
  - Geometría renderizada (siluetas reconocibles)
  - Sin crashes o errores de D3D11
  - Presentación estable a 60 FPS

---

## 8. Bloqueos Reales y Riesgos

### 8.1 Bloqueos Técnicos

1. **Shaders:** 
   - No están documentados en U-1
   - Solución: Implementar shaders básicos (posición, color simple)
   - Riesgo: Posible necesidad de shaders más complejos

2. **Formato de Texturas NCC:**
   - Conversión a D3D11 no documentada
   - Solución: Investigar formato NCC y probar conversiones
   - Riesgo: Posible necesidad de herramientas de conversión

3. **Sistema de Coordenadas:**
   - Transformaciones entre espacios de coordenadas no documentadas
   - Solución: Inferir desde datos de vértices
   - Riesgo: Posible necesidad de ajustes manuales

### 8.2 Riesgos de Proyecto

1. **Complejidad de AZTEC16:**
   - Nivel grande puede exceder memoria o rendimiento
   - Mitigación: ImplementarLOD o usar nivel más pequeño si necesario

2. **Dependencias de D3D11:**
   - Dispositivos con diferentes feature levels
   - Mitigación: Validar en WARP y hardware mínimo

3. **Validación Visual:**
   - Sin ejecución del juego, difícil validar renderizado correcto
   - Mitigación: Comparación con capturas de pantalla originales

---

## 9. Evidencias, Decisiones y Pendientes

### 9.1 Decisiones Técnicas

1. **Enfoque incremental:** Implementar hitos pequeños y verificables
2. **Uso exclusivo de datos demostrados:** No asumir funcionalidades no documentadas
3. **AZTEC16 como nivel de prueba:** Completo y bien documentado
4. **Integración con renderer existente:** Reutilizar componentes R-1 a R-4

### 9.2 Pendientes Expresos (estado a 2026-11-12)

1. ~~**Shaders:** Necesarios pero fuera del alcance de U-1~~ → **hecho**
   (Módulo 5A: vertex/pixel shader con `d3dcompiler_47.dll`; Módulo 4C: además
   muestreo de textura y modulación por el color por vértice).
2. ~~**Formato NCC:** Requiere investigación adicional~~ → **hecho** (Módulo 4B
   con la auditoría correctiva: `GuNccTable`, `GR_TEXFMT_YIQ_422` /
   `_ARGB_1555` / `_ARGB_4444` y decodificadores CPU verificados; Módulo 4C:
   las texturas se suben a D3D11).
3. **Clipping:** Implementación futura con viewport (el *culling* de esfera de
   `0x401C00` ya está implementado en
   [`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md) y `port/src/camera/camera.c`)
4. **Alpha blending:** la ecuación básica está **resuelta y corregida**
   (2026-11-12). En MAP7, el vértice entregado a Glide contiene tres flotantes
   B/G/R, sin canal alfa; el alfa efectivo es constante 1.0. Para ARGB_4444,
   la salida es por tanto el alfa del texel. El port ya no utiliza el byte alto
   del comando como alfa y la prueba de regresión detecta el comportamiento
   anterior (§19.8 y §19.11). La mezcla por comando de los seis triángulos de
   textura 370 se implementó en S-7 (§19.12). Queda pendiente la escala del
   color RGB 0..2 frente a la normalización 0..1 del port (§19.11).
5. **Materiales de producción, *depth buffer* y niebla después de la
   textura:** el recorrido, la visibilidad y la emisión de nivel ya están
   validados contra el ejecutable original (§ 4.3 y § 18.8) y la **cámara real
   del juego está integrada en el renderer** (matriz `cam+0xE0` reconstruida
   bit a bit, misma visibilidad y mismo orden de dibujo). Quedan pendientes
   los materiales, el *depth buffer* y la niebla por polígono.

### 9.3 Evidencias Clave

- `U1_CONSOLIDACION.md`: Estado final de geometría BSP
- `U1H_RESULTADOS.md`: Estructuras de datos demostradas
- Código existente R-1 a R-4: Base para renderizado
- Datos de AZTEC16.DFX: Caso de prueba completo

---

## 10. Siguiente Hito Concreto

**Siguiente hito: construir la primera secuencia completa de entrada al menú
principal en DX11**, usando MAP7 como escenario de referencia. La infraestructura
ya carga el nivel real, reproduce la cámara estática medida, emite la geometría
en el orden original y presenta la escena en una ventana Win32 con GPU hardware.
El trabajo inmediato deja de ser «conseguir dibujar un nivel» y pasa a reconstruir
la experiencia de entrada: movimiento y temporización de la cámara original,
encuadre final del menú, interfaz DX11 y navegación de sus opciones.

> **Estado (2026-11-13).** El **movimiento y la orientacion de la camara** ya
> estan integrados: el port reproduce los 428 frames del vuelo, gira con el
> *look-at* del original y termina en el encuadre del menu
> `(2243, 487, 196)`, Euler `(-29, 0, 2842)`, en una ventana real con GPU
> hardware. Lo que queda del hito es la **interfaz DX11** y su navegacion.
> Detalle en `S3_MENU_CAMERA_SEQUENCE.md` 6.4 y 8.

**La secuencia original ya está capturada y medida** (2026-11-12): al entrar en
la ruta 3D la cámara **vuela sola** 428 frames (~17,1 s a ~25 fps) desde el
encuadre por defecto del nivel `(2341, 4071, 3074)` hasta el encuadre del menú
`(2243, 487, 196)`, y se queda allí. Método, tabla temporal, mecanismo
y límites en [`S3_MENU_CAMERA_SEQUENCE.md`](reports/scene/S3_MENU_CAMERA_SEQUENCE.md); las
428 muestras en `analysis/menu_camera_map7.tsv`. Para implementarla en DX11
falta el instante de aparición de los elementos del menú.

Avances del 2026-11-13 (`S3_MENU_CAMERA_SEQUENCE.md` § 4.5-4.14):

- **De dónde salen los datos**: `level\map7.dfx`, abierto por `0x461B90` en el
  mismo instante en que la cámara despega; `0x461E0B` devuelve su **imagen
  compactada**, que es la misma región que el parser del port ya extrae. El
  encuadre final del menú `(2243, 487, 196)` es un **literal** de esa imagen
  (offset `0xC356`) y la posición del nodo está en `+0x28`.
- **La temporización ya está**: el avance es **por frame**, así que la unidad a
  reproducir son los **428 frames**, no los 17,1 s (a 60 fps serían ≈ 7,1 s).
- **El escritor de la cámara, localizado** con breakpoints de escritura: la
  posición la escriben `0x411BBB`/`0x411BCC`/`0x411BDD` (427 escrituras, una
  por frame, que **paran** al final del vuelo) y la orientación
  `0x4122E8`/`0x4122F6`/`0x412304` (563, una por frame siempre). La cámara
  **copia** tres `int16` de `0x005AC608`.
- **El algoritmo, cerrado y verificado**: el nodo lo avanza `0x53F252`
  (`+1` en la fracción de 15 bits por frame, `idx++` al llegar a `D`) y la
  posición sale de una **Hermite cúbica en Q15** sobre registros de **32 B**
  (`t = (frac15 << 15) / D`, aritmética entera, truncado a `int16`). El array
  está **incrustado en el objeto** del mundo (`obj+8`). Reimplementado y
  comparado con las 428 muestras publicadas: **428/428 exactas**.
- **El módulo ya está en el port** (2026-11-13): `port/include/gex/camera_path.h`
  + `port/src/camera/camera_path.c` reproducen las tres rutinas con **aritmética
  entera** (sin coma flotante), y `port/tests/test_camera_path.c` las valida
  **sin tolerancia** contra las 428 muestras medidas: **428/428**, primera
  `(2341, 4071, 3074)`, última `(2243, 487, 196)`, sin escritura tras el
  centinela; **1437 comprobaciones, 0 fallos** y sanitizers O0/O2/asan/ubsan
  24/24. Los 26 registros se localizan siguiendo la **cadena real de punteros**
  del `.DFX` (header `0x5FC` → actor `0x95EC` → `+0x28` → entidad `0xC00C` →
  objeto `0xC02C` → array `0xC034`); el módulo **recibe los registros ya
  validados** y no parsea el contenedor.
- **La trayectoria llega al renderer** (2026-11-13): `gex_dfx_load_camera_path()`
  lee los registros reales del `.DFX` (y **rechaza** los niveles sin esa
  estructura); `gex_scene_level_load_camera_path()` +
  `gex_scene_level_camera_path_step()` hacen un paso de trayectoria por update
  lógico, calculan la orientación con el *look-at* entero, reconstruyen las
  matrices derivadas y **re-emiten** el nivel con la cámara nueva reutilizando
  el BSP, la emisión y la geometría existentes (0,50 ms por frame medido);
  `gex_d3d11_mesh_update()` sustituye el contenido de los buffers. La app lo
  engancha con `--camera-path`. **Sin tocar** pipeline,
  shaders, atlas, *blending*, niebla ni orden de dibujo. Validación: **8462
  comprobaciones** en tres suites (`test_camera_path_scene` 2701,
  `test_camera_path_tsv` 5735 con **428/428 posiciones, miras y Euler** contra
  los dos TSV crudos leídos en tiempo de
  ejecución, `test_camera_path_render` 26 con lectura de vuelta del **buffer
  de vértices de la GPU**), más `test_camera` (995, la matemática del
  *look-at*), `build.ps1 test` sin fallos y `run_sanitizers.ps1` **32/32**.
  Ejecución real con ventana Win32 y GPU hardware: la cámara
  recorre la escena en los 428 updates y **termina en `(2243, 487, 196)` con
  Euler `(-29, 0, 2842)`**.
- **La orientación, integrada** (2026-11-13): el *look-at* `0x406515` →
  `0x40AE51` se reproduce con `gex_cam_length_2d` (`0x40534F`, raíz entera
  `0x4647EB`), `gex_cam_atan2_q12` (`0x464181`, constante exacta
  `6.283185308` y `4096.0`, truncado) y `gex_cam_look_at`; la mira se lee del
  slot 1 del `.DFX` (`0xC39C`, 26 registros, suma 428) y su nodo avanza
  independiente. La matriz de emisión, la visibilidad y la geometría se
  recalculan con la orientación nueva: la parte rotacional **ya cambia** con
  el vuelo. Queda refutada la premisa de que `0x40A6F2` fuese una rutina de
  matrices: es un muelle sobre **puntos** y en el vuelo no se aplica.
- **Lo que queda para el renderer**: el **estado de menú** y ampliar el
  atlas de texturas (64 entradas) para cubrir las **231** texturas que toca el
  vuelo con la orientación real (con las 64 más usadas se cubre el 82,2 % de
  los vértices).

- **Base ya demostrada:** parser DFX, recorrido BSP, visibilidad, cámara y emisión
  de MAP7; 1 123 triángulos y 62 texturas en la ejecución reportada, con pruebas
  de GPU hardware y suites automatizadas. La geometría del escenario se reutiliza:
  los demás niveles no requieren rehacer el renderer desde cero, aunque sí
  deberán cargarse y validarse y podrán revelar formatos o sistemas específicos.
- **Pendientes de fidelidad del renderer que siguen acotados:** medir la escala
  de los tres canales RGB de entrada (0..2 de Glide frente a 0..1 del port;
  §19.11) y corregir la niebla para que se componga después de la textura
  (§18.5). La mezcla aditiva `(1,4,4,0)` de los seis triángulos de la textura
  370 ya se implementó con tramos de índices en S-7 (§19.12). La equivalencia
  píxel a píxel con el SST-1/Voodoo no está demostrada.
- **No confundir con bloqueos del primer recorrido visible:** el emisor lejano
  no se ejercita en MAP7; el *depth buffer* y las ramas alternativas requieren
  evaluación según el comportamiento que se quiera reproducir. No se deben
  convertir en prerrequisitos automáticos de la secuencia del menú.
- **Criterio de éxito:** arranque DX11 desde cero, cámara animada hasta el
  encuadre del menú principal, escenario y elementos reconocibles con materiales
  aplicados, interfaz del menú visible y selección de opciones operativa. La
  ejecución debe ser real en ventana y GPU hardware, no solo una prueba WARP
  u *offscreen*.

El renderer y la ruta de escena son infraestructura común. Cada nivel posterior
deberá pasar por carga y validación, pero no exige reconstruir manualmente la
cámara, el BSP, las texturas o el pipeline para cada escenario.

---

## 11. Contrato de `gex_level_emit` (2026-11-10, revisado 2026-11-11)

Implementado en `port/src/emit/emit.c` (cabecera `port/include/gex/emit.h`).
Deriva de la reconstrucción estática de
[`S2_BSP_TRAVERSAL.md` §5](reports/scene/S2_BSP_TRAVERSAL.md) y de
[`S2_CAMERA_VISIBILITY.md` §13](reports/scene/S2_CAMERA_VISIBILITY.md). La revisión del
2026-11-11 (18.ª pasada) corrige el contrato de `gex_emit_classify`,
`gex_emit_subdivide` y `gex_level_emit` (`state_flags`), el tipo con signo de
`layer`, el nombre de `GEX_EMIT_F_DEPTH_CLIPPED` y la clave de orden (`maxz`,
no `promedio(z)`).

### 11.1 Principios

1. **Matriz de emisión propia.** `gex_level_emit` **no** acepta `gex_camera` ni
   usa `gex_camera.m` (`+0xE8`, visibilidad). Recibe un contexto de emisión
   independiente con la matriz de `cam+0xE0` (`gex_emit_matrix`).
2. **Separación de fases.** Extracción de polígonos, transformación,
   clasificación, subdivisión y ordenación son funciones distintas con
   estructuras propias; ninguna fase llama a otra implícitamente.
3. **Capacidad segura.** El original reserva 0x34 B por polígono y puede
   desbordar al subdividir (hasta cuatro principales y tres *slivers*). El
   módulo reserva por triángulo emitido y devuelve `GEX_EMIT_ERR_OVERFLOW` si no
   puede crecer.
4. **Sin dependencias de plataforma.** Nada de D3D11, Win32 ni Glide; solo
   `stdint.h`/`stddef.h`.
5. **Incógnitas aisladas.** Lo no demostrado (override `+0x50`, capa
   `byte[uv+0x0B]`, segundo color de niebla) se expone como parámetro explícito
   con valor documentado, nunca se inventa una fórmula.

### 11.2 Contexto de emisión

```c
/* Matriz de emisión: 3x3 Q12 row-major + traslación int32.
 * Equivale al buffer de 0x20 B apuntado por cam+0xE0.
 * NO es gex_cam_mat3 y NO es la matriz de visibilidad (gex_cam.m, +0xE8). */
typedef struct {
    int16_t m[9];      /* fila 0 = x pantalla, 1 = y pantalla, 2 = profundidad */
    int32_t t[3];      /* traslación, ya en unidades de profundidad */
    int32_t focal;     /* [0x646850] = 0x140 */
    int32_t cx, cy;    /* [0x646814] = 0x100, [0x646818] = 0xC0 */
    int32_t near_z;    /* [0x6474E8] = 0xA0 */
} gex_emit_matrix;
```

### 11.3 Niebla

```c
typedef struct {
    int16_t lut[3464];   /* [0x64FEA8]; índice z>>2; relleno por 0x461895 */
    uint8_t fog_rgb[3];  /* +0x40/+0x41/+0x42 */
    int32_t fog_total_z; /* +0x4C */
    int32_t fog_none_z;  /* +0x4E */
    int32_t threshold;   /* [0x65BF80] */
    int32_t split_z;     /* [0x65BF04] */
    int have_lut;        /* 0 => usar la fórmula analítica A/z + B */
    int32_t a_q12, b_q12;/* [0x647564], [0x647570] */
} gex_emit_fog;

int gex_emit_fog_factor(const gex_emit_fog *fog, int32_t z);   /* 0..0x1000 */
```

`gex_emit_fog_factor` acota el índice a `0..3463` (el original no lo hace) y
devuelve el factor sin mezclar colores.

### 11.4 Triángulo normalizado de salida

```c
typedef struct {
    uint32_t color[3];     /* AARRGGBB por vértice, ya con niebla si procede */
    int16_t  x[3], y[3];   /* píxeles, recortados a [-0x400,0x3FF] como 0x46A1D0 */
    int32_t  z[3];         /* profundidad de emisión (sin recorte) */
    uint8_t  u[3], v[3];   /* UV 8 bits */
    uint16_t texture;      /* índice de textura, 14 bits */
    int8_t   layer;        /* byte[uv+0x0B] con signo (movsx) [A] */
    uint8_t  flags;        /* GEX_EMIT_F_* */
    uint32_t source_poly;  /* índice de polígono de origen (trazabilidad) */
    uint32_t seq;          /* secuencia de inserción (desempate LIFO en sort) */
} gex_emit_triangle;
```

Banderas: `GEX_EMIT_F_DEPTH_CLIPPED` (0x01, algún vértice con
`z < near_z` o `z > 0xFFFF`: `[0x647578] |= 0x40000`),
`GEX_EMIT_F_SUBDIVIDED` (0x02), `GEX_EMIT_F_FAR_EMITTER` (0x04),
`GEX_EMIT_F_NEAR_EMITTER` (0x08) y `GEX_EMIT_F_FOG_PASS` (0x10).

- `z` se conserva como `int32` sin recortar; `x`/`y` sí reproducen el clamp
  `[-0x400,0x3FF]` de `0x46A1D0` (el empaquetado de 10 bits es del consumidor).
- Si algún vértice se clipea por profundidad, el original abandona el polígono
  entero; el port publica `x/y = 0` para los tres y marca
  `GEX_EMIT_F_DEPTH_CLIPPED` para que el llamador lo descarte.
- `color` ya incluye la niebla cuando corresponde; la pasada de niebla de
  `0x426588` se emite como triángulo separado con `GEX_EMIT_F_FOG_PASS` y
  colores de niebla puros (base `0x00FFFFFF`), igual que el original.
- `source_poly` permite contrastar contra el ejecutable en la futura validación
  dinámica.

### 11.5 API

```c
typedef enum {
    GEX_EMIT_OK = 0,
    GEX_EMIT_ERR_ARG,        /* puntero nulo o descriptor incoherente */
    GEX_EMIT_ERR_RANGE,      /* offset/índice fuera de la imagen DFX */
    GEX_EMIT_ERR_INCONSIST,  /* conteos o tablas que no cuadran */
    GEX_EMIT_ERR_NOMEM,      /* fallo de reserva */
    GEX_EMIT_ERR_OVERFLOW    /* capacidad máxima de seguridad alcanzada */
} gex_emit_status;

typedef struct {
    gex_emit_triangle *tris;
    size_t             count;
    size_t             capacity;
    size_t             fog_pass_count;  /* subconjunto con GEX_EMIT_F_FOG_PASS */
    int                overflow;        /* !=0 si se forzó parada por capacidad */
} gex_emit_output;

typedef enum {
    GEX_EMIT_NEAR = 0, /* 0x426256: cercano o forzado */
    GEX_EMIT_FAR   = 1 /* 0x426588: lejano, con pasada de niebla */
} gex_emit_emitter;

typedef struct {
    int32_t          maxz;        /* max(z0,z1,z2); -1 = descartado por el gate */
    int32_t          bucket;      /* (maxz sar 2) + 4*layer; -1 si no se calculó */
    int              subdivide;   /* maxz < 0x6A4 (prioridad sobre el gate) */
    int              fog_applies; /* maxz >= threshold (solo si no subdivide) */
    gex_emit_emitter emitter;
    uint32_t         fog_color[3];/* color con niebla aplicada por vértice */
} gex_emit_class;

/* Fase 1: hojas visibles -> polígonos (sin transformar).
 * `image`/`image_size` son la imagen DFX cargada; los offsets de hoja y de
 * polígono son offsets dentro de ella, nunca punteros absolutos. Toda suma se
 * comprueba en size_t antes de leer. */
gex_emit_status gex_emit_collect(const uint8_t *image, size_t image_size,
                                 const gex_dfx_descriptor *desc,
                                 const gex_bsp_walk_result *leaves,
                                 gex_emit_poly_list *out);

/* Fase 2: transformar y proyectar un polígono (0x46A1D0).
 * `color`, `u` y `v` admiten NULL. */
gex_emit_status gex_emit_project(const gex_emit_matrix *mat,
                                 const int16_t vtx[9],   /* x0,y0,z0,x1,y1,z1,x2,y2,z2 */
                                 const uint32_t color[3],
                                 const uint8_t u[3], const uint8_t v[3],
                                 uint16_t texture, int8_t layer,
                                 uint32_t source_poly,
                                 gex_emit_triangle *tri);

/* Fase 3: clasificar y decidir emisor. La subdivisión (maxz < 0x6A4) tiene
 * prioridad sobre el determinante, el bucket y el gate de pantalla.
 * `state_flags` = [0x647578]; si el gate descarta, cls->maxz = -1. */
gex_emit_status gex_emit_classify(const gex_emit_fog *fog,
                                  const gex_emit_triangle *p,
                                  uint16_t poly_flags,
                                  uint32_t state_flags,
                                  gex_emit_class *cls);

/* Fase 4: cuatro principales + hasta tres slivers; solo emisor cercano y sin
 * niebla. Un principal rechazado aborta la subdivisión. */
gex_emit_status gex_emit_subdivide(const gex_emit_matrix *mat,
                                   const int16_t vtx[9],
                                   const uint32_t color[3],
                                   const uint8_t u[3], const uint8_t v[3],
                                   uint16_t texture, int8_t layer,
                                   uint16_t poly_flags,
                                   uint32_t state_flags,
                                   uint32_t source_poly,
                                   gex_emit_output *out);

/* Fase 5: ordenar por (maxz sar 2) + 4 * layer, descendente; desempate LIFO
 * por secuencia de inserción. */
gex_emit_status gex_emit_sort(gex_emit_triangle *tris, size_t count);

/* Orquestador: collect -> project -> classify -> (subdivide) -> sort. */
gex_emit_status gex_level_emit(const uint8_t *image, size_t image_size,
                               const gex_dfx_descriptor *desc,
                               const gex_bsp_walk_result *leaves,
                               const gex_emit_matrix *mat,
                               const gex_emit_fog *fog,
                               uint32_t state_flags,
                               gex_emit_output *out);

void gex_emit_output_free(gex_emit_output *out);
void gex_emit_poly_list_free(gex_emit_poly_list *list);
const char *gex_emit_status_name(gex_emit_status status);
```

### 11.6 Errores y garantías

- `GEX_EMIT_ERR_RANGE` cubre los offsets de hoja tratados como **offsets dentro
  de la imagen**, nunca como punteros absolutos; todas las sumas se hacen en
  `size_t` y se comprueban antes de leer (un offset `0xFFFFFFFF` no envuelve).
- `GEX_EMIT_ERR_INCONSIST` cubre el descriptor DFX frente al descriptor del
  buffer de comandos: son estructuras distintas y el módulo solo acepta el
  primero.
- El *bucket array* no se modela: `gex_level_emit` produce una lista de
  triángulos ordenada por la misma clave que los buckets
  (`(maxz sar 2) + 4*layer`, descendente, LIFO dentro de la clave); el
  equivalente al buffer secuencial de comandos es responsabilidad del
  renderizador.
- El **gate** reproduce `0x426256`/`0x426588`: `[0x647578] & 0x60000`, vértice
  clipeado por profundidad, `det2d >= 0`, bucket fuera de `[0, 0xC00)`,
  `poly+0x06 & 0x8000` y descarte cuando todos los x/y caen al mismo lado de
  `0`, `0x200` o `0x180`. La subdivisión se decide **antes** que el gate.
- Toda reserva se comprueba; `GEX_EMIT_ERR_OVERFLOW` sustituye al desbordamiento
  silencioso del original.
- La aritmética de 32 bits reproduce el wrap de x86 con helpers explícitos
  (`add_wrap`, `sub_wrap`, `mul_wrap`, `neg_wrap`, `sar32`, `idiv32`): sin
  desbordamiento con signo ni desplazamientos de implementación definida.
- La geometría de modelo (`0x4013A0`, traslación `sar 4`) **no** entra en este
  módulo: tiene su propia ruta y su propio contrato.

Validación actual (18.ª pasada): `port/tests/test_level_emit.c` con **38 855
comprobaciones**, 0 fallos, limpio en Clang `-O0`/`-O2` y ASan/UBSan. AZTEC16
se comprueba de forma estructural y de determinismo (815 hojas, 9609 polígonos,
rangos, gate, ambas rutas y repetición bit a bit), **no** visual.

### 11.7 Lo que este contrato no decide

- El valor real de `+0x50` (override) y de `+0x44..+0x46`.
- El generador de `byte[uv+0x0B]`; se transporta tal cual desde la imagen.
- La equivalencia bit a bit de las tablas trigonométricas.
- El modo de mezcla Glide del prefijo `0xE1`.

---

## 12. Módulo 3a: conversión portable `gex_emit_output` → geometría (2026-11-11)

Implementado en `port/include/gex/geometry.h` y `port/src/geometry/geometry.c`.
Pruebas en `port/tests/test_geometry.c`. Sin Windows, sin D3D11, sin Win32 y sin
Glide: solo C11, `stdint.h`, `stddef.h`, `stdlib.h` y `string.h`.

### 12.1 Entrada real

La entrada **no** es la tabla de vértices DFX (12 B) ni `gex_visible_polygon_list`
(el diseño original de §5.1, ya obsoleto): es el `gex_emit_output` que produce
`gex_level_emit` (§11). Cada `gex_emit_triangle` llega con:

- `x[3]`, `y[3]`: píxeles proyectados de 10 bits ya recortados/gateados
- `z[3]`: profundidad de emisión (`int32`, en `[near_z, 0xFFFF]` si el triángulo
  fue aceptado)
- `color[3]`: AARRGGBB por vértice, con la niebla ya mezclada cuando corresponde
- `u[3]`, `v[3]`: bytes 0..255 del registro UV
- `texture`: índice de 14 bits, `layer`: `int8_t`, `flags`: `GEX_EMIT_F_*`

No se recalcula nada: la conversión es de representación, no de geometría. El
resultado de `gex_level_emit` no se altera.

### 12.2 Vértice

`gex_vertex` mide **28 B y no tiene relleno**. El layout es el contrato:

| Offset | Campo | Tipo | Contenido |
|-------:|-------|------|-----------|
| 0  | `x, y, z` | `float` | píxeles proyectados + profundidad |
| 12 | `color` | `uint32_t` | AARRGGBB por vértice |
| 16 | `u, v` | `float` | UV normalizadas 0..1 |
| 24 | `texture` | `uint16_t` | índice de textura |
| 26 | `layer` | `int8_t` | capa con signo |
| 27 | `flags` | `uint8_t` | `GEX_EMIT_F_*` del triángulo de origen |

Constantes públicas: `GEX_VERTEX_STRIDE` (28) y `GEX_VERTEX_OFFSET_POSITION`,
`_COLOR`, `_UV`, `_TEXTURE`, `_LAYER`, `_FLAGS`. `geometry.c` las verifica con
`_Static_assert` sobre `sizeof` y `offsetof`, así que un cambio de ABI rompe la
compilación en vez de corromper la GPU.

**Por qué `z` es `float`:** los triángulos aceptados tienen profundidad en
`[near_z, 0xFFFF]`, muy por debajo de 2^24, así que la conversión `int32 →
float` es exacta y reversible. La profundidad no se usa para el *depth buffer*
todavía (eso necesita la proyección del Módulo 5), pero se conserva para no
perder información en fases posteriores.

**Por qué `u`/`v` se normalizan:** el registro UV original guarda bytes 0..255.
`byte / 255.0f` es exacto en binario para esos valores y `round(u * 255)`
recupera el byte original; la prueba lo comprueba esquina por esquina.

### 12.3 Índices y deduplicación

`indices` es siempre `uint32_t` y `index_count == 3 * triangle_count`. El módulo
D3D11 decide después el formato real (`R16_UINT` o `R32_UINT`).

La deduplicación es **exacta**: dos esquinas comparten vértice solo si sus 28 B
son idénticos (`memcmp`), con hash FNV-1a y tabla abierta de potencia de dos y
carga ≤ 0.5. Es determinista por construcción: el primer vértice visto fija su
índice y el orden del vertex buffer, y el index buffer conserva el orden de
emisión. Una segunda conversión de la misma entrada produce índices idénticos
byte a byte (comprobado con AZTEC16).

Consecuencia práctica en AZTEC16 (cámara sintética de prueba): 2 242 triángulos
emitidos → 6 726 índices y **3 918 vértices** en vez de 6 726 esquinas. No se
duplica geometría y no se fusiona nada que difiera en color, UV, textura, capa
o flags.

### 12.4 Triángulos clipeados

Los triángulos con `GEX_EMIT_F_DEPTH_CLIPPED` se **descartan** y se cuentan en
`skipped_clipped`. El contrato de `gex_emit_project` (§11.4) obliga al llamador
a saltarlos, y sus `x`/`y` valen 0: dibujarlos sería geometría falsa en el
origen de la pantalla.

### 12.5 Validación y errores

Antes de reservar se comprueba, en este orden:

| Condición | Resultado |
|-----------|-----------|
| `out == NULL` | `GEX_GEOM_ERR_ARG` |
| `emit == NULL` | `GEX_GEOM_ERR_ARG` |
| `count > 0 && tris == NULL` | `GEX_GEOM_ERR_ARG` |
| `count > capacity` | `GEX_GEOM_ERR_RANGE` |
| `count == 0` | `GEX_GEOM_OK` vacío, punteros `NULL` |
| `count > SIZE_MAX/3` | `GEX_GEOM_ERR_OVERFLOW` |
| `count*3 > UINT32_MAX` | `GEX_GEOM_ERR_OVERFLOW` |
| `count*3` no cabe en bytes | `GEX_GEOM_ERR_OVERFLOW` |
| tabla hash no representable | `GEX_GEOM_ERR_OVERFLOW` |
| `malloc` falla | `GEX_GEOM_ERR_NOMEM` |

Ninguna multiplicación se calcula antes de comprobar que no desborda. En
cualquier error `out` queda a cero: nunca hay memoria a medias ni punteros
colgantes. `gex_geometry_free` es idempotente y tolera `NULL`.

`gex_geometry_build` **no** consulta `emit->overflow`: una lista truncada sigue
siendo coherente, y quien la construyó ya recibió `GEX_EMIT_ERR_OVERFLOW`.

### 12.6 Pruebas

`port/tests/test_geometry.c` — **6 963 comprobaciones, 0 fallos** con
`-DGEX_GEOM_TEST_FAULT_INJECT`; 6 952 sin él (se omiten las de inyección de
fallo). Ejecutado en Clang `-O0`, `-O2` y `-O1 -fsanitize=address,undefined`
con `-fno-sanitize-recover=all`. Grupos:

1. **Un triángulo:** los 9 atributos de las 3 esquinas, índices `0,1,2`,
   reversibilidad de UV.
2. **Varios triángulos:** orden de índices, reutilización de vértices, conteos.
3. **Clipeados:** se saltan, se cuentan, no entran vértices con `x=y=0`; todo
   clipeado → geometría vacía válida.
4. **Pasada de niebla:** el registro principal y la pasada de niebla del mismo
   triángulo **no** se fusionan (colores y `GEX_EMIT_F_FOG_PASS` distintos).
5. **Subdivisión real** (`gex_emit_subdivide`): 4 principales + 1 *sliver*, todos
   con `GEX_EMIT_F_SUBDIVIDED`.
6. **Extremo a extremo** con una imagen DFX sintética: emisor lejano (principal
   + niebla, 2 triángulos, 6 vértices) y subdivisión (4 triángulos, sin niebla).
7. **Entrada vacía y argumentos nulos**, incluidos nombres de estado y valores
   desconocidos.
8. **Límites y overflow:** `count > capacity`, `count*3` no representable,
   `count*3 > UINT32_MAX`, tabla hash no representable.
9. **Fallo de reserva inyectado:** las tres reservas fallan por turno; `out`
   queda a cero y liberar es seguro.
10. **Liberación repetida** y estructuras ya a cero.
11. **AZTEC16 real** (solo lectura): 2 242 triángulos, 1 121 de niebla, 3 918
    vértices, 6 726 índices, todos en rango, y determinismo bit a bit del index
    buffer entre dos conversiones.

---

## 13. Módulo 3b: vertex/index buffers D3D11 (2026-11-11)

Implementado en `port/include/gex/render/d3d11_mesh.h` y
`port/src/render/d3d11_mesh.c`. Pruebas en `port/tests/test_d3d11_mesh.c`.
Windows-only, igual que `d3d11_device.h`: el código portable no incluye la
cabecera y el `Makefile` POSIX no compila la fuente.

### 13.1 Alcance exacto

**Hace:** crea un `ID3D11Buffer` de vértices y otro de índices a partir de una
`gex_geometry` ya convertida, valida la geometría, elige el formato de índice y
libera todo en `destroy`.

**No hace:** no crea shaders, ni `D3D11_INPUT_ELEMENT_DESC`, ni
`ID3D11InputLayout`, ni texturas, ni samplers, ni constant buffers, ni llama a
`IASetVertexBuffers`/`DrawIndexed`. Los buffers existen y son verificables;
**no hay renderizado visible**.

### 13.2 Estructura

```c
typedef struct gex_d3d11_mesh {
    ID3D11Buffer *vertex_buffer;
    ID3D11Buffer *index_buffer;
    UINT          vertex_count, index_count;
    UINT          vertex_stride;        /* 28 */
    UINT          index_stride;         /* 2 o 4 */
    DXGI_FORMAT   index_format;         /* R16_UINT o R32_UINT */
    UINT          vertex_buffer_bytes, index_buffer_bytes;
    HRESULT       last_hresult;         /* S_OK o el fallo de CreateBuffer */
    int           initialized;          /* 1 = vivo */
} gex_d3d11_mesh;
```

`GEX_D3D11_MESH_INITIALIZER` produce exactamente el mismo estado que
`memset(&mesh, 0, sizeof mesh)` salvo `last_hresult = S_OK`, que en cero también
es `S_OK` (0). `destroy` devuelve la estructura a ese estado, así que se puede
reutilizar y una segunda llamada es un no-op.

### 13.3 Decisiones

1. **`D3D11_USAGE_IMMUTABLE`, sin acceso de CPU.** La geometría de un nivel no
   cambia por frame; inmutable es el uso más barato y el que menos puede
   romperse. `BindFlags` es `VERTEX_BUFFER` o `INDEX_BUFFER` según el buffer.
2. **Formato de índice automático.** `vertex_count <= 65536` →
   `DXGI_FORMAT_R16_UINT` (índices 0..65535 caben); por encima,
   `DXGI_FORMAT_R32_UINT`. La conversión a 16 bits se hace en un bloque temporal
   que se libera siempre, y solo después de validar que todo índice está en
   rango.
3. **Validación antes de crear nada.** Se rechaza la geometría vacía, los
   punteros nulos con conteos > 0, `index_count % 3 != 0`, cualquier índice
   `>= vertex_count`, y cualquier tamaño que no quepa en `UINT` o que desborde
   `size_t`.
4. **Sin fugas en error.** Si falla el buffer de índices se libera el de vértices
   antes de devolver; si falla la reserva temporal no se crea nada.
5. **`BAD_STATE` protege un mesh vivo.** Un segundo `create` sobre un mesh
   inicializado devuelve error y no toca ni un campo: el llamador debe destruir
   primero. Así un fallo de doble creación no filtra dos buffers.
6. **`create_from_emit`** encadena `gex_geometry_build` + `create` y libera
   siempre la geometría intermedia. Los errores de conversión se traducen a
   `BAD_GEOMETRY` (argumentos/conteos) o `OUT_OF_MEMORY` (reserva), con
   `last_hresult = S_OK`.

### 13.4 Estados

| Estado | Significado |
|--------|-------------|
| `GEX_D3D11_MESH_OK` | ambos buffers creados |
| `GEX_D3D11_MESH_BAD_ARGUMENT` | device, geometry o mesh nulos |
| `GEX_D3D11_MESH_BAD_STATE` | el mesh ya estaba inicializado |
| `GEX_D3D11_MESH_BAD_GEOMETRY` | vacía, conteos o índices inválidos, tamaño no representable |
| `GEX_D3D11_MESH_BUFFER_FAILED` | `CreateBuffer` falló; el `HRESULT` está en `last_hresult` |
| `GEX_D3D11_MESH_OUT_OF_MEMORY` | falló la reserva temporal de índices de 16 bits |

### 13.5 Pruebas

`port/tests/test_d3d11_mesh.c` — **108 comprobaciones, 0 fallos** en Clang
`-O0` y `-O2`, con `-Wall -Wextra -Wpedantic` y sin warnings. Sin ventanas, sin
swapchain y sin demos interactivas.

1. **Nombres de estado** y contrato del inicializador (idéntico a cero,
   `destroy` de un mesh inicial es no-op, `destroy(NULL)` seguro).
2. **WARP** (el rasterizador software de Windows): 3 triángulos → 9 vértices y
   9 índices; se comprueban `ByteWidth`, `Usage`, `BindFlags` y
   `CPUAccessFlags` con `GetDesc`, y el **contenido exacto** copiando cada buffer
   a un *staging* y leyéndolo: los 28 B de cada vértice y los índices son los
   convertidos, con color, UV, textura, capa y flags intactos.
3. **Frontera de formato de índice:** 65 536 vértices → `R16_UINT` con
   `0xFFFF` leído de vuelta; 65 537 → `R32_UINT` con `0x10000` leído de vuelta.
4. **Errores:** punteros nulos, geometría vacía, punteros nulos con conteos > 0,
   `index_count` no múltiplo de 3, índice fuera de rango, doble creación
   (`BAD_STATE` con el mesh intacto) y `create_from_emit` con conteos
   incoherentes y con lista vacía.
5. **Hardware** cuando el runtime lo permite; en esta máquina se obtuvo
   *feature level* 11_1 y los buffers se crearon también en hardware. Si el
   runtime lo rechazara, la prueba imprime el límite y omite el bloque (nunca un
   aprobado falso).
6. **AZTEC16 real:** 2 242 triángulos, 3 918 vértices y 6 726 índices →
   vertex buffer de 109 704 B y index buffer de 13 452 B, creados con WARP, con
   los índices leídos de la GPU comprobados uno a uno contra la conversión.

### 13.6 Lo que sigue sin poder afirmarse

- Que la escena se **vea**: no hay shaders, ni input layout, ni pipeline, ni
  `DrawIndexed`.
- Que la emisión sea **idéntica** al ejecutable: falta la comparación cuantitativa
  de S-2.
- Que las texturas estén resueltas: el índice de 14 bits se transporta por
  vértice, pero el `.VFX`/NCC no se carga (Módulo 4).
- Que el *depth buffer* use `z`: la profundidad se conserva por vértice, pero su
  transformación a espacio de proyección pertenece al Módulo 5.

---

## 14. Módulo 5A: primer renderizado de geometría 3D (2026-11-11)

Implementado en `port/include/gex/render/d3d11_pipeline.h` y
`port/src/render/d3d11_pipeline.c` (Windows-only), con la geometría de prueba
en `port/include/gex/geometry_shapes.h` +
`port/src/geometry/geometry_shapes.c` (portable). Pruebas en
`port/tests/test_d3d11_pipeline.c` y `port/tests/test_geometry_shapes.c`.

### 14.1 Qué hace

Cierra el camino `gex_emit_output → gex_geometry → ID3D11Buffer → DrawIndexed`:
compila un vertex shader y un pixel shader mínimos, crea el
`ID3D11InputLayout` que describe los 28 B reales del vértice, configura los
estados, conecta los buffers con `IASetVertexBuffers`/`IASetIndexBuffer` y
dibuja con `DrawIndexed`.

**No hace:** texturas, materiales NCC, blending complejo, *depth buffer*, ni
el `ID3D11InputLayout` definitivo de producción. Es color por vértice.

### 14.2 Shaders y compilación

**Auditoría del entorno (2026-11-11):**

| Herramienta | Estado |
|---|---|
| `fxc.exe` (Windows SDK) | **no disponible** en el entorno |
| `d3dcompiler.h` | disponible en el toolchain (mingw-w64) |
| `libd3dcompiler.a` | disponible en el toolchain |
| `d3dcompiler_47.dll` | **presente** en `C:\Windows\System32` |

Decisión: **compilación HLSL en ejecución** con `d3dcompiler_47.dll`, que es un
componente de Windows con el mismo criterio que `d3d11.dll` y `dsound.dll` ya
usados por el port. No se instala nada ni se modifica la configuración. La DLL
se carga bajo demanda con `LoadLibraryA`/`GetProcAddress`, de modo que la
aplicación no tiene dependencia de arranque: si falta, el pipeline devuelve
`GEX_D3D11_PIPELINE_NO_COMPILER` con el texto del error y el port sigue
funcionando (limpia y presenting).

El HLSL vive como cadenas C en `src/render/d3d11_pipeline.c` (`GEX_HLSL_VERTEX`
y `GEX_HLSL_PIXEL`): no hay bytecode precompilado en el repositorio, así que
no hay que regenerar ni versionar nada, y el fuente es legible y editable.

**Hallazgo importante (comprobado con WARP).** El enlazador de Direct3D 11 no
conecta la entrada de un pixel shader declarada como parámetro suelto con la
salida del vertex shader: `float4 GexPS(float4 color : COLOR)` recibía el
**registro 0** de la salida del VS (SV_POSITION, interpolada como *varying*
normal), de modo que el color que llegaba era en realidad la posición recortada. La
solución es que **el pixel shader reciba la misma estructura que el vertex
shader declara como salida** (el estilo canónico de las muestras de D3D11):

```hlsl
struct VSOut {
    float4 pos   : SV_POSITION;
    float4 color : COLOR;
};
float4 GexPS(VSOut input) : SV_TARGET { return input.color; }
```

Con esa forma el color llega correcto (verificado píxel a píxel). La prueba
`test_d3d11_pipeline` cubre el caso, de modo que una regresión en el enlazado
se detectaría.

### 14.3 Formato de entrada y orden de bytes del color

El `ID3D11InputLayout` describe exactamente los 28 B de `gex_vertex`:

| Semántica | Formato DXGI | Offset |
|---|---|---:|
| `POSITION` | `R32G32B32_FLOAT` | 0 |
| `COLOR` | `R8G8B8A8_UNORM` | 12 |
| `TEXCOORD` | `R32G32_FLOAT` | 16 |
| `TEXINDEX` | `R16_UINT` | 24 |
| `LAYER` | `R8_SINT` | 26 |
| `FLAGS` | `R8_UINT` | 27 |

Dos detalles que se comprobaron contra el SDK de Windows:

1. **`D3D11_INPUT_ELEMENT_DESC` no tiene campo `Offset`.** El byte offset
   dentro del vertex buffer va en `AlignedByteOffset` (el `Offset` de D3D10 no
   existe aquí). Los offsets 26 y 27 son válidos: el runtime acepta el layout
   completo.
2. **El color es AARRGGBB en un `uint32` y D3D11 no admite
   `B8G8R8A8_UNORM` en un vertex buffer.** Con `R8G8B8A8_UNORM` los bytes se
   leen en orden de memoria (BB, GG, RR, AA en little-endian), así que el
   shader recibe los canales R,G,B,A con R y B **intercambiados**. El vertex
   shader reordena: `float4(color.b, color.g, color.r, color.a)`. La prueba
   usa un color con R y B distintos (`0xFF3366CC`) para que un intercambio
   sea detectable.

El render target de las pruebas es `DXGI_FORMAT_R8G8B8A8_UNORM`, cuyos bytes en
memoria son R, G, B, A.

### 14.4 Estados

| Estado | Valor | Motivo |
|---|---|---|
| Topología | `D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST` | la emisión produce triángulos |
| Rasterizador | `FILL_SOLID`, `CULL_NONE`, `DepthClipEnable = TRUE` | la emisión ya descartó por determinante 2D; no se supone el sentido de giro |
| Blend | desactivado, escritura de todos los canales | el color del vértice se escribe tal cual |
| Depth/Stencil | `DepthEnable = FALSE`, escritura cero | sin depth buffer: el orden de dibujo es el de emisión (algoritmo del pintor, como el original) |
| Viewport | el tamaño real del render target | |
| Constant buffer | `viewport_size` (xy = píxeles, z = divisor de z) y `reference_size` (xy = resolución lógica) | dinámico, `MAP_WRITE_DISCARD` |

### 14.5 Coordenadas

Los vértices llevan **X/Y ya proyectadas en píxeles** del espacio lógico del
original (512x384, centro en 256/192) y **Z como profundidad entera**. El
vertex shader **no aplica ninguna matriz de cámara**: solo convierte píxeles
lógicos a espacio de clip, que es lo que exige el rasterizador.

```
p        = pos.xy - reference_size.xy * 0.5      /* centrado */
scale    = min(vp.x / ref.x, vp.y / ref.y)        /* escala uniforme */
ndc.xy   = ( p.xy * scale * 2 ) / vp.xy, con la Y negada
ndc.z    = pos.z / 65535                          /* profundidad -> [0,1] */
```

Con la escala uniforme la imagen lógica no se deforma al cambiar el tamaño de
la ventana, y la profundidad entra en [0,1] para no ser recortada por el
*depth clip* (el clip space exige 0 ≤ z ≤ w). La prueba lo comprueba: con un
viewport de 256x192 y una referencia de 512x384, el vértice lógico (64,64)
cae exactamente en el píxel (32,32); con un viewport de 320x240, en el (40,40).

### 14.6 Integración con el renderer

`gex_d3d11_renderer_set_geometry(renderer, pipeline, mesh, ref_w, ref_h)`
registra la geometría (punteros **prestados**) y el renderer la dibuja en cada
`gex_d3d11_renderer_present`, entre el `ClearRenderTargetView` y el `Present`.
Si no hay pipeline o malla, el renderer se comporta exactamente como antes:
limpia y presenta. Un fallo de dibujo se cuenta en `draw_errors`, se anota en
`last_hresult` y la llamada devuelve error, pero el frame se presenta igualmente.

En la aplicación (`src/app/i4_main_win32.c`) se crea el pipeline, el cubo de
prueba y la malla, y se registran en el renderer. Si algo falla, la aplicación
avisa por consola y sigue con el comportamiento anterior (solo limpiar).

### 14.7 Geometría de prueba

`gex_shape_cube(out, angle_radians)` (portable) emite un cubo con las
estructuras reales de la emisión:

- 6 caras x 2 triángulos = 12 triángulos, en el espacio lógico 512x384;
- color por cara (rojo, verde, azul, amarillo, cian, magenta) sombreado por
  su normal con una luz fija (Lambert; la normal se normaliza, §15.1);
- profundidad por vértice, con las caras ordenadas de atrás hacia delante
  (algoritmo del pintor);
- giro alrededor de Y parametrizable e inclinación fija de 0,35 rad para que
  se vean tres caras a la vez;
- `flags = GEX_EMIT_F_NEAR_EMITTER`, sin niebla y sin texturas.

### 14.8 Pruebas

`port/tests/test_d3d11_pipeline.c` — **137 comprobaciones, 0 fallos** sin
inyección de fallos y **287, 0 fallos** con `-DGEX_PIPELINE_TEST_FAULT_INJECT`
(Clang `-O0` y `-O2`), **offscreen con WARP**: sin ventanas, sin swapchain y
sin demos interactivas. Cubre:

1. nombres de estado y contrato del inicializador;
2. el input layout frente a los offsets y formatos publicados, y que el
   último byte describe los 28 B;
3. init: errores (argumento nulo, dispositivo no inicializado, doble init) y
   que tras un error no queda ningún recurso a medias;
4. init correcto: shaders compilados, los seis recursos vivos y
   `last_error` vacío; cierre y reutilización;
5. dibujo: se generan píxeles distintos del color de limpieza, el color del
   vértice llega con R y B en su sitio y el alfa intacto, y fuera del triángulo
   sigue el color de limpieza;
6. interpolación del color por vértice (el centroide es el promedio);
7. resize: con otro tamaño de render target, la geometría se coloca en la
   posición que corresponde a la nueva escala;
8. geometría vacía, malla nula, destino nulo, tamaños 0 y estados inválidos;
9. recursos parcialmente vivos: una malla con un índice fuera de rango no crea
   nada y el pipeline sigue utilizable;
10. el cubo de prueba se dibuja y cubre una parte apreciable del viewport;
11. el contrato de `gex_d3d11_renderer_set_geometry` (argumentos nulos y
    renderer no inicializado);
12. con la inyección de fallos: un fallo en cada una de las diez etapas de
    inicialización del pipeline no deja ningún recurso vivo y conserva el
    diagnóstico (§15.5).

`port/tests/test_geometry_shapes.c` — **355 comprobaciones, 0 fallos**
(portable, Clang `-O0`, `-O2` y ASan/UBSan): forma de la emisión, colores,
profundidades, orden del pintor, determinismo, efecto del giro y conversión a
`gex_geometry`.

### 14.9 Limitaciones y siguiente paso

- **La validación dinámica del recorrido y la visibilidad está hecha** (§ 4.3); falta la comparación de la emisión: S-2 sigue
  abierto y el primer escenario original **no** está terminado.
- ~~**No hay texturas ni materiales**~~: en esta sección (§14, el Módulo
  5A) era así; desde el Módulo 4C **sí hay texturas** (§18) y lo que sigue
  sin existir son los materiales con iluminación. El índice de
  textura viaja por vértice pero no se resuelve.
- **No hay depth buffer**: el orden de las caras lo resuelve el algoritmo del
  pintor, igual que el original. Con geometría que se solape de forma
  interpenetrada haría falta un *depth buffer* real.
- **La geometría de prueba es estática**: los buffers son inmutables, así que
  animarla exigiría recrearlos o usar buffers dinámicos.
- **Alfa del pipeline de prueba**: las pruebas sintéticas conservan el canal
  alfa que les proporciona su vértice de entrada; eso no describe el formato
  real del vértice de MAP7. ~~Estado 2026-11-11~~ → **actualizado 2026-11-12:**
  la captura de MAP7 demuestra que Glide recibe solo RGB y que el alfa efectivo
  es constante 1.0. El port ya devuelve el alfa del texel, sin usar el byte alto
  del opcode. El modo de mezcla por comando se implementó en S-7 (§19.12);
  queda la escala RGB (§19.11).
- Siguiente paso: **Módulo 4C (carga de texturas `.VFX` en D3D11; el Módulo 4B
  ya decodifica el píxel y las dimensiones)** y, con él, la firma definitiva del
  shader de producción, el *depth buffer* y el `ID3D11InputLayout` con los
  atributos que consuma el material.

---

## 15. Auditoría de inicialización, limpieza y primera ejecución real (2026-11-11)

Auditoría del Módulo 5A sobre el commit `967726e`: orden de recursos COM,
liberación, punteros prestados, diagnóstico de errores y **primera ejecución
real de la aplicación** con ventana Win32 y swapchain.

### 15.1 Defectos encontrados y corregidos

1. **Liberación parcial (el defecto principal).** La limpieza de pipeline, malla
   y geometría estaba dentro de `if (geometry_ready)`, una bandera que solo se
   activaba si la geometría llegaba a registrarse en el renderer. Si la malla
   fallaba **después** de que el pipeline se hubiera creado, el pipeline
   entero (shaders, input layout, estados, constant buffer y el handle de
   `d3dcompiler_47.dll`) y los triángulos del cubo se perdían. **Corrección:**
   cada recurso se libera según su propio estado y todas las llamadas son
   idempotentes, de modo que el cierre es completo aunque cualquier etapa
   intermedia haya fallado.
2. **El diagnóstico se perdía al limpiar.** `release_all()` deja la estructura
   a cero, así que el mensaje de error (el texto del compilador HLSL, o «no se
   pudo cargar d3dcompiler_47.dll») se borraba exactamente cuando el
   llamador iba a leerlo. **Corrección:** helper `fail_init()` que copia el
   mensaje y el `HRESULT` a variables locales, limpia y los restaura.
3. **Normal de la cara sin normalizar (defecto cosmético, encontrado con la
   ejecución real).** El sombreado Lambert del cubo usaba el producto vectorial
   de dos aristas **sin normalizar** (las aristas miden 2 unidades, así que el
   producto vectorial mide hasta 4). El factor de sombra llegaba a 2,6 y las
   caras se quemaban a 255 en el canal rojo. **Corrección:** normalización de
   la normal; los factores quedan en [0,35, 1,0] y los colores ya no saturan.
   Solo se detectó al mirar la ventana real: las pruebas offscreen medían
   posiciones y colores del vértice, no el sombreado de la forma.
4. **Los errores de dibujo no se diagnosticaban.** El renderer contaba los
   fallos pero no exponía la causa. **Corrección:** el renderer guarda
   `last_draw_status` y `last_draw_hresult`, y la aplicación imprime el estado
   del pipeline cuando un frame falla.

### 15.2 Orden de recursos COM

**Creación** (cada paso depende del anterior):

```
ventana Win32
  -> gex_d3d11_device_init           (dispositivo + contexto)
  -> gex_d3d11_swapchain_init        (swapchain + backbuffer)
  -> gex_i4_app_enable_d3d11         (renderer + RTV del backbuffer)
  -> gex_d3d11_pipeline_init         (shaders, layout, estados, constant buffer)
  -> gex_shape_cube                  (geometría en memoria del host)
  -> gex_d3d11_mesh_create_from_emit (vertex/index buffers)
  -> gex_d3d11_renderer_set_geometry (el renderer toma los punteros)
```

**Destrucción** (orden inverso, cada recurso según su propio estado):

```
gex_d3d11_renderer_set_geometry(NULL, NULL)  -> el renderer suelta la geometría
gex_d3d11_mesh_destroy                        -> vertex/index buffers
gex_d3d11_pipeline_shutdown                   -> shaders, layout, estados, DLL
gex_emit_output_free                          -> triángulos del host
gex_i4_app_disable_d3d11                      -> renderer + RTV
gex_d3d11_swapchain_shutdown                  -> swapchain + backbuffer
gex_d3d11_device_shutdown                     -> contexto + dispositivo
```

El paso 1 es el que garantiza que **no se dibuje con recursos destruidos**:
el renderer solo tiene punteros prestados y deja de referenciarlos antes de que
la malla y el pipeline se liberen.

### 15.3 Punteros prestados

| Prestador | Prestado a | Ciclo de vida |
|---|---|---|
| `gex_d3d11_device` | renderer, pipeline | propiedad de R-1; el renderer y el pipeline solo lo apuntan |
| `gex_d3d11_swapchain` | renderer | propiedad de R-2 |
| `gex_d3d11_pipeline` | renderer | propiedad de la aplicación; el renderer no lo libera |
| `gex_d3d11_mesh` | renderer | propiedad de la aplicación; el renderer no lo libera |

El renderer nunca libera lo que no es suyo: `gex_d3d11_renderer_shutdown` deja
la estructura a cero, con lo que los punteros prestados desaparecen.

### 15.4 Comportamiento sin `d3dcompiler_47.dll`

El pipeline devuelve `GEX_D3D11_PIPELINE_NO_COMPILER` con el mensaje «no se
pudo cargar d3dcompiler_47.dll» y **sin dejar ningún recurso vivo**. La
aplicación lo muestra y sigue funcionando con el comportamiento anterior
(limpiar y presentar). Comprobado con una variante de la aplicación que fuerza
ese fallo (etapa 1 de la inyección de fallos):

```
geometry: none (pipeline: shader compiler unavailable, shape: not attempted, mesh: bad argument)
shader error: no se pudo cargar d3dcompiler_47.dll
...
exit: clean, frame errors=0, clock warnings=0
```

### 15.5 Fallos de inicialización en cada etapa

Se añadió inyección de fallos al pipeline (`GEX_PIPELINE_TEST_FAULT_INJECT` y
`gex_d3d11_pipeline_test_fail_stage`), con el mismo patrón que
`GEX_BSP_TEST_FAULT_INJECT` y `GEX_GEOM_TEST_FAULT_INJECT`. Las diez etapas
son: cargar el compilador, compilar el VS, compilar el PS, crear el VS, crear
el PS, crear el input layout, crear el rasterizador, crear el estado de
blend, crear el estado de profundidad y crear el constant buffer.

Para cada etapa se comprueba que: el estado devuelto es el esperado para esa
etapa, **no queda ningún puntero COM vivo** en la estructura, el
diagnóstico sobrevive a la limpieza (`last_error` no vacío y `last_hresult`
distinto de `S_OK`), el handle de la DLL queda liberado y **el dispositivo
sigue siendo utilizable** (un reintento sin fallo tiene éxito).

Limitación: la API pública de D3D11 no expone el recuento de referencias, así
que la ausencia de fugas se comprueba estructuralmente (todos los punteros a
cero) y por el comportamiento observable (el dispositivo sigue vivo), no con
un contador de referencias.

### 15.6 Redimensionado y presentación

- El renderer recrea el RTV tras un `ResizeBuffers` (`gex_d3d11_renderer_resize`).
- El pipeline **no guarda el RTV**: lo recibe en cada `set_target`, que además
  actualiza el viewport y el constant buffer. Por eso un cambio de tamaño se
  refleja en el siguiente frame sin recrear ningún recurso.
- La aplicación crea la ventana a 960x540 fijos y **no** gestiona `WM_SIZE`, así
  que el redimensionado real de la ventana no se ejercita en la ejecución real;
  el caso se cubre con render targets de distinto tamaño en la prueba
  offscreen (256x192 y 320x240), que comprueba además que la proyección
  cambia de escala como debe.

### 15.7 Primera ejecución real

Sí se pudo ejecutar la aplicación real. Entorno: sesión interactiva de
escritorio (sesión 1, 1920x1080), compilador Clang 22.1.8, `d3d11.dll` del
sistema y **GPU real** (el dispositivo se creó en modo hardware, no WARP).

```
Gex native loop - I-4
window: class=GexNativeLoopWindow, 960x540 client area
renderer: Direct3D 11 (hardware)
backbuffer: 960 x 540, 2 buffers
clear color: RGB(0.2, 0.2, 0.8)
geometry: cube, 12 triangles, vertex colors, no textures (512x384 logical)
frame limit reached (30 presents)
final: t=0.38s presents=30 fps=79.6 ...
exit: clean, frame errors=0, clock warnings=0
```

**Evidencia visual:** la ventana se capturó con `PrintWindow`
(`PW_RENDERFULLCONTENT`) mientras la aplicación estaba presenting y se
analizaron los píxeles:

| Comprobación | Resultado |
|---|---|
| Ventana visible | sí, área de cliente 960x540 |
| Píxeles distintos del color de limpieza | 105 959 de 470 000 analizados (22,5 %) |
| Caja del cubo | x=311..663, y=121..479 (centrada en la ventana) |
| Colores presentes | (206,59,206) magenta, (91,26,26) rojo oscuro, (147,147,42) amarillo apagado |

Los tres colores son exactamente las tres caras visibles del cubo con el
sombreado Lambert aplicado (base × factor, sin saturar). La captura
**no** se publica en el repositorio: es una evidencia local, no un asset del
proyecto.

### 15.8 Las cuatro categorías de evidencia (separadas)

| Categoría | Estado | Cómo se comprobó |
|---|---|---|
| **Pipeline validado con pruebas offscreen** | **SÍ** | `test_d3d11_pipeline`: 287 comprobaciones (con inyección de fallos) y 137 (sin ella), 0 fallos; WARP, render target propio, sin ventanas |
| **Aplicación compilada** | **SÍ** | `gexloop.exe` enlazado con device, swapchain, renderer, pipeline, malla y geometría; compilación sin warnings propios |
| **Ejecución real con ventana comprobada** | **SÍ** | la aplicación se ejecutó con ventana Win32 y swapchain real: 30 frames presentados, 0 errores de frame, salida limpia |
| **Evidencia visual confirmada** | **SÍ** | captura de la ventana real: el cubo aparece, con las tres caras y el color esperado |

Lo que **no** se afirma: que esto sea una escena del juego original. En
esta sección (§15, el Módulo 5A) la geometría visible es el cubo de prueba.
**Actualización posterior (2026-11-11):** el nivel real y sus texturas ya se
cargan en la aplicación (§16 y §18) y la emisión de S-2 está validada contra
el ejecutable original para la ruta de MAP7 (§18.8). La cámara real del juego
está además integrada en el renderer (§15 de `S2_CAMERA_VISIBILITY.md`): el
nivel se dibuja con la matriz `cam+0xE0` y la visibilidad original, y el
modo diagnóstico queda como opción (`--diagnostic-view`).

### 15.9 Limitaciones que siguen abiertas

Al cierre del Módulo 5A quedaban estas; **el estado actual es**:

- ~~La geometría de la aplicación es el cubo de prueba, no un nivel~~ →
  **cerrado por el Módulo 5B**: con `--level` se carga el `.DFX` y se dibuja su
  geometría real (§16).
- ~~Sin texturas~~ → **cerrado por el Módulo 4C**: las texturas del `.VFX` se
  decodifican y se muestrean (§18).
- El cubo es estático (buffers inmutables); animarlo exige buffers dinámicos →
  **sigue abierto**.
- **Sin materiales NCC con iluminación, sin *depth buffer* y con el blending
  alfa aplicado a todo el dibujo** (el original lo activa por polígono) →
  **sigue abierto** (§18.5 y §18.8).
- La ventana no se redimensiona (no hay gestión de `WM_SIZE`) → **sigue
  abierto**.
- S-2 tiene el recorrido, la visibilidad y la emisión de nivel (ruta MAP7)
  validados dinámicamente contra el ejecutable original, y la cámara real
  integrada en el renderer; siguen abiertos el emisor lejano, la LUT de
  niebla por vértice y los materiales.

## 16. Módulo 5B: primera geometría real de AZTEC16.DFX (2026-11-11)

Sustituye el cubo de prueba por geometría real de un nivel `.DFX` en la
ventana de `gexloop.exe`. Reutiliza los módulos que ya existían; no hay una
arquitectura paralela.

### 16.1 Módulo nuevo: `gex/scene_level.h`, `src/scene/scene_level.c`

Portable C11 (sin Windows ni D3D11). Encadena los módulos existentes:

```
gex_dfx_load            -> contenedor .DFX en memoria
gex_dfx_load_level      -> descriptor del nivel
gex_bsp_walk            -> hojas visibles del BSP
gex_level_emit          -> triángulos emitidos
gex_geometry_build      -> vértices e índices
```

y expone las estadísticas (`gex_scene_stats`) y la vista diagnóstica
(`gex_scene_diagnostic_view`). La conversión a buffers D3D11 no vive aquí: la
aplicación llama a `gex_d3d11_mesh_create` con la geometría ya convertida y
registra la malla en el renderer con `gex_d3d11_renderer_set_geometry`, igual
que el cubo.

Cada bloque de la escena tiene su propia bandera (`container_loaded`,
`level_loaded`, `leaves_loaded`, `emit_loaded`, `geometry_loaded`), así que
`gex_scene_level_free` libera exactamente lo que se llegó a crear, aunque la
carga falle a mitad (mismo criterio que la auditoría del Módulo 5A).

### 16.2 La vista diagnóstica (NO es la cámara original)

`gex_scene_diagnostic_view` deja una matriz de emisión **sintética y
determinista**, con estos parámetros:

| Parámetro | Valor | Significado |
|---|---|---|
| `m[0] = m[4] = m[8]` | `0x0400` (0,25 en Q12) | escala de los tres ejes |
| `t[2]` | `0x1000` | traslación de profundidad |
| `focal` | `0x140` (320) | el del original |
| `cx`, `cy` | 256, 192 al inicio; ajustados por el encuadre | centro de pantalla de la proyección |
| `near_z` | `0xA0` (160) | el del original |
| niebla | `none_z = 3000`, `total_z = 5000`, `split_z = 0` | generador 0x461895, ruta del emisor lejano |

`cx` y `cy` son un **desplazamiento en pantalla puro** dentro de la
proyección (`xs = cam0*focal/cam2 + cx`), así que recentrar el nivel no altera
la perspectiva.

Esta función **sí** es sintética por diseño y solo sirve para la vista de
diagnóstico y encuadre automático. No debe confundirse con la ruta de escena
real: al cargar MAP7 mediante `gex_scene_level_load_camera`, el port usa el
estado de cámara reconstruido, la matriz de emisión `cam+0xE0` y la visibilidad
BSP por esfera. Esa cámara está validada contra el ejecutable original (§ 4.3,
§ 18.8 y § 15 de `S2_CAMERA_VISIBILITY.md`). La vista sintética se conserva
como herramienta de diagnóstico, no como sustituto de la cámara original.

### 16.3 Encuadre automático

Con `cx = 256` y `cy = 192` la geometría de AZTEC16 cae en x 18..259 e
y 124..408 del espacio lógico 512x384: queda a un lado y se sale por abajo. Se
recentra y se reduce la escala hasta que cabe, en cuatro pasadas de emisión:

1. se emite con la vista base;
2. se acumula la caja envolvente de todas las emisiones (unión, no la última:
   recentrar hace entrar polígonos nuevos por el gate);
3. se calcula el desplazamiento de `cx`/`cy` y, si la caja no cabe en
   512x384, se reduce `m[0]` y `m[4]` por igual (la perspectiva no se deforma);
4. se vuelve a emitir con esa vista.

Es determinista (depende solo de las emisiones anteriores) y vale para
cualquier nivel, no solo para AZTEC16.

### 16.4 Hallazgos durante la implementación

1. **La niebla saturaba y la imagen salía de un solo color.** Con los
   parámetros de niebla de la prueba (`none_z = 100`, `total_z = 400`) y el
   rango de profundidad real de la vista (z entre 3053 y 4896) el factor de
   niebla era 4096 (100 %) en **todo** el nivel: la captura de la ventana
   mostraba un único color, el de la niebla. Corrección: `none_z = 3000`,
   `total_z = 5000`, que dan un degrade de 0 % a 100 % justo en el rango de
   la vista.
2. **El divisor de la LUT es `z`, no `z/4`.** La LUT se indexa con `z >> 2`,
   pero el valor se calculó con `i ≈ z` (el bucle escribe `lut[i>>2]` con
   `i = 4k+1`). Por eso el factor es 0 en `z <= none_z` y total en
   `z >= total_z`, que es justo lo que dicen los nombres de los campos. La
   primera lectura (divisor `z/4`) daba un rango de niebla imposible.
3. **`a_q12` y `b_q12` quedaban a cero.** El generador público
   `gex_emit_fog_generate` los rellena ahora con la convención documentada
   (`b_q12 = B`, `a_q12 = A << 12`), de modo que la ruta analítica
   (0x46A150) da el mismo factor que la LUT. Comprobado con una prueba nueva
   que compara ambas rutas.
4. **El gate depende de la vista.** Al recentrar la geometría entran
   polígonos que antes quedaban fuera de pantalla, así que el número de
   triángulos cambia (2242 → 2854 en AZTEC16). Por eso el encuadre itera.
5. **Un error de signo en el primer encuadre** desplazaba la geometría en
   sentido contrario y el gate descartaba casi todo (2242 → 472 triángulos).
   Detectado al medir la caja envolvente; corregido.
6. **El generador de niebla estaba duplicado** entre la prueba de emisión y
   el consumidor. Ahora es público (`gex_emit_fog_generate`) y la prueba lo
   usa, así que hay una sola implementación.

### 16.5 Estadísticas reales (AZTEC16.DFX)

```
level: entries=16082 vertices=3882 polygons=9609 leaves=815
emitted: triangles=2854 (fog passes=1427) discarded by depth=0
geometry: vertices=4914 indices=8562
view: DIAGNOSTIC: scale=0x3C0 cx=315 cy=154
```

Las 815 hojas y los conteos del descriptor son los del nivel; los triángulos
son los de la **vista diagnóstica** (no los del juego con su cámara real, ya validada).

### 16.6 Integración en la aplicación

`gexloop.exe` acepta `--level <ruta>`:

- con `--level`: carga el nivel, crea la malla y dibuja la geometría real;
- sin `--level`: el cubo de prueba sigue disponible;
- si la carga falla, se informa del error por consola y la aplicación **no
  dibuja geometría** (no se sustituye por resultados inventados): sigue
  limpiando y presentando y cierra con normalidad.

### 16.7 Pruebas

`port/tests/test_scene_level.c` — **8 627 comprobaciones, 0 fallos** (Clang
`-O0`, `-O2` y ASan/UBSan): nombres de estado, argumentos nulos, ruta
inexistente, archivo que no es un contenedor DFX, la vista diagnóstica
(determinista, con su niebla y su degrade) y el nivel real (estadísticas,
coherencia de índices, determinismo entre dos cargas y liberación
idempotente).

`port/tests/test_level_emit.c` sube a **38 855 comprobaciones** (antes
38 855) con el generador de niebla público y la coherencia LUT/analítica.

Suite completa sin regresiones: `test_sag` 69 305, `test_camera` 889,
`test_bsp` 37, `test_level_emit` 38 855, `test_geometry` 6 963,
`test_geometry_shapes` 355, `test_scene_level` 8 627, `test_adpcm` 60 052,
`test_audio` 215, `test_frame` 410, `test_input` 826, `test_i4_app` 117,
`test_d3d11_device` 332, `test_d3d11_mesh` 108, `test_d3d11_pipeline` 287.

### 16.8 Primera visualización real

Sí: `gexloop.exe --level C:\GEX_REZ\E2_A_ORIGINAL\LEVEL\AZTEC16.DFX` con
ventana Win32 y **GPU real** (dispositivo *hardware*). 15 frames presentados,
0 errores de frame, salida limpia. La ventana se capturó con `PrintWindow` y
se analizaron los píxeles:

| Comprobación | Resultado |
|---|---|
| Píxeles distintos del color de limpieza | 88 630 de 470 000 (18,9 %) |
| Caja de la geometría | x=220..574, y=152..539 |
| Colores distintos | 23 574 |

La imagen muestra estructuras arquitectónicas del nivel (paredes, columnas,
repisas y rampas) con el degrade de niebla por profundidad y los artefactos
propios del algoritmo del pintor (sin *depth buffer*). La captura es una
evidencia local y **no se publica** en el repositorio.

### 16.9 Lo que sigue pendiente

- **Texturas**: la imagen usa solo el color por vértice; el nivel real se ve
  como una maqueta monocroma. El contenedor `.VFX` (Módulo 4A, §17), el
  **decodificador de píxel** (Módulo 4B, con formato de píxel y dimensiones
  demostrados) y los **recursos D3D11 con el muestreo de textura** (Módulo 4C,
  §18) ya están implementados: el nivel sale texturizado. Siguen pendientes
  los **materiales de producción**, el ***depth buffer***, el **blending por
  polígono** y la **niebla aplicada después de la textura** (§18.8).
  ~~Estado 2026-11-11~~ → **actualizado 2026-11-12:** el modo principal de
  mezcla está reproducido y el alfa de MAP7 corregido (§19.8 y §19.11).
  **S-7 (2026-11-18):** el **modo de mezcla por comando** de los seis
  triángulos ya está implementado (§19.12). Queda la **escala RGB** de Glide
  frente a la del port (§19.11).
- **Cámara real**: el estado de cámara del juego ya está capturado y validado; la vista sigue siendo diagnóstica en cuanto a la
  juego para usar `cam+0xE0` y la visibilidad por esfera.
- **Sin *depth buffer***: el orden del pintor produce solapes visibles.
- **Sin *blending***: el canal alfa (0 en la pasada de niebla) no se mezcla.
- La geometría se carga una vez al arrancar; no hay animación ni cámara
  interactiva.

---

## 17. Módulos 4A y 4B: el contenedor de texturas `.VFX` y el formato de píxel (2026-11-11)

El documento técnico completo está en
[`VFX_TEXTURE_FORMAT.md`](VFX_TEXTURE_FORMAT.md). Resumen:

- **Contenedor demostrado** contra el ejecutable original y los ficheros
  originales: `count` en `+0x00`; tabla de registros con cabecera de `0x8C` B,
  tamaño del bloque de datos en `+0x84` y datos en `+0x8C`; el siguiente
  registro está en `registro + 0x8C + dword[+0x84]`. El recorrido termina
  exactamente en el EOF de los 37 `.VFX` de `E2_A_ORIGINAL`.
- **El puntero de `+0x10` es un valor de relleno en el fichero** (el juego lo
  sobrescribe con `registro + 0x8C`): hay que ignorarlo.
- **El registro es un `GrTexInfo` de Glide 2.x**: `smallLod` en `+0x00`,
  `largeLod` en `+0x04`, `aspectRatio` en `+0x08`, `format` en `+0x0C` y el
  puntero a los datos en `+0x10`.
- **El formato de la textura está en `+0x0C`** y sus valores son los de la
  enumeración `GrTextureFormat_t` de Glide 2.x: **1 = `GR_TEXFMT_YIQ_422`**,
  **11 = `GR_TEXFMT_ARGB_1555`** y **12 = `GR_TEXFMT_ARGB_4444`**. Solo el 1
  lleva **tabla NCC** (`GuNccTable`, 112 B) en `+0x14` y solo el 12 activa el
  blending alfa.
- **Las dimensiones se derivan del LOD y del aspecto** (LOD → lado mayor,
  aspecto → división): el tamaño del bloque de datos coincide con el previsto
  en **15 251 de 15 251 registros** de los 37 `.VFX`.
- **El índice de 14 bits del `.DFX` indexa esta tabla directamente**; en
  AZTEC16 los 9 609 polígonos usan los índices 0..3 sobre 260 entradas.
- **Implementado** en `gex/vfx.h` + `src/asset/vfx.c` + `src/asset/vfx_decode.c`
  (portable) con `port/tests/test_vfx.c`: **3 010 comprobaciones, 0 fallos**
  (`-O0`, `-O2` y ASan/UBSan).
- **El decodificador de píxel existe** (Módulo 4B): el formato de píxel
  (`YIQ_422`, `ARGB_1555`, `ARGB_4444`), las dimensiones (LOD y aspecto de
  Glide 2.x) y la tabla NCC (`GuNccTable`) están **demostrados** y verificados
  contra los 37 `.VFX` originales.

## 18. Módulo 4C: las texturas del `.VFX` en D3D11 (2026-11-11)

### 18.1 Qué se ha implementado

| Pieza | Dónde | Naturaleza |
|---|---|---|
| Banco de texturas decodificadas (`.VFX` → RGBA8 por índice de 14 bits) | `gex/vfx_texture.h`, `src/asset/vfx_texture.c` | **portable** |
| Atlas D3D11 + `ID3D11ShaderResourceView` + sampler + tabla de búsqueda | `gex/render/d3d11_texture.h`, `src/render/d3d11_texture.c` | **Windows-only** |
| Muestreo de textura en el pixel shader (UV + índice por polígono + color por vértice) | `src/render/d3d11_pipeline.c` | Windows-only |
| Carga del `.VFX` del nivel en la aplicación | `src/app/i4_main_win32.c` | Windows-only |

La ruta del cubo de prueba **no cambia**: sin `--level` no se carga ninguna
textura y el shader no tiene nada que muestrear.

### 18.2 La coordenada de textura: de dónde sale

- El byte de UV del `.DFX` (8 bits por vértice) llega al vértice como
  `float u, v` normalizados **dividiendo entre 256** (antes era 255: con 255
  el último vértice caía exactamente en 1.0 y el sampler con direccionamiento
  WRAP lo devolvía al primer texel, con una costura en el borde de cada
  polígono).
- El **original calcula la coordenada como `byte / 16`** (demons trado en el
  desensamblado, `0x0046619D`), con un divisor **constante**: el espacio de
  coordenadas no depende del tamaño de la textura.
- La lectura elegida por defecto es la de **texel**: el byte es la coordenada en
  texels y la textura **se repite** cada `w × h` texels. El argumento es que
  así la **densidad de texels es la misma para texturas de distinta
  resolución** (una textura de 64×64 y otra de 256×256 se reparten el mismo
  número de texels por unidad de mundo), que es lo que necesita un nivel; la
  lectura "normalizada" (el byte = fracción de la textura) haría que la
  densidad dependiera de la resolución de cada textura.
- El modo es un parámetro (`GEX_NCC_UV_MODE_TEXEL` / `..._NORMALIZED`) que se
  aplica en el shader, así que se puede cambiar sin tocar la geometría. Las
  dos lecturas producen imágenes distintas (el 69 % de los píxeles con
  geometría cambia), y se han capturado las dos en ejecución real (§18.5).
- **Límite conocido:** el factor de zoom exacto (cuántos texels por byte de UV)
  **no se ha podido cerrar** con la evidencia estática: depende de la escala
  de la cámara real del juego, ya validada dinámicamente (S-2). El
  período de repetición (cada `w × h` texels) sí es el mismo en las dos
  lecturas.

### 18.3 Estrategia de recursos: por qué un atlas y no una texture array

El índice de textura es **por polígono** y el nivel usa varias texturas de
**dimensiones distintas**, así que hace falta un recurso único del que el
shader elija (varias llamadas de dibujo romperían el orden del painter, que es
como dibuja el port y como el original).

- **Descartado: varias llamadas de dibujo.** El port dibuja en el orden de
  emisión (algoritmo del painter, sin depth buffer); reordenar las primitivas
  por textura cambiaría el resultado visual.
- **Descartado en la práctica: texture array.** Es la opción más directa (una
  rebanada por textura), pero en el equipo de desarrollo **la creación de un
  array 2D con datos iniciales falla con `E_INVALIDARG`** tanto en hardware
  como en WARP, y llega a colgar el driver. Es un límite del entorno, no del
  diseño, pero hace la opción insegura aquí.
- **Elegido: un atlas.** Una sola textura 2D con todas las texturas del nivel
  dentro, cada una con **un texel de borde replicado** para que el filtrado
  bilineal no mezcle una textura con la vecina. El shader calcula la posición
  del texel dentro de la textura y la traduce a la del atlas.

Consecuencias: las imágenes originales se conservan **intactas y con sus
dimensiones** (están en `gex_vfx_texture`); el recurso del atlas es una
empaquetación; y el índice de 14 bits del `.VFX` no es el número de textura
del atlas, sino una entrada de una **tabla constante** (índice → tamaño y
posición) que el shader recorre.

### 18.4 Modos de filtrado y direccionamiento (los del original)

El ejecutable **no importa** `grTexFilterMode`, `grTexClampMode` ni
`grTexMipMapMode`: usa los **valores por defecto de Glide 2.x**, que son

- filtrado **lineal** (bilineal) en minificación y magnificación,
- direccionamiento **WRAP** (la textura se repite),
- **mipmapping desactivado** (solo el nivel `largeLod`), lo que encaja con que
  los 15 251 registros medidos tengan `smallLod == largeLod`.

El port usa un sampler lineal con WRAP y **no genera mipmaps** ✓.

### 18.5 Composición en el shader

- El **color RGB por vértice** se conserva y se **modula** con el texel.
  La captura de MAP7 demuestra que Glide recibe tres flotantes B/G/R, sin canal
  alfa; el alfa efectivo usado por la mezcla es constante 1.0. Para ARGB_4444,
  el alfa de salida es por tanto el del texel (no el byte alto del opcode).
  La escala de los canales RGB sigue pendiente: Glide recibe valores 0..2
  y el port los normaliza a 0..1 (§19.11).
- La **niebla** sigue viajando dentro del color por vértice (así lo emite el
  módulo 2). **Diferencia con el original:** el original aplica la niebla
  **después** de multiplicar por la textura (la niebla de Glide actúa en el
  combinador de color), mientras que aquí se aplica antes. En las zonas con
  poca niebla la diferencia es despreciable; con niebla fuerte, el color de la
  niebla queda multiplicado por el texel. Queda como corrección pendiente
  (habría que transportar el factor de niebla por vértice).
- El **índice de textura** viaja como atributo `nointerpolation uint`: los
  tres vértices de un triángulo llevan el mismo valor (viene del polígono) y el
  rasterizador no lo interpola ✓.
- El **blending alfa** usa `SRC_ALPHA` / `ONE_MINUS_SRC_ALPHA` para el modo
  principal de MAP7. La ecuación de nGlide produce `texel.a × v0.a`, pero el
  vértice real no aporta canal alfa y el valor efectivo es 1.0: el alfa de salida
  es el del texel. El port ya corrigió la multiplicación indebida por el byte
  alto del opcode y tiene una regresión específica (§19.8 y §19.11). El modo
  `SRC_ALPHA` / `ONE` de los seis triángulos de textura 370 se implementó en
  S-7 como un tramo de mezcla propio (§19.12).

### 18.6 Pruebas

- `port/tests/test_vfx.c`: **3 010 comprobaciones, 0 fallos** (`-O0`, `-O2` y
  ASan/UBSan). Incluye el banco de texturas (carga, decodificación, índices
  válidos e inválidos, entradas que no se pueden decodificar) y el contraste
  con los originales.
- `port/tests/test_d3d11_pipeline.c`: **324 comprobaciones, 0 fallos**
  (WARP). Incluye la creación y destrucción del atlas, los argumentos
  inválidos, el estado "ya inicializado" y una **prueba de muestreo**: un
  `.VFX` sintético de 64×64 en `ARGB_4444` con un degradado conocido, un
  triángulo con la UV en el byte 32 y la comprobación de que el píxel
  resultante es exactamente el del texel 8 (R = 136, G = 136, B = 255).
- Suite completa: **16/16 sin regresiones**.

### 18.7 Ejecución real (GPU hardware, ventana Win32)

`gexloop.exe --level C:\GEX_REZ\E2_A_ORIGINAL\LEVEL\AZTEC16.DFX` sobre el
dispositivo **hardware** (960×540, 120 presents, 0 errores de frame):

```
textures: 2 decodificadas de '...\AZTEC16.vfx' (atlas 132 x 34), 0 fallidas
geometry: level '...\AZTEC16.DFX'
  emitted: triangles=2854 (fog passes=1427) discarded by depth=0
  geometry: vertices=4914 indices=8562
final: t=1.49s presents=120 fps=80.5 ... exit: clean, frame errors=0
```

La **captura de la ventana** (`PrintWindow`) confirma que la geometría sale
**texturizada**: 3 101 colores distintos en la imagen (antes de este módulo el
nivel se veía como una maqueta de color plano) y el contenido de la textura se
reconoce en el panel con marco de la pared.

### 18.8 Lo que queda pendiente

1. **El contexto de emisión real del juego (S-2)**: hasta que la emisión original no esté
   validada, el encuadre es el **diagnóstico** del port y no se puede
   comparar con el original.
2. **El factor de zoom de la UV** (texels por byte) depende de esa cámara.
3. **La niebla** debería aplicarse después de la textura (§18.5).
4. ~~El blending alfa se aplica a **todo** el dibujo; el original lo activa
   **por polígono** según el formato de la textura.~~ **Resuelto en S-7
   (§19.12):** la mezcla se elige por comando y se aplica por tramos contiguos
   de índices.
5. El atlas tiene un límite de 64 texturas y 4 096 px de ancho por fila
   (`GEX_D3D11_TEXTURE_MAX_ENTRIES`, `..._ATLAS_MAX_WIDTH`): con más
   texturas habría que revisar el empaquetado.

## 19. Materiales de MAP7: estado por polígono (2026-11-11)

La emisión ya reproduce el original triángulo a triángulo (§ 18.8). Este
apartado documenta el **material** de cada polígono, que es lo que decide el
aspecto: la textura, el color, la mezcla y la niebla.

### 19.1 El estado de material por polígono, en el original

El comando de 0x34 B que escribe `0x426256` lleva por polígono:

| Offset | Contenido |
|---|---|
| `+0x08` | color0 (AARRGGBB) |
| `+0x0C` | xy0 empaquetado `(y<<16)\|x` |
| `+0x10` | uv0: `u8 u`, `u8 v`, `u16` (indice de textura) |
| `+0x14` | color1 |
| `+0x18` | xy1 |
| `+0x1C` | uv1 |
| `+0x20` | color2 |
| `+0x24` | xy2 |
| `+0x28` | uv2 |
| `+0x2C/+0x2E/+0x30` | `z0`, `z1`, `z2` |
| `+0x0B` | opcode `0xB4 \| ((color0>>24)&3)` |

**El byte alto de `color0` en el flujo de comandos es el opcode**: el opcode
se escribe en `+0x0B`, que coincide con la posición del byte alto de
`color0`, y lo hace **después** del payload. Por eso el registro del comando
puede mostrar `0xB4` en esa posición. No es un canal alfa del vértice que se
entrega a Glide: ese vértice real contiene solo tres flotantes B/G/R (§19.11).

### 19.2 El índice de textura: el segundo dword del registro UV

`0x46558A` toma el índice de textura de `word[cmd+0x1E] & 0x3FFF`, es decir
de la **mitad alta del segundo dword** del registro UV de 12 B (offset `+6`),
no del primero (`+2`).

> **Defecto corregido en el port.** Se leía el primer dword (`+2`), de modo
> que el port seleccionaba **texturas equivocadas**: con `map7.vfx` cargaba 4
> texturas en lugar de 62 y muestrejaba otra cosa. Corregido y verificado:
> los 1123 índices de textura del port coinciden ahora uno a uno con los del
> original (ver `port/tests/ref_material.h`).

### 19.3 El modo de mezcla, por polígono (no global)

`0x46558A` decide el modo de mezcla antes de cada comando, a partir del
**registro de textura en tiempo de ejecución** (`[0x6488F4][índice]`, campo
`+0x0C` = el formato con el que el juego tiene la textura):

| Formato en tiempo de ejecución | `grAlphaCombine` | `grAlphaBlendFunction` | Efecto |
|---|---|---|---|
| `0x0C` (ARGB_4444: trae alfa) | `(3, 4, 1, 0, 0)` | `(1, 5, 4, 0)` | **MEZCLA** con alfa: `src·a + dst·(1-a)` |
| `0x00` (opaco de 8 bits) | `(1, 0, 0, 2, 0)` | `(1, 5, 4, 0)` | **opaco**: con alfa de salida 1 substituye el destino |
| otros (ni alfa ni opaco) | no llama | no llama | el estado anterior persiste |

Evidencia dinámica (MAP7, frame 0, 1123 comandos de nivel):

| `grAlphaCombine` | llamadas | texturas |
|---|---|---|
| `(3, 4, 1, 0, 0)` | 32 | 6, 8, 185, 188, 234, 241 |
| `(1, 0, 0, 2, 0)` | 1091 | las demás |
| `(1, 0, 1, 2, 0)` | 128 | las primitivas 2D (opcode `0x28`), fuera del nivel |

Las **seis** texturas que el original mezcla con alfa son exactamente las de
**formato ARGB_4444** del `map7.vfx`: el juego convierte el YIQ_422 y el
ARGB_1555 a un formato opaco de 8 bits y solo conserva el canal alfa del
ARGB_4444.

**Implementación en el port.** El estado de mezcla viaja con la textura, como
en el original: la tabla de texturas del shader lleva un flag por entrada
("trae alfa") y el *pixel shader* devuelve alfa 1 para las texturas opacas.
Con el estado de mezcla global `SRC_ALPHA/INV_SRC_ALPHA` eso equivale a
substituir el destino (`src*1 + dst*0`), de modo que **el orden de dibujo no
cambia** y no hace falta un *depth buffer* ni agrupar por modo.

La aritmética está **confirmada contra nGlide 2.10** (§19.8): el programa
genérico expresa `alfa de salida = alfa del texel × v0.a`, pero la captura
del vértice real de MAP7 demuestra que no hay canal alfa y que el valor efectivo
es constante 1.0. La salida efectiva es, por tanto, el alfa del texel. El port
ya fue corregido para devolver ese alfa, sin multiplicarlo por el byte alto
del opcode. El estado global reproduce el modo principal; desde S-7 los seis
triángulos con mezcla `SRC_ALPHA`/`ONE` se dibujan con su propio estado
(§19.12).

### 19.4 La niebla, antes que la textura

En la ruta de nivel (`0x4269C2`) el original mezcla la niebla en el **color
del vértice** (antes de la textura): `0x46B727` mezcla cada byte del color
base hacia el color de niebla con el factor `LUT[z>>2]`, y ese color ya
mezclado es el que va al comando. El port hace lo mismo ✓.

El color destino de la mezcla son `[0x6468A0]` (B), `[0x647574]` (G) y
`[0x647560]` (R); el original los actualiza por objeto durante la emisión.
Para MAP7 en el frame 0 el valor general es `B=0x14, G=0x14, R=0x5A`.

> Con esos valores el port reproduce **los 1123 colores por vértice** del
> original (los tres canales RGB, triángulo a triángulo).

La ruta lejana (`0x426588`, que MAP7 no usa porque `[0x65BF04] = 0xFFFF`) sí
hace la niebla **después** de la textura, con un segundo comando de 0x24 B.

### 19.5 La niebla por objeto: hipótesis descartada (2026-11-11)

El módulo anterior dejó abierta la idea de que el color de niebla cambiaba por
polígono u objeto. **Es incorrecta**, y la auditoría lo demuestra capturando
el color destino y el factor en el punto exacto de la mezcla (`0x46B727`, con
breakpoint en esa dirección) para las 3476 mezclas del frame 0 de MAP7:

| Color destino (B,G,R) | mezclas | con factor ≠ 0 |
|---|---|---|
| `(0x14, 0x14, 0x5A)` | 749 | 722 |
| `(0, 0, 0)` | 2728 | **0** |

- El color destino **no cambia** durante la emisión del nivel (un solo cambio
  en 3476 mezclas consecutive), salvo el paso desde el estado anterior.
- Las mezclas con color negro tienen **factor 0**: el color no influye en el
  resultado (queda el color base del vértice).
- Por tanto la variación de color entre polígonos la produce el **factor** de
  niebla (que depende de la profundidad mediante la LUT), no un tinte por
  objeto.

Consecuencia: el port, que usa el valor general del frame
`(B=0x14, G=0x14, R=0x5A)`, reproduce los **1123 colores por vértice de
forma exacta**. La regresión `test_material_reference()` exige ahora la
coincidencia exacta (`same_rgb == 1123`) y no una coincidencia parcial.

**Lo que sí es cierto** es que el juego *mecanismo* actualiza el color por
objeto: `0x43DE14` lo toma de los bytes `+0x48/+0x49/+0x4A` de una estructura
y `0x43DE4D` de los bytes `+0x40/+0x41/+0x42` de la misma (después de la
llamada a `0x471E5F`). En MAP7 todos los objetos del nivel tienen el mismo
valor, así que no se nota; un nivel con niebla distinta por sector sí
divergiría. La procedencia de esa estructura en el `.DFX` sigue sin
identificarse.

### 19.6 La tabla NCC y la iluminación

**La tabla NCC no es una paleta ni una fuente de iluminación**: es la tabla
de descompresión del formato **YIQ_422** (112 B: `yRGB[16]`, `iRGB[4][3]`,
`qRGB[4][3]`, `packed_data[12]`), y el juego la sube a la TMU con
`grTexDownloadTable(tmu=0, type=0, registro+0x14)` **solo** para las texturas
de formato 1 (`0x466136`). Comprobado en ejecución: en el punto de la llamada
los argumentos son `tmu=0`, `type=0` (= `GR_TEXTABLE_NCC0`) y el puntero a la
tabla de cada textura.

Es decir: en Glide la expansión YIQ→RGB la hace el hardware con esa tabla; el
port la reproduce **en la CPU** al decodificar el `.VFX` y sube el resultado
al atlas. La equivalencia está verificada contra la referencia del SDK
(`docs/VFX_TEXTURE_FORMAT.md` § 6: el `packed_data` del fichero coincide byte
a byte con el que calcula el SDK, y los decodificadores del port son los del
SDK). Lo que **no** se ha verificado es una comparación **a nivel de píxel**
con la salida del hardware original, que exigiría capturar el framebuffer del
juego.

**La iluminación no interviene en la ruta de emisión de nivel.** El camino de
nivel (`0x4269C2` → `0x426256`) solo aplica la niebla al color del vértice;
la routine que modula por la normal y la luz (`0x46AA14`, que usa
`0x646860`/`0x646880`) es la de **modelos** (`0x46AA14` en `S2_BSP_TRAVERSAL.md`
§ 5.7) y no se ha implementado en el port (el port todavía no dibuja modelos).

Las diferencias que el port debe reproducir de forma explícita son, por
tanto, solo tres: la expansión YIQ_422 con la tabla NCC (hecha en CPU), el
formato de píxel por textura (ARGB_4444 con alfa de 4 bits, ARGB_1555 con un
bit de alfa, YIQ_422 sin alfa) y el modo de mezcla por polígono.

### 19.7 Qué queda abierto

- El color de niebla por objeto: el mecanismo existe (`0x43DE14`/`0x43DE4D`
  lo actualizan durante la emisión) pero en MAP7 no produce diferencias
  (§ 19.5); la procedencia de la estructura en el `.DFX` no está identificada.
- La equivalencia **a nivel de píxel** de la expansión YIQ_422 del port con la
  del hardware original: verificada contra la referencia del SDK, no contra el
  framebuffer del juego.
- La equivalencia de la ecuación con el **SST-1/Voodoo original**: la
  aritmética está demostrada sobre nGlide 2.10, no sobre el hardware 3dfx.
  Tampoco hay comparación píxel a píxel porque la captura de ventana original
  devuelve negro. Para MAP7, el vértice no aporta alfa y el alfa efectivo es
  1.0; el port devuelve el alfa del texel.
- El emisor lejano y su segunda pasada de niebla: implementados en el port
  pero sin validación dinámica (MAP7 no los usa).
- La tabla NCC y los modos de filtrado: el port usa el atlas con filtrado
  bilineal y direccionamiento *wrap*, como el original.


### 19.8 `grAlphaCombine`: la ecuación, cerrada sobre el driver real (2026-11-12)

**El driver que se usa de verdad no es el de 3dfx.** La DLL de Glide del
entorno es **nGlide 2.10** (Zeus Software): una implementación *software* de
Glide 2.x sobre D3D9. No es el driver del SST-1, y eso condiciona lo que se
puede afirmar (ver «Lo que sigue sin poder afirmarse»).

| Evidencia | Dónde |
|---|---|
| Cadena `Software\Zeus Software\nGlide2` | VA `0x1013CA58` de `glide2x_gex_real.dll` |
| `glide2x.dll` (empaquetado, 243 472 B) reenvía sus exportaciones a `glide2x_gex_real.dll` | cadenas `glide2x_gex_real._grAlphaCombine@20` (`0xB5F3`), `glide2x_gex_real._grAlphaBlendFunction@16` (`0xB5B0`), … |
| El driver genera shaders D3D9 (`ps_2_0`) con un mini-ensamblador propio | `ps_2_0` (`0x1013CBB0`), `dcl t0.xy` (`0x1013CB90`), `texld r0, t0, s0` (`0x1013CB78`) |

**Método: el programa se obtiene dinámicamente, no leído a mano.** Un *harness*
i686 (`i686-w64-mingw32-gcc`) carga la DLL, llama a `grGlideInit` y después a
`grAlphaCombine(...)`, y vuelca el buffer de programa (RVA `0x159250`). El
contenido es texto plano en el mini-lenguaje del driver, así que el barrido de
los cinco parámetros es **exhaustivo y no interpretativo**: no hay que deducir
qué plantilla corresponde a qué parámetro, el driver la elige y se lee.

(Las llamadas capturadas en ejecución y sus recuentos —32 con alfa, 1091
opacas, 128 de primitivas 2D— están en § 19.3; aquí lo que se cierra es la
**aritmética** que esas llamadas producen.)

**El programa para `(3,4,1,0,0)`** (el caso ARGB_4444):

```text
mov r5, c0
mov r6, v0
mov r7, r4.a
mul r8, r7, r6
mov r9.a, r8
```

Los registros del driver (deducidos de las plantillas del propio binario):

| Registro | Qué es |
|---|---|
| `r0` / `r1` | texel de `t0` / `t1` (`texld r0, t0, s0`) |
| `r4` | **texel efectivo** (el de la unidad activa: `mov r4, r1` / `mov r4, r0`) |
| `v0` | **color de vértice interpolado** (`dcl v0`); en MAP7 aporta RGB, sin canal alfa |
| `v1` | factor de niebla (`dcl v1`; `lrp r10.rgb, v1.a, r9, c7`) |
| `c0` | color constante de `grConstantColorValue4` |
| `c5` / `c6` | `0.0` / `1.0` (`def c5, 0.0…`, `def c6, 1.0…`) |
| `r9` | color calculado (RGB y alfa) |
| `r10` | color tras la niebla; `mov oC0, r10` es la salida |

**Ecuación del programa y valor efectivo en MAP7.** El programa genérico
generado por nGlide contiene:

```text
r9.a = r4.a × v0.a
```

Pero el vértice real que MAP7 entrega a Glide no contiene canal alfa: el
color viaja en tres flotantes B/G/R. El alfa efectivo que llega a la unidad
de mezcla es constante **1.0** (coherente con el alpha test habilitado y con
la escena opaca observada). Por tanto, para la geometría MAP7:

```text
r9.a = texel.a × 1.0 = texel.a
```

Los otros programas que el juego usa:

| Llamada | Programa | Resultado |
|---|---|---|
| `(3,4,1,0,0)` | `mov r5,c0 / mov r6,v0 / mov r7,r4.a / mul r8,r7,r6 / mov r9.a,r8` | `r9.a = texel.a × v0.a`; en MAP7, `v0.a` efectivo = 1.0, así que sale `texel.a` |
| `(3,4,1,2,0)` | `mov r5,c0 / mov r6,c0 / mov r7,r4.a / mul r8,r7,r6 / mov r9.a,r8` | `r9.a = texel.a × c0.a` (segunda ruta texturizada) |
| `(1,0,0,2,0)` | `mov r5,v0 / mov r6,c0 / mov r7,c5 / mov r8,r5 / mov r9.a,r8` | `r9.a = v0.a = 1.0` en MAP7 (opaco) |
| `(1,0,1,2,0)` | `mov r5,c0 / mov r6,c0 / mov r7,c5 / mov r8,r5 / mov r9.a,r8` | `r9.a = c0.a` = 1.0 (el juego pone el alfa del color constante a `0x437F0000`) |

**`grAlphaBlendFunction` también está descifrado, y es la otra mitad de la
ecuación.** El driver traduce los cuatro factores a estados D3D9:

| Argumento | Estado | Valor |
|---|---|---|
| `srcRGB` | `D3DRS_SRCBLEND` | `19` (`0x13`) |
| `dstRGB` | `D3DRS_DESTBLEND` | `20` (`0x14`) |
| `srcA` | `D3DRS_SRCBLENDALPHA` | `207` (`0xCF`) |
| `dstA` | `D3DRS_DESTBLENDALPHA` | `208` (`0xD0`) |
| — | `D3DRS_ALPHABLENDENABLE` | `27` (`0x1B`) |

… con esta tabla de factores (constantes `D3DBLEND` verificadas en
`d3d9types.h`):

| Factor | RGB (`SRCBLEND`, `DESTBLENDALPHA`) | Alfa (`DESTBLEND`, `SRCBLENDALPHA`) |
|---|---|---|
| `0` | `ZERO` (1) | `ZERO` (1) |
| `1` | `SRC_ALPHA` (5) | `SRC_ALPHA` (5) |
| `2` | `DEST_COLOR` (9) | `SRC_COLOR` (3) |
| `3` | `DEST_ALPHA` (7) | `DEST_ALPHA` (7) |
| `4` | `ONE` (2) | `ONE` (2) |
| `5` | `INV_SRC_ALPHA` (6) | `INV_SRC_ALPHA` (6) |
| `6` | `INV_DEST_COLOR` (10) | `INV_SRC_COLOR` (4) |
| `7` | `INV_DEST_ALPHA` (8) | `INV_DEST_ALPHA` (8) |
| `15` | `SRC_ALPHA_SAT` (11) | `SRC_ALPHA_SAT` (11) |
| otros | `ZERO` (1) | `ZERO` (1) |

La tabla **no** procede de los encabezados del SDK (no existen en el entorno):
es el comportamiento del driver real, y es **coherente con las nueve llamadas
del juego**, que de otro modo no tendrían sentido gráfico.

**Las llamadas reales del juego** (desensamblado de
`C:\GEX_REZ\SMOKE_H4A\GEX3D.EXE`, función `0x46558A`):

| `grAlphaBlendFunction(src,dst,srcA,dstA)` | Dónde | Efecto con la tabla |
|---|---|---|
| `(4,0,0,0)` | `0x4657BC` | `ONE/ZERO` → **substituye** el destino |
| `(4,4,0,0)` | `0x465831`, `0x465881` | `ONE/ONE` → **aditivo** |
| `(0,6,0,0)` | `0x465859`, `0x4659CA` | borra el RGB del destino (`ZERO`/`INV_DEST_COLOR`) |
| `(1,1,4,0)` | `0x4658A3`, `0x4659F2` | `(src+dst)·a` |
| `(1,4,4,0)` | `0x465A14` | `src·a + dst` |
| **`(1,5,4,0)`** | `0x465A3D` | **`src·a + dst·(1-a)`** |

Y el color: `guColorCombineFunction` con `2`, `3`, `6` y `7` (11 llamadas:
`0x465E33`, `0x466346`, `0x466B1D`, `0x4673AF`, `0x467876`, `0x467E3E`,
`0x4684CE`, `0x46873A`, `0x468AEB`, `0x4691B8`, `0x4696DC`). El modo `6` es el
que modula por el color de vértice: `mov r5, v0 / mov r6, r4 / mov r3, r6 /
mov r7, r5 / mul r8, r7, r6 / mov r9.rgb, r8` → `r9.rgb = v0.rgb × texel.rgb`.

**Cómo elige el juego el caso ARGB_4444** (`0x46558A`): el byte de comando
(`[ebp-0x34]`) se descompone en banderas; con la bandera `0x10` el juego
consulta el registro de textura (`[0x6488F4][índice & 0x3FFF]`) y compara su
campo `+0x0C` (el **formato**) con `0x0C`; si es ARGB_4444 marca
`[ebp-0x14] = 1` y elige `grAlphaCombine(3,4,1,0,0)` (`0x465696`) y, en la
misma pasada, `grAlphaBlendFunction(1,5,4,0)` (`0x465A3D`: camino
`[ebp-8] != 0` → `0x4658B7` → `[ebp-0x28] == 0` → `0x465A25`).

**La ecuación efectiva del caso ARGB_4444 en MAP7** (con `v0.a = 1.0`):

```text
rgb            = v0.rgb × texel.rgb
alfa de salida = texel.a × 1.0 = texel.a
framebuffer    = src.rgb·a + dst.rgb·(1-a)      (canal alfa: src·a)
```

**Contraste con el port: la corrección ya está aplicada.**

| Elemento | Original (nGlide 2.10, ruta MAP7) | Port |
|---|---|---|
| Mezcla del alfa | `texel.a × 1.0 = texel.a` | el *pixel shader* devuelve el alfa del texel, sin multiplicarlo por el byte alto del opcode; regresión específica en `test_d3d11_pipeline.c` ✔ |
| Estado de mezcla | por comando: `(1,5,4,0)` general y `(1,4,4,0)` para los 6 triángulos de la textura 370 | un estado D3D11 por modo, elegido por tramo de índices (§19.12): `SRC_ALPHA`/`INV_SRC_ALPHA` y `SRC_ALPHA`/`ONE` ✔ |
| Caso opaco | `r9.a = 1.0` con `ONE/ZERO` → substituye | alfa 1 con el estado ALPHA → substituye ✔ |
| RGB | `v0.rgb × texel.rgb` (modo `6`) | `color.rgb × t.rgb` ✔ |

La lectura `SRC_ALPHA`/`ONE_MINUS_SRC_ALPHA` de `(3,4,1,0,0)` queda
**confirmada con evidencia**. Los **32 triángulos** ARGB_4444 ya reciben el
alfa correcto del texel tras la corrección del shader. La selección por comando
se implementó en S-7 (§19.12): los 6 triángulos de la textura 370 salen ahora
con `(1,4,4,0)` y el resto conserva `(1,5,4,0)`. La escala RGB sigue sin
cerrarse (§19.11).

**Lo que sigue sin poder afirmarse.**

- La semántica **original del SDK 3dfx**: los encabezados de `glide.h` no están
  en el repo ni en el entorno. Lo demostrado es la semántica **de nGlide 2.10**,
  el driver que el proyecto usa de verdad, más la coherencia interna de su
  tabla con las nueve llamadas del juego.
- La equivalencia **píxel a píxel** con el Voodoo original: la captura de
  ventana del `glide2x` original devuelve negro, así que no hay framebuffer con
  el que comparar; la comparación es a nivel de **ecuación**.
- **Qué es exactamente `v0.a`.** **Resuelto para MAP7 (2026-11-12,
  § 19.11):** el vértice que el juego entrega a Glide **no tiene canal alfa**
  (el color viaja en tres flotantes B, G, R); el byte alto del color del
  comando es el **opcode**, no un alfa. El alfa efectivo de la unidad de
  mezcla es constante 1.0 y el port ya no multiplica por ese byte.
- **Los modos de mezcla por comando.** **Medidos (2026-11-12, § 19.10) e
  implementados (S-7, § 19.12):** MAP7 usa solo tres modos — `(1,5,4,0)` para
  la geometría del nivel, `(1,4,4,0)` para **6** triángulos (la textura 370) y
  `(4,0,0,0)` para las 128 primitivas 2D. Los modos aditivos y de borrado **no
  aparecen**. El port ya reproduce los tres por tramos contiguos de índices.

### 19.9 Auditoría de YIQ_422

**Qué hace el port.** `gex_vfx_decode_yiq422()`
(`port/src/asset/vfx_decode.c`) decodifica **un byte por texel**:

```text
index = byte
iy = (index >> 4) & 0x0F   ->  luminancia   yRGB[iy]
ia = (index >> 2) & 0x03   ->  croma I      iRGB[ia]
ib =  index        & 0x03  ->  croma Q      qRGB[ib]
R = saturar(y + iRGB[ia][0] + qRGB[ib][0])   (y G B igual)
alfa = 255 (el formato no lleva alfa)
```

**Contraste con la referencia.** La referencia es el decodificador software del
propio SDK de Glide 2.x (`swlibs/texus/lib/dequant.c`,
`_txImgDequantizeYIQ422`, que indexa una paleta de 256 construida con
`txYABtoPal256`) y el constructor de la red neuronal que genera esas tablas
(`nccnnet.c`: `iy = (i>>4)&0x0f; ia = (i>>2)&0x03; ib = i&0x03;` y
`color = Y[iy] + A[ia] + B[ib]`), documentado en
[`VFX_TEXTURE_FORMAT.md`](VFX_TEXTURE_FORMAT.md) § 4.4.

| Aspecto | Port | Referencia del SDK | Estado |
|---|---|---|---|
| Disposición de bits | `iy/ia/ib` como arriba | idéntica | ✔ coincide |
| Coeficientes | `Y + A + B` (suma directa, escala 1:1) | idéntica | ✔ coincide |
| Croma | 9 bits con signo (complemento a dos) | idéntico | ✔ coincide |
| Saturación | `clamp` a 0..255 | idéntica | ✔ coincide |
| Alfa | 255 (el formato no lleva alfa) | idéntica | ✔ coincide |
| Pares de píxeles | **no hay**: un byte por texel | el "422" del nombre es el nombre del SDK para el formato YAB de 8 bits con tabla NCC; los datos del `.VFX` son de un byte por texel (la lectura de 16 bits deja la imagen inservible) | ✔ coherente |
| Rondeo | entero, sin redondeo | entero | ✔ coincide |

**Construcción de la tabla NCC.** `gex_vfx_ncc_table_pack()` reproduce el
empaquetado del SDK: los 16 niveles de luminancia en cuatro palabras y los
vectores de croma I y Q en tres campos de 9 bits por palabra. El test
`test_ncc_table()` del port **recalcula el empaquetado de las 7 723 tablas** de
los 37 `.VFX` originales y lo compara byte a byte: coinciden las doce palabras
de todas.

**Lo que NO se puede verificar con los datos disponibles.** La equivalencia
**a nivel de píxel** con la salida del hardware original: el juego sube la
tabla a la TMU (`grTexDownloadTable(tmu=0, type=0, registro+0x14)`, comprobado
en ejecución) y el Voodoo expande el YIQ en silicio, mientras que el port lo
expande en CPU. La comparación exigiría capturar el framebuffer del juego, que
no es accesible con las herramientas disponibles (la captura de ventana del
`glide2x` original devuelve negro salvo en el estado ya capturado). Por tanto
**no se afirma equivalencia píxel a píxel**: lo demostrado es la equivalencia
con la **referencia software del SDK**, más el contraste empírico de la
documentación (imagen coherente, saturación del 0,2 % con croma con signo
frente al 66 % sin signo).

### 19.10 Modos de mezcla por comando: qué usa MAP7 de verdad (2026-11-12)

El original **cambia el estado de mezcla según el comando**, no por polígono de
forma global. La selección ocurre en `0x46558A` y depende de:

- las banderas del byte de comando (`[ebp-0x34]`): `0x04` → camino de
  alphablend (`0x4658B7`), `0x02` → camino de «modo de iluminación»;
- el **modo de iluminación** en `[0x57B8EC]`, que el comando `0xE1` fija con
  los bits 5-6 de una palabra (`0x4655C2`) y que las rutas `0xB4`/`0x34`/
  `0x24`/`0x2C` reescriben con los dos bits altos del índice de textura
  (`0x4658C1`…`0x46593C`).

De ahí salen las seis cuádruplas de `grAlphaBlendFunction` de § 19.8: `ONE/ZERO`
(substituye), `ONE/ONE` (aditivo), `ZERO/ZERO` (borra), `(1,1,4,0)`,
`(1,4,4,0)` y `(1,5,4,0)` (mezcla alfa clásica).

**Captura dinámica (2026-11-12).** Con el trazador del repo
(`tools/frame-trace/tracer.cs`, breakpoints de hardware, **sin tocar un byte**
del ejecutable) sobre una **copia de trabajo** del juego (`md5` del exe
`692b12825003417cc4a5a9d4db13eebe`, idéntico al original) y dos thunks:

| Thunk | Dirección | Qué captura |
|---|---|---|
| `grAlphaBlendFunction@16` | `0x54052C` | la cuádrupla vigente |
| `grAlphaCombine@20` | `0x540532` | la llamada de mezcla alfa |

160 086 impactos en 45 s. El frame de nivel (1 261 llamadas) da:

| `grAlphaCombine` | Llamadas | `grAlphaBlendFunction` | Llamadas |
|---|---|---|---|
| `(1,0,0,2,0)` (opaco) | 1 090 | `(1,5,4,0)` | 1 116 |
| `(1,0,1,2,0)` (primitivas 2D) | 128 | `(1,4,4,0)` | **6** |
| `(3,4,1,0,0)` (ARGB_4444) | 32 | `(4,0,0,0)` | 127 |

**Conclusiones:**

1. Los modos **aditivo** `(4,4,0,0)` y **de borrado** `(0,6,0,0)` **no aparecen
   nunca** en MAP7: 0 ocurrencias en 160 086 llamadas. Las otras dos ramas de
   `grAlphaBlendFunction` (`0x465831`/`0x465881` y `0x465859`/`0x4659CA`) solo
   se alcanzan con el «modo de iluminación» 1, 2 o 3, y en MAP7 el modo es 0
   (los índices de textura son < 16384).
2. El `(4,0,0,0)` (substituye) se aplica a las **128 primitivas 2D** (opcode
   `0x28`), no a la geometría del nivel.
3. La geometría del nivel se dibuja con **`(1,5,4,0)`** (mezcla alfa clásica) y
   **6 triángulos** con **`(1,4,4,0)`** (`SRC_ALPHA`/`ONE`: el destino **no** se
   atenúa, se suma).

**Qué geometría es esa.** Los 6 comandos con `(1,4,4,0)` son los del opcode
`0xB6` (el «modo de textura 1»: `word[+0x1E] & 0x4000`) cuya textura **no** es
ARGB_4444. En la referencia del port (`port/tests/ref_material.h`, opcode
deducido como `0xB4 | ((color0 >> 24) & 3)`) son exactamente los **6
triángulos con la textura 370**; los otros 12 con opcode `0xB6` usan texturas
ARGB_4444 (185, 234, 241) y por tanto van a `(1,5,4,0)`. La correspondencia
cuadra uno a uno.

**Contraste con el port.** Hasta S-6 el port usaba un **único** estado global
(`SRC_ALPHA`/`INV_SRC_ALPHA`, alfa `ONE`/`ZERO`); desde S-7 (§19.12) el estado
se elige por comando y se aplica por tramos contiguos de índices:

| Grupo | Original | Port (S-7) | ¿Coincide? |
|---|---|---|---|
| 1 116 comandos (nivel opaco + ARGB_4444) | `(1,5,4,0)` | `(1,5,4,0)` | ✔ |
| 6 triángulos (textura 370) | `(1,4,4,0)` | `(1,4,4,0)` | ✔ |
| 128 primitivas 2D | `(4,0,0,0)` | `(1,5,4,0)` | ✔ con alfa 1 |

**La corrección se implementó en S-7 (§19.12).** La regla reproduce la decisión
del original en `0x46558A`, no un caso especial de la textura 370:

1. la emisión marca cada triángulo con su `opcode`, su `texture_mode` (bits
   14-15 del word de textura) y, tras la fase `gex_emit_assign_blend`, su modo
   de mezcla;
2. la decisión usa la lista de texturas ARGB_4444 que la aplicación extrae del
   propio `.VFX` del nivel (el original consulta el campo `format` del registro
   de textura), no un índice fijo;
3. la geometría agrupa los índices en **tramos contiguos** con el mismo modo y
   el pipeline emite un `DrawIndexed` por tramo con su estado de mezcla, en el
   mismo orden de emisión;
4. **sin tocar** la cámara, la profundidad, el orden de dibujo ni la niebla.

En MAP7 la regla deja exactamente **6 triángulos aditivos** (textura 370,
opcode `0xB6`, modo de textura 1, sin alfa) y **1 117 alfa**, y la lista de
texturas ARGB_4444 del `.VFX` incluye las 12 de los otros comandos `0xB6`, que
por tanto siguen en alfa. El detalle completo, las pruebas y la comparación
visual están en §19.12.

### 19.11 El byte alto del color de vértice (2026-11-12)

Hay que distinguir **dos** cosas que se confunden:

| Dónde | Qué es el byte alto |
|---|---|
| **Flujo de comandos** (el registro de 0x34 B) | el **opcode**: `0xB4 | ((color0 >> 24) & 3)`. El emisor lo escribe **después** del color (`0x426530`, `0x4268EC`), así que el byte alto del color del comando **es** el opcode (§ 8 de `S2_BSP_TRAVERSAL.md`) |
| **Vértice que se entrega a Glide** | **no existe**: el color viaja en **tres** flotantes |

**El vértice real, capturado en ejecución.** El trazador volcó 6 000 vértices
en el punto de la llamada a `grDrawTriangle` (`0x54051A`, argumento 0). El
vértice son 0x40 B y su contenido es:

| Offset | Contenido | Valor observado (MAP7) |
|---|---|---|
| `+0x00` / `+0x04` | x, y en píxeles | 379.0, 16.0 … |
| `+0x08` | — | 0.0 en los 6 000 |
| `+0x0C` / `+0x10` / `+0x14` | **B, G, R** en el espacio 0..2 de Glide | 40.0, 40.0, 180.0 (= 2 × 20, 20, 90) |
| `+0x18` | — | 0.0 en los 6 000 |
| `+0x1C` | — | 255.0 en los 6 000 |
| `+0x20` | 1/z | 0.0001 … |
| `+0x24` / `+0x28` | u, v en unidades 1/16 | 0 … 15.9375 |

Los tres flotantes del color coinciden **exactamente** con los tres canales RGB
del color del port (0x…5A1414 → 2 × 20, 20, 90) ✓, y **no hay ningún canal
alfa**: los dos huecos son constantes (0.0 y 255.0) en las 6 000 muestras.

⟹ **El byte alto del color del comando (0x34/0xB4/0x36/0xB6) nunca llega a
la GPU**: es información del flujo de comandos (el opcode), no del material.

**Qué alfa usa entonces la unidad de mezcla.** En nGlide el alfa del vértice
(`v0.a` del programa generado, § 19.8) es una **constante 1.0**:

- el vértice no tiene alfa que propagar, y
- el juego **habilita el *alpha test*** para las texturas opacas
  (`grAlphaTest(1)`, `0x46578A`): con el valor por defecto (función
  «mayor que», referencia 0) un alfa 0 **descartaría toda la geometría** del
  nivel, que se ve; y
- con el estado `(1,5,4,0)` (`src·a + dst·(1-a)`) un alfa distinto de 1
  haría **translúcida** la escena entera.

**Consecuencia: el port multiplicaba mal el alfa.** El *pixel shader* hacía
`color.a = color.a * t.a`, es decir el alfa del texel **por el byte alto del
color por vértice** (0xB4 → 0,706; 0x34 → 0,204). Ese byte no es un alfa: es
el opcode. Corregido el 2026-11-12: el alfa de salida es **el alfa del texel**
(y 1.0 si la textura no trae canal alfa o si no hay textura), nunca el byte
alto del color por vértice (`port/src/render/d3d11_pipeline.c`).

El caso opaco no cambia (ya devolvía alfa 1, que es lo que hace el original) y
los **32 triángulos** ARGB_4444 ahora se mezclan con el alfa real de la
textura en lugar de attenuated por un byte sin sentido gráfico.

**La escala del color (pendiente).** Los tres flotantes del color están en el
espacio **0..2** de Glide (2 × el byte), no en 0..1: el byte 0x14 se ve como
40.0 y el byte 0x5A como 180.0. El port normaliza a 0..1 (el color se sube
como `R8G8B8A8_UNORM`). Si el driver no compensa esa escala al final, la
escena del original sería el doble de brillante que la del port. **No se ha
cerrado**: el *pixel shader* capturado en runtime era el de la ruta 2D con
*cromakey*, no el de modulated con niebla del nivel, y no se ha medido el
resultado final (la ventana del juego devuelve negro). Queda como pregunta
abierta, con el método ya disponible (volcar el shader ensamblado y leer el
factor que aplique).

**Límites.** Todo lo anterior está medido sobre **nGlide 2.10**, el driver que
el proyecto usa de verdad; el comportamiento del **SST-1 de 3dfx** no es
observable aquí (y su formato de vértice tampoco: el juego entrega vértices con
flotantes, que no es el `GrVertex` clásico). La captura de ventana del juego
devuelve negro, así que no hay verificación píxel a píxel: la comparación es a
nivel de **ecuación y de estado de mezcla**.

**Cerrado en S-9 (2026-11-19): no es un rango 0..2, es una tabla.** Los tres
flotantes del vértice no salen de multiplicar por 2 en coma flotante: salen de
la **tabla de 256 flotantes en `0x555158`**, leída del ejecutable, con
`tabla[i] = min(2·i, 255)`. Por eso el byte 0x14 se ve como 40.0 y el 0x5A como
180.0 (2 × 20 y 2 × 90), pero el byte 0x80 ya vale **255.0** y de ahí en
adelante satura: no hay ningún valor por encima de 255 en el vértice. nGlide
usa ese flotante como **0..255 sin normalizar** (medido con un arnés 32 bits:
0,5 → 0; 127,5 → 127; 255 → 255), así que el color efectivo del original es
`min(2·byte, 255)`. La corrección del port y la comparación medida están en
§ 25.

### 19.12 S-7: mezcla por comando implementada (2026-11-18)

**Qué se implementó.** La selección de mezcla que el original hace en
`0x46558A` antes de cada comando, transportada hasta el renderer D3D11 sin
tocar la cámara, la profundidad, el orden de dibujo ni la niebla. No es un caso
especial de la textura 370: es la regla completa, y la llama de MAP7 es su
primera consecuencia visible.

**La regla, tal como está en `gex_emit_blend_for_command`.** Con el opcode del
comando (`0xB4 | ((color0 >> 24) & 3)` en el emisor cercano, `0xB6` en el
lejano) y el modo de textura (bits 14-15 del word de textura del polígono):

| Condición | Modo | Cuádrupla del original |
|---|---|---|
| `opcode & 0x04 == 0` | `ALPHA` | `(1,5,4,0)` |
| `opcode & 0x02 == 0` | `ALPHA` | `(1,5,4,0)` |
| modo 0/1 y la textura **tiene** alfa (ARGB_4444) | `ALPHA` | `(1,5,4,0)` |
| modo 0/1 y la textura **no** tiene alfa | `ADDITIVE` | `(1,4,4,0)` |
| modo 2 | `ERASE` | `(0,6,0,0)` |
| modo 3 | `ADDITIVE_ALPHA_OFF` | `(1,4,0,0)` |
| modo > 3 | `ADDITIVE` | `(1,4,4,0)` |

El bit `0x04` es el camino de alphablend del binario; el `0x02` es el camino de
«modo de iluminación». Solo los comandos de nivel lo llevan: el menú (flags 0) y
la pasada de niebla (`GEX_EMIT_F_FOG_PASS`) se quedan en `ALPHA` por contrato.

**Cómo viaja el estado.**

1. La emisión escribe en cada `gex_emit_triangle` su `opcode`, su
   `texture_mode` y su `blend`; `gex_emit_subdivide` recibe el modo como
   parámetro para que los subtriángulos hereden el del polígono. El emisor
   lejano fuerza `texture_mode = 1` y su pasada de niebla usa modo 0.
2. `gex_emit_assign_blend(out, alpha_textures, count)` recorre la emisión y
   aplica la tabla anterior. `has_alpha` se resuelve contra la lista de texturas
   ARGB_4444 **del propio `.VFX`**, no contra un índice fijo: la aplicación
   recorre todos los registros del banco y pasa los que tienen
   `GEX_VFX_FORMAT_ARGB_4444` a `gex_scene_level_set_alpha_textures`. En MAP7
   son **103** registros (incluidas las 12 texturas de los otros comandos
   `0xB6`: 185, 234 y 241), así que esos 12 triángulos siguen en alfa.
3. `gex_geometry_build` agrupa los índices en **tramos contiguos** con el mismo
   modo (`gex_geometry_run`: `index_offset`, `index_count`, `blend`), saltando
   los triángulos descartados por clipeado sin partir el tramo. El orden de los
   índices no cambia.
4. `gex_d3d11_pipeline_draw` hace un `OMSetBlendState` + `DrawIndexed` por
   tramo. Una malla sin tramos (formas sintéticas, pruebas antiguas) recibe un
   único tramo `ALPHA` que cubre todo: el comportamiento anterior se conserva.

**Los cinco estados D3D11** (`blend_desc_for_mode`):

| Modo | `SrcBlend` / `DestBlend` | `SrcBlendAlpha` / `DestBlendAlpha` |
|---|---|---|
| `ALPHA` | `SRC_ALPHA` / `INV_SRC_ALPHA` | `ONE` / `ZERO` |
| `ADDITIVE` | `SRC_ALPHA` / `ONE` | `ONE` / `ZERO` |
| `OPAQUE` | `ONE` / `ZERO` | `ONE` / `ZERO` |
| `ERASE` | `ZERO` / `INV_DEST_COLOR` | `ZERO` / `ZERO` |
| `ADDITIVE_ALPHA_OFF` | `SRC_ALPHA` / `ONE` | `ZERO` / `ZERO` |

`pipeline->blend` sigue existiendo como alias de `blends[GEX_BLEND_ALPHA]` para
no romper el contrato ni las pruebas que lo consultan.

**Resultado en MAP7.** 1 123 comandos → **1 117 `ALPHA` + 6 `ADDITIVE`**; los
6 son la textura 370, opcode `0xB6`, modo de textura 1, `ARGB_1555` (sin alfa).
La geometría queda en **11 tramos**. En el fotograma final de la trayectoria
(428 muestras, 1 722 triángulos) los tramos cubren el index buffer exacto y sin
huecos.

**Pruebas.** Todas en la suite de `port` (`build.ps1 test`), además de
ASan/UBSan y O0/O2 (`run_sanitizers.ps1`, TODO OK):

- `test_level_emit`: `test_blend_rule` (las siete filas de la tabla, el menú y
  la niebla) y `test_map7_blend` (1117 + 6 sobre el `.DFX` real).
- `test_geometry`: tramos contiguos, clipeado que no rompe el tramo, fallback y
  fallo de reserva.
- `test_d3d11_mesh`: copia y validación de tramos (contigüidad, múltiplos de 3,
  cobertura exacta) y rechazo de tramos incoherentes.
- `test_d3d11_pipeline`: `test_blend_runs` con píxeles medidos — negro aditivo
  sobre blanco da ≥253 (no oscurece), el mismo texel en alfa da 116..122, rojo
  aditivo sobre gris 128 da 250/128 (suma) y en alfa 193..199/57..63 — más dos
  `DrawIndexed` para dos tramos y los cinco estados creados.
- `test_camera_path_scene`: 6 aditivos en el fotograma 0 de MAP7, consistencia
  tras las 428 muestras e idempotencia del setter.

**Comparación visual con el baseline `9ecb09d`** (capturas reales 960×540, GPU
hardware, mismo comando y mismo fotograma 1000):

- Sin menú: **56 997 px** distintos, todos dentro del rectángulo de la llama
  (`x 279..839`, `y 38..495`). El fondo negro de la llama deja de tapar el muro
  y la planta, y los píxeles luminosos suman sobre el escenario.
- Con menú: de los **8 861 px** que ocupa el menú, solo **170** cambian, y los
  170 caen dentro del rectángulo de la llama; fuera de él, **0** cambios. El
  panel, los botones y los rótulos no se tocan.

**Límites.** La regla está medida sobre nGlide 2.10, el driver del proyecto; no
se afirma equivalencia píxel a píxel con el SST-1. La escala RGB 0..2 sigue
abierta (§19.11) y no se ha tocado el intercambio R/B (§23.5). Los modos
`ERASE`, `OPAQUE` y `ADDITIVE_ALPHA_OFF` están implementados y probados de forma
sintética, pero MAP7 no los ejercita.

## 20. Captura del fotograma y selección de texturas del encuadre final (2026-11-14)

- **Captura:** `gex_d3d11_renderer_request_capture()` marca un pedido y
  `gex_d3d11_renderer_present()` lo atiende **después** de limpiar y dibujar,
  antes del `Present`: copia el backbuffer a una textura de staging
  (`D3D11_USAGE_STAGING` + `CPU_ACCESS_READ`), la mapea y escribe un PPM (P6)
  de 8 bits (RGBA -> RGB; los formatos BGRA se reordenan). Un pedido
  sustituye al anterior; si la escritura falla, `last_capture_hresult` guarda
  el error y el `Present` sigue. La app lo expone como `--screenshot PATH` y
  `--screenshot-frame N` (sin `--screenshot-frame` se usa el límite de
  `--frames`).
- **Selección:** `gex_scene_camera_path_final_texture_usage()` recorre la
  trayectoria en una escena propia y cuenta los índices de textura (14 bits)
  del **último** fotograma. En MAP7 son **65**; `--textures-final` pide al
  `.VFX` los 64 más usados de ese fotograma (descarta el índice 99, 3
  vértices), dentro del límite del atlas (`GEX_D3D11_TEXTURE_MAX_ENTRIES`) y
  sin tocar el shader.
- **Por qué:** la selección "más usadas del vuelo" deja fuera texturas que
  solo aparecen al final (la pantalla del televisor). Con la selección del
  fotograma final el muro de cuatro pantallas sale texturizado. Las opciones
  del menú siguen sin aparecer porque las dibuja el actor `tvmenu__`, no el
  BSP: verlas exige render de actores.
- **Verificación:** `test_camera_path_scene` exige 65 índices en el fotograma
  final, que su conjunto sea subconjunto del vuelo y que los argumentos
  inválidos devuelvan `GEX_SCENE_ERR_ARG` (2772 comprobaciones, 0 fallos);
  suite completa y sanitizers O0/O2/ASan/UBSan en verde.

## 21. S-4: render de actores y el menú del televisor (2026-11-15)

Hasta aquí el port solo dibujaba BSP. El menú principal de MAP7 **no es BSP**:
es el actor `tvmenu__` (la pantalla del televisor) más cuatro botones
`tvbutn__`, colocados en el mundo. Esta sección añade la primera ruta de
**geometría de actor** al pipeline, sin tocar cámara, BSP ni shader.

### 21.1 Piezas nuevas

| Pieza | Fichero | Contrato |
|---|---|---|
| Lector de actores | `port/include/gex/actor.h`, `port/src/asset/actor.c` | Portable C11. Lee del `.DFX` la clase (nombre, nº de modelos, tabla, `field_0x10`), el modelo (vértices, polígonos, subpartes, normales, radio), el vértice, el polígono, la subparte y el registro UV de 12 B. Todo offset se valida contra la imagen; ante incoherencia devuelve error y no adivina |
| Escena del menú | `port/include/gex/menu.h`, `port/src/scene/menu.c` | Portable C11. Construye los triángulos del panel y de los cuatro rótulos con base/posición/UV **medidas** y los proyecta con `gex_emit_project`, la misma proyección del nivel |
| Emisión | `gex_emit_output_push` | Añade un triángulo ya construido a `gex_emit_output` con el mismo crecimiento y la misma contabilidad (`seq`, `fog_pass_count`) que `gex_level_emit` |
| Escena | `gex_scene_level_add_menu` | Empuja el menú a la emisión del último fotograma y reconstruye `gex_geometry`; no toca el BSP ni la cámara |

### 21.2 Cómo se coloca un actor

El original transforma las **columnas** de un registro de animación de 0x20 B
(base ortonormal Q12) con la matriz de cámara y suma la traslación de mundo:

```text
mundo = posición + (base · local) >> 12
```

con `base` en columnas (`col0` = eje X local, `col1` = Y, `col2` = Z). El port
hace lo mismo sobre los vértices del modelo (que ya están en el espacio local
del actor) y pasa el resultado por `gex_emit_project`, así que los triángulos
del menú entran en el mismo buffer de emisión y en el mismo `DrawIndexed` que
el nivel.

### 21.3 Qué se dibuja (y qué no)

- **Sí:** el panel `tvmenu__` (caja de 8 vértices / 12 triángulos, sin
  textura: el `.DFX` marca `uv_ptr = 0x20800080`) y los cuatro rótulos
  `tvbutn__` (2 triángulos cada uno) con las texturas `600/603/602/601`
  (START/LOAD/OPTIONS/QUIT) y la variante `+4` en el resaltado.
- **No:** el billboard `0x470C7B` (reflexión de Householder). Se usa la base
  **medida** del registro, que ya está orientada a la cámara del menú; para
  otro ángulo habría que reproducir la reflexión.
- **No:** el rectángulo oscuro del televisor que se ve detrás de las opciones.
  El registro del panel se proyecta **fuera** del encuadre (arriba-derecha), así
  que ese rectángulo es otra cosa (BSP del set o una clase de caja sin
  textura); queda sin identificar.

### 21.4 Texturas: la UV se divide por 2 (corregido en § 22)

> **Corrección (S-5, 2026-11-16).** Este apartado describía la hipótesis que se
> aplicó en S-4: dividir la UV entre 2 porque el pipeline muestreaba con
> `texels = uv * 256`. Esa lectura era **errónea** y solo funcionaba para los
> rótulos por casualidad (ver § 22.1). Se conserva como dato histórico; la
> regla medida es `texels = uv * max(w, h)` y la UV **no** se divide.

El registro UV del rótulo llega a `u = 255`, `v = 63`, y el `.VFX` sirve la
textura a **128×32** (LOD 1, la mitad de la resolución a la que se refieren las
UV). El pipeline muestrea en modo **texel** (`texels = uv * 256`, wrap por
tamaño), así que la UV se divide por 2 para recorrer la textura exactamente una
vez. Sin dividir, el shader la repite 2×2 y cada rótulo sale cuatro veces: eso
es lo que mostró la primera captura.

### 21.5 Atlas (ampliado en § 22.2)

El atlas sigue en 64 entradas. Con `--menu`, las ocho texturas del menú se
colocan **las primeras** de la lista de selección, de modo que entran siempre
(antes, el fotograma final usaba 65 índices distintos y podían quedar fuera).
No se amplía el atlas ni se toca el shader.

> **Corrección (S-5).** El fotograma final usa 65 índices y con el menú hacen
> falta 73; el límite de 64 dejaba fuera el 2,4 % de los vértices. En § 22.2 se
> amplía a 128 entradas con la cobertura medida al 100 %.

### 21.6 Verificación

- `test_actor`: **80 comprobaciones, 0 fallos** contra MAP7.DFX (clases por
  offset y por nombre, modelos, vértices, subpartes, UV, marcador sin textura,
  errores y búsqueda). Registrado en `build.ps1`.
- `test_menu`: **193 comprobaciones, 0 fallos** sobre la escena: número de
  triángulos, texturas por rótulo y variantes `+4`, UV, colores, vértices de
  mundo calculados a mano con la base Q12, orden de emisión, `seq`,
  `source_poly` y descarte por plano cercano. No depende de ningún fichero.
- Suite completa (`port\build.ps1`): todos los checks en verde y `gexloop.exe`
  compilado.
- `run_sanitizers.ps1`: **40/40** (10 pruebas × O0/O2/ASan/UBSan), con `menu.c`
  en `$sceneSrc` y `test_actor`/`test_menu` en la lista.
- Ejecución real (ventana Win32, GPU hardware):

```text
gexloop.exe --level C:/GEX_REZ/GEX2/level/map7.dfx --camera-path
            --textures-final --menu --frames 1000 --screenshot menu_s4_final.ppm
menu: panel tvmenu__ + rotulos tvbutn__ anadidos (triangulos=1742)
final: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1742
```

- Comparación con el original (espacio de juego 512×384): centros
  `(144,151)/(144,180)/(144,208)/(143,236)` frente a
  `(145,151)/(145,180)/(145,208)/(144,236)` y anchos `83/70.5/114/64` frente a
  `84/71/114.5/64`, es decir **≤ 1 px** en las ocho medidas, con las mismas
  palabras y colores.
- **Fondo:** el port sigue mostrando cielo y edificios donde el original tiene
  la habitación. Es la limitación conocida de visibilidad del BSP
  (`scene_visible_all` dibuja todas las hojas), ya presente en la captura de
  S-3; **no** es una regresión de S-4.

### 21.7 Lo que falta

Entrada y estado del menú (mover el índice y confirmar), identificar el
rectángulo del televisor o corregir la visibilidad del BSP, la acción de New
Game en el original y las cuatro cinemáticas previas (logo de la
desarrolladora → logo de Ubisoft → cinemática del juego → cinemática del título
no skipeable → menú de la TV). Detalle: `S3_MENU_CAMERA_SEQUENCE.md` § 11.8.

## 22. S-5: auditoría de fidelidad de las texturas de MAP7 (2026-11-16)

S-4 dejó los rótulos a 1 px del original, pero **el resto de MAP7 no era
fiel**: las paredes, el tronco y la columna del fondo mostraban la textura
repetida en mosaico y la pantalla del televisor salía "en cuatro partes". Esta
sección audita la ruta completa (UV → shader → atlas → sampler → orden de
emisión) por separado y corrige **solo** lo demostrado.

### 22.1 La escala de la UV: `256 = lado mayor`

**Qué escribe el original (medido en el binario, solo lectura).**

```text
0x46619D: movb 0x10(%ecx),%dl        ; byte de UV del comando 0x34
0x4661A6: fildl -0x208(%ebp)         ; (float)byte
0x4661AC: fmuls 0x54c188             ; * 1.0f      (0x54c188 = 1.0f)
0x4661B2: fdivs 0x54c18c             ; / 16.0f     (0x54c18c = 16.0f)
0x4661B8: fstps 0x6475a4             ; vertex->tmuvtx[0].sow
...
0x4684EF: escribe 0x3D800000 (1/16) en base+0x20   ; oow
```

Glide almacena `sow = s · oow`; el hardware recupera `s = sow / oow`, es decir
**`s = byte`** (0..255). No hay ninguna división por el tamaño de la textura.

**Qué significa 0..255 en Glide.** El SDK de Glide (fuente original,
`glide-2002.04.10ds1`) lo fija en tres sitios independientes:

- `test17.c` y `qatest00.c`: `sow = 255.0f * oow` para recorrer la textura
  entera.
- `gsplash.c`: "texture coords in [0..255.0f]".
- Ruta de fuentes del juego `0x432BE2`: `u0 = (glyph & 0xF) · 256/16`,
  `v0 = (glyph >> 4) · 256/16`, con `oow = 1.0`, sobre una rejilla de **16
  columnas × 4 filas de celdas de 8×8 texels** en una textura de **128×32**.
  256 unidades = 128 texels (el lado mayor) ⇒ **1 unidad = 0,5 texel**.

Por tanto el espacio de coordenadas es **256 unidades = lado mayor de la
textura, con la misma escala en los dos ejes**. Una textura 64×32 usa
`u 0..255` y `v 0..127`; una 8×64 usa `u 0..31` y `v 0..255`.

**Medición sobre MAP7** (`uvprobe`, herramienta temporal fuera del repo:
16 292 polígonos, 288 texturas distintas, 652 registros VFX). El rango UV
global de cada textura es exactamente el que predice la regla:

| Textura | Rango u | Rango v | Predicción `256·lado/mayor` |
|---|---|---|---|
| 64×32 | 0..255 | 0..127 | u 255, v 127 ✓ |
| 16×32 | 0..127 | 0..255 | u 127, v 255 ✓ |
| 4×4 | 0..255 | 0..255 | ambos 255 ✓ |
| 128×32 | 0..255 | 0..63 | u 255, v 63 ✓ |
| 8×64 | 0..31 | 0..255 | u 31, v 255 ✓ |

**Ninguna textura recorre su rango UV más de una vez.** La repetición no es
intencionada en el original: el direccionamiento WRAP es solo el valor por
defecto de Glide y nunca llega a activarse con estas UV.

**El defecto del port.** El shader en modo texel hacía `texels = uv * 256`, de
modo que una textura de lado `L` se repetía `256/L` veces: 32→8×, 64→4×,
16→16×. Eso explica a la vez los mosaicos de las paredes y la pantalla del
televisor "en cuatro partes" (textura de 64×64 → 4×4 copias).

**Corrección.**

```hlsl
float scale = max(size.x, size.y);   /* lado mayor, escala uniforme */
texels = input.uv * scale;
texels = texels - floor(texels / size) * size;   /* wrap por si acaso */
```

y se retira el `/2` que `menu.c` aplicaba a los rótulos.

**Por qué los rótulos no cambian (demostrado, no observado).** El registro del
rótulo es `(u, v) = (255, 63)` y su textura mide 128×32:

| | Antes | Ahora |
|---|---|---|
| UV en el vértice | `byte/2/256` | `byte/256` |
| Escala del shader | `× 256` | `× 128` (`max(128,32)`) |
| Texel resultante | `byte/2` | `byte/2` |

Ambas son divisiones por potencias de dos sobre enteros, así que el resultado
es **idéntico bit a bit**; la captura de S-5 confirma que los rótulos siguen a
1 px del original.

### 22.2 El atlas: medido antes de ampliarlo

La auditoría del atlas (`texaudit`, temporal) midió qué texturas usa de verdad
el fotograma final del vuelo:

- **65 índices distintos** en el fotograma final; con `--menu` hacen falta
  **73** (65 + las ocho `600..607`).
- Con el límite anterior de **64** entradas se descartaban texturas: con el
  menú, el **2,4 % de los vértices** quedaba sin textura (cobertura 97,6 %);
  sin menú, el 99,87 % (se perdía la textura `99`, de 16×8, con 3 vértices).
- Las ocho menos usadas con `--menu` eran `99, 84, 200, 192, 124, 164, 241,
  136`; las más usadas, `10` (20,30 %), `13` (11,98 %), `260` (7,41 %).

`GEX_D3D11_TEXTURE_MAX_ENTRIES` pasa de **64 a 128**. El HLSL declara
`float4 gex_tex_entries[256]` (dos `float4` por entrada) y el constant buffer
mide **4 KiB**. Resultado medido en ejecución: **73 texturas decodificadas,
100,0 % de cobertura**, atlas **4026×130**, 0 fallos.

No se amplió el atlas "por si acaso": el número sale de contar los índices
usados, y el margen (128 frente a 73) cubre fotogramas con más texturas sin
volver a tocar el límite.

### 22.3 Lo que no era UV: el logo de la pantalla inferior

La pantalla inferior del televisor tiene **dos juegos de quads coplanares** en
el `.DFX`:

| Textura | Contenido | Tamaño | Alfa | `z` | `seq` |
|---|---|---|---|---|---|
| `368` | logo GEX (fondo morado, letras naranjas) | 64×64 | opaca (4096/4096 a 255) | 574/572/570/540/538/536 | 137–145 |
| `311` | "cristal" negro con viñeta | 64×64 | opaca (4096/4096 a 255) | los mismos | 115–122 |

La ordenación de emisión (`tri_compare`: bucket `(maxz >> 2) + 4·layer`,
desempate **LIFO** por `seq`) dibuja primero el `seq` mayor. El logo `368`
(`seq` 137–145) se dibuja antes y el cristal `311` (`seq` 115–122) después, así
que **el cristal tapa el logo**. El original muestra el logo.

**Clasificación:** es un defecto de **visibilidad/orden de emisión y estado de
material**, no de interpretación UV. La UV de ambos quads es correcta (0..255
en ambos ejes para una textura 64×64). No se toca el orden de emisión: antes
hay que demostrar qué modelo/actor posee cada quad y si el cristal pertenece a
un estado (televisor apagado) que el original no dibuja en este fotograma.
Queda como pendiente real de S-6.

### 22.4 Pruebas y validación

- **`test_d3d11_pipeline`** (343 comprobaciones): nueva
  `test_texture_uv_scale` con un `.VFX` sintético de **64×32** cuyo texel
  codifica su posición. Comprueba `byte (128,64) → texel (32,16)`,
  `(255,127) → (63,31)` y `(0,0) → (0,0)`. Las dos lecturas descartadas dan
  otros valores (`uv*256` → `(0,0)`; normalizado por eje → `(32,8)`), así que
  la prueba distingue las tres.
- **Regresión real:** revirtiendo temporalmente el shader a `uv*256`, la
  prueba falla; restaurada la corrección, pasa.
- **`test_menu`** (193 comprobaciones): expectativas UV actualizadas a los
  bytes medidos (`255` / `63`) en vez de los divididos.
- **Suite completa:** 0 fallos.
- **Sanitizers:** `run_sanitizers.ps1` **40/40 OK** (O0/O2/ASan/UBSan).
- **Ejecución real** (ventana Win32, GPU hardware, 960×540):

```text
gexloop.exe --level C:/GEX_REZ/GEX2/level/map7.dfx --camera-path
            --textures-final --menu --frames 1000 --screenshot menu_s5_uv.ppm
textures: 65 distinctas en el fotograma final, se piden 73 (limite del atlas; cubren el 100.0% de los vertices)
textures: 73 decodificadas de 'map7.vfx' (atlas 4026 x 130), 0 fallidas
final: camera path: samples=428 finished=1 error=0 pos=(2243, 487, 196) euler=(-29, 0, 2842) triangles=1742
```

La cámara no se ha tocado: mismas 428 muestras y misma pose que S-4.

### 22.5 Comparación con el original, elemento por elemento

| Elemento | Antes (S-4) | Ahora (S-5) | Clasificación del resto |
|---|---|---|---|
| Rótulos | correctos (con `/2`) | correctos (sin `/2`) | — |
| Pantalla del televisor (superior) | 4×4 copias | una sola copia | — |
| Pantalla inferior (logo GEX) | logo tapado | logo tapado | orden/material (S-6) |
| Paredes | mosaico | una copia | visibilidad BSP (conocida) |
| Suelo | mosaico | una copia | visibilidad BSP (conocida) |
| Objetos del fondo | mosaico | una copia | visibilidad BSP (conocida) |

El fondo sigue mostrando cielo y edificios donde el original tiene la
habitación porque `scene_visible_all` dibuja todas las hojas; es la limitación
conocida de S-2/S-3 y **no** es una regresión de S-5.

> **Corregido en S-10 (§ 26).** Esta afirmación era incorrecta: los modos con
> cámara ya pasaban `cam_ctx` a `gex_bsp_walk` desde S-3, y el predicado
> `scene_visible_all` era redundante. La confusión venía del bloque de
> estadísticas de la aplicación, que imprimía el conteo del fotograma inicial.
> Véase § 26.1 y § 26.4.

### 22.6 Lo que queda (S-6)

1. **Logo de la pantalla inferior:** identificar el modelo/actor de los quads
   `311` y `368`, comprobar si el cristal pertenece a un estado que el original
   no dibuja, y solo entonces ajustar la visibilidad (sin romper la regla LIFO).
2. **Visibilidad del BSP:** sustituir `scene_visible_all` por el recorrido
   visible de cámara para que el fondo coincida con el original. **(Hecho en
   S-10, § 26: el recorrido ya usaba la cámara; se eliminó el predicado
   redundante.)**
3. **Materiales:** blending por polígono y niebla después de la textura.
4. **Entrada y estado del menú** (mover el índice y confirmar) y las
   cinemáticas previas.

## 23. Auditoría visual de MAP7 y correcciones de S-6 (2026-11-17)

S-6 audita los defectos visuales del fotograma de referencia de MAP7 con
**evidencia medida**, no por inspección de la imagen: dos capturas del **mismo
encuadre** (original 512×384 y port a la misma resolución lógica) y sondas que
recorren la emisión real (`probe_pixel`, `polyprobe`, `leafprobe`, `emitprobe`,
`menuprobe`, `actprobe`).

**El encuadre de referencia es correcto.** El texto del menú cae a ±1 px entre
los dos ejecutables (START original `(104,142)-(186,160)` / port
`(104,143)-(187,160)`; LOAD original `(110,173)-(198,199)` / port
`(111,172)-(199,199)`), con `samples=428`, `pos=(2243,487,196)`,
`euler=(-29,0,2842)` en los dos. Ninguna diferencia de esta sección es un
problema de cámara.

### 23.1 El parche plano `(16,16,24)` es el panel del televisor, no el suelo

El defecto más grande del fotograma (un cuarto inferior derecho con color
plano) **no** es geometría del nivel ni un fallo de textura:

- El color es `MENU_PANEL_COLOR 0xFF101018` = `(16,16,24)` de
  `port/src/scene/menu.c`: los 12 triángulos del panel `tvmenu__` del `.DFX`
  (`0xDFF04`), que **no llevan registro UV** (`uv_ptr = 0x20800080`).
- `menuprobe` los proyecta con la matriz final en `(310,305)-(741,848)` del
  espacio lógico y cubren **14 956 px** de los 196 608 de la pantalla; la parte
  visible es `(311,305)-(511,383)`.
- La hipótesis anterior ("parche de suelo con la textura 265 plana") queda
  **refutada**: la textura 265 decodifica en grises (56–83) y `emitprobe` da
  como ganador del píxel `(341,341)` al `poly#136` (tex 265, color interpolado
  `(44,77,152)`, texel ≈63 → `(11,19,38)`), que es exactamente lo que muestra
  la captura **sin** `--menu`. El parche solo aparece con el menú, y el
  contraste entre las dos capturas del port es de 43 944 px con la forma del
  panel y de los rótulos.

**Causa demostrada: el menú se añadía después del ordenado.** El original
dibuja los actores por el mismo renderer que el nivel, con la misma clave de
bucket `(maxz >> 2) + 4·layer` y el mismo desempate LIFO. Medido:

| objeto | z | layer | clave |
|---|---|---|---|
| panel `tvmenu__` (12 tri) | 585..1166 | 0 | 146..291 |
| panel, triángulos de la zona visible | 1108..1166 | 0 | 277..291 |
| suelo tex 265 (`poly#77..80`) | 375..449 | 25 | 193..212 |
| suelo tex 265 (`poly#136`, bajo el panel) | 526..570 | 25 | 231..242 |
| rótulos `tvbutn__` (8 tri) | 537..541 | 0 | 134..135 |
| `poly#116` (tex 317) | 503..557 | −25 | 25..39 |

La clave se ordena **descendente** (mayor = más lejos = se dibuja antes), así
que el panel queda **detrás** de los polígonos del nivel que lo cubren
(277..291 frente a 103..242 en los cuatro píxeles medidos) y el original
muestra suelo marrón en toda su proyección: comprobado con `emitprobe2`, todos
los puntos muestreados del panel están cubiertos por geometría del nivel
(tex 261, 87, 265, 86). Los rótulos, en cambio, están **por encima**: el
original muestra su color sobre `poly#116` (clave 25..39) — `(255,51,31)` en
`(140,150)` y `(56,54,96)` en `(180,180)`.

**Corrección implementada.** El menú se emite en dos partes, siguiendo las dos
rutas medidas en § 11.1 de `S3_MENU_CAMERA_SEQUENCE.md`:

- `GEX_MENU_PART_PANEL` (12 triángulos sin textura) → se emite **antes** de
  `gex_emit_sort`, de modo que participa del ordenado del nivel;
- `GEX_MENU_PART_LABELS` (8 triángulos texturados) → se emite **después**,
  como los dibuja la ruta texturizada `0x470F96`.

`gex_menu_emit` sigue emitiendo los 20 (comportamiento histórico, usado por
`test_menu`). El `seq` lo asigna `push_tri` con el orden de inserción, así que
el desempate LIFO del original deja el panel detrás de los polígonos del nivel
que comparten clave.

**Validación de la corrección.**

- Captura con `--menu` tras el cambio: los 9 puntos muestreados del panel
  coinciden **exactamente** con la captura sin menú, y la región de los rótulos
  es **idéntica** a la de S-5 (0 px distintos de 17 550).
- `test_scene_level` (+1 771 comprobaciones): con el fotograma de referencia,
  la parte ordenada del array está en orden descendente de clave, el panel de
  mayor clave (`poly#9`, 286) queda antes del suelo que lo tapa (`poly#136`,
  234) y los rótulos son los últimos ocho con las texturas medidas
  `604,604,603,603,602,602,601,601`.
- `test_menu` (+30): `PART_PANEL` emite 12 triángulos sin textura,
  `PART_LABELS` emite 8 con las texturas 604..601 y los argumentos inválidos
  devuelven `GEX_EMIT_ERR_ARG`.

**Detalle conocido:** los triángulos del panel con clave baja (146..205) se
dibujan *después* de algunos polígonos del nivel y aportan su color en 84 px de
la zona de la llama, donde la mezcla no es sustitutiva. En esos 84 px el
resultado con menú queda **más cerca** del original que la captura sin menú
(`(452,321)`: original `(7,7,12)`, con menú `(7,6,7)`, sin menú `(14,13,43)`).

### 23.2 Las esquinas azules no son geometría ausente

`(51,51,204)` = `{0.2f, 0.2f, 0.8f}`, el **clear de marcador** de
`port/src/app/i4_main_win32.c:528`. No hay geometría que falte:

- con las **249 hojas** que ve la cámara (2 820 polígonos) **ni** con las
  **1 483 hojas** del nivel entero (16 292 polígonos) hay un polígono que cubra
  `(20,20)`: `polyprobe` y `leafprobe` dan cobertura vacía en los dos casos;
- el original no tiene ese azul: pinta un **rectángulo 2D de fondo** de 512×384
  (constante `0x64FB40`, handler `0x00469268`) con un degradado
  morado/oscuro medido en `(15,8,46)`, `(17,8,64)` y `(20,8,71)`.

**Pendiente, no corregido:** sustituir el clear por ese rectángulo exige medir
la fórmula del degradado (no solo tres muestras); se deja diseñado para no
inventar el gradiente.

### 23.3 El fuego rectangular con fondo negro: mezcla de la textura 370 (corregido en S-7)

La llama usa la textura **370** (32×32, `ARGB_1555`, alfa 255 en los 1 024
texeles y fondo **negro**). El original la dibuja con
`grAlphaBlendFunction (1,4,4,0)` — **aditiva** — en los 6 triángulos del opcode
`0xB6`. Hasta S-6 el port aplicaba el estado global `(1,5,4,0)`, así que el
negro del fondo se volvía opaco y tapaba lo que hay detrás.

**Corregido en S-7 (§19.12):** la mezcla se elige por comando y la geometría se
dibuja por tramos contiguos de índices. Los 6 triángulos de la textura 370 usan
`SRC_ALPHA`/`ONE` y el resto conserva `SRC_ALPHA`/`INV_SRC_ALPHA`. La
comparación con el baseline confirma que el único cambio visual es el
rectángulo de la llama: 56 997 px, todos dentro de su bbox; fuera de él no
cambia ni un píxel, tampoco con el menú encima. La escala de color de §23.5
sigue siendo un asunto aparte y no se ha tocado.

### 23.4 Límites laterales: scissor a la zona lógica (implementado)

El original dibuja en una superficie de **512×384**: fuera de ese rectángulo no
existe framebuffer. El port escala la zona lógica a la ventana (960×540 →
factor 1,40625 y bandas de 120 px), pero dibujaba **fuera** del rectángulo:

| banda | píxeles con geometría | de |
|---|---|---|
| izquierda (x < 120) | 29 941 | 64 800 |
| derecha (x ≥ 840) | 35 680 | 64 800 |

**Corrección:** `ScissorEnable = TRUE` en el rasterizador y
`RSSetScissorRects` en `gex_d3d11_pipeline_set_target`, con el rectángulo de
`gex_d3d11_pipeline_logical_rect`, que usa **la misma matemática del vertex
shader** (`scale = min(vw/rw, vh/rh)`, centrado, bordes hacia fuera con
floor/ceil y acotados al destino):

| destino | rectángulo |
|---|---|
| 960×540 | `(120,0,720,540)` |
| 512×384, 640×480, 1024×768 | todo el destino |
| 1000×540 | `(140,0,720,540)` |
| 960×600 | `(80,0,800,600)` |

**Validación:** `test_logical_rect` (+66 comprobaciones, `test_d3d11_pipeline`
343 → 409) y captura real: **0 px** de geometría en las dos bandas y **0 px
distintos** dentro de la zona lógica respecto a la captura anterior. La captura
de referencia 512×384 no cambia por construcción.

### 23.5 Color por vértice: el intercambio R/B sigue sin demostrar

- Media global (R−B) sin menú: original `+22,12`, port `−25,97`; quitando el
  intercambio del vertex shader, `+25,97`. La correlación por píxel es solo
  `+0,254` y las regiones se contradicen.
- **Medición limpia (suelo, textura 265 gris):** en `(341,341)` el port da
  `(11,19,38)` con el intercambio actual y `(38,19,11)` sin él; el original
  muestra `(55,36,21)`. El original conserva el orden R>G>B del color de
  vértice y el intercambio lo invierte; la región del suelo lo confirma
  (`(330,350)-(440,375)`: original R−B `+19,1`, port `−5,3`, sin intercambio
  `+5,3`).
- **La pared prefiere lo contrario** (`(400,200)-(470,280)`: original R−B
  `+12,2`, port `+5,7`, sin intercambio `−5,7`), y en esos píxeles no está
  identificado qué polígono gana en el original.

**No se toca el shader.** El experimento que lo resolvería está descrito abajo.

### 23.6 Recuento, descarte y depth-clip

- Con la cámara: **249 hojas / 2 820 polígonos** (`draw=764`, `subdivide=466`,
  `backface=983`, `depth-clip=62`, `offscreen=545`). Todas las hojas: 1 483 /
  16 292 (`draw=860`, `subdivide=2 114`, `backface=2 689`, `depth-clip=9 310`,
  `offscreen=1 319`).
- El `depth-clip` del original está verificado en el binario: `0x46A1D0`
  compara la profundidad con `[0x6474E8]` (`0xA0`) y `0xFFFF`, escribe
  `0x40000` en `[0x647578]` y el llamador `0x4015e3` descarta el polígono con
  la máscara `0x7E07E000`. El port hace lo mismo (62 descartes).
- La diferencia de ~1 517 polígonos/frame que citaba la documentación anterior
  **no es comparable**: se midió en AZTEC16 (`S2_BSP_TRAVERSAL.md` § 8), no en
  MAP7.

### 23.7 Lo que queda de S-6

1. **Experimento decisivo del color (R/B):** fotograma de control con un solo
   polígono y una textura conocida (o el mismo polígono con dos texturas de
   color opuesto) para separar el orden del color de vértice del de la textura.
2. **Fondo `0x64FB40`:** medir la fórmula del degradado (más de tres muestras)
   y sustituir el clear azul.
3. **Mezcla por comando:** ~~implementar la selección de § 19.10 para el opcode
   `0xB6` (fuego aditivo)~~ — **hecho en S-7 (§19.12)**.
4. **Logo de la pantalla inferior:** sigue pendiente lo de § 22.6 (el cristal
   `311` tapa el logo `368`).
5. **`poly#116` (tex 317, layer −25):** decidir si el original lo dibuja; hoy
   el port lo dibuja después de los rótulos y solo se evita el efecto porque
   los rótulos se añaden al final.

## 24. S-8: las superficies lisas del vuelo eran el atlas (2026-11-18)

### 24.1 Síntoma y método

Durante el vuelo de cámara de MAP7 aparecían zonas extensas **lisas,
gris/azuladas**, que ocupaban muros, rampas y suelo en vez de la geometría
texturizada; en varios encuadres parecían bloques planos desproporcionados. No
había captura del framebuffer del original (la ventana devuelve negro), así que
la investigación se hizo sobre los datos y el pipeline del port:

- Capturas reales con GPU hardware en **poses congeladas** (`samples=36, 69,
  101, 133, 166, 225, 278`), tomadas con la opción nueva
  `--camera-path-freeze N`.
- Una sonda temporal (fuera del repo) que carga `map7.dfx`, avanza la
  trayectoria **N** muestras exactas, emite la escena y decide el triángulo
  ganador por píxel (orden del pintor, sin *depth buffer*, igual que el
  pipeline). Cuenta las texturas usadas por fotograma y por vuelo.

### 24.2 Causa 1: el atlas admitía 128 entradas y el vuelo usa 231

El vuelo completo de MAP7 toca **231 índices distintos** de textura (y el
fotograma final 65). Hasta S-8 el atlas tenía
`GEX_D3D11_TEXTURE_MAX_ENTRIES 128`, y la aplicación pedía solo las 128 más
usadas. El pixel shader, si no encuentra el índice en `gex_tex_entries`,
**deja el color por vértice y alfa 1**; como ese color ya lleva la niebla, la
superficie sale plana y gris azulada.

Medición sobre el triángulo ganador en el espacio lógico 512×384 (píxeles
cubiertos cuyo textura está fuera del conjunto de 128):

| muestra | píxeles afectados | cubiertos | % |
|---|---|---|---|
| 36 | 7 723 | 162 743 | 4,7 |
| 69 | 29 771 | 193 356 | 15,4 |
| 101 | 28 302 | 166 509 | **17,0** |
| 133 | 3 408 | 184 883 | 1,8 |
| 166 | 9 782 | 172 578 | 5,7 |
| 225 | 3 742 | 141 185 | 2,7 |
| 278 | 0 | 131 671 | 0 |

La comparación visual lo confirma: en `samples=101` el muro de los grafitis
sale como bloques lisos grises con 128 texturas y como **textura legible**
con las 231.

### 24.3 Causa 2: `atlas_layout` devolvía el ancho de la última fila

`atlas_layout` calculaba el alto de cada fila correctamente, pero terminaba con
`*width = x`, donde `x` es el ancho de la **última** fila. Si una fila anterior
es más ancha, el atlas se crea demasiado estrecho:

- `blit_with_border` escribe cada textura con `atlas_width` como paso; las
  texturas de la fila ancha **invaden las filas siguientes**.
- El shader calcula `atlas_uv = (origen + texels)/atlas_w`; con un origen mayor
  que el ancho devuelto, `atlas_uv.x > 1` y el WRAP lee **otra zona del atlas**.

Medido con el conjunto exacto que pedía la aplicación (texturas ordenadas por
uso descendente):

| conjunto | filas (anchos) | `*width` devuelto | máximo real |
|---|---|---|---|
| 128 (vuelo) | 4070 / 1278 | **1278** | **4070** |
| 231 (vuelo) | 4070 / 4080 / 1616 | **1616** | **4080** |

Es decir: la corrupción no la introdujo S-8 sino que ya existía con 128
(texturas de la fila 0 con `x > 1278`), y al subir a 231 empeoró. En
`samples=278`, donde **ninguna** textura falta de el conjunto de 128, el atlas
corregido cambia el **19,7 %** de los píxeles: es el efecto aislado del ancho.

### 24.4 Correcciones

1. `port/include/gex/render/d3d11_texture.h`:
   `GEX_D3D11_TEXTURE_MAX_ENTRIES 128 → 256`. La tabla son 256 × 32 B = 8 KiB;
   el constant buffer completo mide **8 208 B**, muy por debajo de los 64 KiB
   que admite D3D11.
2. `port/src/render/d3d11_pipeline.c`: `gex_tex_entries[256] → [512]` (dos
   `float4` por entrada). Es la única dimensión acoplada.
3. `port/src/render/d3d11_texture.c`: `atlas_layout` devuelve el **ancho máximo
   de fila** (nuevo `max_width`).
4. `port/src/app/i4_main_win32.c`: con el nuevo límite la aplicación pide las
   **231** texturas del vuelo y el log informa de cobertura **100 %** (239 con
   el menú). Se añade `--camera-path-freeze N` para capturas reproducibles.

No se tocan la cámara, la profundidad, el orden de dibujo, el scissor, el menú,
la niebla, las UV ni la mezcla.

### 24.5 Verificación

- Suite completa de `port`: **0 fallos**. Sanitizers O0/O2/ASan/UBSan:
  **TODO OK**.
- `test_d3d11_pipeline`: **504 comprobaciones, 0 fallos**. Nueva prueba
  `test_texture_set_multiatlas`: 130 texturas de 32×32 (dos filas, la última
  más corta) ⇒ ancho **4 080**, alto **68**, y texeles verificados en la fila 0
  (texturas 0 y 100, incluida `x = 3406`, que con el ancho antiguo caía fuera)
  y en la fila 1 (129). Además cruza el antiguo límite de 128 entradas.
- Atlas real: `1278×260` (128, con el bug) → **`4080×326`** (231, corregido);
  menú: 239 texturas, atlas `4066×326`. Con `--textures-final`: 65 texturas,
  atlas `2986×130` (antes también recortado por el mismo defecto).
- Capturas reales 960×540 en las poses congeladas, antes (128 + bug) contra
  después (231 + corrección):

| muestra | píxeles distintos | % |
|---|---|---|
| 36 | 188 677 | 36,4 |
| 69 | 243 632 | 47,0 |
| 101 | 192 399 | 37,1 |
| 133 | 203 415 | 39,2 |
| 166 | 230 902 | 44,5 |
| 225 | 195 899 | 37,8 |
| 278 | 194 878 | 37,6 |

- Menú (`--menu`, 239 texturas) y llama (textura 370 aditiva): capturas y
  `test_menu` **223** / `test_actor` **80**, 0 fallos; sin regresión.

### 24.6 Hipótesis descartadas

- **Triangulación, índices, vértices, normales, materiales, comandos de emisión,
  clipping, orden de dibujo y sombreado:** no hay ninguna diferencia que
  explique el defecto. La emisión de MAP7 ya estaba validada **1123/1123** con
  el mismo orden, y la anomalía desaparece solo con el atlas, sin tocar la
  geometría.
- **UV:** S-5 cerró la regla (`texels = uv · max(w, h)`) y midió que ninguna
  textura recorre su UV más de una vez. No interviene.
- **Patrón de bloques en la hierba:** las texturas 247/249/260/113/166/265 son
  de 64×64 `YIQ_422`; el patrón de bloques está presente en los propios datos
  decodificados (volcados a PPM). No es corrupción del atlas.
- **Oscuridad general:** los 1 123 colores por vértice reproducen los valores
  medidos del original y la niebla actúa antes de la textura como en la ruta de
  nivel (§ 19.4). La **escala del color** quedó abierta aquí y se cerró en S-9:
  el original entrega a Glide `min(2·byte, 255)` (tabla `0x555158`), no un
  flotante 0..1 (§ 19.11 y § 25).

### 24.7 Pendiente tras S-8

1. ~~Escala RGB 0..2 (§ 19.11)~~: **cerrada en S-9** (§ 25). Era la tabla
   `0x555158` del original, `min(2·byte, 255)`.
2. Pantalla inferior del televisor (§ 22.6): el cristal `311` tapa el logo
   `368` por coplanaridad; sin relación demostrada con el atlas.
3. Intercambio R/B (§ 23.5): experimento decisivo pendiente.

## 25. S-9: la oscuridad del vuelo era la tabla de color de Glide (2026-11-19)

### 25.1 Síntoma y método

El vuelo de MAP7 se veía **más oscuro que el original**, sobre todo en las
zonas de sombra: la hierba, la madera y el suelo quedaban casi negros. § 19.11
dejó abierta la «escala del color» porque el vértice de Glide llevaba valores
como 40.0 o 180.0, que parecían un rango 0..2. La investigación de S-9 no
aplica ningún multiplicador a ojo: reconstruye el recorrido completo del color
en el ejecutable original y lo contrasta con el driver real.

1. **Estático**: desensamblado del ejecutable original y lectura directa de la
   tabla de color y de las instrucciones que la usan.
2. **Dinámico**: arnés de 32 bits que carga el `glide2x.dll` real (nGlide 2.10)
   y llama a `grDrawTriangle` con vértices de color conocido, para medir qué
   hace el driver con esos flotantes.
3. **En el port**: capturas reales 960×540 con GPU hardware en poses congeladas
   (`--camera-path-freeze 36/69/101/133/166/225/278`), antes y después, y
   medición por regiones.

### 25.2 La tabla `0x555158`: `tabla[i] = min(2·i, 255)`

En `.data`, dirección `0x555158`, hay **256 flotantes** de 4 B. Leídos del
ejecutable:

| byte | flotante | byte | flotante |
|---|---|---|---|
| 0 | 0.0 | 127 | 254.0 |
| 1 | 2.0 | 128 | **255.0** |
| 2 | 4.0 | 150 | 255.0 |
| 20 | 40.0 | 200 | 255.0 |
| 64 | 128.0 | 255 | 255.0 |

No es un rango 0..2: es una tabla que **duplica el byte y satura en 255**. Por
eso el byte 0x14 se veía como 40.0 y el 0x5A como 180.0 (§ 19.11), pero el
0x80 ya vale 255.0 y de ahí en adelante no crece.

**Dónde se aplica.** En la ruta de nivel, `0x467d85`–`0x467dbf` leen los bytes
`+0x20`, `+0x21` y `+0x22` del vértice, los indexan en `0x555158` y guardan los
tres flotantes en el vértice que se pasa a `grDrawTriangle` (`0x467e5b`). La
ruta 2D usa la misma tabla con `grConstantColorValue4` (`0x46737e`, `0x466328`).

**Orden demostrado.** El byte del registro de comando **no** se escala al
emitirse:

1. el registro de comando conserva el byte crudo;
2. la niebla (`0x46B727`, llamada desde `0x426d41`–`0x426dc5`) mezcla sobre ese
   byte crudo;
3. la tabla `0x555158` convierte el resultado en el flotante del vértice;
4. el vértice se entrega a Glide.

La pasada de niebla lejana usa blanco `0x00FFFFFF`, que la tabla deja en 255.

### 25.3 Qué hace nGlide con ese flotante

El arnés de 32 bits crea un contexto Glide real y dibuja triángulos con colores
conocidos; el framebuffer se lee con `grLfbReadRegion`. Resultados:

| valor en el vértice | píxel leído |
|---|---|
| 0.5 | 0 |
| 1.0 | 0 |
| 127.5 | 127 |
| 255.0 | 255 |
| 510.0 | 255 |

nGlide **trunca el flotante a entero 0..255** y no lo normaliza como 0..1. Por
tanto el color efectivo del original es exactamente `min(2·byte, 255) / 255`.

El port hacía `byte / 255`: la mitad de brillo hasta el byte 127 y **más oscuro
todavía** por encima, porque el original satura en blanco desde 128 y el port
seguía subiendo. Eso explica la oscuridad general y que las zonas claras
perdieran intensidad.

### 25.4 Corrección

`port/src/geometry/geometry.c`: `vertex_from_triangle` aplica la tabla al
construir el vértice (`color_to_vertex`, canal a canal, alfa intacto). Se aplica
**en la construcción del vértice y no en `emit`**, para que el registro de
comando (y `gex_emit_triangle.color`) siga siendo **byte-exacto** frente al
original, igual que en el motor.

El panel del menú es geometría sintética del port: su color vive en espacio de
pantalla (`0xFF101018`) y se entrega a la tabla como su mitad exacta
(`0xFF08080C`), de modo que la pantalla no cambia. El panel queda fuera del
encuadre del menú, así que el resultado visible es idéntico.

No se toca la niebla (opera sobre bytes crudos en ambos), ni el intercambio R/B
(§ 23.5), ni la escala de texturas, ni la cámara, el orden, el scissor, la
mezcla o el atlas.

### 25.5 Verificación

**Pruebas específicas.** Nueva `test_color_table` en `test_geometry` con los
valores medidos del ejecutable: 0→0, 1→2, 2→4, 20→40, 64→128, 127→254,
128→255, 200→255, 255→255, y alfa intacto. Se actualizaron las comprobaciones
de color de vértice de `test_geometry`, `test_d3d11_mesh` (lectura del vertex
buffer en la GPU) y `test_d3d11_pipeline` (píxeles reales), y el color del panel
en `test_menu` y `test_scene_level`. `test_geometry` se añadió a la matriz de
sanitizers.

**Suite y sanitizers.** Suite completa de `port`: **0 fallos**. Sanitizers
O0/O2/ASan/UBSan: **TODO OK** (incluida `test_geometry`).

**Capturas reales.** Mismo binario y mismo comando, solo con el cambio de
color; luminancia media de la imagen completa (0..255) y porcentaje de píxeles
distintos:

| muestra | luminancia antes | después | píxeles distintos |
|---|---|---|---|
| 36 | 34,3 | 45,0 | 61,9 % |
| 69 | 27,0 | 37,7 | 73,3 % |
| 101 | 33,9 | 45,1 | 63,5 % |
| 133 | 32,3 | 45,9 | 68,4 % |
| 166 | 38,5 | 53,5 | 63,2 % |
| 225 | 43,5 | 57,4 | 53,8 % |
| 278 | 48,2 | 65,3 | 50,1 % |
| menú | 33,5 | 46,3 | 60,4 % |

El centro de la imagen (donde estaban las sombras más cerradas) sube entre el
+62 % y el +100 %. **No se satura el detalle**: los píxeles de blanco puro
siguen siendo el 0,00 % en casi todas las poses y como máximo el 0,38 % en una
región de `166`, que son los brillos de la llama. La imagen después coincide con
el aspecto esperado del juego: hierba verde intensa, roca naranja, madera
legible y el logo `GEX` del menú con sus colores.

**Sin regresión en lo demás.** 231 texturas distintas en el vuelo y 239 con el
menú (cobertura 100 %), menú y llama presentes, `test_menu` 223 y `test_actor`
80 comprobaciones sin fallos.

### 25.6 Hipótesis descartadas

- **Multiplicador global arbitrario o ajuste «a ojo»:** el factor no se elige;
  sale de una tabla del ejecutable y de la medición del driver.
- **Niebla:** se aplica sobre el byte crudo antes de la tabla, igual que en el
  original; no se toca.
- **Intercambio R/B (§ 23.5):** el cambio afecta por igual a R y B según su
  byte; la relación entre canales no cambia.
- **Escala de texturas, UV, atlas (§ 24), orden, cámara, scissor y mezcla:** sin
  cambios; la comparación antes/después se explica solo por el color.

## 26. S-10: la visibilidad BSP de MAP7, confirmada y cableada sin predicados (2026-11-19)

### 26.1 Premisa de partida y hallazgo

La premisa decía que `scene_visible_all` dibuja todas las hojas del BSP y que
por eso el fondo muestra cielo y edificios donde el original tiene la habitación.
**Esa descripción no corresponde al estado real del código.** Revisando el
historial, los modos con cámara pasan `cam_ctx` a `gex_bsp_walk` desde S-3
(commit `86c7e3b`, «la trayectoria del menú llega al renderer D3D11»). El
recorrido aplica la prueba de esfera de los seis semiplanos original **además**
del predicado (`if (vis && cam != NULL)`), así que `scene_visible_all` —que
siempre devolvía 1— era un predicado redundante, no una anulación del culling.

El control lo demuestra sin ambigüedad. En la pose final, con la llamada
original (`visible = scene_visible_all`, `cam_ctx = &cam`):

```text
level: leaves=249   emitted: triangles=1722   (1742 con el menú)
```

Cambiando solo `cam_ctx = NULL` (misma vista sintética de encuadre y mismo
código) reaparecen todas las hojas:

```text
level: leaves=1483  emitted: triangles=1818   (1838 con el menú)
```

Es decir: **el culling por cámara ya funcionaba en todo el vuelo**. La
limitación registrada en § 22.5/§ 22.6 era una lectura equivocada del bloque de
estadísticas, agravada por un defecto real de informe que se corrige aquí (§
26.4).

### 26.2 Algoritmo original utilizado para decidir las hojas visibles

No se rehízo: es el de [`S2_BSP_TRAVERSAL.md`](reports/scene/S2_BSP_TRAVERSAL.md) § 4 y
[`S2_CAMERA_VISIBILITY.md`](reports/scene/S2_CAMERA_VISIBILITY.md) § 7, ya validado bit a bit
contra el ejecutable (18/18 fotogramas con la lista completa idéntica).

Datos que usa:

* **De la cámara:** posición `cam+0x00..0x04`, ángulos Euler `cam+0x30..0x34`,
  focal `cam+0x40`, ancho `cam+0x48`, corte lejano `cam+0x5C` (8500 capturado
  en MAP7), marco local `local[0..4]` (`0x402DC0`), matriz M (`transpose(O)`,
  `0x46DD40`→`0x46E643`), matrices A/B (`0x405C41`) y los vectores
  `a_cam`/`b_cam`.
* **Del nodo:** centro `+0x00/+0x02/+0x04`, radio `+0x06` (leído sin signo),
  normal `+0x0C..0x10`, distancia `+0x14` (dword reinterpretado con signo),
  tipo `+0x12` e hijos `+0x18/+0x1C`.

Recorrido: DFS con pila. Por nodo, esfera contra seis semiplanos —fila 0 de A con
el corte lejano y filas 1-2 de A y 0-1 de B con tolerancia `-r`; la fila 2 de B
no se compara—. Si el nodo pasa y es hoja (`(tipo & 1) == 0`), se anexa; si es
interno, los hijos se apilan en el orden dado por
`d = ((camPos·N) >> 12) − distance` (`sar` aritmético y wrap de 32 bits).
Con `cam_ctx = NULL` el recorrido conserva un orden fijo y **no culla**, que es
el modo diagnóstico.

### 26.3 Correcciones

1. **`scene_visible_all` eliminado.** Los dos llamadores de `gex_bsp_walk` en
   `port/src/scene/scene_level.c` usan `visible = NULL`. En los modos con
   cámara la visibilidad la decide solo `cam_ctx` (como en el original, que no
   tiene predicado aparte); en la vista diagnóstica el recorrido pasa también
   `cam_ctx = NULL` y recorre las 1483 hojas, comportamiento que ahora está
   declarado explícitamente como «sin cámara».
2. **Cadena de orientación reconstruida en la escena.**
   `scene_emit_with_camera` copia la cámara y llama a `gex_cam_update` antes del
   recorrido y de la emisión. El original ejecuta la cadena antes de `0x401C00`;
   así la escena no depende de que el llamador haya actualizado A/B, `a_cam` y
   `b_cam`. Es idempotente para las cámaras ya actualizadas.
3. **Documentación del contrato.** `port/include/gex/scene_level.h`: el
   comentario de la vista diagnóstica ya no dice que la visibilidad del juego
   esté pendiente, y `leaf_count` pasa a «hojas visibles del BSP».
4. **Informe de estadísticas de la aplicación.** `i4_main_win32.c` imprimía el
   bloque `geometry:` con las estadísticas del fotograma **inicial** (siempre
   `leaves=307`, `triangles=1123`), antes del bucle de `--camera-path-freeze`;
   cualquier captura congelada parecía tener el mismo conteo. Ahora el bloque
   se rotula `(initial frame)` y, tras congelar, se imprime
   `camera path: frozen pose stats: leaves=... triangles=... vertices=...
   indices=...`; la línea final también incluye `leaves=`. Este defecto de
   medida es la causa más probable de la creencia registrada en § 22.5/§ 22.6.

### 26.4 Comportamiento durante todo el vuelo

Recuento por pose con GPU hardware y `--camera-path-freeze N` (el primer paso
repite la clave 0 de la trayectoria; el estado tras N pasos es el fotograma
medido `N-1`):

| freeze | posición | hojas | triángulos |
|---|---|---|---|
| 1 | (2341, 4071, 3074) | 307 | 1123 |
| 36 | (6871, 6253, 1631) | 402 | 1676 |
| 69 | (5808, 2711, 544) | 455 | 1730 |
| 101 | (1609, 584, 567) | 122 | 414 |
| 133 | (-1994, -2345, 2273) | 353 | 1834 |
| 166 | (1757, -4880, 672) | 166 | 787 |
| 225 | (7460, -8501, 512) | 127 | 414 |
| 278 | (8430, -1239, 1187) | 119 | 437 |
| final (428) | (2243, 487, 196) | 249 | 1722 |

El conjunto visible cambia en cada pose (de 119 a 455 hojas) y nunca son las
1483 del nivel. El primer fotograma reproduce las **307 hojas medidas del
original, en el mismo orden** (`REF_FULL_0`, validadas dinámicamente en S-2), y
los 18 fotogramas de referencia quedan reproducidos a nivel de escena
(`test_map7_visibility_flight`).

### 26.5 Comparación con la vista de todas las hojas

Mismo binario, misma pose, única diferencia `cam_ctx`:

| pose | PSNR medio (todas las hojas vs. cámara) | hojas / triángulos extra |
|---|---|---|
| 36 | 24,45 dB | +1 081 hojas, +473 triángulos |
| 69 | 26,03 dB | +1 028 hojas, +155 triángulos |
| 101 | 80,67 dB | +1 361 hojas, +7 triángulos |
| 278 | 29,37 dB | +1 364 hojas, +13 triángulos |
| menú final | 37,86 dB | +1 234 hojas, +96 triángulos |

Las imágenes de diferencia (blend de diferencia amplificado) muestran que lo
que desaparece con la cámara es exactamente la roca y los edificios lejanos, no
las paredes ni el suelo de la habitación. En 101 la diferencia es casi nula
porque la mayor parte de las hojas fuera de cámara tampoco supera el gate de
emisión; el test de visibilidad y el gate trabajan en cascada.

Las capturas tras la limpieza son **byte-idénticas** a las de S-9 (PSNR
infinito en las ocho poses): la corrección no cambia la imagen, solo hace
explícito que la visibilidad la aporta la cámara.

### 26.6 Verificación

* `test_map7_visibility_flight` (nuevo en `port/tests/test_scene_level.c`):
  18 fotogramas medidos (conteos y primeras 16 hojas), conteo variable,
  subconjunto estricto de las 1483 hojas, pose final 249/1722, determinismo
  entre escenas y reconstrucción de la cadena con A/B/`a_cam`/`b_cam` vacíos.
* Suite completa de `port`: **0 fallos**. Sanitizers O0/O2/ASan/UBSan:
  **TODO OK**.
* Capturas reales 960×540 con GPU hardware en las ocho poses y el menú; menú,
  llama, logo y texturas sin regresión (231 en el vuelo, 239 con menú).

### 26.7 Lo que queda abierto

* **Comparación píxel a píxel con el framebuffer original en poses intermedias:**
  no hay captura de referencia; la validación dinámica disponible son los 18
  fotogramas de hojas y la lista completa del frame 0.
* **Rectángulo 2D de fondo `0x64FB40`:** las esquinas azules son el *clear* y
  el original pinta un degradado 2D; no es visibilidad BSP (§ 23.2).
* **Pantalla inferior del televisor** (cristal `311` tapa logo `368`),
  **intercambio R/B** (§ 23.5) y **`poly#116`** (tex 317, layer −25).
* **Duplicación del fotograma 0 en la trayectoria** (el primer paso repite la
  clave 0): es comportamiento de cámara medido y se conserva; no afecta a la
  lista de poses renderizadas ni a la visibilidad.

## 27. S-11: el fondo de MAP7, medido en el original (2026-11-20)

### 27.1 Síntoma y método

El port limpiaba el *backbuffer* con `{0.2f, 0.2f, 0.8f}` =
**(51, 51, 204)**, un azul de marca que no aparece en ninguna captura del
original. Todas las zonas donde el original tiene cielo o fondo (esquinas del
vuelo, marco completo del menú) salían azules. S-10 ya había demostrado que no
era geometría ausente: ni con 249 hojas ni con las 1483 aparece un polígono en
`(20,20)`; era el color de limpieza.

La referencia es una **grabación externa del ejecutable original** con
`gdigrab` a 640x480 y 38 s. La cronología se midió con la diferencia media
entre fotogramas consecutivos: vuelo aprox. **6,3-15,9 s** sin corte, parada
suave en **16,0 s** (MAD 33,1 -> 9,2) y menú estático **16,2-30 s** (MAD < 2).
Se extrajeron 60 fotogramas a 5 fps, 48 a 30 fps y una pasada de 10 fps sobre
la parada.

**Limitación del método:** el fps del original es variable, así que **no hay
sincronía exacta entre una pose del port y un fotograma del vídeo**. La
comparación se hace por hitos visuales (esquinas, cielo, marco del menú,
televisor, estatua) y con métricas globales sobre el fotograma de reposo.

### 27.2 Medición del fondo

| Zona | Fotogramas | Valor medido |
| --- | --- | --- |
| Vuelo: esquinas y bandas de cielo | 60 a 5 fps + 48 a 30 fps | **(8, 9, 40)** plano |
| Menú: `y = 40` | reposo 16,2-30 s | (15, 10, 51) |
| Menú: `y = 100` | reposo | (29, 10, 74) |
| Menú: `y = 220` | reposo | (46, 10, 118) |

El fondo del vuelo **no cambia** con la pose ni con la cámara: es un color
plano, no un degradado ni un *skybox*. El del menú sí es un degradado
morado/azul, pero pertenece a la interfaz (ver 27.3).

### 27.3 El fondo del menú es 2D y no está en la tabla del nivel

Se volcaron las **652 texturas** de `MAP7.VFX`. Las entradas **325..365** son
un atlas de fondo: gradiente morado/azul con estrellas, en tiles de 16x16 y
32x32. Sus medias reproducen el degradado medido:

| Tile | Media RGB | Fila del original |
| --- | --- | --- |
| 352 | aprox. (15, 10, 51) | `y` aprox. 40 |
| 353 | aprox. (18, 10, 57) | `y` aprox. 60 |
| 333 | aprox. (29, 10, 74) | `y` aprox. 100 |
| 354 | aprox. (32, 10, 82) | `y` aprox. 120 |
| 356 | aprox. (38, 10, 96) | `y` aprox. 160 |
| 357 | aprox. (41, 10, 105) | `y` aprox. 180 |
| 344 | aprox. (46, 10, 118) | `y` aprox. 220 |

Barrida la tabla completa del nivel (`s11_probe3`: **16 292 polígonos**,
9606 vértices) se comprueba que usa las texturas **320..324 y 366..370** y que
**ningún polígono referencia 325..365**. Es decir: el fondo 2D de la interfaz
**no se puede emitir con el BSP**, porque no es geometría del nivel. Además el
tile **325** es plano y vale **(8, 8, 41)**, coherente con el fondo del vuelo
(8, 9, 40).

Consecuencia de diseño: mientras no se reconstruya el compositor 2D de la
interfaz (el rectángulo `0x64FB40` de 23.2 es otra pieza del mismo problema),
el color plano medido es la aproximación documentada para el menú.

> **Corrección de S-13 (§ 29.4).** La tabla de esta sección daba a cada tile una
> fila del original. La medición completa de los 41 tiles muestra que **cada tile
> contiene un degradado vertical entero**, no una rebanada de pantalla, así que
> esa correspondencia fila-a-fila no se sostiene. S-13 tampoco encontró ninguna
> estructura que los coloque; la lectura vigente es que el cielo del menú es una
> textura estirada del grupo `331..333`/`342`. El fondo ya no es plano en el port:
> `--backdrop gradient` dibuja el degradado medido (§ 29.5).

### 27.4 Corrección

* `port/include/gex/scene_level.h`: `GEX_SCENE_BACKGROUND_R/G/B` (8/9/40) y
  `gex_scene_background_rgba(float out[4])`, con la justificación y la
  limitación del menú en el comentario.
* `port/src/scene/scene_level.c`: la función escribe `byte / 255.0f` sin
  redondeo intermedio, para que el *clear* de D3D11 (que multiplica por 255 al
  escribir el UNORM) devuelva exactamente 8, 9 y 40.
* `port/src/app/i4_main_win32.c`: `clear_color` se rellena con la función y la
  consola imprime `clear color: RGB(8, 9, 40)` con los bytes, no con flotantes.

No se tocan cámara, proyección, BSP, culling, atlas, UV, mezcla, orden,
niebla, scissor ni el intercambio R/B.

### 27.5 Verificación

* Nueva `test_background_color` en `port/tests/test_scene_level.c`
  (9 comprobaciones): ida y vuelta a byte 8/9/40, alfa 1, descarte explícito
  del azul anterior (51,51,204) y rango 0..1. `test_scene_level` pasa de
  14 848 a **14 857** comprobaciones, 0 fallos.
* Suite completa de `port`: **0 fallos**. Sanitizers O0/O2/ASan/UBSan:
  **44/44 TODO OK**.
* Capturas reales 960x540 con GPU hardware en `--camera-path-freeze
  1/36/69/101/133/166/225/278` y con `--menu`, recortadas al área lógica
  (720x540 en `x = 120`) y escaladas a 640x480 para comparar con el original.

Cobertura del color de fondo sobre el área lógica:

| Captura | Antes (51,51,204) | Después (8,9,40) |
| --- | --- | --- |
| Pose 225 | 109 615 px (28,19 %) | **239 215 px (46,14 %)** |
| Menú | 37 285 px (9,59 %) | **166 905 px (32,20 %)** |

Menú contra el fotograma real de reposo del original:

| Versión | MAE | MSE | PSNR |
| --- | --- | --- | --- |
| Antes (S-10) | 44,72 | 3869,5 | 12,25 dB |
| Después (S-11) | **39,79** | **3002,5** | **13,36 dB** |

El resto de la diferencia del menú es el fondo 2D (degradado y estrellas que el
BSP no puede emitir) y el encuadre (ver 27.6).

### 27.6 Limitación: el encuadre del menú

La cámara de reposo **sí** está medida: la fila
`# estable 69042 2243 487 196 -29 0 2842` del TSV de `analysis/` es la muestra
427, exactamente la que congela el port (`pos=(2243,487,196)`,
`euler=(-29,0,2842)`). Aun así el encuadre difiere del original: el televisor
aparece más pequeño y la estatua entra completa donde el original la recorta.

Se probó que **no es solo focal**: simulando un aumento de x1,405 sobre el
centro lógico (la escala que separa la ventana de 960 px del área lógica de
720 px) el televisor se acerca al tamaño del original, pero la composición
sigue desplazada y la estatua sigue cortada. La causa más probable es que el
original usa para el menú una cámara distinta de la del vuelo (o una matriz de
presentación 2D), y **el TSV solo sigue el objeto de cámara del vuelo**. Sin
una medición nueva de esa cámara no se toca ni la cámara ni la proyección.

### 27.7 Lo que queda abierto

* **Fondo 2D de la interfaz** (tiles 325..365 + rectángulo `0x64FB40`): requiere
  reconstruir el compositor 2D, no el BSP.
* **Encuadre del menú**: falta medir la cámara (o matriz) que usa el original
  al presentar el menú.
* **Pantalla inferior del televisor** (cristal `311` tapa logo `368`),
  **intercambio R/B** (ver 23.5), **`poly#116`** y el **patrón de bloques de la
  hierba**: pendientes heredados, sin cambios en S-11.

## 28. S-12: las «superficies blancas» de MAP7 eran texturas fuera del atlas (2026-11-21)

### 28.1 Síntoma y método

En el vuelo congelado aparecían grandes superficies **lisas y claras** (blanco,
lavanda, rosa) que daban la impresión de «volúmenes inflados» y de geometría sin
material. Se veían sobre todo en las poses 1, 36, 69, 101 y 166, y no en la 225
ni en la 278. El síntoma no dependía de la cámara ni de la posición: era el
mismo tipo de bloque plano en objetos distintos.

El primer paso fue **separar los datos del camino D3D11**. Se escribió un
rasterizador software (`s12_raster.c`, 512x384) que replica el *vertex shader*
y el *pixel shader* del port: UV afín con escala por lado mayor, tabla de color
`0x555158` (`min(2c,255)`), alfa solo para `ARGB_4444`, modos de mezcla por
comando y orden de pintor sin *depth buffer*. Software y captura de GPU
coinciden casi píxel a píxel. Conclusión: **el defecto no está en D3D11** sino en
los datos que se le entregan (textura, color o UV).

### 28.2 Causa raíz demostrada

`--textures-final` construía el atlas con las texturas del **fotograma final**.
En MAP7 ese fotograma usa **65 índices**, pero el port dibuja **todo el vuelo**
(231 índices distintos). En la muestra 133 la pose usa **97** índices:

| Medición (pose 133) | Valor |
| --- | --- |
| Índices distintos en la pose | 97 |
| Índices presentes en el atlas (`--textures-final`) | 33 |
| **Índices ausentes** | **64** |
| Triángulos afectados | **1 030 de 1 834 (56,2 %)** |

El *pixel shader* no falla cuando el índice no está en la tabla de búsqueda:
cae al **color por vértice sin textura** (`color = input.color`). Ese camino es
deliberado (cubre el panel sintético del menú, `tex=0`) y es exactamente el
bloque liso claro observado. **La geometría era correcta; el material no.**

El mismo defecto explica las diferencias grandes de las poses 1, 36, 69, 101 y
166 y la ausencia de diferencias en la 225 (que casualmente solo usa texturas
del fotograma final).

### 28.3 Corrección

`port/src/app/i4_main_win32.c`:

* El conjunto de texturas del **vuelo** se calcula **siempre** que hay
  `--camera-path` (recorrido de la trayectoria con
  `gex_scene_camera_path_texture_usage`).
* `--textures-final` deja de forzar el fotograma final: pasa a ser un **recurso**
  que solo se aplica si el conjunto del vuelo **no cabe** en
  `GEX_D3D11_TEXTURE_MAX_ENTRIES` (256). En ese caso se avisa por `stderr` de
  que los fotogramas intermedios quedarán sin textura.
* El menú reserva sus ocho texturas (600..607). MAP7: **231 + 8 = 239 <= 256**,
  así que el vuelo entero cabe siempre y la reserva nunca se activa.

No se tocan *shader*, atlas, UV, mezcla, orden de pintor, cámara, proyección,
BSP, niebla, culling ni la tabla de color.

### 28.4 Verificación

Comparación antes/después con **el mismo binario y la misma pose** (área lógica
512x384; MAD = diferencia media absoluta por canal 0..255):

| Pose | MAD antes | MAD después | Píxeles que cambian (>12) antes |
| --- | ---: | ---: | ---: |
| 1 | 18,25 | **0,00** | 23,68 % |
| 36 | 41,22 | **0,00** | 40,34 % |
| 69 | 45,29 | **0,00** | 43,00 % |
| 101 | 39,05 | **0,00** | 36,82 % |
| 133 | 6,73 | **0,00** | 8,42 % |
| 166 | 28,14 | **0,00** | 28,96 % |
| 225 | 0,23 | **0,00** | 0,38 % |
| 278 | 7,93 | **0,00** | 8,12 % |
| Menú | 0,00 | 0,00 | 0,01 % |

Atlas construido:

| Caso | Antes (fotograma final) | Después (vuelo) |
| --- | --- | --- |
| Pose 133 | 2 986 x 130, 65 texturas | **4 080 x 326, 231 texturas** |
| Menú | 4 026 x 130, 73 texturas | **4 066 x 326, 239 texturas** |

* Dos invariantes nuevos en `test_texture_usage`
  (`port/tests/test_camera_path_scene.c`): el vuelo cabe en el atlas y cabe con
  las ocho texturas del menú. `test_camera_path_scene` pasa de 2 877 a
  **2 879** comprobaciones, 0 fallos.
* Suite completa de `port`: **0 fallos**. Sanitizers O0/O2/ASan/UBSan:
  **44/44 TODO OK**.
* Capturas reales 960x540 con GPU hardware en `--camera-path-freeze
  1/36/69/101/133/166/225/278` y con `--menu`, antes y después.
* **Sin regresión en la ruta por defecto:** las capturas sin
  `--textures-final` de las poses 36, 166 y 278 son **byte-idénticas** a las de
  S-11 (SHA-256).

### 28.5 Hipótesis descartadas (con evidencia)

* **El cian de la papelera/barril no es un defecto.** Los 21 polígonos con
  vértice `0x0E8FFF` son una papelera de mimbre: sus texturas **86/87/88**
  (32x64, `ARGB_4444`) son **grises** y todo el color lo pone el vértice. Con el
  orden del `.DFX` (`AARRGGBB`), `0x0E8FFF` = **RGB(14,143,255)**, un azul de
  bolsa de basura; la tabla `0x555158` satura G a 255 y deja el cian. El objeto
  tiene además marrones (`0x51352F`, `0x281A17`) y negro (`0x000000`) en la
  base. La modulación `texel x color de vértice` es la fórmula del original ya
  validada (19.11 y 25) y no se cambia.
* **El borde negro dentado de la colina (pose 101)** aparece igual en el
  original (aprox. t = 8,5 s de la grabación). No es un artefacto del port.
* **El sangrado del atlas** no puede ser la causa: `atlas_layout` +
  `blit_with_border` replican un texel de borde alrededor de cada textura.
* **Faltan texturas en la pose del menú:** falso. Con 239 entradas la cobertura
  es del 100 % y el `tex=0` restante es el **panel sintético del menú**
  (`src = 0..11`, color `0xFF08080C`), intencional.
* **Intercambio R/B como causa del cian:** falso. `geometry.c` guarda
  `0xAARRGGBB` en memoria (bytes B,G,R,A), el VS lee `R8G8B8A8_UNORM` y el PS
  reordena a `(r,g,b)`; el resultado neto es correcto y no hay *swap* efectivo.
* **El fondo azul del menú como geometría ausente:** descartado en S-11. El
  original compone un fondo 2D de interfaz (tiles 325..365 del `.VFX`, que
  ningún polígono referencia) y el port lo aproxima con el *clear* `(8,9,40)`.
  Implementar ese compositor queda fuera de esta tanda.
* **Falta de *depth buffer*:** el renderer usa orden de pintor, igual que el
  original (1 123 de 1 123 triángulos en el mismo orden). No se cambia aquí.

### 28.6 Limitaciones y lo que queda abierto

* **REA no está instalado en este host** (`docs/REA_WINDOWS_ENABLEMENT.md`), así
  que no hay traza en vivo del ejecutable. La evidencia son el código estático
  del repo, las mediciones ya publicadas (`U1F_RESULTADOS.md`,
  `U1G_RESULTADOS.md`) y la grabación real del original (`gdigrab`, 640x480,
  38 s).
* **No hay sincronía exacta pose <-> fotograma** del vídeo original (fps
  variable y velocidad dependiente del *framerate*). La comparación con el
  original es por hitos visuales; las comparaciones antes/después del port sí
  son exactas porque usan la misma pose congelada.
* Sigue abierto: el **compositor 2D del menú** (degradado y estrellas) —
  resuelto parcialmente en S-13 (§ 29) —, el **encuadre del menú** (cámara
  distinta de la del vuelo, 27.6), la **pantalla inferior del televisor**
  (cristal `311` tapa logo `368`), **`poly#116`** y el **patrón de bloques de
  la hierba**.

## 29. S-13: el compositor 2D del ejecutable, reconstruido y cableado (2026-11-22)

### 29.1 Objetivo y método

S-11 dejó el fondo del menú como un color plano medido y S-12 cerró el atlas.
Lo que faltaba era **recuperar las rutinas 2D originales** y dar al port una
capa 2D reutilizable para cualquier nivel, sin tocar la geometría 3D que ya
funciona.

Método: análisis **estático** del PE32 x86 (`llvm-objdump` 22.1.8 sobre
`GEX3D.EXE`, volcado completo en `s13_dis.txt`, 391 745 líneas) más las
mediciones ya publicadas (`U1F_RESULTADOS.md`, `U1G_RESULTADOS.md`,
`U1H_RESULTADOS.md`). REA 6.7.0 sigue instalado pero sin motor nativo
(`rea doctor --json`: `healthy:false`, `missing_analysis_engine`,
`GHIDRA_INSTALL_DIR is not set`), así que no hay descompilador ni traza en
vivo; todo lo de esta sección es evidencia estática o numérica. *(Estado de
S-13; el carril nativo se habilitó en S-14: §30.)*

### 29.2 El original no tiene **una** rutina 2D: son cinco caminos

Reconstruidos en S-13 y reproducidos uno a uno por `port/src/scene/comp2d.c`:

| Ruta | Evidencia en el ejecutable | Comando | Reproduce |
| --- | --- | --- | --- |
| Rectángulo sólido | `0x00469268` (handler) + constante `0x64FB40` | `0xF0` (0x14 B) | `gex_comp2d_rect` |
| Rectángulo sólido (interfaz) | `0x00432DD1` | — | `gex_comp2d_rect` |
| Cuadrilátero texturado | opcodes `0x2C` (0x2C B) y `0x24` (0x24 B); textura en `word[+0x1A] & 0x3FFF`; UV bytes 0..255 (S-5) | `0x2C`/`0x24` | `gex_comp2d_quad` |
| Glifo | `0x00432BBD` sobre `FONT.3DF` | — | `gex_comp2d_glyph` |
| Línea / primitiva 2D | `0x004FF06F`, opcode `0x40`, prefijo `0xE1` | `0x40` | `gex_comp2d_line` |

Detalles medidos que el módulo fija:

* `0xF0` (constante `0x64FB40`): normaliza esquinas, **descarta** si
  `|dx| > 0x800` o `|dy| > 0x800`, y emite **dos** `grDrawTriangle` sin
  textura. Color en `+0x08..+0x0A`, `x/y = 0`, `w/h = 0x200/0x180`; se
  reencadena como último comando del frame desde `0x462240..0x4622AB`.
* `0x00432DD1`: `x = xy & 0xFF`, `y = (xy >> 8) + 3`, `w = (wh & 0xFF) << 4`,
  `h = (wh >> 8) * 12`, con `grAlphaBlendFunction(0, 0, 0, 6)`,
  `grConstantColorValue4(0x43000000 × 3, 0)`, `grAlphaCombine(1, 0, 1, 2, 0)`
  y `guColorCombineFunction(3)`.
* Dispatcher: `idx = (opcode & ~3) - 0x20`, mapa en `0x00469765`, doce
  punteros en `0x00469735`. Activos: `0x20`, `0x24`, `0x28`, `0x2C`, `0x30`,
  `0x34`, `0x40`, `0x48`, `0x4C`, `0xB4`, `0xF0`.
* Lista de visualización 2D en `0x0065BFC0` (registros de 6 B: `word x`,
  `word y`, `byte estilo`, `byte glifo/extra`); contador `0x0065CBE0`
  (máx. 511), emisor `0x00432852`; estilo `0x20` omite, `0x40` consume dos
  ranuras, `&0x80` es glifo.

### 29.3 El rectángulo `0xF0` explica el fondo **del vuelo**, no el del menú

La constante `0x64FB40` pinta un **clear sólido** de 512×384 con el RGB de
`+0x08..+0x0A` (en el vuelo, `(8, 9, 40)`), reencadenado como último comando
del frame. Eso coincide con el fondo plano medido durante el vuelo y
**desautoriza** leerlo como el degradado del menú: el degradado es una capa
distinta.

### 29.4 Los tiles 325..365: contenido real y hipótesis descartadas

Se volcaron las **41** texturas (`s13_sky/*.ppm`) y se midieron fila superior,
fila inferior y media. Tres hechos nuevos:

1. **Todas son opacas** (`fmt = 1`, alfa media 255, píxeles `clear = 0 %`):
   no son overlays de estrellas ni máscaras.
2. **Cada tile contiene un degradado vertical completo** (arriba oscuro →
   abajo brillante), no una rebanada plana del degradado de pantalla. Es decir,
   la lectura de «mosaico 1:1 de la pantalla» que se usó en § 27.3 **no es
   correcta**.
3. La secuencia tiene estructura: `325` y `365` son planos e idénticos
   (media (8.3, 8.1, 41.0) y (8.3, 8.1, 40.6)) y coinciden con el fondo del
   vuelo; `358..361` (32×32) brillan progresivamente hacia abajo y `361`
   contiene el disco solar (fila inferior (196, 137, 101), sd 50,5);
   `327`/`362`/`363` son verdes (suelo).

Hipótesis descartadas **con evidencia**:

* **Tabla literal en `.data`/`.rdata`**: los 32 «aciertos» de `.data` son las
  palabras altas de VAs `0x5501xx` en una tabla de 12 B, y en `.rdata` hay
  rampas lineales en `0x179Fxx`. Ningún inmediato `$0x145`, `$0x16d` ni
  `$0x16e` existe en el desensamblado: la base del rango se calcula en
  *runtime* o llega por estructura.
* **`GEX.DFX`**: sus coincidencias con 325..365 están repartidas en todos los
  slots pares `mod 12` (índices de vértice). Falso positivo.
* **Lista de polígonos de `MAP7`**: 16 292 polígonos; ninguno referencia
  325..365 (los vecinos 316..324 y 366..372 sí son texturas de nivel).
* **Emparejamiento vertical** (borde inferior de `i` contra borde superior de
  `j`): los mejores casos (`334→358:276`, `344→358:347`, `343→358:359`,
  `356→361:340`, `357→360:386`, `358→361:481`, `355→361:501`, `325→339:187`)
  no encadenan en una rejilla coherente, y el mosaico por índice descendente da
  7 → 39 → 20 → 12 → 22 → 77 → 119 → 5 (no monótono).

Hipótesis de trabajo resultante: **el cielo del menú es una textura
estirada**, no una rejilla. La rampa medida (15,10,51) → (46,10,118) casa con
los tiles del grupo `331..333` / `342` (p. ej. `333`: fila superior
(21, 10, 55), inferior (38, 9, 116)), y la variación horizontal lenta medida
es la propia del tile. Falta la rutina emisora para decidir **cuál** y con qué
UV: eso es lo que queda abierto.

Por qué no se ha podido cerrar: el fondo no está en el `.DFX` (no es geometría
ni hay tabla que lo referencie) y el emitter se busca por consumidores de los
buffers `0x650060`/`0x650080` en el rango `0x462240..0x4627C1`, que requiere
descompilación; con el estado actual de REA no es posible.

### 29.5 Lo que sí se ha recuperado y cableado

* `port/include/gex/comp2d.h` + `port/src/scene/comp2d.c`: compositor 2D
  portable, sin D3D11/Win32/Glide. Cinco primitivas más dos conveniencias:
  - `gex_comp2d_rect` (`0xF0`), `gex_comp2d_quad` (`0x2C`/`0x24`),
    `gex_comp2d_glyph` (`0x00432BBD`, con el `+3` del original),
    `gex_comp2d_line` (`0x40`, como cuadrilátero fino: el pipeline es una sola
    lista de triángulos),
    `gex_comp2d_tiles` (lista `(x, y, textura, w, h)`, la forma que tendrá el
    fondo cuando se recupere su tabla),
    `gex_comp2d_vertical_gradient` (bandas entre paradas medidas).
  - Todo se emite en **píxeles lógicos** (0..511, 0..383) y `z = 0`;
    `GEX_COMP2D_NO_TEXTURE = 0x3FFF` es el centinela de «sin textura».
* `gex_emit_output_copy` y `gex_emit_output_prepend` (`gex/emit.h`): copia
  profunda y prepend sin reordenar, con `seq` renumerado y `fog_pass_count`
  recontado. El prepend es lo que permite poner el fondo **detrás** de la
  geometría (el pipeline no tiene depth buffer: manda el orden del array).
* `gex_scene_level_set_backdrop` (`gex/scene_level.h`): guarda una copia del
  fondo y lo prepende en cada re-emisión (la escena vacía `emit` en cada paso
  de la trayectoria). Si ya hay emisión, lo aplica al momento y reconstruye la
  geometría, igual que `set_alpha_textures`.
  - La capa se prepende **una sola vez**: la escena marca `backdrop_in_emit`
    y lo limpia cada vez que reconstruye `emit` desde el nivel. Así `add_menu`
    y `set_alpha_textures`, que trabajan sobre la emisión del fotograma, no
    duplican el fondo (medido: el menú pasaba de 1 998 a 1 870 triángulos, los
    128 de las 64 bandas duplicadas).
  - `gex_scene_level_add_menu` ordena **solo el tramo del nivel**
    (`tris + backdrop.count`). El fondo tiene `z = 0`, es decir la clave de
    bucket mínima, y si entrara en el `gex_emit_sort` quedaría el último, delante
    de la escena. Con la exclusión sigue en las primeras posiciones.
  - Al sustituir o retirar el fondo se quitan primero del frente de `emit` los
    `backdrop.count` triángulos viejos (`scene_strip_backdrop`), porque la capa
    es lo único que se prepende.
* `gexloop.exe --backdrop gradient`: dibuja el fondo medido del menú detrás del
  nivel. La tabla de paradas es la medición de S-11 convertida a filas lógicas
  (`y = 32/80/176` → (15,10,51) / (29,10,74) / (46,10,118)); fuera de ese
  tramo se mantiene el extremo más cercano. Como la conversión de color de la
  geometría duplica el byte (`color_byte_to_vertex`, S-11), el comando lleva
  la **mitad** del valor medido.

### 29.6 Verificación

* `port/tests/test_comp2d.c`: **148** comprobaciones (rectángulo, quad, tiles,
  glifo, línea, degradado, copia/prepend), 0 fallos.
* `port/tests/test_scene_level.c`: nuevo `test_backdrop` (copia independiente,
  prepend en las primeras posiciones, **no duplicación al añadir el menú**,
  sustitución, retirada, geometría regenerada). 14 899 comprobaciones, 0 fallos.
* `port/build.ps1 test`: verde; `port/run_sanitizers.ps1` (O0/O2/ASan/UBSan):
  **TODO OK**.
* **GPU real**: captura `s13_menu_bg.ppm` (960×540, `--menu --backdrop
  gradient`, vuelo completo hasta el menú). Muestreando la capa de fondo en
  `x = 400`:

  | Fila lógica | Medido en el original | Render del port |
  | --- | --- | --- |
  | 32 | (15, 10, 51) | (14, 10, 50) |
  | 80 | (29, 10, 74) | (28, 10, 74) |

  Desviación de ±1 por la división entera de `byte/2`. No hay regresión: con
  `--backdrop off` (por defecto) la emisión del nivel es idéntica.

### 29.7 Limitaciones y lo que queda abierto

* **El fondo del menú sigue siendo una aproximación documentada.** El original
  usa los tiles 325..365 texturizados (con estrellas y sol); el port dibuja un
  degradado de bandas sólidas a partir de tres paradas medidas. Falta
  recuperar la rutina emisora y su tabla de colocación.
* **La guirnalda de luces del menú no se reproduce.** Es visible en la grabación
  original (cadena de puntos rojos/verdes/amarillos sobre el televisor) y no
  aparece en el port. Su tabla de sprites está pendiente de localizar.
* **Las bandas del degradado no replican el banding RGB555** del framebuffer
  original: el port es de 8 bits y el banding medido (saltos de 2-3 niveles
  cada 7-16 filas) es un artefacto de 16 bits. Es una diferencia conscionte y
  menor.
* **El encuadre del menú sigue sin ser el original** (27.6): la comparación es
  por hitos visuales, no píxel a píxel.
* **REA sigue sin motor nativo**; el siguiente paso natural es instalar
  Ghidra + JDK 21 (`docs/REA_WINDOWS_ENABLEMENT.md`) para descompilar el
  emitter del fondo en lugar de seguir buscándolo por evidencia numérica.
  *(Resuelto en S-14: §30.)*

---

## 30. S-14: el fondo del menú de MAP7 es un anillo de 16 paneles de cielo (2026-11-24)

Informe completo:
[`reports/scene/S14_MAP7_MENU_BACKGROUND.md`](reports/scene/S14_MAP7_MENU_BACKGROUND.md).

### 30.1 Qué se ha cerrado

S-13 cerró con una hipótesis («el cielo del menú es una textura estirada del
grupo `331..333`/`342`») y una limitación («falta el emitter y su tabla»).
S-14 **localiza el emisor y la tabla** con el carril nativo ya habilitado:
WSL2 Ubuntu + JDK 21 + Ghidra 12.1.4 + REA 6.7.0 (`healthy:true`, PE32 x86
admitido). Detalle en [`REA_WINDOWS_ENABLEMENT.md`](REA_WINDOWS_ENABLEMENT.md)
§8.

### 30.2 El dato

La cabecera de nivel contiene pares `(cuenta, puntero)`:

| Offset | Valor | Lista |
|---|---|---|
| `+0x10`/`+0x14` | `3` / `0x694` | auxiliar |
| `+0x18`/`+0x1C` | `2` / `0x70C` | auxiliar |
| **`+0x20`/`+0x24`** | **`16` / `0x45CC`** | **paneles de cielo (BG)** |
| `+0x78`/`+0x7C` | `151` / `0x7CCC` | objetos del nivel |

El banco son **16 registros de 24 B**:

```
+0x00 u16 flags (bit 0 = oculto)   +0x02 u16 = 48 polígonos
+0x04 u32 vértices (8 B)           +0x08 u32 polígonos (12 B)
+0x0C s16 x   +0x0E s16 y   +0x10 s16 z   +0x12 u16 radio
+0x14 u16 = 35 vértices            +0x16 u16 relleno
```

Cada panel: **5×7 = 35 vértices** (`v = fila*5 + col`), **24 quads = 48
triángulos**. Los 16 paneles forman un cilindro de radio ≈ 8 765 alrededor de
`(−4364, −3239)`, con separación ~18–22°. **No hay animación**: se dibujan
todos en cada frame.

### 30.3 El emisor

```
FUN_0043DD7A  (frame)   -> registra y llama a +0x4CA4 = FUN_0040172B
FUN_0040172B  (pase BG) -> 16 registros, bit 0 = oculto, matriz + culling
FUN_004013A0  (panel)   -> 48 triángulos -> comandos 0x24 (36 B)
FUN_004659DA  (raster)  -> grTexSource (0x467563) + grDrawTriangle (0x46781B/0x46782F)
```

`FUN_004013A0` copia al comando el `uv_ptr` del polígono (`+0x08`); el
rasterizador toma la textura de `cmd + 0x1A` (mitad alta del segundo dword UV)
y las UV como bytes. El registro UV (12 B) es `{u8 u0,v0, u16 aux, u8 u1,v1,
u16 textura, u8 u2,v2, u16 aux}` con textura en `+0x06` (325..365).

### 30.4 Corrección de §29

- **Los tiles 325..365 sí son una rejilla.** No una textura estirada: son
  ventanas de **4×6 celdas** por panel sobre un panorama de 41 rodajas; las 41
  se usan.
- **El sol** está en el bloque `350..363` de los paneles 8 y 4 (miran a `+X`).
- **El cielo no es BSP**: es la lista BG del nivel, con su propio pase y su
  propio flag de visibilidad (`hideBG`/`unhideBG`, bit 0 del registro).

### 30.5 Qué NO cambia

- **No se toca el port** en S-14: es investigación estática. `gex_comp2d`,
  `gex_scene_level`, shaders, atlas, cámara y BSP quedan igual.
- **No se tocan assets ni el ejecutable**; todo sobre copia verificada por
  SHA-256.
- **Los porcentajes del panel no suben** por instalar herramientas ni por
  investigar: S-14 no implementa un entregable de producto.

### 30.6 Siguiente paso

1. Resolver el orden de celdas de los 7 paneles con topología de vértices
   distinta.
2. Implementar en `gex_comp2d` los 24 quads por panel con las texturas reales y
   validar contra la captura del menú en la pose de reposo medida.
3. Aclarar el origen de las estrellas (`starz___` existe pero no está en la
   tabla de objetos `0x7CCC`).

## 31. S-15: el cielo de MAP7, integrado y validado en DX11 (2026-11-28)

Informe completo:
[`reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md`](reports/scene/S15_MAP7_SKY_IMPLEMENTATION.md).

### 31.1 Qué cierra

S-14 dejó el cielo localizado y documentado, pero el port seguía dibujando un
degradado aproximado. S-15 lo integra en `gex_scene_level` y lo dibuja con la
ruta DX11 real. No se re-investiga el formato: se parte del contrato de S-14 y se
resuelven los dos datos necesarios para emitir (identidad de la matriz y escala
de la traslación).

### 31.2 La matriz de emisión

`FUN_0040172B` llama a `FUN_004013A0(*(param_2 + 0x70), ...)`. En el decompilado
`param_2` es la cámara y `*(param_2 + 0x70)` es el byte `0xE0`: **la misma matriz
de emisión que usa el nivel** (`cam+0xE0`). `FUN_004013A0` lee sus 9 `int16` y las
traslaciones `+0x14/+0x18/+0x1C` con `>>4`; ese desplazamiento opera sobre la
traslación Q16 almacenada y equivale a los `emit_t` del port, que ya son el valor
final. Por eso el cielo usa la matriz del fotograma tal cual.

### 31.3 Vértices absolutos

Los vértices del banco son **coordenadas del nivel** (x de −21 903 a 21 344, y de
−21 515 a 21 612, z de −4 516 a 7 326). La posición del panel (±16 000) y el radio
(8 747..8 871) son datos de **culling**, no un desplazamiento: sumarlos duplicaba
la distancia y dejaba el cielo detrás del plano cercano.

### 31.4 Módulo y capas

| Fichero | Contenido |
|---|---|
| `port/include/gex/sky.h` | formato del banco, límites, API y descarte de pantalla |
| `port/src/scene/sky.c` | carga/validación, emisión por triángulo, texturas |

```c
gex_sky_status gex_sky_load(const uint8_t *image, size_t image_size, gex_sky *out);
gex_sky_status gex_sky_emit(const gex_sky *sky, const gex_emit_matrix *mat,
                            gex_emit_output *out);
size_t         gex_sky_textures(const gex_sky *sky, uint16_t *indices, size_t cap);
```

`gex_scene_level` construye la lista de comandos por **capas**:

```
[backdrop diagnóstico] [cielo] [nivel ordenado] [rótulos]
```

`scene_layer_prefix` / `scene_strip_layers` / `scene_apply_layers` reconstruyen
el prefijo en cada re-emisión; `gex_scene_level_set_sky` activa o desactiva el
cielo; `add_menu` ordena solo el tramo del nivel (con `z = 0` el cielo quedaría
delante). Contadores nuevos: `sky_triangles`, `sky_skipped`, `sky_panels`,
`sky_textures`; `triangles` sigue midiendo solo el nivel. Invariante verificada:
`triangles + sky_triangles == emit.count` sin backdrop.

### 31.5 Emisión

- Un comando por triángulo, en orden del banco (panel 0→15, polígono 0→47).
- `gex_emit_project` con la matriz del fotograma; se descarta el triángulo si
  algún vértice lleva `GEX_EMIT_F_DEPTH_CLIPPED`, como el original.
- Descarte de pantalla equivalente a la prueba empaquetada: solo si los tres
  vértices quedan fuera por el mismo lado (`x < 0`, `y < 0`, `x > 0x200`,
  `y > 0x180`). Los que cruzan el borde los recorta el rasterizador.
- `opcode 0x24`, `GEX_BLEND_OPAQUE`, color `0x25808080`, UV de 8 bits y textura
  de 14 bits del registro UV.

### 31.6 Datos y resultados

| Medida | Valor |
|---|---|
| Paneles / triángulos | 16 / **768** |
| Vértices por panel | 35 |
| Texturas distintas | **41** (`325..365`, todas) |
| Sol (`350..363`) | paneles **4** y **8** (miran a `+X`) |
| Cielo en el fotograma 0 / máximo / pose final | 20 / **184** / 80 triángulos |
| Sol emitido en el vuelo / pose final | 2–4 (máx. 16) / 14 |

Atlas: 512 entradas (16 392 B de constant buffer) para 231 del vuelo + 41 del
cielo + 8 del menú = 280.

`--no-sky` retira la capa; `--backdrop gradient` queda como diagnóstico **detrás**
del cielo. Las capturas reales muestran el cielo morado del atardecer con
estrellas y sin huecos; con el degradado detrás la imagen no cambia, lo que
demuestra que el cielo cubre el fondo.

### 31.7 Pruebas

`test_sky` (nuevo, **530 comprobaciones**): banco sintético, panel oculto,
descartes por profundidad y pantalla, errores de formato/rango, banco real de
MAP7 (16 paneles, 768 polígonos, 41 texturas), emisión con la matriz de
referencia del fotograma 0 (20 triángulos), cámara sintética al sol (168) y
AZTEC16 sin lista BG. `test_scene_level` y `test_camera_path_scene` se adaptan al
prefijo; la pose final pasa de 65 a **89** texturas distintas.

### 31.8 Límites

- Orden de celdas de los 7 paneles especiales (3, 10, 11, 12, 13, 14, 15):
  abierto; se dibujan sus triángulos exactos, sin inventar quads.
- Estrellas: se ven en las capturas y salen de los propios tiles; no se ha
  aislado una malla aparte.
- Guirnalda de luces: no implementada.
- `u16` auxiliares del registro UV y chromakey del original: sin confirmar; el
  port no los emula.
- Culling por panel del original: no emulado (optimización, no cambia lo visible).


## 32. S-16: chromakey, topología 7×5 y límites visuales de MAP7 (2026-11-30)

Informe completo:
[`reports/scene/S16_MAP7_VISUAL_FIDELITY.md`](reports/scene/S16_MAP7_VISUAL_FIDELITY.md).

### 32.1 Qué cierra

S-15 dejó cinco preguntas abiertas: estrellas, guirnalda, orden de los 7 paneles
especiales, chromakey y encuadre. S-16 las cierra por evidencia, sin re-investigar
el banco ni la emisión y sin aproximar geometría.

### 32.2 Chromakey

El arranque del menú fija `grChromakeyMode(1)` + `grChromakeyValue(0)` y el
emisor por polígono lo apaga solo para ARGB_4444 (trae alfa) y para el formato 0;
YIQ_422 y ARGB_1555 lo mantienen activo. La clave se reduce a la palabra de 16
bits `0x0000` y se compara el texel expandido **con alfa**: solo cae el texel
totalmente transparente (alfa 0 y RGB 0), no cualquier negro.

| Fichero | Cambio |
|---|---|
| `port/include/gex/vfx.h` · `port/src/asset/vfx.c` | `gex_vfx_format_uses_chromakey`: 1 para YIQ_422/ARGB_1555, 0 para ARGB_4444 y desconocidos |
| `port/src/asset/vfx_texture.c` | El banco deja el recorte en el alfa: ARGB_1555 palabra 0 → 0, resto → 255; YIQ_422 → 255; ARGB_4444 conserva su alfa |
| `port/src/render/d3d11_texture.c` | El atlas usa el alfa muestreado también para esos formatos |

En MAP7 los rótulos `600..607` llevan el bit de alfa a 1 en sus 4 096 texeles y
no se recortan; solo cinco sprites (`5`, `403`, `417..419`) tienen fondo de
palabra 0. La captura final difiere en **3 píxeles de 518 400** (borde de una
hoja del decorado, el recorte que hace el original) y el resto es idéntico. El
fondo negro de los rótulos es original: no era un artefacto del port.

### 32.3 Topología 7×5

35 vértices y 48 triángulos = 24 celdas por panel. Orden: fila-mayor en los
paneles 0, 1, 2 y 4–9; columna 0 **primero** en 10–15 y **al final** en el
panel 3. `test_map7_grid_topology` lo valida sobre los 16 paneles reales; la
emisión de S-15 ya era correcta.

### 32.4 Estrellas y guirnalda

`starz___` existe en el banco pero no está colocado entre los 151 objetos: las
estrellas van pintadas en los tiles del cielo (`325..365`). La guirnalda de
luces no existe como geometría en MAP7 (ninguna de las 19 clases es de luces) y
las capturas no la muestran: **no reproducible**, no se implementa.

### 32.5 Verificación

`build.ps1 test` completo en verde (exit 0); `test_sky` 564 comprobaciones y
`test_vfx` 3 636. Capturas en GPU real con `gexloop.exe --level MAP7.DFX
--camera-path --menu --frames 900 --screenshot ... --screenshot-frame 880`.

### 32.6 Límites

- Guirnalda de luces: no existe en los datos; requiere evidencia nueva.
- Presentación del televisor: contenido de pantalla pendiente.
- `u16` auxiliares del registro UV y campos de objeto sin identificar: no
  bloquean la fidelidad actual.
- MAP7 se queda en 10/15 (67 %); la barra principal, en 10 % (1/10).


## 33. S-17: comportamiento dinámico de MAP7 (2026-12-01)

Informe completo:
[`reports/scene/S17_MAP7_DYNAMIC_ACTORS.md`](reports/scene/S17_MAP7_DYNAMIC_ACTORS.md).

### 33.1 Método

Grabación del original a 640×480 y 30 fps durante 8.03 s (241 fotogramas).
Cada región se compara con MAD y con imágenes exactas; una animación solo se
declara si el recorte aísla al actor. La estructura se contrasta con
`MAP7.DFX`/`MAP7.VFX`.

### 33.2 Llamas

Cinco imágenes en 90 fotogramas y ciclo estricto `0→1→2→3→4→0` (las
repeticiones son fotogramas duplicados por la captura): un paso por fotograma
dibujado, sin interpolación. `tork____` tiene 23 v / 38 p / 3 subpartes: soporte
con texturas 562/563/564 opacas y dos quad billboard aditivos (`mode = 1`) con
565 y 570, separados exactamente 5. `MAP7.VFX` 565..574 son diez registros
ARGB_1555 de 8×16 idénticos: dos ventanas de 5. La textura 370 es una sola
imagen de 32×32 y no anima.

### 33.3 Cielo y UFO

El cielo es estático (MAD consecutiva máx 0.665, mediana 0.000, 3 imágenes
exactas y 0 píxeles brillantes). No hay objetos voladores: el supuesto UFO no
existe en el menú.

### 33.4 Gex

La figura central de espaldas es estática (MAD máx 1.03 en 241 fotogramas). El
anfitrión de esmoquin del borde derecho anima de forma continua (142 imágenes
en 241, MAD hasta 52.5). Las clases de personaje tienen 1 subparte, así que no
hay articulación de subpartes; el mecanismo exacto queda sin probar. Queda
corregida la atribución del recorte `x=568..640`: era el anfitrión, no la
figura central.

### 33.5 Inventario y registro de objeto

151 registros de 48 B, 115 con clase (16 clases) y 36 vacíos. El registro solo
tiene clase (`+0x00`) y dos offsets a la tabla de stride 12 (`+0x04`,
`+0x20`); no contiene base ni posición.

### 33.6 Implementación y verificación

| Fichero | Cambio |
|---|---|
| `port/include/gex/flame.h` · `port/src/asset/flame.c` | ventanas de flipbook portables (`565..569`, `570..574`) |
| `port/include/gex/actor.h` · `port/src/asset/actor.c` | `gex_actor_uv.mode` (bits 14–15) |
| `port/tests/test_flame.c` · `port/build.ps1` | 144 comprobaciones dentro de la suite |

`build.ps1 test` completo en verde. La captura DX11 final es byte a byte
idéntica a la de S-16 (1 555 200 bytes, 0 diferencias).

### 33.7 Límites

- Colocación de actores (base Q12 + posición): no está en el `.DFX`; el
  trazador aún no la ha devuelto. Es el bloqueo para dibujar antorchas y
  anfitrión en DX11.
- Identidad de clase del anfitrión y mecanismo de su animación: abiertos.
- Parpadeo del rótulo START (texturas 600/604, ~0.32 s): medido, no
  implementado para no alterar el fotograma validado.
- MAP7 se queda en 10/15 (67 %); la barra principal, en 10 % (1/10).

## 34. S-18: actores dinámicos de MAP7 en DX11 (2026-12-05)

Informe completo:
[`reports/scene/S18_MAP7_ACTORS.md`](reports/scene/S18_MAP7_ACTORS.md).

> **Corrección de S-17.** Las secciones 33.3–33.5 describen el estado de
> 2026-12-01. S-18 demuestra que el OVNI **sí** existe (`dork____`), que el
> anfitrión es `tuxgex2_` con **40 subpartes** y que el registro de objeto de
> 48 B **sí** contiene posición (`+0x10`, 3×int16) y orientación (`+0x0C`,
> int16). Lo anterior se conserva como registro histórico.

### 34.1 Tabla de objetos y colocación

151 registros de 48 B en `0x7CCC + i·48`: clase en `+0x00`, offset auxiliar en
`+0x04`, yaw `int16` en `+0x0C` (4096 = 360°) y posición `3×int16` en `+0x10`.
Registros medidos: `tork____` `0x8F2C` `(4098,585,384)` yaw `-11`, `0x8F5C`
`(4098,-284,384)` yaw `-2042`; `slim____` `0x979C` `(4276,-1094,97)`, `0x97CC`
`(5766,3325,-290)`, `0x97FC` `(6272,2599,-290)`, `0x982C` `(3640,1270,97)`;
`dork____` `0x988C` `(8692,-11413,-398)` yaw `-2048`; `tvmenu__` registro 57
`(2900,-84,-528)` y rótulos 61–64 `(2758,412,115/143/170/198)`.

### 34.2 Anfitrión `tuxgex2_`

Clase `0xCD068`, modelo `0xCD0CC`: 334 vértices, 615 polígonos, 40 subpartes,
radio 298; texturas `319` (92 pol.), `441/444/446` (4 cada una), `463` (3),
`465` (2) y 506 polígonos con color plano del payload. La escultura central
`gex_____` de `(2850,175,22)` es estática; el anfitrión se dibuja por la ruta
del jugador y no está en la tabla de objetos.

La pose idle es un volcado de **40 registros de 32 B**: 9 `int16` Q12 por
columnas (base 3×3) + 3 `int32` de posición de mundo. Se aplica a los vértices
locales de `tuxgex2_` (mismo esqueleto). El ancla se reconstruye
retroproyectando `(480,364)` de la referencia sobre `z=0` con la cámara del
fotograma 428 (`pos=(2243,487,196)`, `euler=(-29,0,2842)`): **(2641,99,0)**,
profundidad 515. Es una reconstrucción declarada, no una lectura de runtime.

### 34.3 OVNI `dork____`

Clase `0xD0834`, modelo `0xD0884`: 96 vértices, 186 polígonos, 1 subparte,
radio 715, caja local `[-559,-611,-280]..[560,612,417]`. Traza de **280
muestras** (32 848–59 980 ms, 25 Hz): primer pase de 121 muestras (290
fotogramas), hueco de dibujo de 37 649→52 215 ms (**14,57 s**, 874 fotogramas)
y segundo pase de 159 muestras (381 fotogramas). Relación 12/5 (60/25 Hz):

```
muestra = (frame - 414) * 5 / 12
```

El OVNI se dibuja en 414–703, desaparece en 704–1577 y vuelve en 1578–1958;
periodo 1 545 fotogramas. La primera muestra cae al final del vuelo (el trazado
de actores empieza en 25 939 ms = fotograma 0).

### 34.4 Farolas y antorchas

Cuatro `slim____` (farolas; corrección a S-17) y dos `tork____` (23 v / 38 p /
3 subpartes) con las ventanas de flipbook `565..569` y `570..574`, un fotograma
por actualización desde el 414.

### 34.5 Implementación y verificación

| Fichero | Cambio |
|---|---|
| `port/include/gex/actor_scene.h` · `port/src/scene/actor_scene.c` | capa de actores: mallas, pose, órbita, flipbook y color del payload |
| `port/src/scene/actor_pose_gex.h` | 40 registros de pose medidos |
| `port/src/scene/actor_orbit_dork.h` | 280 muestras de órbita medidas |
| `port/src/scene/scene_level.c` · `port/include/gex/scene_level.h` | emisión tras el nivel y el menú, sufijo idempotente, reloj y tick |
| `port/src/app/i4_main_win32.c` | activación, 43 texturas prioritarias y `--actor-frame N` |
| `port/tests/test_actor_scene.c` · `port/build.ps1` | 741 comprobaciones |

Recuentos: 1 822 triángulos de nivel+menú + **1 257** de actor en el 428 (615
anfitrión + 380 farolas + 76 antorchas + 186 OVNI). En el 704 el OVNI no se
emite y quedan 1 071. Suite completa en verde; capturas DX11 en 414, 428, 600,
704 y 1 620.

### 34.6 Límites

- Sin *depth buffer*: los actores tapan el nivel y el OVNI no puede ocultarse
  tras el televisor.
- Solo hay una pose idle medida; el ciclo completo (142 imágenes distintas en
  S-17) no está reconstruido.
- El ancla del anfitrión es una reconstrucción; el encuadre exacto del menú
  sigue abierto.
- El tono del anfitrión en DX11 sale algo más oscuro que el render offline con
  las mismas texturas; se atribuye al muestreo de textura y al atlas y no se
  ha corregido para no alterar el resto de la escena.
- MAP7 sigue en 10/15 (67 %); la barra principal, en 10 % (1/10).
