/*
 * sky.c - cielo original de un nivel (.DFX): banco BG de paneles (S-14/S-15).
 *
 * Véase gex/sky.h para el formato y las decisiones. Este módulo solo lee lo
 * que está confirmado en el binario y en los datos de MAP7:
 *
 *   - la lista BG de la cabecera de nivel (+0x20 cuenta, +0x24 offset);
 *   - registros de panel de 24 B, vértices de 8 B, polígonos de 12 B y
 *     registros UV de 12 B;
 *   - el emisor FUN_004013A0: proyecta cada triángulo con la matriz de
 *     emisión, descarta los que se clipean por profundidad y los que quedan
 *     completamente fuera de la pantalla por un lado, y escribe el comando
 *     0x24 con color 0x25808080 y el registro UV tal cual.
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32 ni Glide.
 */

#include "gex/sky.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* Lectura acotada de la imagen .DFX                                  */
/* ------------------------------------------------------------------ */

static int sky_range(size_t offset, size_t length, size_t size)
{
    return offset <= size && length <= size - offset;
}

static int sky_u16(const uint8_t *image, size_t size, size_t offset,
                   uint16_t *out)
{
    if (!sky_range(offset, 2u, size)) {
        return -1;
    }
    *out = (uint16_t)((uint16_t)image[offset] |
                      ((uint16_t)image[offset + 1u] << 8));
    return 0;
}

static int sky_s16(const uint8_t *image, size_t size, size_t offset,
                   int16_t *out)
{
    uint16_t raw;

    if (sky_u16(image, size, offset, &raw) != 0) {
        return -1;
    }
    *out = (int16_t)raw;
    return 0;
}

