/*
 * test_actor_scene.c - capa de actores dinamicos del menu de MAP7 (S-18).
 *
 * Comprueba contra MAP7.DFX, con la camara real de la trayectoria:
 *
 *   1. La capa se construye con las cuatro clases medidas y sus recuentos:
 *      anfitrion `tuxgex2_` 615 poligonos, 4 lamparas `slim____` 380,
 *      2 antorchas `tork____` 76 y OVNI `dork____` 186; 280 muestras de
 *      orbita.
 *   2. El reloj: antes del fotograma 414 (primera muestra dibujada por el
 *      trazador) no se emite ningun triangulo de actor; en el 414 aparecen
 *      los 1257 y el OVNI queda visible.
 *   3. El ancla reconstruida del anfitrion: tras el menu (fotograma 428) sus
 *      triangulos proyectados tienen los pies en y ~= 364 y cubren x ~= 480,
 *      el ancla medida sobre la referencia.
 *   4. El hueco medido del OVNI: en el fotograma 704 (fin del primer tramo)
 *      el OVNI no se emite y quedan 1071 triangulos.
 *   5. El flipbook de las antorchas: con una camara que mira a la antorcha,
 *      el fotograma 414 usa las texturas 565 y 570 y el 415 las 566 y 571.
 *   6. S-33: el reproductor original de clips del anfitrion: planificacion
 *      BP->(ranura, fotograma), poses exactas en fotogramas clave (410/443 =
 *      pose estatica medida = clip 0 frame 17; 428 = clip 0 frame 2; 382 =
 *      clip 1 frame 18 = pose de orig_ref.png), raiz constante, cache y
 *      aislamiento de lamparas/antorchas/OVNI.
 *
 * Si MAP7.DFX no esta, el test se salta (igual que el resto de la suite).
 */

#include "gex/actor.h"
#include "gex/actor_light.h"
#include "gex/actor_scene.h"
#include "gex/camera.h"
#include "gex/geometry.h"
#include "gex/scene_level.h"
#include "../src/scene/actor_pose_gex.h"

#include <stdio.h>
#include <string.h>

#ifdef GEX_ACTOR_SCENE_TEST
extern uint32_t gex_actor_scene_test_payload_color(uint32_t payload);
extern int gex_actor_scene_test_host_anim(uint32_t frame, uint16_t *slot,
                                          uint16_t *clip_frame, int16_t *m_out,
                                          int32_t *p_out);
#endif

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
        unsigned long long va = (unsigned long long)(a);                     \
        unsigned long long vb = (unsigned long long)(b);                     \
        checks++;                                                            \
        if (va != vb) {                                                      \
            failures++;                                                      \
            printf("FAIL %s:%d: %s = %llu, esperado %llu\n", __FILE__,       \
                   __LINE__, #a, va, vb);                                    \
        }                                                                    \
    } while (0)

