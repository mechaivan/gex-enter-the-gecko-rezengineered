/*
 * actor_scene.c - capa de actores dinamicos del menu de MAP7 (S-18).
 *
 * Vase gex/actor_scene.h. Todos los numeros de colocacion y la pose del
 * anfitrion son medidos; ver docs/reports/scene/S18_MAP7_ACTORS.md.
 */

#include "gex/actor_scene.h"

#include "gex/actor.h"
#include "gex/actor_light.h"
#include "gex/flame.h"
#include "actor_orbit_dork.h"
#include "actor_pose_gex.h"
#include "actor_anim_gex.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Modelo interno                                                      */
/* ------------------------------------------------------------------ */

typedef struct actor_poly {
    uint16_t idx[3];
    uint8_t  u[3];
    uint8_t  v[3];
    uint16_t texture;     /* indice de textura del .VFX */
    uint8_t  mode;        /* bits 14-15 del registro UV */
    int8_t   layer;
    uint32_t color;       /* AARRGGBB de emision (sin textura) */
    uint8_t  textured;
    /* S-31: solo ruta iluminada del anfitrion. */
    uint8_t  normal[3];   /* indices en la tabla Q12 de 244 normales */
    uint8_t  base[3];     /* RGB base: plano crudo / tinte S-28 deshecho */
    /* S-35: flags del poligono (+0x06 del registro; 0x05FF plano / 0x07FF
     * texturado). El bit 0x200 marca los texturados y es el que el emisor
     * original consulta para leer la capa y sumar layer*2 al bucket. */
    uint16_t flags;
} actor_poly;

typedef struct actor_mesh {
    int16_t   (*verts)[3];
    size_t      vcount;
    actor_poly *polys;
    size_t      pcount;
} actor_mesh;

struct gex_actor_scene {
    actor_mesh host;
    actor_mesh lamps;
    actor_mesh torches;
    actor_mesh ufo;
    uint16_t   textures[GEX_ACTOR_SCENE_MAX_TEXTURES];
    size_t     texture_count;
    int        ufo_visible;
    int16_t    ufo_last[3];
    /* S-31: luz Q12 del anfitrion reconstruida del registro 0 del .DFX. */
    gex_actor_light host_light;
    int        host_light_valid;
    /* S-33: rig del anfitrion (vertices locales + subparte duena) para
     * reproducir los clips originales por subpartes en cada emision. */
    int16_t   (*host_local)[3];
    int32_t    *host_owner;
    size_t      host_rig_vertices;
    uint32_t    host_anim_frame;
    int         host_anim_valid;
    /* S-35: variante de emision del anfitrion y contadores de la ultima. */
    gex_actor_host_mode host_mode;
    size_t      host_emitted;
    size_t      host_culled_back;
    size_t      host_culled_degenerate;
    size_t      host_depth_clipped;
    size_t      host_bucket_dropped;
    int32_t     host_bucket_min;
    int32_t     host_bucket_max;
};

/*
 * Colocaciones medidas (registro de objeto del .DFX: +0x0C yaw, +0x10
 * posicion 3 x int16). Las cuatro lamparas y las dos antorchas estan en la
 * tabla de objetos de MAP7; el anfitrion no (lo coloca el codigo), por eso
 * su ancla es una reconstruccion documentada.
 */
static const int32_t kLampPosition[4][3] = {
    { 3640,  1270,   97},   /* registro 0x982C */
    { 4276, -1094,   97},   /* registro 0x979C */
    { 5766,  3325, -290},   /* registro 0x97CC */
    { 6272,  2599, -290},   /* registro 0x97FC */
};

static const int32_t kTorchPosition[2][3] = {
    { 4098,   585, 384},    /* registro 0x8F2C, yaw -11 */
    { 4098,  -284, 384},    /* registro 0x8F5C, yaw -2042 */
};

/* S-28: tinte historico de los poligonos TEXTURADOS del anfitrion. La
 * constante estaba mal transcrita y se corrigio a `0xFF633942`. S-33 (a partir
 * de S-32) demuestra que el original NO aplica ese tinte: usa la base real
 * [UV+0xC] = 0x808080 y la tabla min(2c,255). Se conserva solo como
 * referencia historica; ya no se aplica al anfitrion. */
#define GEX_ACTOR_HOST_TINT 0xFF633942u /* (0x63,0x39,0x42) x2 = (198,114,132) */
#define GEX_ACTOR_NO_TINT   0xFFFFFFFFu

/*
 * S-26: color de emision de un poligono plano del actor.
 *
 * S-25 demostro, con las instrucciones de FUN_0046ACD0 (0x46B1C0 lee
 * 0x6474C4 como R, 0x46B1D3 lee 0x6474C5 como G y 0x46B1E7 lee 0x6474C6
 * como B), que el payload del poligono es 0x00BBGGRR: byte 0 = R, byte 1 =
 * G y byte 2 = B. La lectura anterior tomaba el byte 2 como R y el byte 0
 * como B, de modo que intercambiaba rojo y azul (0x301FBAE1, naranja
 * (225,186,31) en el motor, salia cian (31,186,225) en el port).
 *
 * La division entre 2 no es una perdida de color: `color_to_vertex`
 * (geometry.c) aplica a TODO vertice la tabla del original 0x555158,
 * `tabla[c] = min(2*c, 255)`. Entregar aqui la mitad hace que esa tabla
 * devuelva el valor del motor (a lo sumo 1 menos por el truncamiento de los
 * canales impares: 225 -> 112 -> 224; 31 -> 15 -> 30). Sin dividir, la tabla
 * satura (min(2*225,255) = 255) y el actor sale neon. La compensacion se
 * aplica UNA sola vez, en geometry.c; aqui solo se reordena el payload.
 */
