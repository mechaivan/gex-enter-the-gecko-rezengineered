/*
 * test_sky.c - Banco de cielo BG de un nivel (.DFX), S-15.
 *
 * Comprueba el parseo del banco real de MAP7 (16 paneles, 48 poligonos y 35
 * vertices por panel, 768 triangulos, texturas 325..365), el descarte de
 * paneles ocultos y poligonos sin UV, la emision con una matriz conocida, los
 * limites de pantalla y los errores de formato/rango. Sin Windows ni D3D11.
 *
 * El caso real usa MAP7.DFX si esta disponible (solo lectura); los casos de
 * error usan una imagen sintetica propia en memoria.
 */

#include "gex/sky.h"
#include "ref_emit_frames.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAP7_PATH "C:/GEX_REZ/GEX2/level/map7.dfx"
#define AZTEC_PATH "C:/GEX_REZ/E2_A_ORIGINAL/LEVEL/AZTEC16.DFX"

static int checks;
static int failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            failures++;                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #cond);                                                  \
        }                                                                    \
    } while (0)

/* ------------------------------------------------------------------ */
/* Imagen sintetica: 1 panel, 3 vertices, 2 poligonos                  */
/* ------------------------------------------------------------------ */

#define SYN_SIZE 0x800u
#define SYN_PANEL 0x100u
#define SYN_VERTEX 0x200u
#define SYN_POLY 0x300u
#define SYN_UV0 0x400u
#define SYN_UV1 0x500u

static void put_u16(uint8_t *p, size_t off, uint16_t v)
{
    p[off] = (uint8_t)(v & 0xFFu);
    p[off + 1u] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, size_t off, uint32_t v)
{
    p[off] = (uint8_t)(v & 0xFFu);
    p[off + 1u] = (uint8_t)((v >> 8) & 0xFFu);
    p[off + 2u] = (uint8_t)((v >> 16) & 0xFFu);
    p[off + 3u] = (uint8_t)((v >> 24) & 0xFFu);
}

static void put_s16(uint8_t *p, size_t off, int16_t v)
{
    put_u16(p, off, (uint16_t)v);
}

static void syn_vertex(uint8_t *img, size_t base, int16_t x, int16_t y,
                       int16_t z)
{
    put_s16(img, base + 0x00u, x);
    put_s16(img, base + 0x02u, y);
    put_s16(img, base + 0x04u, z);
    put_u16(img, base + 0x06u, 0);
}

static void syn_poly(uint8_t *img, size_t base, uint16_t v0, uint16_t v1,
                     uint16_t v2, uint32_t uv_ptr)
{
    put_u16(img, base + 0x00u, v0);
    put_u16(img, base + 0x02u, v1);
    put_u16(img, base + 0x04u, v2);
    put_u16(img, base + 0x06u, 0);
    put_u32(img, base + 0x08u, uv_ptr);
}

static void syn_uv(uint8_t *img, size_t base, uint8_t u0, uint8_t v0,
                   uint8_t u1, uint8_t v1, uint16_t texture, uint8_t u2,
                   uint8_t v2, int8_t layer)
{
    img[base + 0x00u] = u0;
    img[base + 0x01u] = v0;
    put_u16(img, base + 0x02u, 3);
    img[base + 0x04u] = u1;
    img[base + 0x05u] = v1;
    put_u16(img, base + 0x06u, texture);
    img[base + 0x08u] = u2;
    img[base + 0x09u] = v2;
    put_u16(img, base + 0x0Au, 31);
    img[base + 0x0Bu] = (uint8_t)layer;
}