#define CHECK_EQ_I(a, b)                                                     \
    do {                                                                     \
        long long va = (long long)(a);                                       \
        long long vb = (long long)(b);                                       \
        checks++;                                                            \
        if (va != vb) {                                                      \
            failures++;                                                      \
            printf("FAIL %s:%d: %s = %lld, esperado %lld\n", __FILE__,       \
                   __LINE__, #a, va, vb);                                    \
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

static int has_texture(const uint16_t *list, size_t n, uint16_t texture)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (list[i] == texture) {
            return 1;
        }
    }
    return 0;
}

/* ======================================================================
 * S-26: orden de canales del payload de color de los actores.
 *
 * S-25 demostro que el motor guarda el color como 0x00BBGGRR (byte 0 = R,
 * byte 1 = G, byte 2 = B). La comprobacion va en dos niveles:
 *
 *   - decodificacion: `actor_payload_color` produce el AARRGGBB de emision
 *     a la mitad, incluidos los limites y los canales iguales o cero;
 *   - pipeline completo: los 615 triangulos del anfitrion pasan por
 *     `gex_geometry_build`, cuya tabla min(2*c,255) debe devolver el color
 *     del motor; ademas, los colores permutados (la lectura R/B
 *     equivocada) NO pueden aparecer.
 * ====================================================================== */

typedef struct payload_case {
    uint32_t payload;
    uint8_t  r, g, b;          /* color del motor */
    unsigned n;                /* poligonos del grupo en el anfitrion */
} payload_case;

static const payload_case kPayloadGroups[7] = {
    {0x301FBAE1u, 225, 186,  31, 255},  /* naranja: manos, pies, antebrazos */
    {0x301F9000u,   0, 144,  31, 146},  /* verde: piel */
    {0x309B6800u,   0, 104, 155,  54},  /* azul: hocico y manos */
    {0x300000ACu, 172,   0,   0,  20},  /* rojo */
    {0x3088004Fu,  79,   0, 136,  14},  /* violeta */
    {0x303636BEu, 190,  54,  54,   9},  /* rojo */
    {0x305F5FBBu, 187,  95,  95,   8},  /* rosa */
};

static uint32_t expect_emission_color(uint8_t r, uint8_t g, uint8_t b)
{
    return 0xFF000000u | ((uint32_t)(r / 2u) << 16) |
           ((uint32_t)(g / 2u) << 8) | (uint32_t)(b / 2u);
}

static void check_payload_decode(void)
{
#ifdef GEX_ACTOR_SCENE_TEST
    /* Limites y canales iguales o cero. El byte alto (0x30 o 0x00) no es
     * alfa: la emision siempre queda opaca (0xFF). */
    static const struct {
        uint32_t payload;
        uint32_t expected;
    } edges[] = {
        {0x00000000u, 0xFF000000u},  /* negro */
        {0x00FFFFFFu, 0xFF7F7F7Fu},  /* blanco: 255 -> 127 */
        {0x00123456u, 0xFF2B1A09u},  /* R=0x56 G=0x34 B=0x12 */
        {0x00808080u, 0xFF404040u},  /* canales iguales */
        {0x000000FFu, 0xFF7F0000u},  /* byte 0 = R */
        {0x0000FF00u, 0xFF007F00u},  /* byte 1 = G */
        {0x00FF0000u, 0xFF00007Fu},  /* byte 2 = B */
    };
    size_t i;

    for (i = 0; i < sizeof(kPayloadGroups) / sizeof(kPayloadGroups[0]); i++) {
        const payload_case *g = &kPayloadGroups[i];
        CHECK_EQ_U(gex_actor_scene_test_payload_color(g->payload),
                   expect_emission_color(g->r, g->g, g->b));
    }
    for (i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
        CHECK_EQ_U(gex_actor_scene_test_payload_color(edges[i].payload),
                   edges[i].expected);
    }
    /* Detector directo de la inversion R/B: 0x00FF0000 es AZUL en el motor
     * y 0x000000FF es ROJO. */
    CHECK_EQ_U((gex_actor_scene_test_payload_color(0x00FF0000u) >> 16) & 0xFFu,
               0u);
    CHECK_EQ_U((gex_actor_scene_test_payload_color(0x000000FFu) >> 16) & 0xFFu,
               127u);
#endif
}

/* ======================================================================
 * S-31: iluminacion Q12 por vertice del anfitrion
 *
 * S-33: los 506 planos llevan payload crudo como base y flag VERTEX_LIT
 * (saltan la tabla); los 109 texturados llevan base real [UV+0xC] = 0x808080
 * y pasan por la tabla min(2c,255) tras Q12. Lamparas, antorchas, OVNI y
 * nivel conservan la ruta antigua.
 * ====================================================================== */

static const int16_t kS31Pose0[9] = {
    -2559, 3197, 0,
    -3197, -2559, 0,
    0, 0, 4096
};

static int s31_load_host_light(const gex_scene_level *scene,
                               gex_actor_light *light)
{
    int16_t rot[9];
    gex_actor_attached_light attached;

    gex_actor_light_rotation_from_pose(kS31Pose0, rot);
    gex_actor_light_host_attached(&attached);
    return gex_actor_light_load(scene->container.image,
                                scene->container.image_size, 0u, rot,
                                &attached, light);
}

static int s31_host_model(const gex_scene_level *scene,
                          gex_actor_model *model)
{
    gex_actor_class cls;

    if (gex_actor_class_find(scene->container.image,
                             scene->container.image_size, "tuxgex2_",
                             &cls) != GEX_ACTOR_OK) {
        return 0;
    }
    return gex_actor_model_read(scene->container.image,
                                scene->container.image_size, &cls, 0,
                                model) == GEX_ACTOR_OK;
}

/* Color esperado de un triangulo del anfitrion (indice `pi` del modelo) con
 * la formula Q12 y datos leidos del .DFX: normal +6 de cada vertice, base
 * plana cruda o base texturada real [UV+0xC] == 0x808080 (S-33). El color
 * devuelto es el Q12; en los texturados `geometry.c` aplica despues la tabla
 * min(2c,255), mientras que los planos la saltan con VERTEX_LIT. */
static int s31_expected_host_triangle(const gex_scene_level *scene,
                                      const gex_actor_model *model,
                                      uint32_t pi,
                                      const gex_actor_light *light,
                                      uint32_t color[3], uint8_t base[3],
                                      int *textured)
{
    const uint8_t *image = scene->container.image;
    size_t size = scene->container.image_size;
    gex_actor_polygon poly;
    const int16_t *normals[3];
    uint8_t rgb[3][3];
    int k;

    if (gex_actor_read_polygon(image, size, model, pi, &poly) !=
        GEX_ACTOR_OK) {
        return 0;
    }
    *textured = gex_actor_polygon_textured(image, size, &poly);
    if (*textured) {
        gex_actor_uv uv;
        uint8_t real_base[3];
        if (gex_actor_read_uv(image, size, &poly, &uv) != GEX_ACTOR_OK ||
            gex_actor_read_uv_base(image, size, &poly, real_base) !=
                GEX_ACTOR_OK) {
            return 0;
        }
        if (real_base[0] != 128u || real_base[1] != 128u ||
            real_base[2] != 128u) {
            return 0;
        }
        /* S-33: base real [UV+0xC] = 0x808080 (sin tinte S-28). */
        base[0] = real_base[0];
        base[1] = real_base[1];
        base[2] = real_base[2];
    } else {
        /* Payload plano crudo 0x00BBGGRR: byte 0 R, 1 G, 2 B. */
        base[0] = (uint8_t)(poly.uv_ptr & 0xFFu);
        base[1] = (uint8_t)((poly.uv_ptr >> 8) & 0xFFu);
        base[2] = (uint8_t)((poly.uv_ptr >> 16) & 0xFFu);
    }
    for (k = 0; k < 3; k++) {
        uint8_t ni;
        if (gex_actor_vertex_normal(image, size, model, poly.vtx[k],
                                    &ni) != GEX_ACTOR_OK) {
            return 0;
        }
        normals[k] = gex_actor_light_normal(ni);
        if (normals[k] == NULL) {
            return 0;
        }
    }
    if (!gex_actor_light_shade(light, normals[0], normals[1], normals[2],
                               base, rgb)) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        color[k] = 0xFF000000u | ((uint32_t)rgb[k][0] << 16) |
                   ((uint32_t)rgb[k][1] << 8) | (uint32_t)rgb[k][2];
    }
    return 1;
}

static uint8_t s31_table(uint8_t c)
{
    unsigned v = (unsigned)c * 2u;
    return (uint8_t)(v > 255u ? 255u : v);
}