static uint32_t actor_payload_color(uint32_t payload)
{
    uint32_t r = payload & 0xFFu;
    uint32_t g = (payload >> 8) & 0xFFu;
    uint32_t b = (payload >> 16) & 0xFFu;

    r /= 2u;
    g /= 2u;
    b /= 2u;
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

/* S-31: bases RGB de la ruta iluminada del anfitrion. */
/* Poligono plano: payload crudo 0x00BBGGRR (byte 0 = R, 1 = G, 2 = B), sin
 * dividir entre 2 y sin pasar por la tabla min(2c,255): la iluminacion Q12
 * recibe el color base real del motor. */
static void actor_host_flat_base(uint32_t payload, uint8_t rgb[3])
{
    rgb[0] = (uint8_t)(payload & 0xFFu);
    rgb[1] = (uint8_t)((payload >> 8) & 0xFFu);
    rgb[2] = (uint8_t)((payload >> 16) & 0xFFu);
}

static uint32_t actor_argb(const uint8_t rgb[3])
{
    return 0xFF000000u | ((uint32_t)rgb[0] << 16) |
           ((uint32_t)rgb[1] << 8) | (uint32_t)rgb[2];
}

#ifdef GEX_ACTOR_SCENE_TEST
/* Gancho de pruebas (mismo patron que GEX_GEOM_TEST_FAULT_INJECT): expone la
 * decodificacion exacta que usa el cargador de la capa. */
uint32_t gex_actor_scene_test_payload_color(uint32_t payload)
{
    return actor_payload_color(payload);
}
#endif

/* S-33: el ancla (2850,175,22) es el origen de la pose medida (registro 0),
 * el pie del actor. La escala 3/4 de S-19 queda retirada. */

/*
 * Ancla del anfitrion (S-19). La pose medida (actor_pose_gex.h) se trazó sobre
 * el objeto de la escultura `gex_____` y su registro 0 lleva la posicion de
 * mundo de ese objeto: (2850,175,22), que es el pie de la figura en el plano
 * del suelo. S-18 la sustituyo por una retroproyeccion de (480,364) en
 * 512x384 que, con la camara medida del 428, cae en (2641,99,0) y proyecta
 * otra vez sobre (480,364) = (960,728) en 1024x768: la esquina inferior
 * derecha, no los pies. Medido en la referencia original de S-19, los pies
 * estan en (640,600) de 1024x768 = (320,300) de 512x384, y el origen de la
 * pose (2850,175,22) proyecta exactamente ahi (317,8 / 299,5). Por eso la
 * pose se aplica **sin sesgo**: el ancla es su propio origen.
 */

/* Base Q12 por columnas de la rotacion en z del registro (yaw -11 y -2042). */
static const int16_t kTorchBasis[2][3][3] = {
    {{ 4095,  -69, 0}, {  69, 4095, 0}, {0, 0, 4096}},
    {{-4095,  -37, 0}, {  37,-4095, 0}, {0, 0, 4096}},
};

static const int16_t kIdentityBasis[3][3] = {
    {4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096},
};

/* sar 12 definido para negativos (mismo criterio que menu.c). */
static int32_t actor_sar12(int32_t v)
{
    return (v >= 0) ? (v >> 12) : ~(~v >> 12);
}

static int32_t actor_clamp16(int32_t v)
{
    if (v > 32767) {
        return 32767;
    }
    if (v < -32768) {
        return -32768;
    }
    return v;
}

/* ------------------------------------------------------------------ */
/* S-33: reproductor original de clips del anfitrion                   */
/* ------------------------------------------------------------------ */

/*
 * Reproduce la matematica medida en el ejecutable original (0x46fe16 y
 * helpers 0x46d6cc/0x46cd38/0x46c3a4/0x46ba10/0x4698b0/0x46999c/0x46d75f):
 *
 *  - rotacion local: Rx(e0) * Ry(e1) * Rz(e2) con la tabla de seno real
 *    (0x646c20, 1025 int16, 0x1000 = 360 grados), cada producto Q12 con
 *    sar 12 (redondeo hacia -infinito) y resultado envuelto a int16;
 *  - escala local: columnas multiplicadas por s[c] con sar 12 (floor) y
 *    envuelta a int16;
 *  - jerarquia: Mw[i] = Mw[padre] * L[i] (raiz: rootM * L[i]);
 *    Pw[i] = Pw[padre] + sar12(Mw[padre] * t_local[i]) (raiz: rootP + ...);
 *  - vertex final: world = sar12(Mw[sub] * local) + Pw[sub].
 *
 * Validado fuera del port contra 66/66 poses idle capturadas (claves
 * 393..458) y contra las 2841 poses capturadas de S-32. El redondeo floor
 * (sar 12) es el que reproduce exactamente el clip 7 (52/52) con sus
 * canales de escala activos.
 */

static int32_t host_anim_wrap16(int32_t v)
{
    uint32_t u = (uint32_t)v & 0xFFFFu;
    return (u >= 0x8000u) ? (int32_t)u - 0x10000 : (int32_t)u;
}

static int16_t host_anim_sin(int32_t angle)
{
    int32_t a = angle & 0xFFF;

    if (a < 0x400) {
        return gex_actor_anim_sin[a];
    }
    if (a < 0x800) {
        return gex_actor_anim_sin[0x800 - a];
    }
    if (a < 0xC00) {
        return (int16_t)-gex_actor_anim_sin[a - 0x800];
    }
    return (int16_t)-gex_actor_anim_sin[0x1000 - a];
}

static int16_t host_anim_cos(int32_t angle)
{
    return host_anim_sin(angle + 0x400);
}

/* Producto 3x3 Q12 con sar 12 y resultado envuelto a int16 (0x4698b0). */
static void host_anim_mul(const int32_t a[3][3], const int32_t b[3][3],
                          int32_t out[3][3])
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            int32_t v = a[i][0] * b[0][j] + a[i][1] * b[1][j] +
                        a[i][2] * b[2][j];
            out[i][j] = host_anim_wrap16(actor_sar12(v));
        }
    }
}

/* Identidad + Rz(e2) + Ry(e1) + Rx(e0), en el orden exacto de 0x46d6cc. */
static void host_anim_euler(int32_t e0, int32_t e1, int32_t e2,
                            int32_t out[3][3])
{
    int32_t m[3][3] = {
        {4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}
    };
    int32_t r[3][3];
    int32_t tmp[3][3];
    int32_t s, c;

    /* Rz(e2): [[c,-s,0],[s,c,0],[0,0,4096]] */
    s = host_anim_sin(e2);
    c = host_anim_cos(e2);
    r[0][0] = c;     r[0][1] = -s;    r[0][2] = 0;
    r[1][0] = s;     r[1][1] = c;     r[1][2] = 0;
    r[2][0] = 0;     r[2][1] = 0;     r[2][2] = 4096;
    host_anim_mul(r, m, tmp);
    memcpy(m, tmp, sizeof(m));

    /* Ry(e1): [[c,0,s],[0,4096,0],[-s,0,c]] */
    s = host_anim_sin(e1);
    c = host_anim_cos(e1);
    r[0][0] = c;     r[0][1] = 0;     r[0][2] = s;
    r[1][0] = 0;     r[1][1] = 4096;  r[1][2] = 0;
    r[2][0] = -s;    r[2][1] = 0;     r[2][2] = c;
    host_anim_mul(r, m, tmp);
    memcpy(m, tmp, sizeof(m));

    /* Rx(e0): [[4096,0,0],[0,c,-s],[0,s,c]] */
    s = host_anim_sin(e0);
    c = host_anim_cos(e0);
    r[0][0] = 4096;  r[0][1] = 0;     r[0][2] = 0;
    r[1][0] = 0;     r[1][1] = c;     r[1][2] = -s;
    r[2][0] = 0;     r[2][1] = s;     r[2][2] = c;
    host_anim_mul(r, m, tmp);
    memcpy(out, tmp, sizeof(tmp));
}

static const gex_actor_anim_clip *host_anim_clip(uint32_t slot)
{
    uint32_t i;

    for (i = 0; i < GEX_ACTOR_ANIM_HOST_CLIP_COUNT; i++) {
        if (gex_actor_anim_host_clips[i].slot == slot) {
            return &gex_actor_anim_host_clips[i];
        }
    }
    return NULL;
}

/*
 * Planificacion original: BP 0..3224 de la tabla medida; a partir de 3225 no
 * hay captura y se repite el bucle idle del clip 0 (33 ticks: frames 0..31 y
 * 31), el mismo patron observado en 544..708. Ver actor_anim_gex.h.
 */
static void host_anim_schedule(uint32_t frame, uint32_t *slot,
                               uint32_t *clip_frame)
{
    if (frame < GEX_ACTOR_ANIM_HOST_SCHEDULE_LEN) {
        uint32_t code = gex_actor_anim_host_schedule[frame];
        *slot = code >> 8;
        *clip_frame = code & 0xFFu;
        return;
    }
    *slot = 0u;
    {
        uint32_t t = (frame - 544u) % 33u;
        *clip_frame = (t >= 31u) ? 31u : t;
    }
}

