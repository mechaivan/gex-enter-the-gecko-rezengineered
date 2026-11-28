/*
 * gex/sky.h - cielo original de un nivel (.DFX): banco BG de paneles
 * (S-14/S-15, portable).
 *
 * El "fondo 2D" del menu de MAP7 no es 2D: es una **lista BG** de 16 paneles
 * texturados, independiente del BSP, referenciada por la cabecera de nivel:
 *
 *   image + 0x20  u32  numero de paneles (MAP7: 16)
 *   image + 0x24  u32  offset del banco dentro de la imagen
 *
 * Cada panel es un registro de 24 B:
 *
 *   +0x00 u16  flags (bit 0 = oculto; hideBG/unhideBG lo alternan)
 *   +0x02 u16  numero de poligonos (MAP7: 48)
 *   +0x04 u32  offset de la tabla de vertices (8 B por vertice)
 *   +0x08 u32  offset de la tabla de poligonos (12 B por poligono)
 *   +0x0C s16  posicion X (solo para el culling del original)
 *   +0x0E s16  posicion Y
 *   +0x10 s16  posicion Z
 *   +0x12 u16  radio (solo para el culling del original)
 *   +0x14 u16  numero de vertices (MAP7: 35)
 *   +0x16 u16  relleno
 *
 * Vertice (8 B): { s16 x, s16 y, s16 z, u16 relleno }. Las coordenadas son
 * **absolutas del nivel** (no relativas al panel), asi que el cielo se proyecta
 * con la misma matriz de emision que la geometria del nivel (cam+0xE0), igual
 * que hace FUN_004013a0.
 *
 * Poligono (12 B): { u16 v0, u16 v1, u16 v2, u16 flags, u32 uv_ptr }.
 * El registro UV (12 B) se copia tal cual al comando 0x24 del original:
 *
 *   +0x00 u8 u0, +0x01 u8 v0, +0x02 u16 auxiliar
 *   +0x04 u8 u1, +0x05 u8 v1, +0x06 u16 textura (14 bits utiles + modo)
 *   +0x08 u8 u2, +0x09 u8 v2, +0x0A u16 auxiliar
 *
 * Este modulo reproduce **solo lo confirmado**: emite los triangulos del banco
 * con la proyeccion del port (`gex_emit_project`, la misma de 0x46A1D0), el
 * color de comando medido (0x25808080) y la textura/UV exactos. No reconstruye
 * quads ni inventa topologia: los 48 triangulos de cada panel salen del .DFX.
 *
 * Descarte de pantalla: FUN_004013A0 no recorta contra el viewport. Empaqueta
 * cada vertice como `(y << 16) | x` y descarta el triangulo **solo si los tres
 * vertices quedan fuera por el mismo lado** (x < 0, y < 0, x > 0x200 o
 * y > 0x180). Los triangulos que cruzan el borde se emiten y los recorta el
 * rasterizador, como en Glide.
 *
 * El culling por panel del original (esferas contra seis semiplanos de la
 * camara) es una optimizacion: el port emite todos los paneles visibles y deja
 * que la proyeccion descarte los triangulos detras del plano cercano o fuera
 * del clip. El resultado visible es el mismo y el orden de dibujo se conserva
 * (el banco, en orden).
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32 ni Glide.
 */

#ifndef GEX_SKY_H
#define GEX_SKY_H

#include <stddef.h>
#include <stdint.h>

#include "gex/asset/dfx.h"
#include "gex/emit.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Cabecera de nivel: par (cuenta, puntero) de la lista BG de cielo. */
#define GEX_SKY_HEADER_COUNT_OFFSET   0x20u
#define GEX_SKY_HEADER_POINTER_OFFSET 0x24u

/* Tamanos del banco (S-14, verificados en MAP7). */
#define GEX_SKY_PANEL_SIZE   24u
#define GEX_SKY_VERTEX_SIZE   8u
#define GEX_SKY_POLYGON_SIZE 12u
#define GEX_SKY_UV_SIZE      12u

/* Limites defensivos: MAP7 usa 16 paneles, 35 vertices y 48 poligonos por
 * panel. Los niveles de GEX no pasan de ahi; un valor mayor se rechaza en vez
 * de reservar memoria arbitraria. */