static void check_host_color_pipeline(const gex_scene_level *scene)
{
    static const struct { uint32_t payload; unsigned n; } groups[7] = {
        {0x301FBAE1u, 255u}, {0x301F9000u, 146u}, {0x309B6800u, 54u},
        {0x300000ACu, 20u},  {0x3088004Fu, 14u},  {0x303636BEu, 9u},
        {0x305F5FBBu, 8u},
    };
    const size_t base_off = scene->emit.count - scene->actor_triangles;
    gex_actor_model model;
    gex_actor_light light;
    gex_emit_output host;
    gex_geometry geom;
    uint32_t expected[615u * 3u];
    size_t i, flat = 0, textured = 0, mismatch = 0, bad_flag = 0;
    size_t distinct_tris = 0, flat_table_would_change = 0, unmatched = 0;
    size_t textured_table = 0, flat_bypass = 0, bad_alpha = 0;
    unsigned group_count[7] = {0};
    int max_r = 0, max_g = 0, max_b = 0;
    size_t gv;

    CHECK(s31_host_model(scene, &model));
    CHECK_EQ_U(model.polygon_count, 615u);
    CHECK_EQ_U(s31_load_host_light(scene, &light), 1);

    /* S-31: cobertura de normales del anfitrion sobre sus 334 vertices:
     * 166 indices distintos, maximo 241 y ninguno fuera de la tabla de 244. */
    {
        uint64_t seen[4] = {0, 0, 0, 0};
        unsigned distinct = 0, out_of_range = 0, max_ni = 0;
        uint32_t vi;
        for (vi = 0; vi < model.vertex_count; vi++) {
            uint8_t ni = 0xFFu;
            if (gex_actor_vertex_normal(scene->container.image,
                                        scene->container.image_size,
                                        &model, vi, &ni) != GEX_ACTOR_OK ||
                ni >= GEX_ACTOR_LIGHT_NORMAL_COUNT) {
                out_of_range++;
                continue;
            }
            if ((seen[ni >> 6] & (1ull << (ni & 63u))) == 0) {
                seen[ni >> 6] |= (uint64_t)1u << (ni & 63u);
                distinct++;
            }
            if ((unsigned)ni > max_ni) {
                max_ni = ni;
            }
        }
        printf("S-31 normales anfitrion: vertices=%u indices_distintos=%u "
               "max=%u fuera_rango=%u\n", (unsigned)model.vertex_count,
               distinct, max_ni, out_of_range);
        CHECK_EQ_U(model.vertex_count, 334u);
        CHECK_EQ_U(distinct, 166u);
        CHECK_EQ_U(max_ni, 241u);
        CHECK_EQ_U(out_of_range, 0u);
    }

    for (i = 0; i < 615u; i++) {
        uint32_t want[3];
        uint8_t base[3] = {0, 0, 0};
        int tex = 0;
        const gex_emit_triangle *tri = &scene->emit.tris[base_off + i];
        int k;

        CHECK(s31_expected_host_triangle(scene, &model, (uint32_t)i,
                                         &light, want, base, &tex));
        if (tex) {
            textured++;
            CHECK(tri->texture != GEX_ACTOR_NO_TEXTURE);
        } else {
            flat++;
            CHECK(tri->texture == GEX_ACTOR_NO_TEXTURE);
        }
        for (k = 0; k < 3; k++) {
            uint8_t r = (uint8_t)((want[k] >> 16) & 0xFFu);
            uint8_t g = (uint8_t)((want[k] >> 8) & 0xFFu);
            uint8_t b = (uint8_t)(want[k] & 0xFFu);
            /* S-33: los planos saltan la tabla (VERTEX_LIT); los texturados
             * conservan la tabla min(2c,255) sobre el color Q12. */
            if (tex) {
                expected[i * 3u + (size_t)k] =
                    0xFF000000u | ((uint32_t)s31_table(r) << 16) |
                    ((uint32_t)s31_table(g) << 8) | (uint32_t)s31_table(b);
            } else {
                expected[i * 3u + (size_t)k] = want[k];
            }
            if (tri->color[k] != want[k]) {
                mismatch++;
            }
            if ((tri->color[k] >> 24) != 0xFFu) {
                bad_alpha++;
            }
        }
        /* Flag VERTEX_LIT: obligatorio en los 506 planos, ausente en los 109
         * texturados (que deben pasar por la tabla en geometry.c). */
        if (tex) {
            if (tri->flags & GEX_EMIT_F_VERTEX_LIT) {
                bad_flag++;
            }
        } else {
            if ((tri->flags & GEX_EMIT_F_VERTEX_LIT) == 0u) {
                bad_flag++;
            }
        }
        if (tri->color[0] != tri->color[1] ||
            tri->color[1] != tri->color[2]) {
            distinct_tris++;
        }
        if (!tex) {
            for (k = 0; k < 7; k++) {
                if (base[0] == (uint8_t)(groups[k].payload & 0xFFu) &&
                    base[1] == (uint8_t)((groups[k].payload >> 8) & 0xFFu) &&
                    base[2] == (uint8_t)((groups[k].payload >> 16) & 0xFFu)) {
                    group_count[k]++;
                }
            }
        }
    }
    printf("S-33 anfitrion: planos=%u texturados=%u con_3_colores_distintos=%u "
           "discrepancias_Q12=%u flag_incorrecto=%u alfa_malo=%u\n",
           (unsigned)flat, (unsigned)textured, (unsigned)distinct_tris,
           (unsigned)mismatch, (unsigned)bad_flag, (unsigned)bad_alpha);
    CHECK_EQ_U(flat, 506u);
    CHECK_EQ_U(textured, 109u);
    CHECK_EQ_U(mismatch, 0u);
    CHECK_EQ_U(bad_flag, 0u);
    CHECK_EQ_U(bad_alpha, 0u);
    CHECK(distinct_tris > 0u);
    for (i = 0; i < 7u; i++) {
        printf("S-31 payload 0x%08X: triangulos=%u\n",
               (unsigned)groups[i].payload, (unsigned)group_count[i]);
        CHECK_EQ_U(group_count[i], groups[i].n);
    }

    /* Una sola pasada de iluminacion: el ejemplo de piel (S-30) da
     * (124,56,8); aplicarle otra vez la formula cambia el color. */
    {
        int16_t n_ex[3] = {3193, -2269, -1194};
        uint8_t base_ex[3] = {225, 186, 31};
        uint8_t once[3], twice[3];
        CHECK_EQ_I(gex_actor_light_shade_vertex(&light, n_ex, base_ex, once),
                   1);
        CHECK_EQ_I(gex_actor_light_shade_vertex(&light, n_ex, once, twice),
                   1);
        CHECK(once[0] == 124 && once[1] == 56 && once[2] == 8);
        CHECK(memcmp(once, twice, 3) != 0);
    }

    /* Pipeline completo (S-33): los planos llevan flag 0x20 y saltan
     * min(2c,255); los texturados NO llevan flag y la tabla se aplica una
     * vez sobre su color Q12 (base 0x808080), como en el original. El alfa
     * sigue siendo 0xFF en todos. Los planos nunca superan el maximo de su
     * base (225,186,155); los texturados pueden subir hasta 255 por la tabla. */
    memset(&host, 0, sizeof(host));
    host.tris = scene->emit.tris + base_off;
    host.count = 615u;
    host.capacity = 615u;
    CHECK(gex_geometry_build(&host, &geom) == GEX_GEOM_OK);
    for (gv = 0; gv < geom.vertex_count; gv++) {
        const gex_vertex *v = &geom.vertices[gv];
        size_t e;
        int found = 0, is_textured;
        uint8_t r = (uint8_t)((v->color >> 16) & 0xFFu);
        uint8_t g = (uint8_t)((v->color >> 8) & 0xFFu);
        uint8_t b = (uint8_t)(v->color & 0xFFu);
        is_textured = (v->flags & GEX_EMIT_F_VERTEX_LIT) == 0u;
        if ((v->color >> 24) != 0xFFu) {
            bad_flag++;
        }
        for (e = 0; e < 615u * 3u; e++) {
            if (v->color == expected[e]) {
                found = 1;
                break;
            }
        }
        if (!found) {
            unmatched++;
        }
        if (is_textured) {
            if (s31_table(r) != r || s31_table(g) != g ||
                s31_table(b) != b) {
                textured_table++;
            }
        } else {
            flat_bypass++;
            if (s31_table(r) != r || s31_table(g) != g ||
                s31_table(b) != b) {
                flat_table_would_change++;
            }
            if ((int)r > max_r) max_r = r;
            if ((int)g > max_g) max_g = g;
            if ((int)b > max_b) max_b = b;
        }
    }
    printf("S-33 pipeline: vertices=%u sin_coincidencia=%u "
           "planos_vertices=%u planos_con_bypass_efectivo=%u "
           "texturados_con_tabla_efectiva=%u max_rgb_planos=(%d,%d,%d)\n",
           (unsigned)geom.vertex_count, (unsigned)unmatched,
           (unsigned)flat_bypass, (unsigned)flat_table_would_change,
           (unsigned)textured_table, max_r, max_g, max_b);
    CHECK(geom.vertex_count > 0u);
    CHECK_EQ_U(unmatched, 0u);
    CHECK(flat_bypass > 0u);
    CHECK(textured_table > 0u);
    CHECK(flat_table_would_change > 0u);
    CHECK_EQ_U(bad_flag, 0u);
    CHECK(max_r <= 225);
    CHECK(max_g <= 186);
    CHECK(max_b <= 155);
    gex_geometry_free(&geom);
}