/* Escribe la pose de mundo de las 40 subpartes para el fotograma BP dado. */
static int host_anim_play(uint32_t frame,
                          gex_actor_pose_entry pose[GEX_ACTOR_ANIM_HOST_SUBPARTS])
{
    int32_t root_m[3][3];
    int32_t root_p[3] = {
        gex_actor_gex_host_pose[0].p[0],
        gex_actor_gex_host_pose[0].p[1],
        gex_actor_gex_host_pose[0].p[2]
    };
    int32_t local_m[GEX_ACTOR_ANIM_HOST_SUBPARTS][3][3];
    int32_t mw[GEX_ACTOR_ANIM_HOST_SUBPARTS][3][3];
    int32_t pw[GEX_ACTOR_ANIM_HOST_SUBPARTS][3];
    uint32_t slot;
    uint32_t clip_frame;
    const gex_actor_anim_clip *clip;
    uint32_t cursor;
    uint32_t nf;
    uint32_t i;
    int r, c, k;

    host_anim_schedule(frame, &slot, &clip_frame);
    clip = host_anim_clip(slot);
    if (clip == NULL || clip->frames == 0u || clip->stream == NULL) {
        return 0;
    }
    nf = clip->frames;
    if (clip_frame >= nf) {
        clip_frame = nf - 1u;
    }
    cursor = clip_frame;
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            root_m[r][c] = gex_actor_gex_host_pose[0].m[r * 3 + c];
        }
    }

    /* Paso 1: rotacion y escala locales, en el orden del stream. */
    for (i = 0; i < GEX_ACTOR_ANIM_HOST_SUBPARTS; i++) {
        uint32_t mask = clip->masks[i];
        const int16_t *defs = &clip->defs[i * 6u];
        int32_t scale[3] = {4096, 4096, 4096};

        if ((mask & 7u) != 0u) {
            int32_t e[3];
            for (k = 0; k < 3; k++) {
                if ((mask & (1u << k)) != 0u) {
                    e[k] = clip->stream[cursor];
                    cursor += nf;
                } else {
                    e[k] = defs[3 + k];
                }
            }
            host_anim_euler(e[0], e[1], e[2], local_m[i]);
        } else if (defs[3] != 0 || defs[4] != 0 || defs[5] != 0) {
            host_anim_euler(defs[3], defs[4], defs[5], local_m[i]);
        } else {
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 3; c++) {
                    local_m[i][r][c] = (r == c) ? 4096 : 0;
                }
            }
        }
        if ((mask & 0x1C0u) != 0u) {
            for (k = 0; k < 3; k++) {
                if ((mask & (0x40u << k)) != 0u) {
                    scale[k] = clip->stream[cursor];
                    cursor += nf;
                }
            }
        }
        if (scale[0] != 4096 || scale[1] != 4096 || scale[2] != 4096) {
            for (r = 0; r < 3; r++) {
                for (c = 0; c < 3; c++) {
                    local_m[i][r][c] = host_anim_wrap16(
                        actor_sar12(local_m[i][r][c] * scale[c]));
                }
            }
        }
    }
    for (i = 0; i < GEX_ACTOR_ANIM_HOST_SUBPARTS; i++) {
        int32_t parent = gex_actor_anim_host_parent[i];
        if (parent < 0) {
            host_anim_mul(root_m, local_m[i], mw[i]);
        } else {
            host_anim_mul(mw[parent], local_m[i], mw[i]);
        }
    }

    /* Paso 2: traslaciones (mismo cursor, a continuacion de rot+escala). */
    for (i = 0; i < GEX_ACTOR_ANIM_HOST_SUBPARTS; i++) {
        uint32_t mask = clip->masks[i];
        const int16_t *defs = &clip->defs[i * 6u];
        int32_t t[3];
        int32_t parent = gex_actor_anim_host_parent[i];
        const int32_t (*mp)[3] = (parent < 0) ? root_m : mw[parent];
        const int32_t *pp = (parent < 0) ? root_p : pw[parent];

        if ((mask & 0x38u) != 0u) {
            for (k = 0; k < 3; k++) {
                if ((mask & (0x8u << k)) != 0u) {
                    t[k] = clip->stream[cursor];
                    cursor += nf;
                } else {
                    t[k] = defs[k];
                }
            }
        } else {
            t[0] = defs[0];
            t[1] = defs[1];
            t[2] = defs[2];
        }
        for (r = 0; r < 3; r++) {
            int32_t acc = mp[r][0] * t[0] + mp[r][1] * t[1] +
                          mp[r][2] * t[2];
            pw[i][r] = pp[r] + actor_sar12(acc);
        }
    }

    for (i = 0; i < GEX_ACTOR_ANIM_HOST_SUBPARTS; i++) {
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 3; c++) {
                pose[i].m[r * 3 + c] = (int16_t)mw[i][r][c];
            }
            pose[i].p[r] = pw[i][r];
        }
    }
    return 1;
}

/* Actualiza los vertices de mundo del anfitrion (cachea el ultimo BP). */
static int host_anim_apply(gex_actor_scene *scene, uint32_t frame)
{
    gex_actor_pose_entry pose[GEX_ACTOR_ANIM_HOST_SUBPARTS];
    size_t v;

    if (scene->host_anim_valid && scene->host_anim_frame == frame) {
        return 1;
    }
    if (scene->host_local == NULL || scene->host_owner == NULL ||
        scene->host_rig_vertices != scene->host.vcount) {
        return 0;
    }
    if (!host_anim_play(frame, pose)) {
        return 0;
    }
    for (v = 0; v < scene->host_rig_vertices; v++) {
        int32_t sub = scene->host_owner[v];
        const gex_actor_pose_entry *e;
        const int16_t *local;
        int k;

        if (sub < 0 || sub >= (int32_t)GEX_ACTOR_ANIM_HOST_SUBPARTS) {
            return 0;
        }
        e = &pose[sub];
        local = scene->host_local[v];
        for (k = 0; k < 3; k++) {
            int32_t acc = (int32_t)e->m[k * 3 + 0] * local[0] +
                          (int32_t)e->m[k * 3 + 1] * local[1] +
                          (int32_t)e->m[k * 3 + 2] * local[2];
            int32_t world = actor_sar12(acc) + e->p[k];
            scene->host.verts[v][k] = (int16_t)actor_clamp16(world);
        }
    }
    scene->host_anim_frame = frame;
    scene->host_anim_valid = 1;
    return 1;
}

/* Lee los vertices locales y la subparte duena del modelo tuxgex2_. */
static int host_load_rig(gex_actor_scene *scene, const uint8_t *image,
                         size_t image_size)
{
    gex_actor_class cls;
    gex_actor_model model;
    int16_t (*local)[3];
    int32_t *owner;
    size_t i;
    int32_t sub;

    if (gex_actor_class_find(image, image_size, "tuxgex2_", &cls) !=
        GEX_ACTOR_OK) {
        return 0;
    }
    if (gex_actor_model_read(image, image_size, &cls, 0, &model) !=
        GEX_ACTOR_OK) {
        return 0;
    }
    if (model.vertex_count != scene->host.vcount ||
        model.subpart_count != GEX_ACTOR_ANIM_HOST_SUBPARTS) {
        return 0;
    }
    local = (int16_t (*)[3])malloc((size_t)model.vertex_count *
                                   sizeof(*local));
    owner = (int32_t *)malloc((size_t)model.vertex_count * sizeof(*owner));
    if (local == NULL || owner == NULL) {
        free(local);
        free(owner);
        return 0;
    }
    for (i = 0; i < model.vertex_count; i++) {
        owner[i] = -1;
        if (gex_actor_vertex(image, image_size, &model, i, local[i]) !=
            GEX_ACTOR_OK) {
            free(local);
            free(owner);
            return 0;
        }
    }
    for (sub = 1; sub < (int32_t)model.subpart_count; sub++) {
        gex_actor_subpart part;
        int32_t v;

        if (gex_actor_read_subpart(image, image_size, &model,
                                   (size_t)sub, &part) != GEX_ACTOR_OK) {
            free(local);
            free(owner);
            return 0;
        }
        if (part.first_vertex < 0 || part.last_vertex < 0) {
            continue;
        }
        for (v = part.first_vertex; v <= part.last_vertex; v++) {
            if ((uint32_t)v < model.vertex_count) {
                owner[v] = sub;
            }
        }
    }
    for (i = 0; i < model.vertex_count; i++) {
        if (owner[i] < 0) {
            free(local);
            free(owner);
            return 0;
        }
    }
    scene->host_local = local;
    scene->host_owner = owner;
    scene->host_rig_vertices = model.vertex_count;
    return 1;
}

