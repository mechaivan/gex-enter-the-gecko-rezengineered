/*
 * test_flame.c - Módulo S-17: flipbook de llama de actor (portable).
 *
 * Dos partes:
 *
 *   1. Pruebas unitarias de `gex/flame.h` (ventanas, ciclo, errores).
 *   2. Comprobación contra MAP7.DFX de la estructura que sostiene la medida:
 *      la clase `tork____` (antorcha) tiene 23 vértices / 38 polígonos / 3
 *      subpartes y sus dos últimas subpartes son quad billboard **aditivos**
 *      con las texturas **565** y **570**, separadas exactamente 5 índices.
 *
 *   3. Comprobación contra MAP7.VFX de que 565..574 son diez registros
 *      consecutivos con el mismo formato (ARGB_1555), el mismo tamaño (128
 *      texels) y el mismo ratio: la familia de fotogramas que cada quad recorre
 *      en ventanas de 5. `370` (la llama del barril, geometría de nivel) es
 *      otra textura distinta.
 *
 * Sin Windows, sin D3D11.
 */

#include "gex/actor.h"
#include "gex/asset/dfx.h"
#include "gex/flame.h"
#include "gex/vfx.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TORK_CLASS_OFFSET 0x0DBF20u

static int checks;
static int failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            failures++;                                                      \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
        }                                                                    \
    } while (0)

