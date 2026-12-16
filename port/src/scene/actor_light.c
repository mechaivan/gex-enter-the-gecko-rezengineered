/*
 * actor_light.c - iluminacion Q12 por vertice del anfitrion (S-31).
 *
 * Vease gex/actor_light.h. Implementacion entera, sin flotantes ni
 * dependencias de plataforma.
 */

#include "gex/actor_light.h"

#include "actor_light_gex.h"

#include <string.h>

_Static_assert(sizeof(kGexActorNormalQ12) / sizeof(kGexActorNormalQ12[0]) ==
                   GEX_ACTOR_LIGHT_NORMAL_COUNT,
               "la tabla generada debe tener 244 normales");

/* Respaldo documentado de la atmosfera del paso de actores (S-30): MAP7
 * imagen+0x48 = 08 06 24. Solo se usa si la imagen no cubre la cabecera. */
#define GEX_ACTOR_LIGHT_FALLBACK_ATM_R 8u
#define GEX_ACTOR_LIGHT_FALLBACK_ATM_G 6u
#define GEX_ACTOR_LIGHT_FALLBACK_ATM_B 36u

#define LIGHT_REC_L_OFFSET  0x00u
#define LIGHT_REC_M_OFFSET  0x20u

static uint16_t light_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static int16_t light_s16(const uint8_t *p)
{
    return (int16_t)light_u16(p);
}

static uint32_t light_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int32_t gex_actor_light_sar12(int64_t v)
{
    if (v >= 0) {
        return (int32_t)(v >> 12);
    }
    /* Equivalente a sar 12 aritmetico sin depender del comportamiento de
     * desplazamiento de negativos del compilador: floor(v / 4096). */
    return (int32_t)(~((~v) >> 12));
}

const int16_t *gex_actor_light_normal(uint32_t index)
{
    if (index >= GEX_ACTOR_LIGHT_NORMAL_COUNT) {
        return NULL;
    }
    return kGexActorNormalQ12[index];
}

uint32_t gex_actor_light_normal_fnv1a(void)
{
    uint32_t h = 2166136261u;
    size_t i;
    int j;

    /* Mismo orden que el volcado: 244 entradas x 3 int16 little-endian. */
    for (i = 0; i < GEX_ACTOR_LIGHT_NORMAL_COUNT; i++) {
        for (j = 0; j < 3; j++) {
            uint16_t u = (uint16_t)kGexActorNormalQ12[i][j];
            h ^= (uint32_t)(u & 0xFFu);
            h *= 16777619u;
            h ^= (uint32_t)(u >> 8);
            h *= 16777619u;
        }
    }
    return h;
}

int gex_actor_light_shade_vertex(const gex_actor_light *light,
                                 const int16_t normal[3],
                                 const uint8_t base[3],
                                 uint8_t out[3])
{
    int32_t d[3];
    int k, c;

    if (light == NULL || normal == NULL || base == NULL || out == NULL) {
        return 0;
    }

    /* d_k = max(0, sar12(L_k . n)) */
    for (k = 0; k < 3; k++) {
        int64_t dot;
        dot = (int64_t)light->L[k * 3 + 0] * normal[0] +
              (int64_t)light->L[k * 3 + 1] * normal[1] +
              (int64_t)light->L[k * 3 + 2] * normal[2];
        {
            int32_t v = gex_actor_light_sar12(dot);
            if (v < 0) {
                v = 0;
            }
            d[k] = v;
        }
    }

    /* i_c = min(0x1000, amb_c + sar12(sum_k M[c][k] * d_k)) */
    for (c = 0; c < 3; c++) {
        int64_t sum = (int64_t)light->M[c * 3 + 0] * d[0] +
                      (int64_t)light->M[c * 3 + 1] * d[1] +
                      (int64_t)light->M[c * 3 + 2] * d[2];
        int64_t ic = (int64_t)light->amb[c] + gex_actor_light_sar12(sum);
        int64_t lit;
        int64_t outc;

        if (ic > 0x1000) {
            ic = 0x1000;
        }
        lit = gex_actor_light_sar12((int64_t)base[c] * ic);
        outc = lit + gex_actor_light_sar12(
                         ((int64_t)light->atm[c] - lit) * light->fade);
        /* Recorte final 0..255 del contrato de S-30 §5. */
        if (outc < 0) {
            outc = 0;
        } else if (outc > 255) {
            outc = 255;
        }
        out[c] = (uint8_t)outc;
    }
    return 1;
}

int gex_actor_light_shade(const gex_actor_light *light,
                          const int16_t n0[3], const int16_t n1[3],
                          const int16_t n2[3],
                          const uint8_t base[3],
                          uint8_t out[3][3])
{
    if (light == NULL || n0 == NULL || n1 == NULL || n2 == NULL ||
        base == NULL || out == NULL) {
        return 0;
    }
    /* Tres sombreados independientes: cada vertice usa solo su normal. */
    if (!gex_actor_light_shade_vertex(light, n0, base, out[0])) {
        return 0;
    }
    if (!gex_actor_light_shade_vertex(light, n1, base, out[1])) {
        return 0;
    }
    return gex_actor_light_shade_vertex(light, n2, base, out[2]);
}