#ifdef GEX_ACTOR_SCENE_TEST
/* Gancho de pruebas: planificacion y pose (40 x 9 int16 + 40 x 3 int32). */
int gex_actor_scene_test_host_anim(uint32_t frame, uint16_t *slot,
                                   uint16_t *clip_frame, int16_t *m_out,
                                   int32_t *p_out)
{
    gex_actor_pose_entry pose[GEX_ACTOR_ANIM_HOST_SUBPARTS];
    uint32_t s, f;
    uint32_t i;
    int k;

    host_anim_schedule(frame, &s, &f);
    if (slot != NULL) {
        *slot = (uint16_t)s;
    }
    if (clip_frame != NULL) {
        *clip_frame = (uint16_t)f;
    }
    if (m_out == NULL || p_out == NULL) {
        return 1;
    }
    if (!host_anim_play(frame, pose)) {
        return 0;
    }
    for (i = 0; i < GEX_ACTOR_ANIM_HOST_SUBPARTS; i++) {
        for (k = 0; k < 9; k++) {
            m_out[i * 9u + (size_t)k] = pose[i].m[k];
        }
        for (k = 0; k < 3; k++) {
            p_out[i * 3u + (size_t)k] = pose[i].p[k];
        }
    }
    return 1;
}
#endif

/* ------------------------------------------------------------------ */
/* Orbita del OVNI                                                     */
/* ------------------------------------------------------------------ */

/*
 * La captura del trazador (s18_tr13.tsv) muestreo el actor a 25 Hz (40 ms).
 * El bucle logico del port es de 60 Hz, asi que una muestra cada 12/5
 * actualizaciones reproduce la velocidad medida (25 muestras/s).
 *
 * La traza tiene dos tramos dibujados: la salida (muestras 0..120, 4,84 s)
 * y el regreso (muestras 121..279). Entre los dos hay 14,6 s en los que el
 * original **no dibuja** el OVNI (culling/oclusion); se conserva ese hueco
 * para no inventar una posicion que la captura no tiene. El ciclo completo
 * dura 1545 actualizaciones (25,75 s).
 *
 * El reloj de actores empieza con la trayectoria de camara y la muestra 0
 * cae en el fotograma 414 (primera muestra dibujada por el trazador, casi
 * el final del vuelo de 428): la fase se aplica aqui, no en el llamador.
 */
#define GEX_ORBIT_STEP_NUM  12u
#define GEX_ORBIT_STEP_DEN   5u
#define GEX_ORBIT_LEG1      121u
#define GEX_ORBIT_GAP       874u
#define GEX_ORBIT_LEG1_FRAMES \
    ((GEX_ORBIT_LEG1 * GEX_ORBIT_STEP_NUM) / GEX_ORBIT_STEP_DEN)
#define GEX_ORBIT_LEG2_FRAMES \
    (((GEX_ACTOR_DORK_ORBIT_COUNT - GEX_ORBIT_LEG1) * GEX_ORBIT_STEP_NUM) / \
     GEX_ORBIT_STEP_DEN)
#define GEX_ORBIT_PERIOD \
    (GEX_ORBIT_LEG1_FRAMES + GEX_ORBIT_GAP + GEX_ORBIT_LEG2_FRAMES)

/*
 * Devuelve 1 y la muestra de la orbita para el fotograma pedido (contado
 * desde el inicio de la trayectoria), o 0 si en ese instante el original no
 * dibuja el OVNI. No extrapola: fuera de la ventana medida el OVNI no se
 * emite.
 */
static int actor_orbit_sample(uint32_t frame, const int16_t **out)
{
    uint32_t t;

    if (frame < GEX_ACTOR_SCENE_UFO_START_FRAME) {
        return 0;
    }
    t = (frame - GEX_ACTOR_SCENE_UFO_START_FRAME) % GEX_ORBIT_PERIOD;
    uint32_t idx;

    if (t < GEX_ORBIT_LEG1_FRAMES) {
        idx = (t * GEX_ORBIT_STEP_DEN) / GEX_ORBIT_STEP_NUM;
        if (idx >= GEX_ORBIT_LEG1) {
            idx = GEX_ORBIT_LEG1 - 1u;
        }
        *out = gex_actor_dork_orbit[idx];
        return 1;
    }
    t -= GEX_ORBIT_LEG1_FRAMES;
    if (t < GEX_ORBIT_GAP) {
        return 0;
    }
    t -= GEX_ORBIT_GAP;
    idx = GEX_ORBIT_LEG1 +
          (t * GEX_ORBIT_STEP_DEN) / GEX_ORBIT_STEP_NUM;
    if (idx >= GEX_ACTOR_DORK_ORBIT_COUNT) {
        idx = GEX_ACTOR_DORK_ORBIT_COUNT - 1u;
    }
    *out = gex_actor_dork_orbit[idx];
    return 1;
}

/* ------------------------------------------------------------------ */
/* Construccion de mallas                                              */
/* ------------------------------------------------------------------ */

typedef struct mesh_builder {
    int16_t   (*verts)[3];
    size_t      vcount;
    size_t      vcapacity;
    actor_poly *polys;
    size_t      pcount;
    size_t      pcapacity;
} mesh_builder;

static void builder_free(mesh_builder *b)
{
    free(b->verts);
    free(b->polys);
    memset(b, 0, sizeof(*b));
}

static int builder_reserve_verts(mesh_builder *b, size_t extra)
{
    size_t need = b->vcount + extra;
    int16_t (*grown)[3];

    if (need <= b->vcapacity) {
        return 1;
    }
    if (b->vcapacity == 0) {
        b->vcapacity = 64;
    }
    while (b->vcapacity < need) {
        b->vcapacity *= 2;
    }
    grown = (int16_t (*)[3])realloc(b->verts,
                                    b->vcapacity * sizeof(*b->verts));
    if (grown == NULL) {
        return 0;
    }
    b->verts = grown;
    return 1;
}

static int builder_reserve_polys(mesh_builder *b, size_t extra)
{
    size_t need = b->pcount + extra;
    actor_poly *grown;

    if (need <= b->pcapacity) {
        return 1;
    }
    if (b->pcapacity == 0) {
        b->pcapacity = 64;
    }
    while (b->pcapacity < need) {
        b->pcapacity *= 2;
    }
    grown = (actor_poly *)realloc(b->polys,
                                  b->pcapacity * sizeof(*b->polys));
    if (grown == NULL) {
        return 0;
    }
    b->polys = grown;
    return 1;
}

/* Anade el modelo 0 de `name` con la transformacion indicada.
 *
 * `pose` != NULL usa el array de subpartes medido (transformacion absoluta
 * por subparte); `basis`/`pos` se ignoran y `bias` se suma a la posicion de
 * cada subparte. `basis == NULL` copia los vertices locales (malla dinamica,
 * el OVNI). */