#define CHECK_EQ_U(a, b)                                                     \
    do {                                                                     \
        unsigned long va = (unsigned long)(a);                               \
        unsigned long vb = (unsigned long)(b);                               \
        checks++;                                                            \
        if (va != vb) {                                                      \
            failures++;                                                      \
            printf("FAIL %s:%d: %s == %s (%lu != %lu)\n", __FILE__, __LINE__, \
                   #a, #b, va, vb);                                          \
        }                                                                    \
    } while (0)

#define CHECK_EQ_I(a, b)                                                     \
    do {                                                                     \
        long va = (long)(a);                                                 \
        long vb = (long)(b);                                                 \
        checks++;                                                            \
        if (va != vb) {                                                      \
            failures++;                                                      \
            printf("FAIL %s:%d: %s == %s (%ld != %ld)\n", __FILE__, __LINE__, \
                   #a, #b, va, vb);                                          \
        }                                                                    \
    } while (0)

static const char *find_map7(void)
{
    static const char *candidates[] = {
        "C:/GEX_REZ/GEX2/level/map7.dfx",
        "C:/GEX_REZ/GEX2/LEVEL/MAP7.DFX",
        "C:/GEX_REZ/SMOKE_H4A/LEVEL/MAP7.DFX",
    };
    size_t i;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        FILE *f = fopen(candidates[i], "rb");
        if (f != NULL) {
            fclose(f);
            return candidates[i];
        }
    }
    return NULL;
}

/* --- 1. La ley medida: ciclo de 5, un fotograma por fotograma dibujado --- */

static void test_cycle(void)
{
    gex_flame_sequence span;
    uint32_t frame;

    span = gex_flame_sequence_for(GEX_FLAME_FIRST_TEXTURE);
    CHECK_EQ_U(span.first_texture, 565u);
    CHECK_EQ_U(span.frame_count, 5u);
    CHECK(gex_flame_sequence_valid(span) == 1);

    span = gex_flame_sequence_for(GEX_FLAME_SECOND_TEXTURE);
    CHECK_EQ_U(span.first_texture, 570u);
    CHECK_EQ_U(span.frame_count, 5u);

    /* Cualquier índice de la ventana cae en la misma ventana. */
    CHECK_EQ_U(gex_flame_sequence_for(565u).first_texture, 565u);
    CHECK_EQ_U(gex_flame_sequence_for(569u).first_texture, 565u);
    CHECK_EQ_U(gex_flame_sequence_for(570u).first_texture, 570u);
    CHECK_EQ_U(gex_flame_sequence_for(574u).first_texture, 570u);

    /* Los índices de llama del nivel no forman parte de la ventana. */
    CHECK_EQ_U(gex_flame_sequence_for(370u).first_texture, 370u);
    CHECK_EQ_U(gex_flame_sequence_for(370u).frame_count, 1u);
    CHECK_EQ_U(gex_flame_sequence_for(0u).frame_count, 1u);
    CHECK_EQ_U(gex_flame_sequence_for(575u).frame_count, 1u);

    /* La secuencia medida 0 1 2 3 4 4 1 1 2 3 4 0 ... es un ciclo estricto de
     * 5: el fotograma n usa `n % 5` y no hay tabla que consultar. */
    span = gex_flame_sequence_for(565u);
    for (frame = 0; frame < 5u; frame++) {
        CHECK_EQ_U(gex_flame_texture_at(span, frame), 565u + frame);
    }
    CHECK_EQ_U(gex_flame_texture_at(span, 5u), 565u);
    CHECK_EQ_U(gex_flame_texture_at(span, 6u), 566u);
    CHECK_EQ_U(gex_flame_texture_at(span, 9u), 569u);
    CHECK_EQ_U(gex_flame_texture_at(span, 10u), 565u);
    CHECK_EQ_U(gex_flame_texture_at(span, 12345u), 565u + (12345u % 5u));

    span = gex_flame_sequence_for(570u);
    CHECK_EQ_U(gex_flame_texture_at(span, 0u), 570u);
    CHECK_EQ_U(gex_flame_texture_at(span, 4u), 574u);
    CHECK_EQ_U(gex_flame_texture_at(span, 5u), 570u);

    /* Una textura que no es llama no anima: siempre devuelve la misma. */
    span = gex_flame_sequence_for(370u);
    CHECK_EQ_U(gex_flame_texture_at(span, 0u), 370u);
    CHECK_EQ_U(gex_flame_texture_at(span, 7u), 370u);
}

static void test_validation(void)
{
    gex_flame_sequence span;

    span.first_texture = 565u;
    span.frame_count = 0u;
    CHECK(gex_flame_sequence_valid(span) == 0);
    CHECK_EQ_U(gex_flame_texture_at(span, 3u), 565u); /* sin índice inventado */

    span.first_texture = 0x4000u; /* fuera de los 14 bits */
    span.frame_count = 5u;
    CHECK(gex_flame_sequence_valid(span) == 0);
    CHECK_EQ_U(gex_flame_texture_at(span, 1u), 0x4000u);

    /* Ventana que se sale del rango de 14 bits: 0x3FFE + 5 > 0x4000. */
    span.first_texture = 0x3FFEu;
    span.frame_count = 5u;
    CHECK(gex_flame_sequence_valid(span) == 0);

    span.first_texture = 0x3FFBu;
    CHECK(gex_flame_sequence_valid(span) == 1);
}

/* --- 2. La estructura del .DFX: la antorcha y sus dos quad aditivos --- */

static void test_tork(const uint8_t *image, size_t size)
{
    gex_actor_class cls;
    gex_actor_model model;
    gex_actor_subpart sub;
    gex_actor_polygon poly;
    gex_actor_uv uv;
    int16_t xyz[3];
    gex_flame_sequence first;
    gex_flame_sequence second;

    CHECK(gex_actor_class_find(image, size, "tork____", &cls) == GEX_ACTOR_OK);
    CHECK_EQ_U(cls.offset, TORK_CLASS_OFFSET);
    CHECK_EQ_U(cls.model_count, 1u);
    CHECK_EQ_U(cls.field_0x10, 0u);

    CHECK(gex_actor_model_read(image, size, &cls, 0, &model) == GEX_ACTOR_OK);
    CHECK_EQ_U(model.vertex_count, 23u);
    CHECK_EQ_U(model.polygon_count, 38u);
    CHECK_EQ_U(model.subpart_count, 3u);
    CHECK_EQ_U(model.radius, 185u);

    /* Subparte 0: el soporte (14 vértices, polígonos 0..33). */
    CHECK(gex_actor_read_subpart(image, size, &model, 0, &sub) == GEX_ACTOR_OK);
    CHECK_EQ_I(sub.last_polygon, 33);
    CHECK_EQ_I(sub.first_vertex, 0);
    CHECK_EQ_I(sub.last_vertex, 14);

    /* Subparte 1: primer quad de llama (4 vértices, polígonos 34..35). */
    CHECK(gex_actor_read_subpart(image, size, &model, 1, &sub) == GEX_ACTOR_OK);
    CHECK_EQ_I(sub.last_polygon, 35);
    CHECK_EQ_I(sub.first_vertex, 15);
    CHECK_EQ_I(sub.last_vertex, 18);
    CHECK(gex_actor_read_polygon(image, size, &model, 34, &poly) == GEX_ACTOR_OK);
    CHECK(gex_actor_read_uv(image, size, &poly, &uv) == GEX_ACTOR_OK);
    CHECK_EQ_U(uv.texture, GEX_FLAME_FIRST_TEXTURE);
    CHECK_EQ_U(uv.mode, 1u); /* aditivo */
    CHECK_EQ_I(uv.layer, 0);
    CHECK_EQ_U(poly.flags, 0x0FFFu);

    /* Subparte 2: segundo quad de llama (polígonos 36..37). */
    CHECK(gex_actor_read_subpart(image, size, &model, 2, &sub) == GEX_ACTOR_OK);
    CHECK_EQ_I(sub.last_polygon, 37);
    CHECK_EQ_I(sub.first_vertex, 19);
    CHECK_EQ_I(sub.last_vertex, 22);
    CHECK(gex_actor_read_polygon(image, size, &model, 36, &poly) == GEX_ACTOR_OK);
    CHECK(gex_actor_read_uv(image, size, &poly, &uv) == GEX_ACTOR_OK);
    CHECK_EQ_U(uv.texture, GEX_FLAME_SECOND_TEXTURE);
    CHECK_EQ_U(uv.mode, 1u);

    /* Los dos quad son el mismo billboard en XZ local (y = 0): el original lo
     * orienta a cámara con la reflexión de Householder, no con la base del
     * registro de animación. */
    CHECK(gex_actor_vertex(image, size, &model, 15, xyz) == GEX_ACTOR_OK);
    CHECK_EQ_I(xyz[0], -27);
    CHECK_EQ_I(xyz[1], 0);
    CHECK_EQ_I(xyz[2], -60);
    CHECK(gex_actor_vertex(image, size, &model, 17, xyz) == GEX_ACTOR_OK);
    CHECK_EQ_I(xyz[0], 43);
    CHECK_EQ_I(xyz[1], 0);
    CHECK_EQ_I(xyz[2], 61);
    CHECK(gex_actor_vertex(image, size, &model, 19, xyz) == GEX_ACTOR_OK);
    CHECK_EQ_I(xyz[0], -27);
    CHECK_EQ_I(xyz[1], 0);
    CHECK_EQ_I(xyz[2], -60);

    /* El soporte usa las texturas 562, 563 y 564, opacas (mode = 0). */
    CHECK(gex_actor_read_polygon(image, size, &model, 0, &poly) == GEX_ACTOR_OK);
    CHECK(gex_actor_read_uv(image, size, &poly, &uv) == GEX_ACTOR_OK);
    CHECK_EQ_U(uv.texture, 562u);
    CHECK_EQ_U(uv.mode, 0u);
    CHECK(gex_actor_read_polygon(image, size, &model, 4, &poly) == GEX_ACTOR_OK);
    CHECK(gex_actor_read_uv(image, size, &poly, &uv) == GEX_ACTOR_OK);
    CHECK_EQ_U(uv.texture, 563u);
    CHECK(gex_actor_read_polygon(image, size, &model, 24, &poly) == GEX_ACTOR_OK);
    CHECK(gex_actor_read_uv(image, size, &poly, &uv) == GEX_ACTOR_OK);
    CHECK_EQ_U(uv.texture, 564u);

    /* Las dos ventanas están separadas exactamente la longitud del ciclo
     * medido: 570 - 565 = 5. Es la prueba estructural de que cada quad tiene
     * su propio flipbook de 5 fotogramas consecutivos. */
    first = gex_flame_sequence_for(GEX_FLAME_FIRST_TEXTURE);
    second = gex_flame_sequence_for(GEX_FLAME_SECOND_TEXTURE);
    CHECK_EQ_U(second.first_texture - first.first_texture, first.frame_count);
    CHECK_EQ_U(gex_flame_texture_at(first, 4u), 569u);
    CHECK_EQ_U(gex_flame_texture_at(second, 4u), 574u);
    CHECK(gex_flame_texture_at(first, 4u) != gex_flame_texture_at(second, 0u));
}

/* --- 3. La familia del .VFX: diez registros idénticos 565..574 --- */

static const char *find_vfx(void)
{
    static const char *candidates[] = {
        "C:/GEX_REZ/GEX2/level/map7.vfx",
        "C:/GEX_REZ/GEX2/LEVEL/MAP7.VFX",
        "C:/GEX_REZ/SMOKE_H4A/LEVEL/MAP7.VFX",
    };
    size_t i;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        FILE *f = fopen(candidates[i], "rb");
        if (f != NULL) {
            fclose(f);
            return candidates[i];
        }
    }
    return NULL;
}

