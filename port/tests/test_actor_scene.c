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
 *
 * Si MAP7.DFX no esta, el test se salta (igual que el resto de la suite).
 */

#include "gex/actor_scene.h"
#include "gex/camera.h"
#include "gex/scene_level.h"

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

int main(void)
{
    const char *path = find_map7();
    gex_scene_level scene;
    gex_camera cam;
    gex_actor_scene_stats st;
    uint16_t textures[GEX_ACTOR_SCENE_MAX_TEXTURES];
    size_t texture_count;
    uint32_t i;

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
            /* S-19: la pose se aplica SIN sesgo, con el origen del propio
             * registro (2850,175,22). Medido en la referencia de PC a
             * 1024x768, los pies estan en (640,600) = (320,300) de 512x384 y
             * la cabeza en (634,280) = (317,140); el ancla de S-18 (480,364)
             * era una retroproyeccion equivocada y caia fuera del actor.
             * Valores medidos de esta linea base (pose + escala 3/4):
             * x=[281..356] y=[140..305] en 512x384 = x=[562..712]
             * y=[280..610] en 1024x768; el original mide 148x333 px. */
            CHECK(min_x >= 275 && min_x <= 288);
            CHECK(max_x >= 350 && max_x <= 362);
            CHECK(min_y >= 133 && min_y <= 147);
            CHECK(min_y <= 300 && max_y >= 300);
            CHECK(max_y >= 298 && max_y <= 312);
        }

        /* S-19: color plano en los TRES vertices y centinela de textura. */
        {
            size_t base = scene.emit.count - scene.actor_triangles;
            size_t t, flat = 0, textured = 0, bad_color = 0;
            for (t = base; t < base + 615u; t++) {
                const gex_emit_triangle *tri = &scene.emit.tris[t];
                if (tri->texture == GEX_ACTOR_NO_TEXTURE) {
                    flat++;
                    if (tri->color[0] != tri->color[1] ||
                        tri->color[1] != tri->color[2]) {
                        bad_color++;
                    }
                } else {
                    textured++;
                }
            }
            printf("anfitrion: planos=%u texturados=%u color_desigual=%u\n",
                   (unsigned)flat, (unsigned)textured, (unsigned)bad_color);
            /* 615 poligonos: 506 planos + 109 texturados (medidos). */
            CHECK_EQ_U(flat, 506u);
            CHECK_EQ_U(textured, 109u);
            CHECK_EQ_U(bad_color, 0u);
        }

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