void gex_actor_light_rotation_from_pose(const int16_t pose_m[9],
                                        int16_t rot_out[9])
{
    int c, j;

    if (pose_m == NULL || rot_out == NULL) {
        return;
    }
    /* La matriz de la pose se aplica por filas a los vertices
     * (world[k] = sum_j m[k*3+j]*local[j]); la rotacion de luces R usa la
     * traspuesta (verificado en S-31 contra la captura de S-30). */
    for (c = 0; c < 3; c++) {
        for (j = 0; j < 3; j++) {
            rot_out[c * 3 + j] = pose_m[j * 3 + c];
        }
    }
}

void gex_actor_light_host_attached(gex_actor_attached_light *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->present = 1;
    out->direction[0] = -3042;
    out->direction[1] = 549;
    out->direction[2] = 2913;
    out->scale = 4096;
    out->color[0] = 255u;
    out->color[1] = 123u;
    out->color[2] = 43u;
}

int gex_actor_light_atmosphere(const uint8_t *image, size_t image_size,
                               uint8_t atm[3])
{
    if (atm == NULL) {
        return 0;
    }
    if (image != NULL && image_size > GEX_ACTOR_LIGHT_DFX_ATMOSPHERE + 2u) {
        atm[0] = image[GEX_ACTOR_LIGHT_DFX_ATMOSPHERE + 0u];
        atm[1] = image[GEX_ACTOR_LIGHT_DFX_ATMOSPHERE + 1u];
        atm[2] = image[GEX_ACTOR_LIGHT_DFX_ATMOSPHERE + 2u];
        return 1;
    }
    atm[0] = GEX_ACTOR_LIGHT_FALLBACK_ATM_R;
    atm[1] = GEX_ACTOR_LIGHT_FALLBACK_ATM_G;
    atm[2] = GEX_ACTOR_LIGHT_FALLBACK_ATM_B;
    return 0;
}

int gex_actor_light_load(const uint8_t *image, size_t image_size,
                         uint32_t light_index, const int16_t rot[9],
                         const gex_actor_attached_light *attached,
                         gex_actor_light *out)
{
    uint32_t count;
    uint32_t table;
    size_t rec_off;
    int16_t raw_l[9];
    int16_t m[9];
    uint8_t atm[3];
    int i, c;

    if (image == NULL || rot == NULL || out == NULL) {
        return 0;
    }
    if (image_size < GEX_ACTOR_LIGHT_DFX_HEADER) {
        return 0;
    }

    count = light_u32(image + GEX_ACTOR_LIGHT_DFX_COUNT);
    table = light_u32(image + GEX_ACTOR_LIGHT_DFX_TABLE);
    if (light_index >= count) {
        return 0;
    }
    /* Validar la tabla y el registro de 64 B contra la imagen sin desbordar. */
    if ((uint64_t)table + (uint64_t)light_index * GEX_ACTOR_LIGHT_DFX_RECORD +
            GEX_ACTOR_LIGHT_DFX_RECORD >
        (uint64_t)image_size) {
        return 0;
    }
    rec_off = (size_t)table + (size_t)light_index * GEX_ACTOR_LIGHT_DFX_RECORD;

    memset(out, 0, sizeof(*out));

    /* L0, L1 y L2 crudas del registro, y M por filas M[3*c + k]. */
    for (i = 0; i < 9; i++) {
        raw_l[i] = light_s16(image + rec_off + LIGHT_REC_L_OFFSET + (size_t)i * 2u);
        m[i] = light_s16(image + rec_off + LIGHT_REC_M_OFFSET + (size_t)i * 2u);
    }

    if (attached != NULL && attached->present) {
        /* Rama 0x45FEBA: la luz adjunta forma L2 (direccion * escala >> 12)
         * y la tercera columna de M (color del registro * 16). */
        for (c = 0; c < 3; c++) {
            int32_t l2 = gex_actor_light_sar12(
                (int64_t)attached->direction[c] * attached->scale);
            raw_l[6 + c] = (int16_t)l2;
            m[2 + c * 3] = (int16_t)((uint16_t)attached->color[c] << 4);
        }
    }
    /* Si no hay luz adjunta (node+0xA0 == 0) L2 y la tercera columna de M
     * quedan tomadas del registro, como en la rama 0x460223/0x4604ED. */

    /* Rotacion de las tres luces: L'[r][c] = sar12(sum_j R[c][j]*raw[r][j]). */
    for (i = 0; i < 3; i++) {
        for (c = 0; c < 3; c++) {
            int64_t acc = (int64_t)rot[c * 3 + 0] * raw_l[i * 3 + 0] +
                          (int64_t)rot[c * 3 + 1] * raw_l[i * 3 + 1] +
                          (int64_t)rot[c * 3 + 2] * raw_l[i * 3 + 2];
            out->L[i * 3 + c] = (int16_t)gex_actor_light_sar12(acc);
        }
    }
    memcpy(out->M, m, sizeof(out->M));

    /* Ambiente: FUN_00460678 con las tramas de luz de imagen+0x73C. */
    for (c = 0; c < 3; c++) {
        out->amb[c] = (int16_t)(((uint32_t)image[GEX_ACTOR_LIGHT_DFX_AMBIENT +
                                                      (uint32_t)c] >> 1) << 4);
    }
    /* Atmosfera del paso de actores (imagen+0x48), nunca la de nivel +0x40. */
    (void)gex_actor_light_atmosphere(image, image_size, atm);
    for (c = 0; c < 3; c++) {
        out->atm[c] = atm[c];
    }
    /* fade = 0 en todo el sombreado del anfitrion (S-30 §4.3). */
    out->fade = 0;
    return 1;
}