static void syn_build(uint8_t *img, uint16_t panel_flags,
                      uint16_t polygon_count, uint16_t vertex_count)
{
    memset(img, 0, SYN_SIZE);
    /* Cabecera: lista BG (cuenta, puntero). */
    put_u32(img, GEX_SKY_HEADER_COUNT_OFFSET, 1u);
    put_u32(img, GEX_SKY_HEADER_POINTER_OFFSET, SYN_PANEL);
    /* Panel. */
    put_u16(img, SYN_PANEL + 0x00u, panel_flags);
    put_u16(img, SYN_PANEL + 0x02u, polygon_count);
    put_u32(img, SYN_PANEL + 0x04u, SYN_VERTEX);
    put_u32(img, SYN_PANEL + 0x08u, SYN_POLY);
    put_s16(img, SYN_PANEL + 0x0Cu, 0);
    put_s16(img, SYN_PANEL + 0x0Eu, 0);
    put_s16(img, SYN_PANEL + 0x10u, 0);
    put_u16(img, SYN_PANEL + 0x12u, 1000);
    put_u16(img, SYN_PANEL + 0x14u, vertex_count);
    put_u16(img, SYN_PANEL + 0x16u, 0);
    /* Vertices: triangulo rectangulo delante de la camara. */
    syn_vertex(img, SYN_VERTEX + 0u * GEX_SKY_VERTEX_SIZE, 0, 0, 0);
    syn_vertex(img, SYN_VERTEX + 1u * GEX_SKY_VERTEX_SIZE, 100, 0, 0);
    syn_vertex(img, SYN_VERTEX + 2u * GEX_SKY_VERTEX_SIZE, 0, 100, 0);
    /* Poligonos: el primero con UV, el segundo sin registro UV. */
    syn_poly(img, SYN_POLY + 0u * GEX_SKY_POLYGON_SIZE, 0, 1, 2, SYN_UV0);
    syn_poly(img, SYN_POLY + 1u * GEX_SKY_POLYGON_SIZE, 0, 1, 2, 0u);
    syn_uv(img, SYN_UV0, 0, 0, 255, 0, 350u, 0, 255, 3);
    syn_uv(img, SYN_UV1, 0, 0, 255, 0, 351u, 0, 255, 3);
}

/* Matriz identidad Q12 con traslacion z=1000: el triangulo sintetico cae en
 * (256,192)-(288,192)-(256,224) con focal 320, centro (256,192). */
static void identity_matrix(gex_emit_matrix *mat)
{
    memset(mat, 0, sizeof(*mat));
    mat->m[0] = 4096;
    mat->m[4] = 4096;
    mat->m[8] = 4096;
    mat->t[2] = 1000;
    mat->focal = 320;
    mat->cx = 256;
    mat->cy = 192;
    mat->near_z = 160;
}

/* ------------------------------------------------------------------ */
/* Casos                                                              */
/* ------------------------------------------------------------------ */

