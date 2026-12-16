/*
 * test_actor_light.c - iluminacion Q12 por vertice del anfitrion (S-31).
 *
 * Comprueba el modulo portable gex/actor_light.h:
 *   1. tabla de 244 normales Q12: rango, norma unitaria, entradas conocidas,
 *      limites de indice y FNV-1a 0x67AED074;
 *   2. sar12 aritmetico (redondeo hacia -infinito) y rotacion de luces
 *      traspuesta de la pose 0;
 *   3. reconstruccion desde el registro de luz 0 de un .DFX sintetico:
 *      valores capturados en S-30 para el fotograma 428, rama sin luz
 *      adjunta (+0xA0 == 0) y sensibilidad a la luz adjunta;
 *   4. formula Q12 con los vectores reales de D.log (8 materiales),
 *      saturacion, signo, truncamiento, fade y limites de 64 bits;
 *   5. atmosfera de imagen+0x48 (no la de nivel +0x40) y respaldo.
 *
 * No depende de MAP7.DFX: la imagen sintetica tiene la misma cabecera y el
 * mismo registro 0 medidos en MAP7.
 */

#include "gex/actor_light.h"

#include <stdio.h>
#include <string.h>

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

/* Offsets de la imagen sintetica (los mismos de MAP7.DFX). */
#define IMG_SIZE     0x948u
#define OFF_ATMOS    0x48u
#define OFF_LEVEL_AT 0x40u
#define OFF_AMBIENT  0x73Cu
#define OFF_COUNT    0x740u
#define OFF_TABLE    0x744u
#define OFF_REC0     0x748u
#define OFF_REC_M    0x20u

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_s16(uint8_t *p, int v)
{
    put_u16(p, (uint16_t)(int16_t)v);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void build_image(uint8_t *img)
{
    int i;
    static const int l_raw[9] = {
        3780, -127, 1570,
        -1714, 3379, -1555,
        1363, -3643, 1281
    };
    static const int m_raw[9] = {
        4096, 1381, 3148,
        2377, 1108, 1349,
        1525, 2746, 2586
    };

    memset(img, 0, IMG_SIZE);
    /* Atmosfera de nivel (la que NO debe usarse) y del paso de actores. */
    img[OFF_LEVEL_AT + 0] = 20u;
    img[OFF_LEVEL_AT + 1] = 20u;
    img[OFF_LEVEL_AT + 2] = 90u;
    img[OFF_ATMOS + 0] = 8u;
    img[OFF_ATMOS + 1] = 6u;
    img[OFF_ATMOS + 2] = 36u;
    img[OFF_ATMOS + 3] = 0u;
    /* Cabecera de luces: bytes de ambiente 0A 0A 0A 00, 8 registros. */
    img[OFF_AMBIENT + 0] = 0x0Au;
    img[OFF_AMBIENT + 1] = 0x0Au;
    img[OFF_AMBIENT + 2] = 0x0Au;
    img[OFF_AMBIENT + 3] = 0x00u;
    put_u32(img + OFF_COUNT, 8u);
    put_u32(img + OFF_TABLE, OFF_REC0);
    for (i = 0; i < 9; i++) {
        put_s16(img + OFF_REC0 + (size_t)i * 2u, l_raw[i]);
        put_s16(img + OFF_REC0 + OFF_REC_M + (size_t)i * 2u, m_raw[i]);
    }
}

static const int16_t kPose0[9] = {
    -2559, 3197, 0,
    -3197, -2559, 0,
    0, 0, 4096
};

static const int16_t kRot0[9] = {
    -2559, -3197, 0,
    3197, -2559, 0,
    0, 0, 4096
};

static const int16_t kHostL[9] = {
    -2263, 3029, 1570,
    -1567, -3449, -1555,
    1472, -2718, 2913
};

static const int16_t kHostM[9] = {
    4096, 1381, 4080,
    2377, 1108, 1968,
    1525, 2746, 688
};

static const int16_t kHostLNoAtt[9] = {
    -2263, 3029, 1570,
    -1567, -3449, -1555,
    1991, 3339, 1281
};

static const int16_t kHostMNoAtt[9] = {
    4096, 1381, 3148,
    2377, 1108, 1349,
    1525, 2746, 2586
};

static void test_normals(void)
{
    uint32_t i;
    int known_zero_matches = 0;

    for (i = 0; i < GEX_ACTOR_LIGHT_NORMAL_COUNT; i++) {
        const int16_t *n = gex_actor_light_normal(i);
        int32_t sq;
        CHECK(n != NULL);
        if (n == NULL) {
            continue;
        }
        CHECK(n[0] >= -4095 && n[0] <= 4096);
        CHECK(n[1] >= -4095 && n[1] <= 4096);
        CHECK(n[2] >= -4095 && n[2] <= 4096);
        sq = (int32_t)n[0] * n[0] + (int32_t)n[1] * n[1] +
             (int32_t)n[2] * n[2];
        CHECK(sq >= 16764819 && sq <= 16777216);
        if (sq == 16777216) {
            known_zero_matches++;
        }
    }
    CHECK(known_zero_matches > 0);
    CHECK(gex_actor_light_normal(GEX_ACTOR_LIGHT_NORMAL_COUNT) == NULL);
    CHECK(gex_actor_light_normal(0xFFFFFFFFu) == NULL);

    /* Entradas conocidas de la tabla 0x558800. */
    {
        const int16_t *n0 = gex_actor_light_normal(0);
        const int16_t *n1 = gex_actor_light_normal(1);
        const int16_t *n2 = gex_actor_light_normal(2);
        const int16_t *n4 = gex_actor_light_normal(4);
        CHECK(n0 != NULL && n0[0] == 0 && n0[1] == 0 && n0[2] == 4096);
        CHECK(n1 != NULL && n1[0] == -1930 && n1[1] == -3344 &&
              n1[2] == -1365);
        CHECK(n2 != NULL && n2[0] == 3861 && n2[1] == 0 &&
              n2[2] == -1365);
        CHECK(n4 != NULL && n4[0] == -353 && n4[1] == -613 &&
              n4[2] == 4034);
    }
    CHECK_EQ_I(gex_actor_light_normal_fnv1a(), GEX_ACTOR_LIGHT_TABLE_FNV1A);
    CHECK_EQ_I(gex_actor_light_normal_fnv1a(), 0x67AED074u);
}

static void test_sar12(void)
{
    static const struct { long long in; int out; } cases[] = {
        {0, 0}, {1, 0}, {4095, 0}, {4096, 1}, {4097, 1},
        {8192, 2}, {-1, -1}, {-4095, -1}, {-4096, -1}, {-4097, -2},
        {-8192, -2}, {-8193, -3}, {16777216, 4096},
        {-16777216, -4096}, {123456789, 30140}, {-123456789, -30141},
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        CHECK_EQ_I(gex_actor_light_sar12((int64_t)cases[i].in),
                   cases[i].out);
        /* Identidad con floor(v / 4096) en todos los casos. */
        {
            int64_t v = (int64_t)cases[i].in;
            int64_t fl = v / 4096;
            if ((v % 4096) != 0 && v < 0) {
                fl--;
            }
            CHECK_EQ_I(gex_actor_light_sar12(v), fl);
        }
    }
    /* Valores de 64 bits: no debe haber UB ni desbordamiento de 32 bits. */
    CHECK_EQ_I(gex_actor_light_sar12((int64_t)1 << 40), 1 << 28);
    CHECK_EQ_I(gex_actor_light_sar12(-((int64_t)1 << 40)), -(1 << 28));
    CHECK_EQ_I(gex_actor_light_sar12((int64_t)0x123456789ABLL),
               0x123456789ABLL / 4096);
}

static void test_rotation(void)
{
    int16_t rot[9];
    int i;

    memset(rot, 0x5A, sizeof(rot));
    gex_actor_light_rotation_from_pose(kPose0, rot);
    for (i = 0; i < 9; i++) {
        CHECK_EQ_I(rot[i], kRot0[i]);
    }
    CHECK_EQ_I(rot[0], kPose0[0]); /* diagonal de bloque 2x2 */
    CHECK_EQ_I(rot[1], kPose0[3]);
    CHECK_EQ_I(rot[3], kPose0[1]);
    /* Nulos: no tocan memoria ni fallan. */
    gex_actor_light_rotation_from_pose(NULL, rot);
    gex_actor_light_rotation_from_pose(kPose0, NULL);
}

static void test_load_and_reconstruct(void)
{
    uint8_t img[IMG_SIZE];
    gex_actor_light light;
    gex_actor_light light_noatt;
    gex_actor_attached_light attached;
    int16_t rot[9];
    uint8_t atm[3];
    int i;

    build_image(img);

    /* Atmosfera del paso de actores, no la de nivel. */
    CHECK_EQ_I(gex_actor_light_atmosphere(img, sizeof(img), atm), 1);
    CHECK_EQ_I(atm[0], 8);
    CHECK_EQ_I(atm[1], 6);
    CHECK_EQ_I(atm[2], 36);
    /* Respaldo documentado si la imagen no cubre la cabecera. */
    atm[0] = atm[1] = atm[2] = 0xEEu;
    CHECK_EQ_I(gex_actor_light_atmosphere(img, 0x40u, atm), 0);
    CHECK_EQ_I(atm[0], 8);
    CHECK_EQ_I(atm[1], 6);
    CHECK_EQ_I(atm[2], 36);
    CHECK_EQ_I(gex_actor_light_atmosphere(NULL, 0, atm), 0);
    CHECK_EQ_I(atm[0], 8);
    CHECK_EQ_I(atm[1], 6);
    CHECK_EQ_I(atm[2], 36);
    CHECK_EQ_I(gex_actor_light_atmosphere(img, sizeof(img), NULL), 0);

    gex_actor_light_rotation_from_pose(kPose0, rot);
    gex_actor_light_host_attached(&attached);
    CHECK_EQ_I(attached.present, 1);
    CHECK_EQ_I(attached.direction[0], -3042);
    CHECK_EQ_I(attached.direction[1], 549);
    CHECK_EQ_I(attached.direction[2], 2913);
    CHECK_EQ_I(attached.scale, 4096);
    CHECK_EQ_I(attached.color[0], 255);
    CHECK_EQ_I(attached.color[1], 123);
    CHECK_EQ_I(attached.color[2], 43);

    /* Estado capturado en S-30 (fotograma 428). */
    memset(&light, 0x5A, sizeof(light));
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 1);
    for (i = 0; i < 9; i++) {
        CHECK_EQ_I(light.L[i], kHostL[i]);
        CHECK_EQ_I(light.M[i], kHostM[i]);
    }
    CHECK_EQ_I(light.amb[0], 80);
    CHECK_EQ_I(light.amb[1], 80);
    CHECK_EQ_I(light.amb[2], 80);
    CHECK_EQ_I(light.atm[0], 8);
    CHECK_EQ_I(light.atm[1], 6);
    CHECK_EQ_I(light.atm[2], 36);
    CHECK_EQ_I(light.fade, 0);

    /* Rama sin luz adjunta (node+0xA0 == 0): L2 y M3 salen del registro. */
    attached.present = 0;
    memset(&light_noatt, 0x5A, sizeof(light_noatt));
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light_noatt), 1);
    for (i = 0; i < 9; i++) {
        CHECK_EQ_I(light_noatt.L[i], kHostLNoAtt[i]);
        CHECK_EQ_I(light_noatt.M[i], kHostMNoAtt[i]);
    }
    /* La primera luz y la primera columna de M no cambian entre ramas. */
    CHECK_EQ_I(light_noatt.L[0], light.L[0]);
    CHECK_EQ_I(light_noatt.L[1], light.L[1]);
    CHECK_EQ_I(light_noatt.L[2], light.L[2]);
    CHECK_EQ_I(light_noatt.M[0], light.M[0]);
    CHECK_EQ_I(light_noatt.M[1], light.M[1]);
    CHECK_EQ_I(light_noatt.M[3], light.M[3]);
    CHECK_EQ_I(light_noatt.M[4], light.M[4]);
    CHECK_EQ_I(light_noatt.M[6], light.M[6]);
    CHECK_EQ_I(light_noatt.M[7], light.M[7]);

    /* La luz adjunta es un dato, no una constante: cambiar direccion,
     * escala y color cambia L2 y la tercera columna de M. */
    memset(&attached, 0, sizeof(attached));
    attached.present = 1;
    attached.direction[0] = 0;
    attached.direction[1] = 0;
    attached.direction[2] = 4096;
    attached.scale = 2048;
    attached.color[0] = 10;
    attached.color[1] = 20;
    attached.color[2] = 30;
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 1);
    CHECK_EQ_I(light.L[6], 0);
    CHECK_EQ_I(light.L[7], 0);
    CHECK_EQ_I(light.L[8], 2048);
    CHECK_EQ_I(light.M[2], 160);
    CHECK_EQ_I(light.M[5], 320);
    CHECK_EQ_I(light.M[8], 480);

    /* Otra direccion en el plano XY: R * (1000,0,0) = (-625, 780, 0). */
    attached.direction[0] = 1000;
    attached.direction[1] = 0;
    attached.direction[2] = 0;
    attached.scale = 4096;
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 1);
    CHECK_EQ_I(light.L[6], -625);
    CHECK_EQ_I(light.L[7], 780);
    CHECK_EQ_I(light.L[8], 0);

    /* Errores de carga: nada se inventa. */
    CHECK_EQ_I(gex_actor_light_load(NULL, sizeof(img), 0u, rot, &attached,
                                    &light), 0);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, NULL, &attached,
                                    &light), 0);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    NULL), 0);
    CHECK_EQ_I(gex_actor_light_load(img, 0x744u, 0u, rot, &attached,
                                    &light), 0);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 8u, rot, &attached,
                                    &light), 0);
    put_u32(img + OFF_TABLE, 0xFFFFFF00u);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 0);
    put_u32(img + OFF_TABLE, OFF_REC0);
    put_u32(img + OFF_COUNT, 0u);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 0);
}