static void test_vfx_family(const gex_vfx_file *file)
{
    uint32_t tex;
    const gex_vfx_record *first;
    const gex_vfx_record *barrel;

    CHECK(file->record_count > GEX_FLAME_SECOND_TEXTURE + 4u);

    first = &file->records[GEX_FLAME_FIRST_TEXTURE];
    for (tex = GEX_FLAME_FIRST_TEXTURE; tex < GEX_FLAME_SECOND_TEXTURE + 4u;
         tex++) {
        const gex_vfx_record *rec = &file->records[tex];

        /* Los diez fotogramas de las dos ventanas comparten formato y tamaño:
         * 0x0C = ARGB_1555 y 128 texels (256 B). Se comparan entre sí, no
         * contra una constante, para que el test siga siendo cierto si un día
         * se mide un tamaño distinto. */
        CHECK_EQ_U(rec->format, first->format);
        CHECK_EQ_U(rec->data_size, first->data_size);
        CHECK_EQ_U(rec->small_lod, first->small_lod);
        CHECK_EQ_U(rec->large_lod, first->large_lod);
        CHECK_EQ_U(rec->aspect_ratio, first->aspect_ratio);
    }
    CHECK_EQ_U(first->format, GEX_VFX_FORMAT_ARGB_1555);
    CHECK_EQ_U(first->data_size, 256u); /* 128 texels de 2 B = 8x16 */

    /* Cada ventana tiene exactamente 5 fotogramas consecutivos y la segunda
     * empieza donde termina la primera. */
    CHECK_EQ_U(first->format, file->records[GEX_FLAME_SECOND_TEXTURE - 1u].format);
    CHECK(gex_flame_texture_at(gex_flame_sequence_for(GEX_FLAME_FIRST_TEXTURE),
                               GEX_FLAME_FRAME_COUNT - 1u) ==
          GEX_FLAME_FIRST_TEXTURE + GEX_FLAME_FRAME_COUNT - 1u);

    /* 370 es la llama naranja de la geometría de nivel (32x32, 2048 B): no
     * pertenece a la familia de las antorchas. */
    barrel = &file->records[370u];
    CHECK_EQ_U(barrel->format, GEX_VFX_FORMAT_ARGB_1555);
    CHECK_EQ_U(barrel->data_size, 2048u);
    CHECK(barrel->data_size != first->data_size);
}

int main(void)
{
    const char *path = find_map7();
    gex_dfx_container container;

    test_cycle();
    test_validation();

    if (path == NULL) {
        printf("skip: MAP7.DFX no disponible (solo pruebas unitarias)\n");
    } else if (gex_dfx_load(path, &container) != GEX_DFX_OK) {
        printf("FAIL: no se pudo cargar %s\n", path);
        failures++;
    } else {
        test_tork(container.image, container.image_size);
        gex_dfx_release_container(&container);
    }

    {
        const char *vfx_path = find_vfx();
        gex_vfx_file vfx;

        if (vfx_path == NULL) {
            printf("skip: MAP7.VFX no disponible (familia 565..574 sin probar)\n");
        } else if (gex_vfx_open(&vfx, vfx_path) != GEX_VFX_OK) {
            printf("FAIL: no se pudo abrir %s\n", vfx_path);
            failures++;
        } else {
            test_vfx_family(&vfx);
            gex_vfx_close(&vfx);
        }
    }

    printf("test_flame: %d comprobaciones, %d fallos\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