static void test_synthetic(void)
{
    static uint8_t img[SYN_SIZE];
    gex_sky sky;
    gex_emit_matrix mat;
    gex_emit_output out;

    /* Banco valido: un poligono con UV y otro sin el. */
    syn_build(img, 0u, 2u, 3u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_OK);
    CHECK(sky.loaded == 1);
    CHECK(sky.panel_count == 1u);
    CHECK(sky.panels[0].polygon_count == 2u);
    CHECK(sky.panels[0].vertex_count == 3u);
    CHECK(sky.polygon_total == 2u);
    CHECK(sky.texture_count == 1u);
    CHECK(sky.textures[0] == 350u);

    identity_matrix(&mat);
    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    CHECK(out.count == 1u); /* el poligono sin uv_ptr no se emite */
    if (out.count == 1u) {
        const gex_emit_triangle *t = &out.tris[0];
        CHECK(t->opcode == 0x24u);
        CHECK(t->blend == (uint8_t)GEX_BLEND_OPAQUE);
        CHECK(t->texture == 350u);
        CHECK(t->layer == 3);
        CHECK(t->color[0] == GEX_SKY_COMMAND_COLOR);
        CHECK(t->color[1] == GEX_SKY_COMMAND_COLOR);
        CHECK(t->color[2] == GEX_SKY_COMMAND_COLOR);
        CHECK(t->x[0] == 256 && t->y[0] == 192);
        CHECK(t->x[1] == 288 && t->y[1] == 192);
        CHECK(t->x[2] == 256 && t->y[2] == 224);
        CHECK((t->flags & GEX_EMIT_F_DEPTH_CLIPPED) == 0u);
    }
    gex_emit_output_free(&out);

    /* Panel oculto: no se emite nada. */
    syn_build(img, GEX_SKY_FLAG_HIDDEN, 2u, 3u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_OK);
    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    CHECK(out.count == 0u);
    gex_emit_output_free(&out);

    /* Detras del plano cercano: descarte por profundidad. */
    syn_build(img, 0u, 1u, 3u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_OK);
    identity_matrix(&mat);
    mat.t[2] = 100; /* z = 100 < near_z = 160 */
    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    CHECK(out.count == 0u);
    gex_emit_output_free(&out);

    /* Fuera de pantalla por el mismo lado: descarte trivial. */
    identity_matrix(&mat);
    mat.t[0] = -4000; /* los tres vertices a x < 0 */
    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    CHECK(out.count == 0u);
    gex_emit_output_free(&out);

    /* Argumentos nulos. */
    CHECK(gex_sky_load(NULL, SYN_SIZE, &sky) == GEX_SKY_ERR_ARG);
    CHECK(gex_sky_load(img, SYN_SIZE, NULL) == GEX_SKY_ERR_ARG);
    CHECK(gex_sky_emit(NULL, &mat, &out) == GEX_SKY_ERR_ARG);
    CHECK(gex_sky_emit(&sky, NULL, &out) == GEX_SKY_ERR_ARG);
    CHECK(gex_sky_emit(&sky, &mat, NULL) == GEX_SKY_ERR_ARG);

    /* Cuenta mayor que el limite defensivo. */
    syn_build(img, 0u, 1u, 3u);
    put_u32(img, GEX_SKY_HEADER_COUNT_OFFSET, GEX_SKY_MAX_PANELS + 1u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_ERR_FORMAT);

    /* Tabla de paneles fuera de la imagen. */
    syn_build(img, 0u, 1u, 3u);
    put_u32(img, GEX_SKY_HEADER_POINTER_OFFSET, SYN_SIZE - 4u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_ERR_RANGE);

    /* Indice de vertice fuera de la tabla. */
    syn_build(img, 0u, 1u, 3u);
    put_u16(img, SYN_POLY + 0x04u, 3u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_ERR_RANGE);

    /* Puntero UV fuera de la imagen. */
    syn_build(img, 0u, 1u, 3u);
    put_u32(img, SYN_POLY + 0x08u, SYN_SIZE);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_ERR_RANGE);

    /* Nivel sin lista BG: valido y vacio. */
    syn_build(img, 0u, 1u, 3u);
    put_u32(img, GEX_SKY_HEADER_COUNT_OFFSET, 0u);
    put_u32(img, GEX_SKY_HEADER_POINTER_OFFSET, 0u);
    CHECK(gex_sky_load(img, SYN_SIZE, &sky) == GEX_SKY_OK);
    CHECK(sky.panel_count == 0u);
    CHECK(sky.texture_count == 0u);
    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    CHECK(out.count == 0u);
    gex_emit_output_free(&out);

    /* La copia de texturas respeta la capacidad. */
    {
        uint16_t tex[2];
        CHECK(gex_sky_textures(NULL, tex, 2u) == 0u);
        CHECK(gex_sky_textures(&sky, NULL, 2u) == 0u);
        CHECK(gex_sky_textures(&sky, tex, 0u) == 0u);
    }
}

/* Lee un .DFX y devuelve la imagen de nivel ya montada (offset del contenedor).
 * El llamador conserva `buffer` mientras use `gex_sky` (el banco guarda un
 * puntero a la imagen). */