static int builder_add_model(mesh_builder *b, const uint8_t *image,
                             size_t image_size, const char *name,
                             const int16_t basis[3][3],
                             const int32_t pos[3],
                             const gex_actor_pose_entry *pose,
                             size_t pose_count,
                             const int32_t *bias, uint32_t tint,
                             int host_lit)
{
    gex_actor_class cls;
    gex_actor_model model;
    size_t base;
    uint32_t i;
    int32_t *owner = NULL;
    int32_t *pivots = NULL;

    if (gex_actor_class_find(image, image_size, name, &cls) != GEX_ACTOR_OK) {
        return 0;
    }
    if (gex_actor_model_read(image, image_size, &cls, 0, &model) !=
        GEX_ACTOR_OK) {
        return 0;
    }
    if (!builder_reserve_verts(b, model.vertex_count) ||
        !builder_reserve_polys(b, model.polygon_count)) {
        return 0;
    }
    base = b->vcount;

    if (pose != NULL) {
        if (pose_count < model.subpart_count) {
            return 0;
        }
    }
    /* S-19: `owner` y los pivotes se leen para TODOS los modelos, no solo
     * para el posado: el vector +0x0C de la subparte es un desplazamiento
     * local que hay que sumar antes de girar (las llamas de `tork____` lo
     * necesitan; `slim____`, `dork____` y la subparte 0 de la antorcha lo
     * tienen a cero). */
    owner = (int32_t *)malloc((size_t)model.vertex_count * sizeof(*owner));
    pivots = (int32_t *)calloc((size_t)model.subpart_count * 3u, sizeof(*pivots));
    if (owner == NULL || (model.subpart_count != 0 && pivots == NULL)) {
        free(owner);
        free(pivots);
        return 0;
    }
    for (i = 0; i < model.vertex_count; i++) {
        owner[i] = -1;
    }
    for (i = 1; i < model.subpart_count; i++) {
        gex_actor_subpart sub;
        int32_t v;
        if (gex_actor_read_subpart(image, image_size, &model, i, &sub) !=
            GEX_ACTOR_OK) {
            free(owner);
            free(pivots);
            return 0;
        }
        pivots[i * 3 + 0] = sub.pivot[0];
        pivots[i * 3 + 1] = sub.pivot[1];
        pivots[i * 3 + 2] = sub.pivot[2];
        if (sub.first_vertex < 0 || sub.last_vertex < 0) {
            continue;
        }
        for (v = sub.first_vertex; v <= sub.last_vertex; v++) {
            if ((uint32_t)v < model.vertex_count) {
                owner[v] = (int32_t)i;
            }
        }
    }

    for (i = 0; i < model.vertex_count; i++) {
        int16_t local[3];
        int32_t world[3];
        int k;

        if (gex_actor_vertex(image, image_size, &model, i, local) !=
            GEX_ACTOR_OK) {
            free(owner);
            free(pivots);
            return 0;
        }
        if (pose != NULL) {
            const gex_actor_pose_entry *e;
            int32_t sub = owner[i];
            if (sub < 0) {
                free(owner);
                free(pivots);
                return 0;
            }
            e = &pose[sub];
            for (k = 0; k < 3; k++) {
                int32_t acc = (int32_t)e->m[k * 3 + 0] * local[0] +
                              (int32_t)e->m[k * 3 + 1] * local[1] +
                              (int32_t)e->m[k * 3 + 2] * local[2];
                world[k] = actor_sar12(acc) + e->p[k];
                if (bias != NULL) {
                    world[k] += bias[k];
                }
            }
            /* S-33: la escala 3/4 de S-19 no tiene respaldo en el original.
             * S-32 midio que la pose REA a escala 1,0 da ~449 px de alto a
             * 1024x768 frente a ~433 px del original (~+4 %), mientras que
             * 3/4 daba 329 px (-24 %). La pose se aplica a escala real, sin
             * correccion: los pivotes de la pose ya son los del modelo del
             * anfitrion. */
        } else {
            int32_t local_pivot[3];
            int32_t sub = owner[i];
            local_pivot[0] = local[0];
            local_pivot[1] = local[1];
            local_pivot[2] = local[2];
            if (sub >= 0) {
                /* S-19: vector local de la subparte, sumado antes de girar. */
                local_pivot[0] += pivots[sub * 3 + 0];
                local_pivot[1] += pivots[sub * 3 + 1];
                local_pivot[2] += pivots[sub * 3 + 2];
            }
            if (basis == NULL) {
                world[0] = local_pivot[0];
                world[1] = local_pivot[1];
                world[2] = local_pivot[2];
            } else {
                for (k = 0; k < 3; k++) {
                    int32_t acc = (int32_t)basis[0][k] * local_pivot[0] +
                                  (int32_t)basis[1][k] * local_pivot[1] +
                                  (int32_t)basis[2][k] * local_pivot[2];
                    world[k] = actor_sar12(acc) + pos[k];
                }
            }
        }
        for (k = 0; k < 3; k++) {
            b->verts[base + i][k] = (int16_t)actor_clamp16(world[k]);
        }
    }
    free(owner);
    free(pivots);
    b->vcount += model.vertex_count;

    for (i = 0; i < model.polygon_count; i++) {
        gex_actor_polygon poly;
        actor_poly *dst = &b->polys[b->pcount + i];
        int k;

        if (gex_actor_read_polygon(image, image_size, &model, i, &poly) !=
            GEX_ACTOR_OK) {
            return 0;
        }
        memset(dst, 0, sizeof(*dst));
        dst->flags = poly.flags;
        for (k = 0; k < 3; k++) {
            dst->idx[k] = (uint16_t)(base + poly.vtx[k]);
        }
        if (host_lit) {
            /* S-31: indice de normal Q12 por esquina (byte +6 del vertice);
             * se valida el indice de vertice y el rango de la tabla. */
            for (k = 0; k < 3; k++) {
                uint8_t ni;
                if (gex_actor_vertex_normal(image, image_size, &model,
                                            poly.vtx[k], &ni) !=
                        GEX_ACTOR_OK ||
                    ni >= GEX_ACTOR_LIGHT_NORMAL_COUNT) {
                    return 0;
                }
                dst->normal[k] = ni;
            }
        }
        if (gex_actor_polygon_textured(image, image_size, &poly)) {
            gex_actor_uv uv;
            if (gex_actor_read_uv(image, image_size, &poly, &uv) !=
                GEX_ACTOR_OK) {
                return 0;
            }
            dst->textured = 1;
            dst->texture = uv.texture;
            dst->mode = (uint8_t)uv.mode;
            dst->layer = uv.layer;
            /* S-33: el original usa como base real del texturado el campo
             * [UV+0xC] (0x808080 en los 109 texturados del anfitrion) y la
             * tabla min(2c,255) se aplica despues de la iluminacion Q12 (ver
             * emit_mesh: los texturados NO llevan GEX_EMIT_F_VERTEX_LIT).
             * El tinte S-28 (198,114,132) queda retirado de la ruta visible. */
            if (host_lit) {
                if (gex_actor_read_uv_base(image, image_size, &poly,
                                           dst->base) != GEX_ACTOR_OK) {
                    return 0;
                }
                dst->color = actor_argb(dst->base);
            } else {
                dst->color = tint;
            }
            for (k = 0; k < 3; k++) {
                dst->u[k] = uv.u[k];
                dst->v[k] = uv.v[k];
            }
        } else {
            /* S-26: el payload de un poligono plano es 0x00BBGGRR (S-25:
             * FUN_0046ACD0 lee byte 0 = R, byte 1 = G, byte 2 = B). La
             * funcion devuelve ya el AARRGGBB de emision a la MITAD, para
             * que la tabla min(2*c,255) de `color_to_vertex` (geometry.c)
             * recupere el color del motor sin saturar ni duplicar la
             * compensacion. Ver el comentario de `actor_payload_color`.
             *
             * Grupos del anfitrion (S-25, fotograma 428): 0x301FBAE1
             * (225,186,31) naranja, manos/pies/antebrazos (255 pol.);
             * 0x301F9000 (0,144,31) verde, piel (146); 0x309B6800
             * (0,104,155) azul, hocico/manos (54); 0x300000AC (172,0,0)
             * rojo (20); 0x3088004F (79,0,136) violeta (14); 0x303636BE
             * (190,54,54) rojo (9); 0x305F5FBB (187,95,95) rosa (8).
             *
             * S-19: los poligonos planos NO llevan textura. Con textura 0 el
             * atlas del nivel (que ahora recibe el 0 del actor) si contiene
             * la textura 0 del .VFX, un muro de piedra gris, y el shader la
             * multiplicaba sobre toda la piel: de ahi el tono oscuro y
             * moteado. Se marca con 0x3FFF, el centinela "sin textura" que
             * la aplicacion excluye del atlas. */
            dst->texture = GEX_ACTOR_NO_TEXTURE;
            if (host_lit) {
                actor_host_flat_base(poly.uv_ptr, dst->base);
                dst->color = actor_argb(dst->base);
            } else {
                dst->color = actor_payload_color(poly.uv_ptr);
            }
        }
    }
    b->pcount += model.polygon_count;
    return 1;
}

static void builder_to_mesh(mesh_builder *b, actor_mesh *mesh)
{
    mesh->verts = b->verts;
    mesh->vcount = b->vcount;
    mesh->polys = b->polys;
    mesh->pcount = b->pcount;
    memset(b, 0, sizeof(*b));
}

static void mesh_free(actor_mesh *mesh)
{
    free(mesh->verts);
    free(mesh->polys);
    memset(mesh, 0, sizeof(*mesh));
}