#define GEX_SKY_MAX_PANELS    64u
#define GEX_SKY_MAX_VERTICES  4096u
#define GEX_SKY_MAX_POLYGONS  4096u
#define GEX_SKY_MAX_TEXTURES  256u

/* Bit 0 del primer u16: el pase BG no dibuja el panel. */
#define GEX_SKY_FLAG_HIDDEN   0x0001u

/* Color del comando 0x24 que escribe FUN_004013a0 (AARRGGBB). En Glide los
 * canales se convierten con la tabla 0x5552C0 (float 2*i), asi que 0x80 llega
 * como 1.0 y la textura se dibuja a plena intensidad. */
#define GEX_SKY_COMMAND_COLOR 0x25808080u

typedef enum gex_sky_status {
    GEX_SKY_OK = 0,
    GEX_SKY_ERR_ARG,      /* punteros nulos */
    GEX_SKY_ERR_FORMAT,   /* la cabecera o un registro no cuadra */
    GEX_SKY_ERR_RANGE,    /* offset/indice fuera de la imagen */
    GEX_SKY_ERR_NOMEM     /* fallo de reserva al emitir */
} gex_sky_status;

/* Un panel del banco, ya validado y con sus offsets resueltos. */
typedef struct gex_sky_panel {
    uint16_t flags;
    uint16_t polygon_count;
    uint32_t vertex_offset;
    uint32_t polygon_offset;
    int16_t  position[3];
    uint16_t radius;
    uint16_t vertex_count;
    uint16_t reserved;
} gex_sky_panel;

typedef struct gex_sky {
    const uint8_t *image;      /* prestada: la imagen del contenedor .DFX */
    size_t         image_size;
    uint32_t       panel_offset;
    size_t         panel_count;
    gex_sky_panel  panels[GEX_SKY_MAX_PANELS];
    size_t         polygon_total;  /* suma de poligonos de todos los paneles */
    uint16_t       textures[GEX_SKY_MAX_TEXTURES];
    size_t         texture_count;  /* indices distintos, en orden de aparicion */
    int            loaded;
} gex_sky;

/*
 * Lee y valida la lista BG de cielo de la imagen de un .DFX.
 *
 *   image == NULL o out == NULL            -> ERR_ARG
 *   la cabecera no tiene una lista valida  -> ERR_FORMAT
 *   cualquier offset/indice se sale        -> ERR_RANGE
 *
 * No reserva memoria: los paneles viven en `out` y la imagen se guarda como
 * puntero prestado (debe seguir viva mientras se use el cielo).
 *
 * Un nivel sin lista BG (cuenta 0) es valido: `panel_count == 0`.
 */
gex_sky_status gex_sky_load(const uint8_t *image, size_t image_size,
                            gex_sky *out);

/*
 * Proyecta y anade a `out` los triangulos de todos los paneles no ocultos,
 * en el orden del banco. Cada triangulo se emite con `gex_emit_project` (la
 * misma proyeccion que el nivel), color 0x25808080, las UV y la textura del
 * registro UV. Los triangulos con `GEX_EMIT_F_DEPTH_CLIPPED` se descartan, y
 * tambien los que quedan fuera de la pantalla por el mismo lado (descarte de
 * FUN_004013A0). Los que se emiten llevan `opcode = 0x24` y
 * `blend = GEX_BLEND_OPAQUE`: el original los dibuja con alfa constante 255.
 *
 * `out` debe estar inicializado (a cero o con memoria propia); la funcion usa
 * `gex_emit_output_push`, que crece y conserva lo que ya hubiera.
 *
 * Devuelve ERR_ARG si el cielo no esta cargado o faltan punteros, ERR_RANGE
 * si un registro deja de ser legible y ERR_NOMEM si no hay memoria.
 */
gex_sky_status gex_sky_emit(const gex_sky *sky, const gex_emit_matrix *mat,
                            gex_emit_output *out);

/*
 * Copia en `indices` los indices de textura distintos del cielo (14 bits), en
 * orden de aparicion, sin repetir. Devuelve cuantos ha escrito (como maximo
 * `capacity`). `sky->texture_count` da el total disponible.
 */
size_t gex_sky_textures(const gex_sky *sky, uint16_t *indices,
                        size_t capacity);

const char *gex_sky_status_name(gex_sky_status status);

#ifdef __cplusplus
}
#endif

#endif /* GEX_SKY_H */