static int read_level_image(const char *path, uint8_t **buffer,
                            const uint8_t **image, size_t *image_size)
{
    FILE *f = fopen(path, "rb");
    long size;
    uint8_t *data;
    uint32_t count;

    if (f == NULL) {
        return -1;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return -1;
    }
    data = (uint8_t *)malloc((size_t)size);
    if (data == NULL || fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return -1;
    }
    fclose(f);

    count = (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
            ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
    *buffer = data;
    *image = data + (size_t)(((count + 0x200u) & ~0x1FFu) * 4u);
    *image_size = (size_t)size - (size_t)(*image - data);
    return 0;
}

static void test_map7(void)
{
    gex_sky sky;
    gex_emit_matrix mat;
    gex_emit_output out;
    uint16_t tex[GEX_SKY_MAX_TEXTURES];
    uint8_t *buffer = NULL;
    const uint8_t *image = NULL;
    size_t image_size = 0;
    size_t i, j;

    /* Carga desde el fichero real (solo lectura). El buffer se conserva hasta
     * el final porque el banco apunta a la imagen. */
    if (read_level_image(MAP7_PATH, &buffer, &image, &image_size) != 0) {
        printf("SKIP: no se encuentra %s\n", MAP7_PATH);
        return;
    }
    CHECK(gex_sky_load(image, image_size, &sky) == GEX_SKY_OK);

    CHECK(sky.loaded == 1);
    CHECK(sky.panel_count == 16u);
    CHECK(sky.polygon_total == 768u);
    CHECK(sky.texture_count == 41u);
    for (i = 0; i < sky.panel_count; i++) {
        CHECK(sky.panels[i].flags == 0u);
        CHECK(sky.panels[i].polygon_count == 48u);
        CHECK(sky.panels[i].vertex_count == 35u);
        CHECK(sky.panels[i].radius >= 8747u && sky.panels[i].radius <= 8871u);
    }

    /* El conjunto de texturas es exactamente 325..365. */
    CHECK(sky.texture_count == 41u);
    for (i = 325u; i <= 365u; i++) {
        int found = 0;
        for (j = 0; j < sky.texture_count; j++) {
            if (sky.textures[j] == (uint16_t)i) {
                found = 1;
            }
        }
        CHECK(found);
    }
    for (j = 0; j < sky.texture_count; j++) {
        CHECK(sky.textures[j] >= 325u && sky.textures[j] <= 365u);
    }

    CHECK(gex_sky_textures(&sky, tex, GEX_SKY_MAX_TEXTURES) == 41u);
    for (j = 0; j < 41u; j++) {
        CHECK(tex[j] == sky.textures[j]);
    }

    /* Emision con la matriz de referencia del fotograma 0 del vuelo. La
     * camara del menu mira a la habitacion, asi que solo un trozo del anillo
     * asoma: el port emite los triangulos que caen en pantalla (20 medidos en
     * la escena integrada). Todo comando debe ser 0x24 opaco, texturado con el
     * bloque del sol/cielo y sin quedar completamente fuera por un lado. */
    memset(&mat, 0, sizeof(mat));
    memcpy(mat.m, REF_EMIT_M[0], sizeof(mat.m));
    mat.t[0] = REF_EMIT_T[0][0];
    mat.t[1] = REF_EMIT_T[0][1];
    mat.t[2] = REF_EMIT_T[0][2];
    mat.focal = REF_EMIT_PARAMS[0][0];
    mat.cx = REF_EMIT_PARAMS[0][1];
    mat.cy = REF_EMIT_PARAMS[0][2];
    mat.near_z = REF_EMIT_PARAMS[0][3];

    memset(&out, 0, sizeof(out));
    CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
    printf("MAP7 sky: %zu de 768 triangulos emitidos en el fotograma 0\n",
           out.count);
    CHECK(out.count == 20u);
    CHECK(out.count <= 768u);
    {
        size_t emitted = out.count;

        for (i = 0; i < out.count; i++) {
            const gex_emit_triangle *t = &out.tris[i];
            int c;

            CHECK(t->opcode == 0x24u);
            CHECK(t->blend == (uint8_t)GEX_BLEND_OPAQUE);
            CHECK(t->texture >= 325u && t->texture <= 365u);
            CHECK(t->seq == (uint32_t)i);
            for (c = 0; c < 3; c++) {
                CHECK(t->x[c] >= -0x400 && t->x[c] <= 0x3FF);
                CHECK(t->y[c] >= -0x400 && t->y[c] <= 0x3FF);
            }
            /* Ningun triangulo emitido esta completamente fuera por un lado. */
            CHECK(!(t->x[0] < 0 && t->x[1] < 0 && t->x[2] < 0));
            CHECK(!(t->x[0] > 0x200 && t->x[1] > 0x200 && t->x[2] > 0x200));
            CHECK(!(t->y[0] < 0 && t->y[1] < 0 && t->y[2] < 0));
            CHECK(!(t->y[0] > 0x180 && t->y[1] > 0x180 && t->y[2] > 0x180));
        }
        gex_emit_output_free(&out);

        /* Determinismo. */
        {
            gex_emit_output again;
            memset(&again, 0, sizeof(again));
            CHECK(gex_sky_emit(&sky, &mat, &again) == GEX_SKY_OK);
            CHECK(again.count == emitted);
            gex_emit_output_free(&again);
        }
    }

    /* Camara sintetica en el centro del anillo mirando al panel del sol
     * (+X, paneles 4 y 8). Es una prueba de la geometria, no una medida del
     * original: con la vista puesta en el panel, buena parte de sus 48
     * triangulos debe caer en pantalla y las texturas del sol (350..363)
     * tienen que aparecer. */
    {
        size_t sun = 0;

        memset(&mat, 0, sizeof(mat));
        /* Vista: z = x, x = y, y = z; camara en (0,0,1000). */
        mat.m[0] = 0;    mat.m[1] = 4096; mat.m[2] = 0;
        mat.m[3] = 0;    mat.m[4] = 0;    mat.m[5] = 4096;
        mat.m[6] = 4096; mat.m[7] = 0;    mat.m[8] = 0;
        mat.t[0] = 0;
        mat.t[1] = -1000;
        mat.t[2] = 0;
        mat.focal = 320;
        mat.cx = 256;
        mat.cy = 192;
        mat.near_z = 160;

        memset(&out, 0, sizeof(out));
        CHECK(gex_sky_emit(&sky, &mat, &out) == GEX_SKY_OK);
        printf("MAP7 sky (camara sintetica al sol): %zu triangulos\n",
               out.count);
        CHECK(out.count > 48u);
        for (i = 0; i < out.count; i++) {
            if (out.tris[i].texture >= 350u && out.tris[i].texture <= 363u) {
                sun++;
            }
        }
        CHECK(sun > 0u);
        gex_emit_output_free(&out);
    }

    /* AZTEC16 no trae lista BG. */
    {
        uint8_t *aztec_buffer = NULL;
        const uint8_t *aztec_image = NULL;
        size_t aztec_size = 0;

        if (read_level_image(AZTEC_PATH, &aztec_buffer, &aztec_image,
                             &aztec_size) == 0) {
            gex_sky aztec;

            CHECK(gex_sky_load(aztec_image, aztec_size, &aztec) ==
                  GEX_SKY_OK);
            CHECK(aztec.panel_count == 0u);
            free(aztec_buffer);
        }
    }

    free(buffer);
}

/* ---------------------------------------------------------------------------
 * Topologia de la rejilla 7x5 de cada panel BG de MAP7 (S-16).
 *
 * Los 48 triangulos de cada panel no son una lista suelta: forman 24 celdas
 * (2 triangulos por celda) de una rejilla de 7x5 vertices. La columna inicial
 * del banco no sigue el orden fila-mayor:
 *
 *   - paneles 0..9  (salvo el 3): fila-mayor, v = fila*5 + col;
 *   - paneles 10..15: la columna 0 va PRIMERO (v0..v6) y luego el resto
 *     fila-mayor (v7..v34);
 *   - panel 3: la columna 0 va AL FINAL (v28..v34) y el resto fila-mayor
 *     (v0..v27).
 *
 * El test no se limita a mirar el orden: para cada panel reconstruye las 24
 * celdas con las dos diagonales posibles, exige que los 48 triangulos reales
 * se usen exactamente una vez y que la unica disposicion valida sea la
 * esperada. Asi cualquier cambio de vertices en los datos o en el parseo se
 * detecta.
 * ------------------------------------------------------------------------- */

#define GRID_ROWS 7
#define GRID_COLS 5

static uint16_t grid_u16(const uint8_t *img, size_t off)
{
    return (uint16_t)(img[off] | ((uint16_t)img[off + 1u] << 8));
}

static uint32_t grid_u32(const uint8_t *img, size_t off)
{
    return (uint32_t)img[off] | ((uint32_t)img[off + 1u] << 8) |
           ((uint32_t)img[off + 2u] << 16) | ((uint32_t)img[off + 3u] << 24);
}

/* Clave canonica de un triangulo (vertices ordenados ascendente). Los indices
 * son < 1024, asi que caben 10 bits por vertice. */
static uint32_t grid_tri_key(uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t t;

    if (a > b) { t = a; a = b; b = t; }
    if (b > c) { t = b; b = c; c = t; }
    if (a > b) { t = a; a = b; b = t; }
    return ((uint32_t)a << 20) | ((uint32_t)b << 10) | (uint32_t)c;
}

/* Indice del vertice (fila, columna) segun la disposicion `kind`:
 * 0 = fila-mayor, 1 = columna 0 primero, 2 = columna 0 al final. */
static int grid_vertex(int kind, int row, int col)
{
    if (kind == 0) {
        return row * GRID_COLS + col;
    }
    if (kind == 1) {
        return (col == 0) ? row : GRID_ROWS + row * (GRID_COLS - 1) + (col - 1);
    }
    return (col == 0) ? GRID_ROWS * (GRID_COLS - 1) + row
                      : row * (GRID_COLS - 1) + (col - 1);
}

/* Busca los dos triangulos de una celda sin marcar nada si falta alguno. */
static int grid_take_pair(uint32_t *keys, uint8_t *used, size_t count,
                          uint32_t key0, uint32_t key1)
{
    size_t i;
    int a = -1;
    int b = -1;

    for (i = 0; i < count; i++) {
        if (!used[i] && keys[i] == key0) {
            a = (int)i;
            break;
        }
    }
    if (a < 0) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        if (!used[i] && (int)i != a && keys[i] == key1) {
            b = (int)i;
            break;
        }
    }
    if (b < 0) {
        return 0;
    }
    used[a] = 1u;
    used[b] = 1u;
    return 1;
}