/* ------------------------------------------------------------------ */
/* Formula Q12                                                         */
/* ------------------------------------------------------------------ */

typedef struct formula_case {
    uint8_t base[3];
    int16_t n[3][3];
    uint8_t out[3][3];
} formula_case;

/* Ocho materiales reales medidos en D.log bajo la luz del anfitrion
 * (fotograma 428) con sus tres normales y tres salidas exactas. */
static const formula_case kFormulaCases[8] = {
    { {172, 0, 0},
      { {-3883, 0, -1302}, {293, -2785, 2989}, {3536, 0, 2065} },
      { {100, 0, 0}, {172, 0, 0}, {117, 0, 0} } },
    { {0, 144, 31},
      { {0, 0, 4096}, {1028, -2591, -3000}, {3504, 938, 1901} },
      { {0, 84, 8}, {0, 30, 15}, {0, 36, 3} } },
    { {225, 186, 31},
      { {3193, -2269, -1194}, {-3562, -1630, -1194},
        {1753, -2094, -3052} },
      { {124, 56, 8}, {80, 50, 17}, {46, 31, 12} } },
    { {190, 54, 54},
      { {4028, 0, 738}, {-3845, 0, 1409}, {-2252, -2186, 2631} },
      { {94, 13, 5}, {141, 24, 22}, {175, 27, 24} } },
    { {187, 95, 95},
      { {33, -1270, 3893}, {3409, -1907, 1230}, {2912, -1808, 2240} },
      { {187, 49, 20}, {156, 39, 14}, {178, 44, 16} } },
    { {79, 0, 136},
      { {4028, 0, 738}, {2912, -1808, 2240}, {3536, 0, 2065} },
      { {39, 0, 13}, {75, 0, 24}, {54, 0, 17} } },
    { {0, 104, 155},
      { {-353, -613, 4034}, {3917, 800, -889}, {-1311, 3498, -1678} },
      { {0, 59, 41}, {0, 5, 4}, {0, 41, 40} } },
    { {128, 128, 128},
      { {-2047, -3547, 30}, {2445, -3285, 61}, {-52, -3906, 1230} },
      { {93, 58, 89}, {118, 64, 56}, {128, 78, 80} } },
};