/* S-33: base real de los texturados del anfitrion.
 *
 * S-32 demostro que el original usa [UV+0xC] = 0x808080 como base de los 109
 * texturados y aplica la tabla min(2c,255) despues de la iluminacion Q12; el
 * tinte S-28 (198,114,132) queda retirado. Aqui se valida que la base leida
 * coincide con 0x808080, que el color Q12 emitido coincide con la formula y
 * que la tabla se aplica una vez en geometry.c a esos texturados. El resto de
 * actores y el nivel siguen sin flag iluminado, sin tinte y con su emision
 * antigua. */
static void check_host_tint(const gex_scene_level *scene)
{
    static const uint8_t kBase[3] = {128u, 128u, 128u};
    const size_t base_off = scene->emit.count - scene->actor_triangles;
    static const uint32_t kLegacyTint = 0xFF633942u;
    static const uint32_t kWrongTint = 0xFFC6D284u;
    gex_actor_model model;
    gex_actor_light light;
    size_t i, textured = 0, base_ok = 0, match = 0, bad = 0;
    size_t others = 0, others_lit = 0, others_tinted = 0;
    size_t others_textured = 0, others_white = 0;
    size_t others_flat = 0, others_flat_bad = 0, level_lit = 0;
    size_t host_legacy = 0, host_textured_lit = 0;

    CHECK(s31_host_model(scene, &model));
    CHECK_EQ_U(s31_load_host_light(scene, &light), 1);

    for (i = 0; i < 615u; i++) {
        uint32_t want[3];
        uint8_t base[3] = {0, 0, 0};
        int tex = 0, k, ok = 1;
        CHECK(s31_expected_host_triangle(scene, &model, (uint32_t)i,
                                         &light, want, base, &tex));
        if (!tex) {
            continue;
        }
        textured++;
        if (base[0] == kBase[0] && base[1] == kBase[1] &&
            base[2] == kBase[2]) {
            base_ok++;
        }
        if (scene->emit.tris[base_off + i].flags &
            GEX_EMIT_F_VERTEX_LIT) {
            host_textured_lit++;
        }
        for (k = 0; k < 3; k++) {
            uint32_t c = scene->emit.tris[base_off + i].color[k];
            if (c == kLegacyTint || c == kWrongTint) {
                host_legacy++;
            }
            if (c != want[k]) {
                ok = 0;
            }
        }
        if (ok) {
            match++;
        } else {
            bad++;
        }
    }
    printf("S-33 texturados anfitrion: total=%u base_128_128_128=%u "
           "coinciden_Q12=%u discrepancias=%u con_flag_iluminado=%u "
           "color_tinte_legacy=%u\n",
           (unsigned)textured, (unsigned)base_ok, (unsigned)match,
           (unsigned)bad, (unsigned)host_textured_lit,
           (unsigned)host_legacy);
    CHECK_EQ_U(textured, 109u);
    CHECK_EQ_U(base_ok, 109u);
    CHECK_EQ_U(match, 109u);
    CHECK_EQ_U(bad, 0u);
    CHECK_EQ_U(host_textured_lit, 0u);
    CHECK_EQ_U(host_legacy, 0u);

    /* Aislamiento: fuera del anfitrion nada usa la ruta iluminada y la
     * emision antigua queda exactamente como estaba (texturados blancos,
     * planos con el color a la mitad y los tres vertices iguales). */
    for (i = 0; i < scene->emit.count; i++) {
        const gex_emit_triangle *tri = &scene->emit.tris[i];
        int k;
        if (i >= base_off && i < base_off + 615u) {
            continue;
        }
        if (i < base_off) {
            if (tri->flags & GEX_EMIT_F_VERTEX_LIT) {
                level_lit++;
            }
            continue;
        }
        others++;
        if (tri->flags & GEX_EMIT_F_VERTEX_LIT) {
            others_lit++;
        }
        for (k = 0; k < 3; k++) {
            if (tri->color[k] == kLegacyTint || tri->color[k] == kWrongTint) {
                others_tinted++;
            }
        }
        if (tri->texture != GEX_ACTOR_NO_TEXTURE) {
            others_textured++;
            if (tri->color[0] == 0xFFFFFFFFu &&
                tri->color[1] == 0xFFFFFFFFu &&
                tri->color[2] == 0xFFFFFFFFu) {
                others_white++;
            }
        } else {
            others_flat++;
            if (tri->color[0] != tri->color[1] ||
                tri->color[1] != tri->color[2]) {
                others_flat_bad++;
            }
            for (k = 0; k < 3; k++) {
                uint32_t c = tri->color[k];
                if ((c >> 24) != 0xFFu || ((c >> 16) & 0xFFu) > 0x7Fu ||
                    ((c >> 8) & 0xFFu) > 0x7Fu || (c & 0xFFu) > 0x7Fu) {
                    others_flat_bad++;
                }
            }
        }
    }
    printf("S-33 aislamiento: ajenos=%u con_flag_iluminado=%u "
           "con_tinte_anfitrion=%u texturados_ajenos=%u blancos=%u "
           "planos_ajenos=%u planos_raros=%u nivel_con_flag=%u\n",
           (unsigned)others, (unsigned)others_lit,
           (unsigned)others_tinted, (unsigned)others_textured,
           (unsigned)others_white, (unsigned)others_flat,
           (unsigned)others_flat_bad, (unsigned)level_lit);
    CHECK_EQ_U(others, 1257u - 615u);
    CHECK_EQ_U(others_lit, 0u);
    CHECK_EQ_U(others_tinted, 0u);
    CHECK_EQ_U(level_lit, 0u);
    CHECK(others_textured > 0u);
    CHECK_EQ_U(others_white, others_textured);
    CHECK(others_flat > 0u);
    CHECK_EQ_U(others_flat_bad, 0u);
}