static int grid_kind_matches(const gex_sky *sky, size_t panel_index, int kind)
{
    const gex_sky_panel *panel = &sky->panels[panel_index];
    uint32_t keys[GEX_SKY_MAX_POLYGONS];
    uint8_t used[GEX_SKY_MAX_POLYGONS];
    size_t count = 0;
    size_t p;
    int r, c;

    if (panel->polygon_count == 0u ||
        panel->polygon_count > GEX_SKY_MAX_POLYGONS) {
        return 0;
    }
    for (p = 0; p < panel->polygon_count; p++) {
        size_t off = (size_t)panel->polygon_offset + p * GEX_SKY_POLYGON_SIZE;
        uint32_t uv = grid_u32(sky->image, off + 0x08u);

        if (uv == 0u) {
            continue;
        }
        keys[count] = grid_tri_key(grid_u16(sky->image, off + 0x00u),
                                   grid_u16(sky->image, off + 0x02u),
                                   grid_u16(sky->image, off + 0x04u));
        used[count] = 0u;
        count++;
    }
    if (count != 48u) {
        return 0;
    }

    for (r = 0; r < GRID_ROWS - 1; r++) {
        for (c = 0; c < GRID_COLS - 1; c++) {
            uint16_t a = (uint16_t)grid_vertex(kind, r, c);
            uint16_t b = (uint16_t)grid_vertex(kind, r + 1, c);
            uint16_t cc = (uint16_t)grid_vertex(kind, r, c + 1);
            uint16_t d = (uint16_t)grid_vertex(kind, r + 1, c + 1);
            int ok;

            /* Las dos diagonales posibles del quad. */
            ok = grid_take_pair(keys, used, count, grid_tri_key(a, b, d),
                                grid_tri_key(a, d, cc));
            if (!ok) {
                ok = grid_take_pair(keys, used, count, grid_tri_key(a, b, cc),
                                    grid_tri_key(b, d, cc));
            }
            if (!ok) {
                return 0;
            }
        }
    }
    for (p = 0; p < count; p++) {
        if (!used[p]) {
            return 0;
        }
    }
    return 1;
}