static int sky_u32(const uint8_t *image, size_t size, size_t offset,
                   uint32_t *out)
{
    if (!sky_range(offset, 4u, size)) {
        return -1;
    }
    *out = (uint32_t)image[offset] |
           ((uint32_t)image[offset + 1u] << 8) |
           ((uint32_t)image[offset + 2u] << 16) |
           ((uint32_t)image[offset + 3u] << 24);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Carga                                                              */
/* ------------------------------------------------------------------ */

gex_sky_status gex_sky_load(const uint8_t *image, size_t image_size,
                            gex_sky *out)
{
    uint32_t count = 0;
    uint32_t offset = 0;
    size_t i;
    uint16_t seen[GEX_SKY_MAX_TEXTURES];
    size_t seen_count = 0;

    if (image == NULL || out == NULL) {
        return GEX_SKY_ERR_ARG;
    }
    memset(out, 0, sizeof(*out));
    out->image = image;
    out->image_size = image_size;

    if (sky_u32(image, image_size, GEX_SKY_HEADER_COUNT_OFFSET, &count) != 0 ||
        sky_u32(image, image_size, GEX_SKY_HEADER_POINTER_OFFSET, &offset) !=
            0) {
        return GEX_SKY_ERR_FORMAT;
    }

    /* Un nivel sin lista BG es válido: no tiene cielo propio. */
    if (count == 0u) {
        out->loaded = 1;
        return GEX_SKY_OK;
    }
    if (count > GEX_SKY_MAX_PANELS) {
        return GEX_SKY_ERR_FORMAT;
    }
    if (!sky_range(offset, (size_t)count * GEX_SKY_PANEL_SIZE, image_size)) {
        return GEX_SKY_ERR_RANGE;
    }

    out->panel_offset = offset;
    out->panel_count = count;

    for (i = 0; i < count; i++) {
        size_t rec = (size_t)offset + i * GEX_SKY_PANEL_SIZE;
        gex_sky_panel *panel = &out->panels[i];
        size_t p;

        if (sky_u16(image, image_size, rec + 0x00u, &panel->flags) != 0 ||
            sky_u16(image, image_size, rec + 0x02u,
                    &panel->polygon_count) != 0 ||
            sky_u32(image, image_size, rec + 0x04u,
                    &panel->vertex_offset) != 0 ||
            sky_u32(image, image_size, rec + 0x08u,
                    &panel->polygon_offset) != 0 ||
            sky_s16(image, image_size, rec + 0x0Cu,
                    &panel->position[0]) != 0 ||
            sky_s16(image, image_size, rec + 0x0Eu,
                    &panel->position[1]) != 0 ||
            sky_s16(image, image_size, rec + 0x10u,
                    &panel->position[2]) != 0 ||
            sky_u16(image, image_size, rec + 0x12u, &panel->radius) != 0 ||
            sky_u16(image, image_size, rec + 0x14u,
                    &panel->vertex_count) != 0 ||
            sky_u16(image, image_size, rec + 0x16u, &panel->reserved) != 0) {
            return GEX_SKY_ERR_RANGE;
        }

        if (panel->polygon_count > GEX_SKY_MAX_POLYGONS ||
            panel->vertex_count > GEX_SKY_MAX_VERTICES) {
            return GEX_SKY_ERR_FORMAT;
        }
        if (panel->vertex_count > 0u &&
            !sky_range(panel->vertex_offset,
                       (size_t)panel->vertex_count * GEX_SKY_VERTEX_SIZE,
                       image_size)) {
            return GEX_SKY_ERR_RANGE;
        }
        if (panel->polygon_count > 0u &&
            !sky_range(panel->polygon_offset,
                       (size_t)panel->polygon_count * GEX_SKY_POLYGON_SIZE,
                       image_size)) {
            return GEX_SKY_ERR_RANGE;
        }
        if (out->polygon_total > SIZE_MAX - panel->polygon_count) {
            return GEX_SKY_ERR_FORMAT;
        }
        out->polygon_total += panel->polygon_count;

        /* Valida cada polígono y recoge las texturas distintas en orden de
         * aparición. Los índices y el puntero UV se comprueban aquí para que
         * la emisión no pueda leer fuera de la imagen. */
        for (p = 0; p < panel->polygon_count; p++) {
            size_t poly = (size_t)panel->polygon_offset +
                          p * GEX_SKY_POLYGON_SIZE;
            uint16_t v0, v1, v2;
            uint32_t uv_ptr;
            uint16_t texture_word;
            uint16_t texture;
            size_t k;

            if (sky_u16(image, image_size, poly + 0x00u, &v0) != 0 ||
                sky_u16(image, image_size, poly + 0x02u, &v1) != 0 ||
                sky_u16(image, image_size, poly + 0x04u, &v2) != 0 ||
                sky_u32(image, image_size, poly + 0x08u, &uv_ptr) != 0) {
                return GEX_SKY_ERR_RANGE;
            }
            if (v0 >= panel->vertex_count || v1 >= panel->vertex_count ||
                v2 >= panel->vertex_count) {
                return GEX_SKY_ERR_RANGE;
            }
            /* El original solo emite el comando si el puntero UV no es nulo
             * (FUN_004013A0: `if (*(int *)(local_1c + 4) != 0)`). */
            if (uv_ptr == 0u) {
                continue;
            }
            if (!sky_range(uv_ptr, GEX_SKY_UV_SIZE, image_size)) {
                return GEX_SKY_ERR_RANGE;
            }
            if (sky_u16(image, image_size, (size_t)uv_ptr + 0x06u,
                        &texture_word) != 0) {
                return GEX_SKY_ERR_RANGE;
            }
            texture = (uint16_t)(texture_word & 0x3FFFu);
            for (k = 0; k < seen_count; k++) {
                if (seen[k] == texture) {
                    break;
                }
            }
            if (k == seen_count) {
                if (seen_count >= GEX_SKY_MAX_TEXTURES) {
                    return GEX_SKY_ERR_FORMAT;
                }
                seen[seen_count++] = texture;
            }
        }
    }

    memcpy(out->textures, seen, seen_count * sizeof(*seen));
    out->texture_count = seen_count;
    out->loaded = 1;
    return GEX_SKY_OK;
}

/* ------------------------------------------------------------------ */
/* Emisión                                                            */
/* ------------------------------------------------------------------ */

/* Descarte de pantalla de FUN_004013A0.
 *
 * El original empaqueta cada vértice como (y << 16) | x y aplica
 *   (v0 & 0x80008000 & v1 & v2) == 0
 *   ((0x1800200 - v0) & 0x80008000 & (0x1800200 - v1) &
 *    (0x1800200 - v2)) == 0
 * es decir: **descarta el triángulo solo si los tres vértices están fuera
 * por el mismo lado** (x<0, y<0, x>0x200 o y>0x180). No es un recorte: los
 * triángulos que cruzan el borde se emiten y los recorta el rasterizador,
 * igual que en Glide. Las comparaciones por componente de abajo son
 * equivalentes en el rango de coordenadas de pantalla ([-0x400, 0x3FF]). */
static int sky_trivial_reject(const gex_emit_triangle *tri)
{
    int c;
    int left = 1, right = 1, up = 1, down = 1;

    for (c = 0; c < 3; c++) {
        if (tri->x[c] >= 0) {
            left = 0;
        }
        if (tri->x[c] <= GEX_EMIT_SCREEN_MAX_X) {
            right = 0;
        }
        if (tri->y[c] >= 0) {
            down = 0;
        }
        if (tri->y[c] <= GEX_EMIT_SCREEN_MAX_Y) {
            up = 0;
        }
    }
    return left || right || up || down;
}

gex_sky_status gex_sky_emit(const gex_sky *sky, const gex_emit_matrix *mat,
                            gex_emit_output *out)
{
    size_t i;
    uint32_t source = 0;

    if (sky == NULL || mat == NULL || out == NULL) {
        return GEX_SKY_ERR_ARG;
    }
    if (!sky->loaded) {
        return GEX_SKY_ERR_ARG;
    }

    for (i = 0; i < sky->panel_count; i++) {
        const gex_sky_panel *panel = &sky->panels[i];
        size_t p;

        if ((panel->flags & GEX_SKY_FLAG_HIDDEN) != 0u) {
            continue;
        }
        for (p = 0; p < panel->polygon_count; p++) {
            size_t poly = (size_t)panel->polygon_offset +
                          p * GEX_SKY_POLYGON_SIZE;
            uint16_t v0, v1, v2;
            uint32_t uv_ptr;
            uint16_t texture_word;
            int16_t vtx[9];
            uint8_t u[3], v[3];
            uint32_t color[3];
            gex_emit_triangle tri;
            gex_emit_status est;
            int c;

            if (sky_u16(sky->image, sky->image_size, poly + 0x00u, &v0) != 0 ||
                sky_u16(sky->image, sky->image_size, poly + 0x02u, &v1) != 0 ||
                sky_u16(sky->image, sky->image_size, poly + 0x04u, &v2) != 0 ||
                sky_u32(sky->image, sky->image_size, poly + 0x08u,
                        &uv_ptr) != 0) {
                return GEX_SKY_ERR_RANGE;
            }
            if (uv_ptr == 0u) {
                continue;
            }
            if (!sky_range(uv_ptr, GEX_SKY_UV_SIZE, sky->image_size)) {
                return GEX_SKY_ERR_RANGE;
            }

            /* Tabla de vértices del panel (stride 8, coordenadas absolutas
             * del nivel) en el orden v0, v1, v2. */
            {
                const uint16_t idx[3] = {v0, v1, v2};
                for (c = 0; c < 3; c++) {
                    size_t voff = (size_t)panel->vertex_offset +
                                  (size_t)idx[c] * GEX_SKY_VERTEX_SIZE;
                    if (sky_s16(sky->image, sky->image_size, voff + 0x00u,
                                &vtx[3 * c + 0]) != 0 ||
                        sky_s16(sky->image, sky->image_size, voff + 0x02u,
                                &vtx[3 * c + 1]) != 0 ||
                        sky_s16(sky->image, sky->image_size, voff + 0x04u,
                                &vtx[3 * c + 2]) != 0) {
                        return GEX_SKY_ERR_RANGE;
                    }
                }
            }

            /* Registro UV de 12 B: u0,v0 en +0, u1,v1 en +4, textura en +6,
             * u2,v2 en +8. El byte +0x0B es el `layer` con signo. */
            u[0] = sky->image[uv_ptr + 0x00u];
            v[0] = sky->image[uv_ptr + 0x01u];
            u[1] = sky->image[uv_ptr + 0x04u];
            v[1] = sky->image[uv_ptr + 0x05u];
            u[2] = sky->image[uv_ptr + 0x08u];
            v[2] = sky->image[uv_ptr + 0x09u];
            if (sky_u16(sky->image, sky->image_size, (size_t)uv_ptr + 0x06u,
                        &texture_word) != 0) {
                return GEX_SKY_ERR_RANGE;
            }

            for (c = 0; c < 3; c++) {
                color[c] = GEX_SKY_COMMAND_COLOR;
            }
            est = gex_emit_project(mat, vtx, color, u, v,
                                   (uint16_t)(texture_word & 0x3FFFu),
                                   (int8_t)sky->image[uv_ptr + 0x0Bu],
                                   source, &tri);
            source++;
            if (est != GEX_EMIT_OK) {
                return (est == GEX_EMIT_ERR_NOMEM) ? GEX_SKY_ERR_NOMEM
                                                   : GEX_SKY_ERR_RANGE;
            }
            /* El original abandona el polígono entero si algún vértice se
             * clipea por profundidad (FUN_0046A620 -> flag 0x40000). */
            if ((tri.flags & GEX_EMIT_F_DEPTH_CLIPPED) != 0u) {
                continue;
            }
            if (sky_trivial_reject(&tri)) {
                continue;
            }

            /* Comando 0x24: triángulo texturado opaco. El original fija
             * alfa constante 255 y el combinador 7 (textura pura), que es
             * ONE/ZERO en D3D11. */
            tri.opcode = 0x24u;
            tri.blend = (uint8_t)GEX_BLEND_OPAQUE;
            tri.texture_mode = (uint8_t)((texture_word >> 14) & 0x3u);
            tri.flags &= (uint8_t)~GEX_EMIT_F_DEPTH_CLIPPED;
            if (gex_emit_output_push(out, &tri) != GEX_EMIT_OK) {
                return GEX_SKY_ERR_NOMEM;
            }
        }
    }
    return GEX_SKY_OK;
}

/* ------------------------------------------------------------------ */
/* Consultas                                                          */
/* ------------------------------------------------------------------ */

size_t gex_sky_textures(const gex_sky *sky, uint16_t *indices,
                        size_t capacity)
{
    size_t n;

    if (sky == NULL || indices == NULL || capacity == 0u) {
        return 0u;
    }
    n = sky->texture_count;
    if (n > capacity) {
        n = capacity;
    }
    memcpy(indices, sky->textures, n * sizeof(*indices));
    return n;
}

const char *gex_sky_status_name(gex_sky_status status)
{
    switch (status) {
    case GEX_SKY_OK:
        return "ok";
    case GEX_SKY_ERR_ARG:
        return "bad argument";
    case GEX_SKY_ERR_FORMAT:
        return "invalid sky bank";
    case GEX_SKY_ERR_RANGE:
        return "sky offset out of range";
    case GEX_SKY_ERR_NOMEM:
        return "out of memory";
    }
    return "unknown";
}