/* ------------------------------------------------------------------ */
/* Texturas                                                            */
/* ------------------------------------------------------------------ */

static int scene_add_texture(gex_actor_scene *scene, uint16_t texture)
{
    size_t i;
    for (i = 0; i < scene->texture_count; i++) {
        if (scene->textures[i] == texture) {
            return 1;
        }
    }
    if (scene->texture_count >= GEX_ACTOR_SCENE_MAX_TEXTURES) {
        return 0;
    }
    scene->textures[scene->texture_count++] = texture;
    return 1;
}

static int scene_collect_mesh_textures(gex_actor_scene *scene,
                                       const actor_mesh *mesh)
{
    size_t i;
    for (i = 0; i < mesh->pcount; i++) {
        const actor_poly *p = &mesh->polys[i];
        if (!p->textured) {
            continue;
        }
        if (gex_flame_sequence_for(p->texture).frame_count > 1u) {
            gex_flame_sequence seq = gex_flame_sequence_for(p->texture);
            uint32_t k;
            for (k = 0; k < seq.frame_count; k++) {
                if (!scene_add_texture(scene,
                                       (uint16_t)(seq.first_texture + k))) {
                    return 0;
                }
            }
        } else if (!scene_add_texture(scene, p->texture)) {
            return 0;
        }
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* API                                                                 */
/* ------------------------------------------------------------------ */

gex_actor_scene *gex_actor_scene_create(const uint8_t *image,
                                        size_t image_size)
{
    gex_actor_scene *scene;
    mesh_builder b;
    int i;

    if (image == NULL || image_size == 0) {
        return NULL;
    }
    scene = (gex_actor_scene *)calloc(1, sizeof(*scene));
    if (scene == NULL) {
        return NULL;
    }
    scene->host_mode = GEX_ACTOR_HOST_MODE_D;

    /* S-31: luz Q12 del anfitrion reconstruida del registro 0 de la tabla
     * de luces del .DFX (imagen+0x748 en MAP7), con la rotacion traspuesta
     * de la pose 0 y el estado de luz adjunta medido en el fotograma 428.
     * Si la imagen no trae cabecera/registro valido, el anfitrion conserva
     * la ruta antigua (no se inventan luces). */
    {
        int16_t rot[9];
        gex_actor_attached_light attached;
        gex_actor_light_host_attached(&attached);
        gex_actor_light_rotation_from_pose(gex_actor_gex_host_pose[0].m,
                                           rot);
        if (gex_actor_light_load(image, image_size, 0u, rot, &attached,
                                 &scene->host_light)) {
            scene->host_light_valid = 1;
        }
    }

    /* Anfitrion: tuxgex2_ con la pose medida; el registro 0 de la pose ya
     * trae su posicion de mundo, asi que no se aplica sesgo. S-33: la pose
     * medida es el fotograma 17 del clip idle 0 (poses 410/443); ademas se
     * guarda el rig (locales + subparte duena) para animar por subpartes. */
    memset(&b, 0, sizeof(b));
    if (!builder_add_model(&b, image, image_size, "tuxgex2_", NULL, NULL,
                           gex_actor_gex_host_pose,
                           GEX_ACTOR_GEX_HOST_SUBPARTS, NULL,
                           GEX_ACTOR_NO_TINT,
                           scene->host_light_valid)) {
        builder_free(&b);
        goto fail;
    }
    builder_to_mesh(&b, &scene->host);
    if (!host_load_rig(scene, image, image_size)) {
        goto fail;
    }

    /* Lamparas: cuatro instancias de slim____. */
    memset(&b, 0, sizeof(b));
    for (i = 0; i < 4; i++) {
        if (!builder_add_model(&b, image, image_size, "slim____",
                               kIdentityBasis, kLampPosition[i], NULL, 0,
                               NULL, GEX_ACTOR_NO_TINT, 0)) {
            builder_free(&b);
            goto fail;
        }
    }
    builder_to_mesh(&b, &scene->lamps);

    /* Antorchas: dos instancias de tork____. */
    memset(&b, 0, sizeof(b));
    for (i = 0; i < 2; i++) {
        if (!builder_add_model(&b, image, image_size, "tork____",
                               kTorchBasis[i], kTorchPosition[i], NULL, 0,
                               NULL, GEX_ACTOR_NO_TINT, 0)) {
            builder_free(&b);
            goto fail;
        }
    }
    builder_to_mesh(&b, &scene->torches);

    /* OVNI: dork____, vertices locales; la orbita se aplica al emitir. */
    memset(&b, 0, sizeof(b));
    if (!builder_add_model(&b, image, image_size, "dork____", NULL, NULL,
                           NULL, 0, NULL,
                           GEX_ACTOR_NO_TINT, 0)) {
        builder_free(&b);
        goto fail;
    }
    builder_to_mesh(&b, &scene->ufo);

    if (!scene_collect_mesh_textures(scene, &scene->host) ||
        !scene_collect_mesh_textures(scene, &scene->lamps) ||
        !scene_collect_mesh_textures(scene, &scene->torches) ||
        !scene_collect_mesh_textures(scene, &scene->ufo)) {
        goto fail;
    }
    return scene;

fail:
    gex_actor_scene_destroy(scene);
    return NULL;
}

void gex_actor_scene_destroy(gex_actor_scene *scene)
{
    if (scene == NULL) {
        return;
    }
    mesh_free(&scene->host);
    mesh_free(&scene->lamps);
    mesh_free(&scene->torches);
    mesh_free(&scene->ufo);
    free(scene->host_local);
    free(scene->host_owner);
    free(scene);
}

size_t gex_actor_scene_textures(const gex_actor_scene *scene, uint16_t *dst,
                                size_t capacity)
{
    size_t n;

    if (scene == NULL || dst == NULL || capacity == 0) {
        return 0;
    }
    n = scene->texture_count;
    if (n > capacity) {
        n = capacity;
    }
    memcpy(dst, scene->textures, n * sizeof(*dst));
    return n;
}

/*
 * S-19: las llamas de `tork____` son dos quads coplanares en el plano Y=0
 * local (vertices 15..18 y 19..22, identicos) con `mode = 1`. En el original
 * se dibujan como billboard que mira a la camara; vistos de canto
 * desaparecen. El port los dejaba en el plano del modelo y la llama se
 * reducia a una astilla palida (medido: 654 px amarillo (188,142,56) frente
 * a 798 px naranja (191,76,81) de la referencia). Se proyectan los tres
 * vertices sobre el plano de la camara que pasa por su centroide: conserva
 * tamano y forma y elimina el canto. Solo afecta a poligonos `mode = 1`, que
 * en MAP7 solo tiene la antorcha (4 triangulos de 38; el resto de clases del
 * menu tiene 0, medido con s19_modes).
 */
static void actor_billboard(const gex_emit_matrix *mat, int16_t v[9])
{
    double r[3], u[3], c[3];
    double rl, ul;
    int k, j;

    r[0] = mat->m[0]; r[1] = mat->m[1]; r[2] = mat->m[2];
    u[0] = mat->m[3]; u[1] = mat->m[4]; u[2] = mat->m[5];
    rl = r[0] * r[0] + r[1] * r[1] + r[2] * r[2];
    ul = u[0] * u[0] + u[1] * u[1] + u[2] * u[2];
    if (rl <= 0.0 || ul <= 0.0) {
        return;
    }
    for (k = 0; k < 3; k++) {
        c[k] = ((double)v[k] + (double)v[3 + k] + (double)v[6 + k]) / 3.0;
    }
    for (k = 0; k < 3; k++) {
        double d[3], x = 0.0, y = 0.0;
        for (j = 0; j < 3; j++) {
            d[j] = (double)v[k * 3 + j] - c[j];
        }
        for (j = 0; j < 3; j++) {
            x += d[j] * r[j] / rl;
            y += d[j] * u[j] / ul;
        }
        for (j = 0; j < 3; j++) {
            double w = c[j] + x * r[j] + y * u[j];
            v[k * 3 + j] = (int16_t)actor_clamp16(
                (int32_t)(w >= 0.0 ? w + 0.5 : w - 0.5));
        }
    }
}

/*
 * Construye un triangulo de actor (proyeccion + color/iluminacion + flipbook
 * + flags). `clipped` recibe 1 si algun vertice cae fuera de la profundidad
 * utilizable; en ese caso el triangulo no debe empujarse. Compartido por la
 * ruta generica (lamparas, antorchas, OVNI) y la del anfitrion (S-35) para
 * que materiales, iluminacion y UV sean identicos en todas las variantes.
 */
static gex_emit_status actor_prepare_triangle(const actor_mesh *mesh,
                                              const actor_poly *p, size_t i,
                                              const gex_emit_matrix *mat,
                                              uint32_t frame,
                                              const int16_t offset[3],
                                              const gex_actor_light *light,
                                              gex_emit_triangle *tri,
                                              int *clipped)
{
    int16_t flat[9];
    gex_emit_status st;
    int k;

    for (k = 0; k < 3; k++) {
        int32_t x = mesh->verts[p->idx[k]][0];
        int32_t y = mesh->verts[p->idx[k]][1];
        int32_t z = mesh->verts[p->idx[k]][2];
        if (offset != NULL) {
            x += offset[0];
            y += offset[1];
            z += offset[2];
        }
        flat[k * 3 + 0] = (int16_t)actor_clamp16(x);
        flat[k * 3 + 1] = (int16_t)actor_clamp16(y);
        flat[k * 3 + 2] = (int16_t)actor_clamp16(z);
    }
    if (p->mode == 1u) {
        actor_billboard(mat, flat);
    }
    /* S-19: `gex_emit_project` copia TRES colores (uno por vertice) y
     * `geometry.c` los aplica a cada esquina. El poligono plano del actor
     * trae UN solo color; pasar `&p->color` leia los dos dwords
     * siguientes del propio registro (campos y el poligono vecino) y los
     * daba por color de los vertices 1 y 2: el modelo salia con un
     * degradado casi negro que es el "moteado" de S-18. El original
     * pinta el poligono entero con el mismo color. */
    {
        uint32_t flat_color[3] = {p->color, p->color, p->color};
        if (light != NULL) {
            /* S-31: ruta iluminada del anfitrion. Un color base y tres
             * normales crudas -> tres colores finales Q12 independientes. */
            const int16_t *n0 = gex_actor_light_normal(p->normal[0]);
            const int16_t *n1 = gex_actor_light_normal(p->normal[1]);
            const int16_t *n2 = gex_actor_light_normal(p->normal[2]);
            uint8_t rgb[3][3];
            if (n0 == NULL || n1 == NULL || n2 == NULL ||
                !gex_actor_light_shade(light, n0, n1, n2, p->base, rgb)) {
                return GEX_EMIT_ERR_ARG;
            }
            for (k = 0; k < 3; k++) {
                flat_color[k] = 0xFF000000u |
                                ((uint32_t)rgb[k][0] << 16) |
                                ((uint32_t)rgb[k][1] << 8) |
                                (uint32_t)rgb[k][2];
            }
        }
        st = gex_emit_project(mat, flat, flat_color,
                              p->u, p->v,
                              p->texture, p->layer, (uint32_t)i, tri);
    }
    if (st != GEX_EMIT_OK) {
        return st;
    }
    *clipped = (tri->flags & GEX_EMIT_F_DEPTH_CLIPPED) != 0u;
    if (*clipped) {
        return GEX_EMIT_OK;
    }
    tri->texture_mode = p->mode;
    if (p->textured) {
        gex_flame_sequence seq = gex_flame_sequence_for(p->texture);
        if (seq.frame_count > 1u) {
            /* Flipbook aditivo medido en S-17: un fotograma por update. */
            tri->texture = gex_flame_texture_at(seq, frame);
            tri->texture_mode = 1u;
            tri->opcode = 0xB6u;
            tri->flags |= GEX_EMIT_F_NEAR_EMITTER;
        }
    }
    /* S-33: los planos del anfitrion ya llevan el color final Q12 y
     * saltan la tabla min(2c,255) (flag VERTEX_LIT). Los texturados usan
     * la base real 0x808080 -> color Q12 y CONSERVAN la tabla, igual que
     * el original. Lamparas, antorchas, OVNI y nivel no llevan flag. */
    if (light != NULL && !p->textured) {
        tri->flags |= GEX_EMIT_F_VERTEX_LIT;
    }
    return GEX_EMIT_OK;
}

static gex_emit_status emit_mesh(const actor_mesh *mesh,
                                 const gex_emit_matrix *mat, uint32_t frame,
                                 const int16_t offset[3],
                                 const gex_actor_light *light,
                                 gex_emit_output *out)
{
    size_t i;

    for (i = 0; i < mesh->pcount; i++) {
        const actor_poly *p = &mesh->polys[i];
        gex_emit_triangle tri;
        gex_emit_status st;
        int clipped = 0;

        st = actor_prepare_triangle(mesh, p, i, mat, frame, offset, light,
                                    &tri, &clipped);
        if (st != GEX_EMIT_OK) {
            return st;
        }
        if (clipped) {
            continue;
        }
        if (gex_emit_output_push(out, &tri) != GEX_EMIT_OK) {
            return GEX_EMIT_ERR_NOMEM;
        }
    }
    return GEX_EMIT_OK;
}

/* ------------------------------------------------------------------ */
/* S-35: emision del anfitrion con culling y buckets del original      */
/* ------------------------------------------------------------------ */

/* Determinante 2D de 0x46b6b5 sobre las coordenadas ya proyectadas:
 * (x1-x0)(y2-y0) - (x2-x0)(y1-y0) con imul/sub de 32 bits. El original
 * emite si det < 0 y descarta det >= 0 ([0x648900] = 0). */
static int32_t actor_host_det2d(const int16_t x[3], const int16_t y[3])
{
    uint32_t a = (uint32_t)(int32_t)x[1] - (uint32_t)(int32_t)x[0];
    uint32_t b = (uint32_t)(int32_t)y[2] - (uint32_t)(int32_t)y[0];
    uint32_t c = (uint32_t)(int32_t)x[2] - (uint32_t)(int32_t)x[0];
    uint32_t d = (uint32_t)(int32_t)y[1] - (uint32_t)(int32_t)y[0];
    uint32_t r = a * b - c * d;
    int32_t out;

    memcpy(&out, &r, sizeof(out));
    return out;
}

/* Bucket de 0x4250af..0x4250f1: (z0+z1+z2) idiv 12 + layer*2. El idiv de
 * 32 bits trunca hacia cero (division C). La capa solo se suma cuando el
 * byte alto de los flags del poligono tiene el bit 2 (flags & 0x200), que
 * es cuando el original lee [UV+0xB]. */
static int32_t actor_host_bucket(const gex_emit_triangle *tri,
                                 const actor_poly *p)
{
    uint32_t sum = (uint32_t)tri->z[0] + (uint32_t)tri->z[1] +
                   (uint32_t)tri->z[2];
    int32_t s;
    int32_t q;
    uint32_t b;

    memcpy(&s, &sum, sizeof(s));
    q = s / 12;
    b = (uint32_t)q;
    if ((p->flags & 0x200u) != 0u) {
        b += (uint32_t)((int32_t)p->layer * 2);
    }
    memcpy(&q, &b, sizeof(q));
    return q;
}

typedef struct actor_host_item {
    gex_emit_triangle tri;
    int32_t           bucket;
    uint32_t          order;   /* indice del poligono (insercion LIFO) */
} actor_host_item;

/* Orden de dibujo: bucket descendente (lejos -> cerca) y, dentro del mismo
 * bucket, el ultimo poligono insertado primero (la tabla original enlaza
 * cada comando al frente de la lista del bucket). */
static int actor_host_item_compare(const void *pa, const void *pb)
{
    const actor_host_item *a = (const actor_host_item *)pa;
    const actor_host_item *b = (const actor_host_item *)pb;

    if (a->bucket != b->bucket) {
        return (a->bucket > b->bucket) ? -1 : 1;
    }
    if (a->order != b->order) {
        return (a->order > b->order) ? -1 : 1;
    }
    return 0;
}

static gex_emit_status emit_host(gex_actor_scene *scene,
                                 const gex_emit_matrix *mat, uint32_t frame,
                                 const gex_actor_light *light,
                                 gex_emit_output *out)
{
    const actor_mesh *mesh = &scene->host;
    gex_actor_host_mode mode = scene->host_mode;
    int use_cull = (mode == GEX_ACTOR_HOST_MODE_D ||
                    mode == GEX_ACTOR_HOST_MODE_B);
    int use_order = (mode == GEX_ACTOR_HOST_MODE_D ||
                     mode == GEX_ACTOR_HOST_MODE_C);
    actor_host_item *items = NULL;
    size_t count = 0;
    size_t i;
    int have_bucket = 0;
    gex_emit_status st = GEX_EMIT_OK;

    scene->host_emitted = 0;
    scene->host_culled_back = 0;
    scene->host_culled_degenerate = 0;
    scene->host_depth_clipped = 0;
    scene->host_bucket_dropped = 0;
    scene->host_bucket_min = -1;
    scene->host_bucket_max = -1;

    if (use_order && mesh->pcount > 0) {
        items = (actor_host_item *)malloc(mesh->pcount * sizeof(*items));
        if (items == NULL) {
            return GEX_EMIT_ERR_NOMEM;
        }
    }
    for (i = 0; i < mesh->pcount; i++) {
        const actor_poly *p = &mesh->polys[i];
        gex_emit_triangle tri;
        int clipped = 0;
        int32_t bucket;

        st = actor_prepare_triangle(mesh, p, i, mat, frame, NULL, light,
                                    &tri, &clipped);
        if (st != GEX_EMIT_OK) {
            break;
        }
        if (clipped) {
            scene->host_depth_clipped++;
            continue;
        }
        bucket = actor_host_bucket(&tri, p);
        if (!have_bucket || bucket < scene->host_bucket_min) {
            scene->host_bucket_min = bucket;
        }
        if (!have_bucket || bucket > scene->host_bucket_max) {
            scene->host_bucket_max = bucket;
        }
        have_bucket = 1;
        if (use_cull) {
            int32_t det = actor_host_det2d(tri.x, tri.y);
            if (det > 0) {
                scene->host_culled_back++;
                continue;
            }
            if (det == 0) {
                scene->host_culled_degenerate++;
                continue;
            }
        }
        if (use_order) {
            if (bucket < 0 || bucket >= (int32_t)GEX_EMIT_BUCKET_COUNT) {
                scene->host_bucket_dropped++;
                continue;
            }
            items[count].tri = tri;
            items[count].bucket = bucket;
            items[count].order = (uint32_t)i;
            count++;
        } else {
            if (gex_emit_output_push(out, &tri) != GEX_EMIT_OK) {
                st = GEX_EMIT_ERR_NOMEM;
                break;
            }
            scene->host_emitted++;
        }
    }
    if (st == GEX_EMIT_OK && use_order) {
        size_t k;

        if (count > 1u) {
            qsort(items, count, sizeof(*items), actor_host_item_compare);
        }
        for (k = 0; k < count; k++) {
            if (gex_emit_output_push(out, &items[k].tri) != GEX_EMIT_OK) {
                st = GEX_EMIT_ERR_NOMEM;
                break;
            }
            scene->host_emitted++;
        }
    }
    free(items);
    return st;
}

gex_emit_status gex_actor_scene_emit(gex_actor_scene *scene,
                                     const gex_emit_matrix *mat,
                                     uint32_t frame, int ufo,
                                     gex_emit_output *out)
{
    const int16_t *orbit = NULL;
    gex_emit_status st;
    uint32_t anim;

    if (scene == NULL || mat == NULL || out == NULL) {
        return GEX_EMIT_ERR_ARG;
    }
    scene->ufo_visible = 0;
    /* El flipbook empieza en su fotograma 0 cuando la capa aparece (414),
     * no en el 0 de la trayectoria: el original avanza uno por fotograma
     * dibujado y la fase absoluta no es medible. */
    anim = (frame >= GEX_ACTOR_SCENE_UFO_START_FRAME)
               ? frame - GEX_ACTOR_SCENE_UFO_START_FRAME
               : 0u;
    /* S-33: el anfitrion reproduce la planificacion original de clips por
     * subpartes para el fotograma BP pedido; el resto de actores conserva
     * su ruta (solo `anim` mueve flipbook y orbita). */
    if (!host_anim_apply(scene, frame)) {
        return GEX_EMIT_ERR_ARG;
    }
    /* S-31/S-35: solo el anfitrion usa la ruta iluminada Q12 y la emision
     * con culling + buckets (segun scene->host_mode; por defecto D, la ruta
     * del emisor original). Lamparas, antorchas y OVNI conservan exactamente
     * la emision anterior. */
    st = emit_host(scene, mat, anim, scene->host_light_valid
                                             ? &scene->host_light
                                             : NULL,
                   out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    st = emit_mesh(&scene->lamps, mat, anim, NULL, NULL, out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    st = emit_mesh(&scene->torches, mat, anim, NULL, NULL, out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    if (ufo && actor_orbit_sample(frame, &orbit)) {
        st = emit_mesh(&scene->ufo, mat, anim, orbit, NULL, out);
        if (st != GEX_EMIT_OK) {
            return st;
        }
        scene->ufo_visible = 1;
        scene->ufo_last[0] = orbit[0];
        scene->ufo_last[1] = orbit[1];
        scene->ufo_last[2] = orbit[2];
    }
    return GEX_EMIT_OK;
}

int gex_actor_scene_set_host_mode(gex_actor_scene *scene,
                                  gex_actor_host_mode mode)
{
    if (scene == NULL || (int)mode < 0 ||
        mode >= GEX_ACTOR_HOST_MODE_COUNT) {
        return 0;
    }
    scene->host_mode = mode;
    return 1;
}

gex_actor_host_mode gex_actor_scene_host_mode(const gex_actor_scene *scene)
{
    if (scene == NULL) {
        return GEX_ACTOR_HOST_MODE_D;
    }
    return scene->host_mode;
}

const char *gex_actor_host_mode_name(gex_actor_host_mode mode)
{
    switch (mode) {
    case GEX_ACTOR_HOST_MODE_D: return "D";
    case GEX_ACTOR_HOST_MODE_A: return "A";
    case GEX_ACTOR_HOST_MODE_B: return "B";
    case GEX_ACTOR_HOST_MODE_C: return "C";
    default: return "?";
    }
}

int gex_actor_scene_get_stats(const gex_actor_scene *scene,
                              gex_actor_scene_stats *out)
{
    if (scene == NULL || out == NULL) {
        return 0;
    }
    memset(out, 0, sizeof(*out));
    out->host_triangles = scene->host.pcount;
    out->lamp_triangles = scene->lamps.pcount;
    out->torch_triangles = scene->torches.pcount;
    out->ufo_triangles = scene->ufo.pcount;
    out->ufo_samples = GEX_ACTOR_DORK_ORBIT_COUNT;
    out->ufo_visible = scene->ufo_visible;
    out->ufo_position[0] = scene->ufo_last[0];
    out->ufo_position[1] = scene->ufo_last[1];
    out->ufo_position[2] = scene->ufo_last[2];
    out->host_emitted = scene->host_emitted;
    out->host_culled_back = scene->host_culled_back;
    out->host_culled_degenerate = scene->host_culled_degenerate;
    out->host_culled = scene->host_culled_back +
                       scene->host_culled_degenerate;
    out->host_depth_clipped = scene->host_depth_clipped;
    out->host_bucket_dropped = scene->host_bucket_dropped;
    out->host_bucket_min = scene->host_bucket_min;
    out->host_bucket_max = scene->host_bucket_max;
    out->host_mode = (int)scene->host_mode;
    return 1;
}
