/*
 * actor_scene.c - capa de actores dinamicos del menu de MAP7 (S-18).
 *
 * Vase gex/actor_scene.h. Todos los numeros de colocacion y la pose del
 * anfitrion son medidos; ver docs/reports/scene/S18_MAP7_ACTORS.md.
 */

#include "gex/actor_scene.h"

#include "gex/actor.h"
#include "gex/flame.h"
#include "actor_orbit_dork.h"
#include "actor_pose_gex.h"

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

/*
 * Ancla del anfitrion. La pose medida (actor_pose_gex.h) es la del actor
 * `gex_____` de MAP7 en (2850,175,22). El anfitrion de esmoquin (`tuxgex2_`)
 * no esta en la tabla de objetos: lo coloca el codigo del juego. Su posicion
 * se reconstruye con la referencia del menu detenido (borde derecho, cabeza
 * a media altura, pies fuera del encuadre), la camara final medida y el plano
 * del suelo z=0: retroproyeccion de (480,364) -> (2641,99,0).
 *
 * Se conserva la orientacion del actor medido: la matriz raiz de la pose
 * mira hacia (+x,-y), que desde el ancla apunta al televisor, como en la
 * referencia. El sesgo solo traslada; no gira ni escala.
 */
static const int32_t kHostPosition[3] = { 2641, 99, 0 };
static const int32_t kHostPoseOrigin[3] = { 2850, 175, 22 };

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
                             const int32_t *bias)
{
    gex_actor_class cls;
    gex_actor_model model;
    size_t base;
    uint32_t i;
    int32_t *owner = NULL;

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
        owner = (int32_t *)malloc((size_t)model.vertex_count * sizeof(*owner));
        if (owner == NULL) {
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
                return 0;
            }
            if (sub.first_vertex < 0 || sub.last_vertex < 0) {
                continue;
            }
            for (v = sub.first_vertex; v <= sub.last_vertex; v++) {
                if ((uint32_t)v < model.vertex_count) {
                    owner[v] = (int32_t)i;
                }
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
            return 0;
        }
        if (pose != NULL) {
            const gex_actor_pose_entry *e;
            int32_t sub = owner[i];
            if (sub < 0) {
                free(owner);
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
        } else if (basis == NULL) {
            world[0] = local[0];
            world[1] = local[1];
            world[2] = local[2];
        } else {
            for (k = 0; k < 3; k++) {
                int32_t acc = (int32_t)basis[0][k] * local[0] +
                              (int32_t)basis[1][k] * local[1] +
                              (int32_t)basis[2][k] * local[2];
                world[k] = actor_sar12(acc) + pos[k];
            }
        }
        for (k = 0; k < 3; k++) {
            b->verts[base + i][k] = (int16_t)actor_clamp16(world[k]);
        }
    }
    free(owner);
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
        for (k = 0; k < 3; k++) {
            dst->idx[k] = (uint16_t)(base + poly.vtx[k]);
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
            dst->color = 0xFFFFFFFFu;
            for (k = 0; k < 3; k++) {
                dst->u[k] = uv.u[k];
                dst->v[k] = uv.v[k];
            }
        } else {
            /* Payload 0x30RRGGBB: color RGB de pantalla. La tabla del
             * original (0x555158, min(2c,255)) duplica el byte al construir
             * el vertice, asi que se entrega la mitad exacta, igual que el
             * panel del menu (S-4). */
            uint32_t rgb = poly.uv_ptr;
            uint32_t r = (rgb >> 16) & 0xFFu;
            uint32_t g = (rgb >> 8) & 0xFFu;
            uint32_t bl = rgb & 0xFFu;
            dst->color = 0xFF000000u | ((r >> 1) << 16) | ((g >> 1) << 8) |
                         (bl >> 1);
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
    int32_t host_bias[3];
    int i;

    if (image == NULL || image_size == 0) {
        return NULL;
    }
    scene = (gex_actor_scene *)calloc(1, sizeof(*scene));
    if (scene == NULL) {
        return NULL;
    }

    /* Anfitrion: tuxgex2_ con la pose medida, trasladada a su ancla. */
    for (i = 0; i < 3; i++) {
        host_bias[i] = kHostPosition[i] - kHostPoseOrigin[i];
    }
    memset(&b, 0, sizeof(b));
    if (!builder_add_model(&b, image, image_size, "tuxgex2_", NULL, NULL,
                           gex_actor_gex_host_pose,
                           GEX_ACTOR_GEX_HOST_SUBPARTS, host_bias)) {
        builder_free(&b);
        goto fail;
    }
    builder_to_mesh(&b, &scene->host);

    /* Lamparas: cuatro instancias de slim____. */
    memset(&b, 0, sizeof(b));
    for (i = 0; i < 4; i++) {
        if (!builder_add_model(&b, image, image_size, "slim____",
                               kIdentityBasis, kLampPosition[i], NULL, 0,
                               NULL)) {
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
                               NULL)) {
            builder_free(&b);
            goto fail;
        }
    }
    builder_to_mesh(&b, &scene->torches);

    /* OVNI: dork____, vertices locales; la orbita se aplica al emitir. */
    memset(&b, 0, sizeof(b));
    if (!builder_add_model(&b, image, image_size, "dork____", NULL, NULL,
                           NULL, 0, NULL)) {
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

static gex_emit_status emit_mesh(const actor_mesh *mesh,
                                 const gex_emit_matrix *mat, uint32_t frame,
                                 const int16_t offset[3],
                                 gex_emit_output *out)
{
    size_t i;
    uint32_t white[3] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};

    for (i = 0; i < mesh->pcount; i++) {
        const actor_poly *p = &mesh->polys[i];
        int16_t flat[9];
        gex_emit_triangle tri;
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
        st = gex_emit_project(mat, flat,
                              p->textured ? white : &p->color, p->u, p->v,
                              p->texture, p->layer, (uint32_t)i, &tri);
        if (st != GEX_EMIT_OK) {
            return st;
        }
        if (tri.flags & GEX_EMIT_F_DEPTH_CLIPPED) {
            continue;
        }
        tri.texture_mode = p->mode;
        if (p->textured) {
            gex_flame_sequence seq = gex_flame_sequence_for(p->texture);
            if (seq.frame_count > 1u) {
                /* Flipbook aditivo medido en S-17: un fotograma por update. */
                tri.texture = gex_flame_texture_at(seq, frame);
                tri.texture_mode = 1u;
                tri.opcode = 0xB6u;
                tri.flags |= GEX_EMIT_F_NEAR_EMITTER;
            }
        }
        if (gex_emit_output_push(out, &tri) != GEX_EMIT_OK) {
            return GEX_EMIT_ERR_NOMEM;
        }
    }
    return GEX_EMIT_OK;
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
    st = emit_mesh(&scene->host, mat, anim, NULL, out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    st = emit_mesh(&scene->lamps, mat, anim, NULL, out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    st = emit_mesh(&scene->torches, mat, anim, NULL, out);
    if (st != GEX_EMIT_OK) {
        return st;
    }
    if (ufo && actor_orbit_sample(frame, &orbit)) {
        st = emit_mesh(&scene->ufo, mat, anim, orbit, out);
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
    return 1;
}