static void check_flipbook(gex_actor_scene *actors, uint32_t frame,
                           uint16_t first, uint16_t second)
{
    gex_camera cam;
    gex_cam_emit_matrix cm;
    gex_emit_matrix mat;
    gex_emit_output out;
    size_t i;
    int found_first = 0;
    int found_second = 0;

    memset(&out, 0, sizeof(out));
    gex_scene_reference_camera(&cam);
    cam.pos[0] = 4098;
    cam.pos[1] = 585;
    cam.pos[2] = 1200;
    {
        int16_t target[3] = {4098, 585, 384};
        gex_cam_look_at(cam.euler, cam.pos, target);
    }
    gex_cam_update(&cam);
    CHECK(gex_cam_build_emit_matrix(&cam, &cm) == 0);
    memcpy(mat.m, cm.m, sizeof(mat.m));
    memcpy(mat.t, cm.t, sizeof(mat.t));
    mat.focal = 320;
    mat.cx = 256;
    mat.cy = 192;
    mat.near_z = 160;

    CHECK(gex_actor_scene_emit(actors, &mat, frame, 0, &out) == GEX_EMIT_OK);
    for (i = 0; i < out.count; i++) {
        const gex_emit_triangle *t = &out.tris[i];
        if (t->opcode != 0xB6u) {
            continue;
        }
        if (t->texture == first) {
            found_first = 1;
        }
        if (t->texture == second) {
            found_second = 1;
        }
    }
    checks++;
    if (!found_first || !found_second) {
        failures++;
        printf("FAIL flipbook frame %u: texturas %u/%u no encontradas "
               "(first=%d second=%d)\n",
               (unsigned)frame, (unsigned)first, (unsigned)second,
               found_first, found_second);
    }
    gex_emit_output_free(&out);
}

/* ======================================================================
 * S-33: reproductor original de clips del anfitrion.
 *
 * Hashes FNV-1a 64 sobre la serializacion <9h3i por subparte (40 registros)
 * calculados con el emulador Python validado contra las 2841 poses
 * capturadas de S-32 (40/40 subpartes exactas en cada fotograma).
 * ====================================================================== */

static uint64_t host_pose_hash(const int16_t *m, const int32_t *p)
{
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i;
    int k;
    int b;

    for (i = 0; i < 40u; i++) {
        for (k = 0; k < 9; k++) {
            uint16_t u = (uint16_t)m[i * 9u + (size_t)k];
            h ^= (uint64_t)(u & 0xFFu);
            h *= 0x100000001b3ull;
            h ^= (uint64_t)(u >> 8);
            h *= 0x100000001b3ull;
        }
        for (k = 0; k < 3; k++) {
            uint32_t u = (uint32_t)p[i * 3u + (size_t)k];
            for (b = 0; b < 4; b++) {
                h ^= (uint64_t)((u >> (8 * b)) & 0xFFu);
                h *= 0x100000001b3ull;
            }
        }
    }
    return h;
}

static int tri_same_render(const gex_emit_triangle *a,
                           const gex_emit_triangle *b)
{
    int k;

    for (k = 0; k < 3; k++) {
        if (a->x[k] != b->x[k] || a->y[k] != b->y[k] ||
            a->z[k] != b->z[k] || a->color[k] != b->color[k] ||
            a->u[k] != b->u[k] || a->v[k] != b->v[k]) {
            return 0;
        }
    }
    return a->texture == b->texture && a->layer == b->layer &&
           a->texture_mode == b->texture_mode && a->opcode == b->opcode &&
           a->blend == b->blend && a->flags == b->flags;
}