static void test_formula_cases(void)
{
    uint8_t img[IMG_SIZE];
    gex_actor_light light;
    gex_actor_attached_light attached;
    int16_t rot[9];
    size_t c;

    build_image(img);
    gex_actor_light_rotation_from_pose(kPose0, rot);
    gex_actor_light_host_attached(&attached);
    CHECK_EQ_I(gex_actor_light_load(img, sizeof(img), 0u, rot, &attached,
                                    &light), 1);

    for (c = 0; c < sizeof(kFormulaCases) / sizeof(kFormulaCases[0]); c++) {
        const formula_case *fc = &kFormulaCases[c];
        uint8_t out[3][3];
        int k, j;

        CHECK_EQ_I(gex_actor_light_shade(&light, fc->n[0], fc->n[1],
                                         fc->n[2], fc->base, out), 1);
        for (k = 0; k < 3; k++) {
            uint8_t one[3];
            for (j = 0; j < 3; j++) {
                CHECK_EQ_I(out[k][j], fc->out[k][j]);
            }
            /* El contrato de tres colores coincide con el sombreado
             * individual de cada normal. */
            CHECK_EQ_I(gex_actor_light_shade_vertex(&light, fc->n[k],
                                                    fc->base, one), 1);
            CHECK(memcmp(one, fc->out[k], 3) == 0);
        }
    }

    /* Independencia: cambiar solo una normal deja intactas las otras dos
     * salidas. Caso 3 (piel): tres salidas distintas. */
    {
        const formula_case *fc = &kFormulaCases[2];
        uint8_t out_a[3][3], out_b[3][3];
        int16_t other[3] = {0, 0, 4096};
        CHECK_EQ_I(gex_actor_light_shade(&light, fc->n[0], fc->n[1],
                                         fc->n[2], fc->base, out_a), 1);
        CHECK_EQ_I(gex_actor_light_shade(&light, fc->n[0], other,
                                         fc->n[2], fc->base, out_b), 1);
        CHECK(memcmp(out_a[0], out_b[0], 3) == 0);
        CHECK(memcmp(out_a[2], out_b[2], 3) == 0);
        CHECK(memcmp(out_a[1], out_b[1], 3) != 0);
        /* Los tres colores del caso son distintos entre si. */
        CHECK(memcmp(out_a[0], out_a[1], 3) != 0);
        CHECK(memcmp(out_a[1], out_a[2], 3) != 0);
        CHECK(memcmp(out_a[0], out_a[2], 3) != 0);
    }

    /* Un color base distinto produce salidas distintas (no hay color
     * cableado dentro del sombreador). */
    {
        const formula_case *fc = &kFormulaCases[7];
        uint8_t out_a[3][3], out_b[3][3];
        static const uint8_t other_base[3] = {255, 255, 255};
        CHECK_EQ_I(gex_actor_light_shade(&light, fc->n[0], fc->n[1],
                                         fc->n[2], fc->base, out_a), 1);
        CHECK_EQ_I(gex_actor_light_shade(&light, fc->n[0], fc->n[1],
                                         fc->n[2], other_base, out_b), 1);
        CHECK(memcmp(out_a, out_b, sizeof(out_a)) != 0);
    }

    /* Argumentos nulos. */
    {
        uint8_t out[3][3];
        uint8_t one[3];
        const int16_t n[3] = {0, 0, 4096};
        const uint8_t base[3] = {1, 2, 3};
        CHECK_EQ_I(gex_actor_light_shade(NULL, n, n, n, base, out), 0);
        CHECK_EQ_I(gex_actor_light_shade(&light, NULL, n, n, base, out), 0);
        CHECK_EQ_I(gex_actor_light_shade(&light, n, NULL, n, base, out), 0);
        CHECK_EQ_I(gex_actor_light_shade(&light, n, n, NULL, base, out), 0);
        CHECK_EQ_I(gex_actor_light_shade(&light, n, n, n, NULL, out), 0);
        CHECK_EQ_I(gex_actor_light_shade(&light, n, n, n, base, NULL), 0);
        CHECK_EQ_I(gex_actor_light_shade_vertex(NULL, n, base, one), 0);
        CHECK_EQ_I(gex_actor_light_shade_vertex(&light, NULL, base, one), 0);
        CHECK_EQ_I(gex_actor_light_shade_vertex(&light, n, NULL, one), 0);
        CHECK_EQ_I(gex_actor_light_shade_vertex(&light, n, base, NULL), 0);
    }
}