static void test_map7_grid_topology(void)
{
    gex_sky sky;
    uint8_t *buffer = NULL;
    const uint8_t *image = NULL;
    size_t image_size = 0;
    size_t i;

    if (read_level_image(MAP7_PATH, &buffer, &image, &image_size) != 0) {
        printf("SKIP: no se encuentra %s\n", MAP7_PATH);
        return;
    }
    CHECK(gex_sky_load(image, image_size, &sky) == GEX_SKY_OK);
    CHECK(sky.panel_count == 16u);

    for (i = 0; i < sky.panel_count; i++) {
        int matches[3];
        int expected;
        int total;

        matches[0] = grid_kind_matches(&sky, i, 0);
        matches[1] = grid_kind_matches(&sky, i, 1);
        matches[2] = grid_kind_matches(&sky, i, 2);
        total = matches[0] + matches[1] + matches[2];

        /* Exactamente una disposicion explica los 48 triangulos. */
        CHECK(total == 1);

        if (i == 3u) {
            expected = 2;      /* columna 0 al final */
        } else if (i >= 10u) {
            expected = 1;      /* columna 0 primero */
        } else {
            expected = 0;      /* fila-mayor */
        }
        CHECK(matches[expected] == 1);
    }

    printf("MAP7 grid: 16 paneles con 24 celdas 7x5 verificadas\n");
    free(buffer);
}

int main(void)
{
    test_synthetic();
    test_map7();
    test_map7_grid_topology();

    printf("test_sky: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