static void check_host_animation(gex_actor_scene *actors,
                                 const gex_camera *cam)
{
#ifdef GEX_ACTOR_SCENE_TEST
    static const struct {
        uint32_t frame;
        uint16_t slot;
        uint16_t clip_frame;
        uint64_t hash;
    } cases[] = {
        {0u, 0u, 0u, 0xf013c3ee3c425128ull},
        {1u, 0u, 0u, 0xf013c3ee3c425128ull},
        {2u, 0u, 1u, 0x94c0bb880bc4ebdfull},
        {17u, 0u, 16u, 0x97dc1cf457cf59baull},
        {31u, 0u, 30u, 0x0728e74c216c0c48ull},
        {382u, 1u, 18u, 0xc623934fb4fc39cfull}, /* pose de orig_ref.png */
        {410u, 0u, 17u, 0x7c394b3d4f88b5a9ull}, /* pose estatica medida */
        {427u, 0u, 1u, 0x94c0bb880bc4ebdfull},
        {428u, 0u, 2u, 0x6f0cb5324e23684aull},  /* menu */
        {429u, 0u, 3u, 0x8cdad3194f2ea18bull},
        {443u, 0u, 17u, 0x7c394b3d4f88b5a9ull},
        {459u, 7u, 0u, 0xa821ddc2923826faull},
        {460u, 7u, 1u, 0x4d7ee7443cf2731full},
        {500u, 7u, 41u, 0x17c1e616a0ac81b9ull},
        {510u, 7u, 50u, 0xd854c3013b6cd45aull},
        {544u, 0u, 0u, 0xf013c3ee3c425128ull},
        {576u, 0u, 31u, 0x18bd5ab24500c840ull},
        {610u, 0u, 0u, 0xf013c3ee3c425128ull},
        {618u, 0u, 8u, 0xd702d4a6f692addfull},
        {619u, 0u, 9u, 0x4177508ed4586eefull},
        {643u, 0u, 0u, 0xf013c3ee3c425128ull},
        {700u, 0u, 24u, 0x9dec19b40ecea839ull},
        {708u, 0u, 31u, 0x18bd5ab24500c840ull},
        {709u, 1u, 0u, 0xa821ddc2923826faull},
        {710u, 2u, 1u, 0x0a567a0999bbd237ull},
        {3224u, 2u, 17u, 0xe1361a8229f659dbull},
        {3225u, 0u, 8u, 0xd702d4a6f692addfull}, /* bucle idle > 3224 */
        {3250u, 0u, 0u, 0xf013c3ee3c425128ull},
    };
    static const int16_t kRootM[9] = {
        -2559, 3197, 0, -3197, -2559, 0, 0, 0, 4096
    };
    static const int32_t kRootP[3] = {2850, 175, 22};
    int16_t m[40 * 9];
    int32_t p[40 * 3];
    uint16_t slot = 0;
    uint16_t cf = 0;
    size_t i;
    int k;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        CHECK(gex_actor_scene_test_host_anim(cases[i].frame, &slot, &cf, m,
                                             p) == 1);
        CHECK_EQ_U(slot, cases[i].slot);
        CHECK_EQ_U(cf, cases[i].clip_frame);
        CHECK_EQ_U(host_pose_hash(m, p), cases[i].hash);
        for (k = 0; k < 9; k++) {
            CHECK_EQ_I(m[k], kRootM[k]);
        }
        for (k = 0; k < 3; k++) {
            CHECK_EQ_I(p[k], kRootP[k]);
        }
    }

    /* 410 y 443 == pose estatica medida (actor_pose_gex.h) 40/40. */
    {
        static const uint32_t frames[2] = {410u, 443u};
        size_t f;

        for (f = 0; f < 2u; f++) {
            size_t bad = 0;

            CHECK(gex_actor_scene_test_host_anim(frames[f], &slot, &cf, m,
                                                 p) == 1);
            CHECK_EQ_U(slot, 0u);
            CHECK_EQ_U(cf, 17u);
            for (i = 0; i < 40u; i++) {
                for (k = 0; k < 9; k++) {
                    if (m[i * 9u + (size_t)k] !=
                        gex_actor_gex_host_pose[i].m[k]) {
                        bad++;
                    }
                }
                for (k = 0; k < 3; k++) {
                    if (p[i * 3u + (size_t)k] !=
                        gex_actor_gex_host_pose[i].p[k]) {
                        bad++;
                    }
                }
            }
            CHECK_EQ_U(bad, 0u);
        }
    }

    /* 382 = pose 1458 capturada (clip 1 frame 18): subpartes clave. */
    {
        static const int16_t m1[9] = {
            -2564, 3191, -49, -3193, -2563, 38, -1, 61, 4095
        };
        static const int32_t p1[3] = {2852, 173, 137};
        static const int16_t m20[9] = {
            3426, 2209, -246, -2223, 3418, -322, 23, 399, 4070
        };
        static const int32_t p20[3] = {2846, 151, 275};
        static const int16_t m39[9] = {
            531, 3813, 1371, -3993, 251, 859, 715, -1454, 3747
        };
        static const int32_t p39[3] = {2995, 151, 132};
        int bad = 0;

        CHECK(gex_actor_scene_test_host_anim(382u, &slot, &cf, m, p) == 1);
        CHECK_EQ_U(slot, 1u);
        CHECK_EQ_U(cf, 18u);
        for (k = 0; k < 9; k++) {
            if (m[1 * 9 + k] != m1[k]) bad++;
            if (m[20 * 9 + k] != m20[k]) bad++;
            if (m[39 * 9 + k] != m39[k]) bad++;
        }
        for (k = 0; k < 3; k++) {
            if (p[1 * 3 + k] != p1[k]) bad++;
            if (p[20 * 3 + k] != p20[k]) bad++;
            if (p[39 * 3 + k] != p39[k]) bad++;
        }
        CHECK_EQ_I(bad, 0);
    }

    /* Emision real con la camara congelada del menu (428): aislamiento. */
    {
        gex_emit_output out_a, out_b, out_c, out_d, out_e, out_f;
        gex_cam_emit_matrix cm;
        gex_emit_matrix mat;
        size_t t;
        size_t host_diff_410_411 = 0, lamp_diff_410_411 = 0;
        size_t torch_diff_410_411 = 0, host_diff_410_443 = 0;
        size_t host_diff_428_429 = 0, lamp_diff_428_429 = 0;
        size_t torch_geom_diff_428_429 = 0, torch_tex_diff_428_429 = 0;
        size_t host_diff_410_428 = 0, cache_diff = 0;

        memset(&mat, 0, sizeof(mat));
        CHECK(gex_cam_build_emit_matrix(cam, &cm) == 0);
        memcpy(mat.m, cm.m, sizeof(mat.m));
        memcpy(mat.t, cm.t, sizeof(mat.t));
        mat.focal = cam->focal;
        mat.cx = cam->proj_cx;
        mat.cy = cam->proj_cy;
        mat.near_z = cam->near_z;

        memset(&out_a, 0, sizeof(out_a));
        memset(&out_b, 0, sizeof(out_b));
        memset(&out_c, 0, sizeof(out_c));
        memset(&out_d, 0, sizeof(out_d));
        memset(&out_e, 0, sizeof(out_e));
        memset(&out_f, 0, sizeof(out_f));
        CHECK(gex_actor_scene_emit(actors, &mat, 410u, 0, &out_a) ==
              GEX_EMIT_OK);
        CHECK(gex_actor_scene_emit(actors, &mat, 411u, 0, &out_b) ==
              GEX_EMIT_OK);
        CHECK(gex_actor_scene_emit(actors, &mat, 443u, 0, &out_c) ==
              GEX_EMIT_OK);
        CHECK(gex_actor_scene_emit(actors, &mat, 428u, 0, &out_d) ==
              GEX_EMIT_OK);
        CHECK(gex_actor_scene_emit(actors, &mat, 429u, 0, &out_e) ==
              GEX_EMIT_OK);
        CHECK(gex_actor_scene_emit(actors, &mat, 428u, 0, &out_f) ==
              GEX_EMIT_OK);
        CHECK_EQ_U(out_a.count, 1071u);
        CHECK_EQ_U(out_b.count, 1071u);
        CHECK_EQ_U(out_c.count, 1071u);
        CHECK_EQ_U(out_d.count, 1071u);
        CHECK_EQ_U(out_e.count, 1071u);
        CHECK_EQ_U(out_f.count, 1071u);

        for (t = 0; t < 1071u; t++) {
            if (t < 615u) {
                if (!tri_same_render(&out_a.tris[t], &out_b.tris[t])) {
                    host_diff_410_411++;
                }
                if (!tri_same_render(&out_a.tris[t], &out_c.tris[t])) {
                    host_diff_410_443++;
                }
                if (!tri_same_render(&out_a.tris[t], &out_d.tris[t])) {
                    host_diff_410_428++;
                }
                if (!tri_same_render(&out_d.tris[t], &out_e.tris[t])) {
                    host_diff_428_429++;
                }
                if (!tri_same_render(&out_d.tris[t], &out_f.tris[t])) {
                    cache_diff++;
                }
            } else if (t < 995u) {
                if (!tri_same_render(&out_a.tris[t], &out_b.tris[t])) {
                    lamp_diff_410_411++;
                }
                if (!tri_same_render(&out_d.tris[t], &out_e.tris[t])) {
                    lamp_diff_428_429++;
                }
            } else {
                if (!tri_same_render(&out_a.tris[t], &out_b.tris[t])) {
                    torch_diff_410_411++;
                }
                if (!tri_same_render(&out_d.tris[t], &out_e.tris[t])) {
                    if (out_d.tris[t].texture != out_e.tris[t].texture) {
                        torch_tex_diff_428_429++;
                    } else {
                        torch_geom_diff_428_429++;
                    }
                }
            }
        }
        printf("S-33 animacion: host_diff(410,411)=%u host_diff(410,443)=%u "
               "host_diff(410,428)=%u host_diff(428,429)=%u "
               "lamparas_diff(410,411)=%u lamparas_diff(428,429)=%u "
               "antorchas_diff(410,411)=%u antorchas_textura(428,429)=%u "
               "antorchas_geom(428,429)=%u cache=%u\n",
               (unsigned)host_diff_410_411, (unsigned)host_diff_410_443,
               (unsigned)host_diff_410_428, (unsigned)host_diff_428_429,
               (unsigned)lamp_diff_410_411, (unsigned)lamp_diff_428_429,
               (unsigned)torch_diff_410_411,
               (unsigned)torch_tex_diff_428_429,
               (unsigned)torch_geom_diff_428_429, (unsigned)cache_diff);
        CHECK(host_diff_410_411 > 0u);
        CHECK(host_diff_410_428 > 0u);
        CHECK(host_diff_428_429 > 0u);
        CHECK_EQ_U(host_diff_410_443, 0u);
        CHECK_EQ_U(lamp_diff_410_411, 0u);
        CHECK_EQ_U(lamp_diff_428_429, 0u);
        CHECK_EQ_U(torch_diff_410_411, 0u);
        CHECK_EQ_U(torch_geom_diff_428_429, 0u);
        CHECK(torch_tex_diff_428_429 > 0u);
        CHECK_EQ_U(cache_diff, 0u);

        gex_emit_output_free(&out_a);
        gex_emit_output_free(&out_b);
        gex_emit_output_free(&out_c);
        gex_emit_output_free(&out_d);
        gex_emit_output_free(&out_e);
        gex_emit_output_free(&out_f);
    }