static void identity_light(gex_actor_light *l)
{
    int k;

    memset(l, 0, sizeof(*l));
    /* Tres luces a lo largo de +X con la misma direccion. */
    for (k = 0; k < 3; k++) {
        l->L[k * 3 + 0] = 4096;
        l->L[k * 3 + 1] = 0;
        l->L[k * 3 + 2] = 0;
        l->M[k * 3 + k] = 4096;
    }
}

static void test_limits(void)
{
    gex_actor_light l;
    int16_t n_pos[3] = {4096, 0, 0};
    int16_t n_neg[3] = {-4096, 0, 0};
    int16_t n_half[3] = {2048, 0, 0};
    uint8_t base[3] = {200, 100, 50};
    uint8_t out[3];

    /* d = max(0, sar12(L . n)): normal alineada -> i=4096 -> lit = base. */
    identity_light(&l);
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 200);
    CHECK_EQ_I(out[1], 100);
    CHECK_EQ_I(out[2], 50);

    /* Normal opuesta: dot < 0 -> d = 0 -> i = amb = 0 -> negro. */
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_neg, base, out), 1);
    CHECK_EQ_I(out[0], 0);
    CHECK_EQ_I(out[1], 0);
    CHECK_EQ_I(out[2], 0);

    /* Normal a media intensidad: d=2048, i=2048, lit=base/2 truncado. */
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_half, base, out), 1);
    CHECK_EQ_I(out[0], 100);
    CHECK_EQ_I(out[1], 50);
    CHECK_EQ_I(out[2], 25);

    /* Saturacion superior de i: amb=80 + M*d=4096 = 4176 -> clamp 4096.
     * Sin el clamp, 200*4176>>12 = 203; con el, 200 exacto. */
    identity_light(&l);
    l.amb[0] = l.amb[1] = l.amb[2] = 80;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 200);
    CHECK_EQ_I(out[1], 100);
    CHECK_EQ_I(out[2], 50);
    /* Y con base 255 el limite tambien queda en 255, nunca mas. */
    {
        uint8_t white[3] = {255, 255, 255};
        CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, white, out), 1);
        CHECK_EQ_I(out[0], 255);
        CHECK_EQ_I(out[1], 255);
        CHECK_EQ_I(out[2], 255);
    }

    /* Truncamiento exacto: d=2048, M=2310 -> sar12(2310*2048)=1155, mas
     * amb 1155 = i 2310. base 225,186,31 -> 126,104,17 (no redondea). */
    identity_light(&l);
    l.M[0] = l.M[4] = l.M[8] = 2310;
    l.amb[0] = l.amb[1] = l.amb[2] = 1155;
    {
        uint8_t skin[3] = {225, 186, 31};
        CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_half, skin, out), 1);
        CHECK_EQ_I(out[0], 126);
        CHECK_EQ_I(out[1], 104);
        CHECK_EQ_I(out[2], 17);
    }

    /* i negativa (sin clamp inferior en la formula): lit negativo y salida
     * recortada a 0. amb=80, M=-4096, d=4096 -> i=-4016. */
    identity_light(&l);
    l.M[0] = l.M[4] = l.M[8] = -4096;
    l.amb[0] = l.amb[1] = l.amb[2] = 80;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 0);
    CHECK_EQ_I(out[1], 0);
    CHECK_EQ_I(out[2], 0);

    /* Mezcla con atmosfera: fade=0 no cambia; fade=2048 mezcla mitad;
     * fade=4096 da la atmosfera exacta. lit=base. */
    identity_light(&l);
    base[0] = 100; base[1] = 200; base[2] = 50;
    l.atm[0] = 8; l.atm[1] = 6; l.atm[2] = 36;
    l.fade = 0;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 100);
    CHECK_EQ_I(out[1], 200);
    CHECK_EQ_I(out[2], 50);
    l.fade = 2048;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 54);  /* 100 + floor((8-100)*2048/4096) = 100-46 */
    CHECK_EQ_I(out[1], 103); /* 200 + floor((6-200)*2048/4096) = 200-97 */
    CHECK_EQ_I(out[2], 43);  /* 50 + floor((36-50)*2048/4096) = 50-7 */
    l.fade = 4096;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 8);
    CHECK_EQ_I(out[1], 6);
    CHECK_EQ_I(out[2], 36);

    /* Mezcla positiva truncada: lit=0, atm=255, fade=2048 -> 127. */
    identity_light(&l);
    {
        uint8_t black[3] = {0, 0, 0};
        l.atm[0] = l.atm[1] = l.atm[2] = 255;
        l.fade = 2048;
        CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_neg, black, out), 1);
        CHECK_EQ_I(out[0], 127);
        CHECK_EQ_I(out[1], 127);
        CHECK_EQ_I(out[2], 127);
    }

    /* Recorte final 0..255: fade fuera de [0,4096] extrapola y se recorta. */
    identity_light(&l);
    l.atm[0] = 8; l.atm[1] = 6; l.atm[2] = 36;
    l.fade = 8192;
    base[0] = 100; base[1] = 200; base[2] = 50;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_pos, base, out), 1);
    CHECK_EQ_I(out[0], 0);   /* 100 - 184 < 0 */
    CHECK_EQ_I(out[1], 0);   /* 200 - 388 < 0 */
    CHECK_EQ_I(out[2], 22);  /* 50 - 28 = 22 (positivo, no se recorta) */
    base[0] = 0; base[1] = 0; base[2] = 0;
    l.atm[0] = 255; l.atm[1] = 255; l.atm[2] = 255;
    CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_neg, base, out), 1);
    CHECK_EQ_I(out[0], 255);
    CHECK_EQ_I(out[1], 255);
    CHECK_EQ_I(out[2], 255);

    /* Extremos int16 en L, M y normales: todo en int64, sin desbordar, y
     * comparado con la referencia entera de 64 bits. */
    {
        int k, c;
        int16_t n_max[3] = {4096, 4096, 4096};
        uint8_t b_max[3] = {255, 255, 255};
        int64_t d[3];
        int64_t base64[3] = {255, 255, 255};
        int64_t atm64[3] = {8, 6, 36};

        for (k = 0; k < 3; k++) {
            l.L[k * 3 + 0] = 32767;
            l.L[k * 3 + 1] = 32767;
            l.L[k * 3 + 2] = 32767;
        }
        for (c = 0; c < 9; c++) {
            l.M[c] = 32767;
        }
        l.amb[0] = l.amb[1] = l.amb[2] = 80;
        l.atm[0] = 8; l.atm[1] = 6; l.atm[2] = 36;
        l.fade = 1000;
        for (k = 0; k < 3; k++) {
            int64_t dot = (int64_t)32767 * 4096 * 3;
            d[k] = gex_actor_light_sar12(dot);
        }
        CHECK_EQ_I(gex_actor_light_shade_vertex(&l, n_max, b_max, out), 1);
        for (c = 0; c < 3; c++) {
            int64_t sum = (int64_t)32767 * (d[0] + d[1] + d[2]);
            int64_t ic = 80 + gex_actor_light_sar12(sum);
            int64_t lit;
            int64_t o;
            if (ic > 0x1000) {
                ic = 0x1000;
            }
            lit = gex_actor_light_sar12(base64[c] * ic);
            o = lit + gex_actor_light_sar12((atm64[c] - lit) * 1000);
            if (o < 0) {
                o = 0;
            }
            if (o > 255) {
                o = 255;
            }
            CHECK_EQ_I(out[c], o);
        }
        /* El producto M*d de esta prueba supera el rango de int32. */
        CHECK((int64_t)32767 * (d[0] + d[1] + d[2]) > 2147483647LL);
    }

    /* Ambase las salidas de los casos anteriores son bytes 0..255. */
    CHECK(sizeof(out) == 3);
}

int main(void)
{
    test_normals();
    test_sar12();
    test_rotation();
    test_load_and_reconstruct();
    test_formula_cases();
    test_limits();

    printf("test_actor_light: %d comprobaciones, %d fallos\n", checks,
           failures);
    return failures == 0 ? 0 : 1;
}