#else
    (void)actors;
    (void)cam;
#endif
}

int main(void)
{
    const char *path = find_map7();
    gex_scene_level scene;
    gex_camera cam;
    gex_actor_scene_stats st;
    uint16_t textures[GEX_ACTOR_SCENE_MAX_TEXTURES];
    size_t texture_count;
    uint32_t i;

    check_payload_decode();

    if (path == NULL) {
        printf("SKIP: MAP7.DFX no encontrado\n");
        return 0;
    }

    memset(&scene, 0, sizeof(scene));
    gex_scene_reference_camera(&cam);
    CHECK(gex_scene_level_load_camera_path(&scene, path, &cam) ==
          GEX_SCENE_OK);
    CHECK(gex_scene_level_enable_actors(&scene) == GEX_SCENE_OK);
    if (scene.actors == NULL) {
        printf("FAIL: capa de actores no creada\n");
        gex_scene_level_free(&scene);
        return 1;
    }

    /* 1. Recuentos medidos. */
    CHECK(gex_actor_scene_get_stats(scene.actors, &st) == 1);
    CHECK_EQ_U(st.host_triangles, 615u);
    CHECK_EQ_U(st.lamp_triangles, 380u);
    CHECK_EQ_U(st.torch_triangles, 76u);
    CHECK_EQ_U(st.ufo_triangles, 186u);
    CHECK_EQ_U(st.ufo_samples, 280u);

    texture_count = gex_scene_level_actor_textures(&scene, textures,
                                                   GEX_ACTOR_SCENE_MAX_TEXTURES);
    CHECK(texture_count >= 30u);
    CHECK(has_texture(textures, texture_count, 319u)); /* traje */
    CHECK(has_texture(textures, texture_count, 565u)); /* llama A */
    CHECK(has_texture(textures, texture_count, 570u)); /* llama B */
    CHECK(has_texture(textures, texture_count, 466u)); /* OVNI */

    /* 2. Reloj: 413 fotogramas sin actores, 414 con todos. */
    for (i = 0; i < GEX_ACTOR_SCENE_UFO_START_FRAME - 1u; i++) {
        CHECK(gex_scene_level_camera_path_step(&scene, &cam) == 1);
    }
    CHECK_EQ_U(scene.stats.actor_triangles, 0u);
    CHECK(gex_scene_level_camera_path_step(&scene, &cam) == 1);
    CHECK_EQ_U(scene.stats.actor_triangles, 1257u);
    CHECK(gex_actor_scene_get_stats(scene.actors, &st) == 1);
    CHECK(st.ufo_visible == 1);
    {
        int16_t first_ufo[3];
        memcpy(first_ufo, st.ufo_position, sizeof(first_ufo));

        /* 3. Hasta el menu (428): el OVNI sigue visible y se ha movido. */
        for (i = GEX_ACTOR_SCENE_UFO_START_FRAME; i < 428u; i++) {
            CHECK(gex_scene_level_camera_path_step(&scene, &cam) == 1);
        }
        CHECK_EQ_U(scene.actor_frame, 428u);
        CHECK(gex_scene_level_add_menu(&scene, 0) == GEX_SCENE_OK);
        CHECK_EQ_U(scene.stats.actor_triangles, 1257u);
        CHECK(gex_actor_scene_get_stats(scene.actors, &st) == 1);
        CHECK(st.ufo_visible == 1);
        CHECK(st.ufo_position[0] != first_ufo[0] ||
              st.ufo_position[1] != first_ufo[1] ||
              st.ufo_position[2] != first_ufo[2]);

        /* Ancla del anfitrion: los 615 primeros triangulos del sufijo. */
        {
            size_t base = scene.emit.count - scene.actor_triangles;
            int32_t min_x = 100000, max_x = -100000;
            int32_t min_y = 100000, max_y = -100000;
            size_t t;
            for (t = base; t < base + 615u; t++) {
                int k;
                for (k = 0; k < 3; k++) {
                    int32_t x = scene.emit.tris[t].x[k];
                    int32_t y = scene.emit.tris[t].y[k];
                    if (x < min_x) min_x = x;
                    if (x > max_x) max_x = x;
                    if (y < min_y) min_y = y;
                    if (y > max_y) max_y = y;
                }
            }
            printf("anfitrion: x=[%d..%d] y=[%d..%d]\n", (int)min_x,
                   (int)max_x, (int)min_y, (int)max_y);
            /* S-33: la pose se aplica a escala 1,0 (retirada la escala 3/4 de
             * S-19) y animada con el clip original (BP 428 = clip 0 frame 2).
             * Medido en 512x384 con la emision animada en 428:
             * x=[268..372] y=[84..307] = x=[536..744] y=[168..614] en
             * 1024x768 (208x446 px). La pose estatica 410/443 daba
             * x=[268..371] y=[82..307] (206x450). El original mide ~148x433 px
             * en la referencia lateral; la pose REA de pie frontal mide
             * ~208x446 (+3 % de alto). Los pies siguen en y~=300 (307 en la
             * emision) y la cabeza sube hasta y~=84 (168 en 1024x768). */
            CHECK(min_x >= 262 && min_x <= 274);
            CHECK(max_x >= 365 && max_x <= 377);
            CHECK(min_y >= 76 && min_y <= 88);
            CHECK(min_y <= 300 && max_y >= 300);
            CHECK(max_y >= 300 && max_y <= 314);
        }

        /* S-31/S-33: ruta iluminada del anfitrion. Cada esquina lleva su
         * color final Q12 (opaco); los 506 planos llevan flag VERTEX_LIT
         * (saltan la tabla) y los 109 texturados NO lo llevan (conservan la
         * tabla min(2c,255) tras Q12, con base real 0x808080). */
        {
            size_t base = scene.emit.count - scene.actor_triangles;
            size_t t, flat = 0, textured = 0, bad_alpha = 0, bad_flag = 0;
            for (t = base; t < base + 615u; t++) {
                const gex_emit_triangle *tri = &scene.emit.tris[t];
                int k;
                int tex = (tri->texture != GEX_ACTOR_NO_TEXTURE);
                if (tex) {
                    textured++;
                } else {
                    flat++;
                }
                for (k = 0; k < 3; k++) {
                    if ((tri->color[k] >> 24) != 0xFFu) {
                        bad_alpha++;
                    }
                }
                if (tex) {
                    if (tri->flags & GEX_EMIT_F_VERTEX_LIT) {
                        bad_flag++;
                    }
                } else if ((tri->flags & GEX_EMIT_F_VERTEX_LIT) == 0u) {
                    bad_flag++;
                }
            }
            printf("anfitrion: planos=%u texturados=%u alfa_malo=%u "
                   "flag_incorrecto=%u\n",
                   (unsigned)flat, (unsigned)textured, (unsigned)bad_alpha,
                   (unsigned)bad_flag);
            /* 615 poligonos: 506 planos + 109 texturados (medidos). */
            CHECK_EQ_U(flat, 506u);
            CHECK_EQ_U(textured, 109u);
            CHECK_EQ_U(bad_alpha, 0u);
            CHECK_EQ_U(bad_flag, 0u);
        }

        /* S-26/S-31/S-33: payloads, Q12 y tabla del anfitrion, de la emision
         * al vertice. */
        check_host_color_pipeline(&scene);

        /* S-33: base real 0x808080 en texturados y aislamiento del resto. */
        check_host_tint(&scene);

        /* S-33: reproductor original de clips por subpartes. */
        check_host_animation(scene.actors, &cam);

        /* S-19: la llama de cada antorcha. Los 76 triangulos de `tork____`
         * van tras el anfitrion y las farolas, dos instancias de 38; en cada
         * una los 34 primeros son el poste y los 4 ultimos la llama
         * (mode = 1). El vector de subparte +0x0C sube las llamas 187
         * unidades y el billboard las pone de cara a la camara: deben quedar
         * por ENCIMA de la boca y con area no nula. */
        {
            size_t base = scene.emit.count - scene.actor_triangles + 615u +
                          380u;
            size_t inst;
            for (inst = 0; inst < 2u; inst++) {
                size_t body0 = base + inst * 38u;
                size_t flame0 = body0 + 34u;
                int32_t body_top = 100000, flame_top = 100000;
                int32_t flame_bottom = -100000;
                double area = 0.0;
                size_t t;
                int k;
                for (t = body0; t < body0 + 34u; t++) {
                    for (k = 0; k < 3; k++) {
                        if (scene.emit.tris[t].y[k] < body_top) {
                            body_top = scene.emit.tris[t].y[k];
                        }
                    }
                }
                for (t = flame0; t < flame0 + 4u; t++) {
                    const gex_emit_triangle *tri = &scene.emit.tris[t];
                    double ax = tri->x[1] - tri->x[0];
                    double ay = tri->y[1] - tri->y[0];
                    double bx = tri->x[2] - tri->x[0];
                    double by = tri->y[2] - tri->y[0];
                    CHECK(tri->texture >= 565u && tri->texture <= 574u);
                    CHECK_EQ_U(tri->texture_mode, 1u);
                    area += (ax * by - ay * bx) / 2.0;
                    for (k = 0; k < 3; k++) {
                        if (tri->y[k] < flame_top) flame_top = tri->y[k];
                        if (tri->y[k] > flame_bottom) flame_bottom = tri->y[k];
                    }
                }
                if (area < 0.0) area = -area;
                printf("antorcha %u: boca_y=%d llama_y=[%d..%d] area=%.0f\n",
                       (unsigned)inst, (int)body_top, (int)flame_top,
                       (int)flame_bottom, area);
                CHECK(flame_top < body_top);   /* la llama sobresale arriba */
                CHECK(flame_bottom > flame_top);
                /* Medido: 534 y 440 px2 de area proyectada. Sin billboard
                 * los quads quedan casi de canto (astilla palida). */
                CHECK(area > 400.0);
            }
        }
    }

    /* 4. Fin del primer tramo medido (414 + 121*12/5 = 704): hueco. */
    for (i = 428u; i < 704u; i++) {
        scene.actor_frame++;
        CHECK(gex_scene_level_actors_tick(&scene, scene.actor_frame) ==
              GEX_SCENE_OK);
    }
    CHECK(gex_actor_scene_get_stats(scene.actors, &st) == 1);
    CHECK(st.ufo_visible == 0);
    CHECK_EQ_U(scene.stats.actor_triangles, 1071u);

    /* 5. Flipbook de la antorcha (camara mirandola). */
    check_flipbook(scene.actors, GEX_ACTOR_SCENE_UFO_START_FRAME, 565u, 570u);
    check_flipbook(scene.actors, GEX_ACTOR_SCENE_UFO_START_FRAME + 1u, 566u,
                   571u);
    /* La puerta tambien se comprueba en la propia capa. */
    {
        gex_emit_matrix mat;
        gex_emit_output out;
        memset(&out, 0, sizeof(out));
        memset(&mat, 0, sizeof(mat));
        mat.focal = 320;
        mat.cx = 256;
        mat.cy = 192;
        mat.near_z = 160;
        CHECK(gex_actor_scene_emit(scene.actors, &mat,
                                   GEX_ACTOR_SCENE_UFO_START_FRAME - 1u, 1,
                                   &out) == GEX_EMIT_OK);
        CHECK_EQ_U(out.count, 0u);
        gex_emit_output_free(&out);
    }

    gex_scene_level_free(&scene);
    printf("test_actor_scene: %d comprobaciones, %d fallos\n", checks,
           failures);
    return failures == 0 ? 0 : 1;
}
