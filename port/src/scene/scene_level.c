/*
 * scene_level.c - carga de un nivel real (.DFX) hasta geometría (portable).
 *
 * Véase gex/scene_level.h. Encadena los módulos existentes (DFX, BSP, emisión
 * y geometría) sin duplicar ninguna implementación. Sin Windows ni D3D11.
 */

#include "gex/scene_level.h"
#include "gex/menu.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Capas de fondo: [backdrop][cielo][nivel]                            */
/* ------------------------------------------------------------------ */

/* Numero de triangulos que ocupan el prefijo de capas de `emit`. */
static size_t scene_layer_prefix(const gex_scene_level *scene)
{
    size_t n = 0;

    if (scene->backdrop_in_emit) {
        n += scene->backdrop.count;
    }
    if (scene->sky_in_emit) {
        n += scene->sky_layer.count;
    }
    return n;
}

/* Quita del frente de `emit` las capas ya prependidas (fondo y cielo), en
 * cualquier orden en que esten, y renumera `seq`/cuenta las pasadas de niebla.
 * Las capas ocupan siempre las primeras posiciones porque son lo unico que se
 * prepende. */
static void scene_strip_layers(gex_scene_level *scene)
{
    size_t n, i;

    if (!scene->backdrop_in_emit && !scene->sky_in_emit) {
        return;
    }
    n = scene_layer_prefix(scene);
    scene->backdrop_in_emit = 0;
    scene->sky_in_emit = 0;
    if (!scene->emit_loaded) {
        return;
    }
    if (n == 0 || n > scene->emit.count) {
        return;
    }
    memmove(scene->emit.tris, scene->emit.tris + n,
            (scene->emit.count - n) * sizeof(*scene->emit.tris));
    scene->emit.count -= n;
    scene->emit.fog_pass_count = 0;
    for (i = 0; i < scene->emit.count; i++) {
        scene->emit.tris[i].seq = (uint32_t)i;
        if (scene->emit.tris[i].flags & GEX_EMIT_F_FOG_PASS) {
            scene->emit.fog_pass_count++;
        }
    }
}

/* Reconstruye la capa de cielo del fotograma con la ultima matriz de emision.
 * Sin banco, en vista diagnostica o con el cielo desactivado deja la capa
 * vacia; `stats.sky_triangles` se pone a cero. */
static gex_scene_status scene_sky_rebuild(gex_scene_level *scene)
{
    gex_sky_status sst;

    if (scene->sky_layer_loaded) {
        gex_emit_output_free(&scene->sky_layer);
        scene->sky_layer_loaded = 0;
    }
    scene->stats.sky_triangles = 0;
    scene->stats.sky_skipped = 0;
    if (!scene->sky_loaded || scene->sky.panel_count == 0) {
        return GEX_SCENE_OK;
    }
    scene->stats.sky_panels = scene->sky.panel_count;
    scene->stats.sky_textures = scene->sky.texture_count;
    if (!scene->sky_enabled || !scene->stats.camera_mode ||
        !scene->emit_matrix_valid) {
        return GEX_SCENE_OK;
    }
    sst = gex_sky_emit(&scene->sky, &scene->emit_matrix, &scene->sky_layer);
    if (sst != GEX_SKY_OK) {
        return (sst == GEX_SKY_ERR_NOMEM) ? GEX_SCENE_ERR_NOMEM
                                          : GEX_SCENE_ERR_EMIT;
    }
    scene->sky_layer_loaded = 1;
    scene->stats.sky_triangles = scene->sky_layer.count;
    /* Poligonos del banco que no llegaron a comando: paneles ocultos,
     * punteros UV nulos, recorte de profundidad o descarte de pantalla. */
    if (scene->sky.polygon_total >= scene->sky_layer.count) {
        scene->stats.sky_skipped =
            scene->sky.polygon_total - scene->sky_layer.count;
    }
    return GEX_SCENE_OK;
}

/* Aplica las capas en el orden de dibujo: primero el cielo y despues el fondo
 * de diagnostico, de modo que el array quede [backdrop][cielo][nivel]. El
 * pipeline no tiene depth buffer: manda el orden. */
static gex_scene_status scene_apply_layers(gex_scene_level *scene)
{
    if (!scene->emit_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    scene_strip_layers(scene);
    if (scene->sky_enabled && scene->sky_layer_loaded &&
        scene->sky_layer.count > 0 && scene->stats.camera_mode) {
        if (gex_emit_output_prepend(&scene->emit, &scene->sky_layer) !=
            GEX_EMIT_OK) {
            return GEX_SCENE_ERR_NOMEM;
        }
        scene->sky_in_emit = 1;
    }
    if (scene->backdrop_loaded && scene->backdrop.count > 0) {
        if (gex_emit_output_prepend(&scene->emit, &scene->backdrop) !=
            GEX_EMIT_OK) {
            return GEX_SCENE_ERR_NOMEM;
        }
        scene->backdrop_in_emit = 1;
    }
    return GEX_SCENE_OK;
}

/* Carga el banco de cielo de la imagen ya montada. Un banco ausente (cuenta 0)
 * o malformado no invalida el nivel: la escena se queda sin cielo. */
static gex_scene_status scene_load_sky(gex_scene_level *scene)
{
    gex_sky_status sst;

    if (!scene->container_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    sst = gex_sky_load(scene->container.image, scene->container.image_size,
                       &scene->sky);
    if (sst != GEX_SKY_OK) {
        memset(&scene->sky, 0, sizeof(scene->sky));
        scene->sky_loaded = 0;
        return GEX_SCENE_OK;
    }
    scene->sky_loaded = 1;
    scene->sky_enabled = 1;
    scene->stats.sky_panels = scene->sky.panel_count;
    scene->stats.sky_textures = scene->sky.texture_count;
    return GEX_SCENE_OK;
}


void gex_scene_background_rgba(float out[4])
{
    if (out == NULL) {
        return;
    }
    /* S-11: color medido en el original (ver gex/scene_level.h). Se pasa a
     * 0..1 sin redondeo intermedio para que el clear de D3D11, que multiplica
     * por 255 al escribir el UNORM, devuelva exactamente 8, 9 y 40. */
    out[0] = (float)GEX_SCENE_BACKGROUND_R / 255.0f;
    out[1] = (float)GEX_SCENE_BACKGROUND_G / 255.0f;
    out[2] = (float)GEX_SCENE_BACKGROUND_B / 255.0f;
    out[3] = 1.0f;
}

void gex_scene_diagnostic_view(gex_emit_matrix *mat, gex_emit_fog *fog)
{
    static const uint8_t fog_rgb[3] = {40, 60, 90};

    if (mat != NULL) {
        memset(mat, 0, sizeof(*mat));
        /* Matriz de emisión sintética: escala 0,25 (0x400 en Q12) en los tres
         * ejes y traslación de profundidad +0x1000. Con cx=256 y cy=192 el
         * centro de pantalla cae donde el original lo tenía. */
        mat->m[0] = 0x0400;
        mat->m[4] = 0x0400;
        mat->m[8] = 0x0400;
        mat->focal = 0x140;  /* 320 */
        mat->cx = 0x100;     /* 256 */
        mat->cy = 0x0C0;     /* 192 */
        mat->near_z = 0xA0;  /* 160 */
        mat->t[2] = 0x1000;
    }
    if (fog != NULL) {
        /* Niebla con el generador 0x461895 y parametros ajustados al rango
         * de profundidad real de la vista diagnostica (z entre 3053 y 4896 en
         * AZTEC16): con total_z=400 y none_z=100 la niebla saturaba al
         * 100 % en todo el nivel y la imagen salia de un solo color.
         *
         * El generador da factor 0 en z <= none_z y 4096 (niebla total) en
         * z >= total_z, asi que con none_z=3000 y total_z=5000 el degrade va
         * de 0 (cerca) a 100 % (lejos) justo en el rango de la vista.
         *
         * split_z = 0 selecciona la ruta del emisor lejano (registro
         * principal + pasada de niebla), la misma que usa la prueba de
         * emision. */
        gex_emit_fog_generate(fog, 5000, 3000, fog_rgb);
        fog->split_z = 0;
    }
}

/*
 * Encuadre de la vista diagnóstica.
 *
 * La primera emisión deja la geometría donde cae con cx=256 y cy=192, que
 * son el centro de pantalla del original pero no el del nivel (en AZTEC16 la
 * geometría occupies x 18..259 e y 124..408 del espacio lógico 512x384:
 * queda a un lado y se sale por abajo). Se recentra desplazando cx y cy, que
 * son un desplazamiento en pantalla puro dentro de la proyección.
 *
 * Es determinista: depende solo de la emisión anterior.
 */
/*
 * Encuadre de la vista diagnóstica.
 *
 * La primera emisión deja la geometría donde cae con cx=256 y cy=192, que
 * son el centro de pantalla del original pero no el del nivel (en AZTEC16 la
 * geometría ocupa x 18..259 e y 124..408 del espacio lógico 512x384:
 * queda a un lado y se sale por abajo). Se recentra desplazando cx y cy, que
 * son un desplazamiento en pantalla puro dentro de la proyección.
 *
 * El encuadre se calcula sobre la **unión** de las cajas de las emisiones
 * sucesivas: recentrar hace entrar polígonos nuevos por el gate, así que la
 * caja crece y una única estimación no basta.
 *
 * Es determinista: depende solo de las emisiones anteriores.
 */
typedef struct scene_box {
    int32_t min_x, max_x, min_y, max_y;
} scene_box;

static void scene_box_add(scene_box *box, const gex_emit_output *emit)
{
    size_t i;

    for (i = 0; i < emit->count; i++) {
        const gex_emit_triangle *t = &emit->tris[i];
        int c;
        if (t->flags & GEX_EMIT_F_DEPTH_CLIPPED) {
            continue;
        }
        for (c = 0; c < 3; c++) {
            if (t->x[c] < box->min_x) box->min_x = t->x[c];
            if (t->x[c] > box->max_x) box->max_x = t->x[c];
            if (t->y[c] < box->min_y) box->min_y = t->y[c];
            if (t->y[c] > box->max_y) box->max_y = t->y[c];
        }
    }
}

static void scene_frame_view(gex_emit_matrix *mat, const scene_box *box)
{
    int32_t center_x, center_y;
    int32_t width, height;
    int32_t fit;

    if (box->min_x > box->max_x || box->min_y > box->max_y) {
        return; /* nada emitido: no hay nada que encuadrar */
    }
    center_x = (box->min_x + box->max_x) / 2;
    center_y = (box->min_y + box->max_y) / 2;
    /* cx y cy son el centro de pantalla de la proyección: desplazarlos mueve
     * la imagen en pantalla sin tocar la perspectiva. */
    mat->cx = 256 + (256 - center_x);
    mat->cy = 192 + (192 - center_y);

    /* Si el nivel no cabe en la pantalla lógica, se reduce la escala (m[0] y
     * m[4] escalan por igual, así que la perspectiva no se deforma). */
    width = box->max_x - box->min_x + 1;
    height = box->max_y - box->min_y + 1;
    fit = 0x1000;
    if (width > 512) {
        fit = (int32_t)((int64_t)0x1000 * 512 / width);
    }
    if (height > 384 && (int32_t)((int64_t)0x1000 * 384 / height) < fit) {
        fit = (int32_t)((int64_t)0x1000 * 384 / height);
    }
    if (fit < 0x1000) {
        /* Escala absoluta: se parte siempre de la escala base de la vista
         * diagnóstica (0x400 en Q12), no de la iteración anterior. */
        mat->m[0] = (int16_t)(((int32_t)0x400 * fit) / 0x1000);
        mat->m[4] = mat->m[0];
    }
}


/* ------------------------------------------------------------------ */
/* Camara original del juego                                           */
/* ------------------------------------------------------------------ */

/*
 * Camara de referencia del escenario MAP7.
 *
 * Estado capturado del objeto de camara del GEX3D.EXE (0x0065CD80) en el
 * frame 0 del escenario `map7.dfx` (el mismo nivel que carga el original),
 * con el breakpoint de hardware en 0x004269C2:
 *
 *   cam+0x00..0x05  posicion   (2341, 4071, 3074)
 *   cam+0x30..0x35  Euler      (-397, 0, 2802)   Q12 de media vuelta
 *   cam+0x40        focal      0x140 (320)
 *   cam+0x48        ancho      0x180 (384)
 *   cam+0x5C        corte lejano 8500
 *   cam+0x490/492/494 escala por fila de la matriz de emision 0x1000
 *   cam+0x43C       bandera de base identica 0
 *
 * Los angulos de arriba son el estado capturado del frame 0, que coincide
 * con el look-at calculado desde la posicion y el primer punto de mira. Se
 * usan como semilla de los modos sin trayectoria (camara fija). El modo
 * `gex_scene_level_load_camera_path` **no los conserva**: en cada update
 * sustituye `cam->euler` por el look-at entero de `gex_cam_look_at`.
 *
 * Los parametros de proyeccion (centro 256/192 y plano cercano 160) los fija
 * el juego una vez en 0x4636DD..0x4636FB y no dependen de la camara.
 */
void gex_scene_reference_camera(gex_camera *cam) {
    if (cam == NULL) {
        return;
    }
    memset(cam, 0, sizeof(*cam));
    cam->pos[0] = 2341;
    cam->pos[1] = 4071;
    cam->pos[2] = 3074;
    /* Estado medido del frame 0. Es la semilla del modo de camara fija; el
     * modo trayectoria lo sustituye en cada update por el look-at calculado
     * desde el .DFX (gex_cam_look_at). */
    cam->euler[0] = -397;
    cam->euler[1] = 0;
    cam->euler[2] = 2802;
    cam->focal = 0x140;       /* 320 */
    cam->field_0x44 = 0x200;  /* 512 */
    cam->width = 0x180;       /* 384 */
    cam->far_plane = 8500;
    cam->row_scale[0] = 0x1000;
    cam->row_scale[1] = 0x1000;
    cam->row_scale[2] = 0x1000;
    cam->proj_cx = 256;       /* [0x646814] */
    cam->proj_cy = 192;       /* [0x646818] */
    cam->near_z = 160;        /* [0x6474E8] */
    /* Marco local, O, M, A/B, a_cam y b_cam (la cadena completa). */
    gex_cam_update(cam);
}

/*
 * Matriz de emision y niebla de la camara original (escenario MAP7).
 *
 * La matriz es la de `cam+0xE0` reconstruida por
 * `gex_cam_build_emit_matrix` (0x46DD40): las mismas nueve palabras que el
 * juego copia a 0x646BE0 y la misma traslacion que deja en +0x14/+0x18/+0x1C.
 *
 * Los parametros de niebla son los capturados del original en ese frame:
 * umbral 6299 ([0x65BF80]), split 0xFFFF ([0x65BF04], emisor cercano siempre),
 * A = -93584512 ([0x647564]) y B = 14848 ([0x647570]). El factor por vertice
 * se evalua con la formula analitica (el juego usa su LUT de [0x64FEA8], que
 * el port no reproduce todavia: solo afecta al color, no a la geometria).
 */
static void scene_camera_view(const gex_camera *cam, gex_emit_matrix *mat,
                               gex_emit_fog *fog) {
    gex_cam_emit_matrix em;

    if (mat != NULL) {
        memset(mat, 0, sizeof(*mat));
        if (cam != NULL && gex_cam_build_emit_matrix(cam, &em) == 0) {
            memcpy(mat->m, em.m, sizeof(mat->m));
            mat->t[0] = em.t[0];
            mat->t[1] = em.t[1];
            mat->t[2] = em.t[2];
            mat->focal = cam->focal;
            mat->cx = cam->proj_cx;
            mat->cy = cam->proj_cy;
            mat->near_z = cam->near_z;
        }
    }
    if (fog != NULL) {
        /* Color destino de la mezcla de niebla: [0x6468A0] (B),
         * [0x647574] (G) y [0x647560] (R), capturados del original en
         * ejecucion con el nivel map7.dfx. El juego lo actualiza por
         * objeto durante la emision, asi que este es el valor general
         * del frame 0 (el mas frecuente en los 1123 comandos del
         * original); los poligonos con tinte propio siguen sin
         * reproducirse (ver la documentacion). */
        static const uint8_t fog_rgb[3] = {0x14, 0x14, 0x5A}; /* B, G, R */
        memset(fog, 0, sizeof(*fog));
        memcpy(fog->fog_rgb, fog_rgb, sizeof(fog->fog_rgb));
        fog->threshold = 6299;       /* [0x65BF80] */
        fog->split_z = 0xFFFF;       /* [0x65BF04]: emisor cercano */
        fog->a_q12 = -93584512;      /* [0x647564] */
        fog->b_q12 = 14848;          /* [0x647570] */
        fog->have_lut = 0;
    }
}

/*
 * Aplica la regla de mezcla por comando (S-7) a la emision actual. Se llama
 * justo antes de construir la geometria, en cada re-emision: la trayectoria
 * vuelve a emitir y los triangulos nuevos tienen que llevar su `blend`.
 */
static void scene_apply_blend(gex_scene_level *scene)
{
    (void)gex_emit_assign_blend(&scene->emit, scene->alpha_textures,
                                scene->alpha_texture_count);
}

gex_scene_status gex_scene_level_load(gex_scene_level *scene, const char *path)
{
    gex_emit_matrix mat;
    gex_emit_fog fog;
    gex_dfx_status dst;
    gex_bsp_status bst;
    gex_emit_status est;
    gex_geom_status gst;
    int round;

    if (scene == NULL || path == NULL || path[0] == '\0') {
        return GEX_SCENE_ERR_ARG;
    }
    if (scene->loaded) {
        return GEX_SCENE_ERR_ARG;
    }

    /* 1. Contenedor .DFX. */
    dst = gex_dfx_load(path, &scene->container);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LOAD;
    }
    scene->container_loaded = 1;
    scene->stats.container_entries = scene->container.count;

    /* 2. Descriptor del nivel. */
    dst = gex_dfx_load_level(&scene->container, &scene->level);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LEVEL;
    }
    scene->level_loaded = 1;
    scene->stats.descriptor_vertices = scene->level.descriptor.vertex_count;
    scene->stats.descriptor_polygons = scene->level.descriptor.polygon_count;

    /* 2b. Cielo BG del nivel (lista de paneles de la cabecera). Un banco
     *     ausente o malformado no invalida el nivel: la escena se queda sin
     *     cielo. Se carga antes de emitir porque la capa se proyecta con la
     *     matriz del fotograma. */
    (void)scene_load_sky(scene);

    /* 3. Recorrido del BSP. La vista diagnóstica no tiene cámara del juego:
     *    se recorren todas las hojas (predicado y `cam_ctx` nulos), que es
     *    el comportamiento histórico de este modo. El modo con cámara usa
     *    la prueba de esfera original en `scene_emit_with_camera`. */
    bst = gex_bsp_walk(scene->container.image, scene->container.image_size,
                       scene->level.descriptor.root_bsp, NULL, NULL, NULL,
                       &scene->leaves);
    if (bst != GEX_BSP_OK) {
        return GEX_SCENE_ERR_BSP;
    }
    scene->leaves_loaded = 1;
    scene->stats.leaf_count = (uint32_t)scene->leaves.count;

    /* 4. Emisión de polígonos (triángulos). Se hacen varias pasadas: cada una
     *    sitúa la geometría y la siguiente recentra el encuadre (el
     *    desplazamiento cambia qué polígonos pasan el gate, así que hace
     *    falta iterar hasta que el encuadre deja de cambiar). */
    gex_scene_diagnostic_view(&mat, &fog);
    {
        scene_box box;
        box.min_x = 0x7FFFFFFF;
        box.max_x = -0x7FFFFFFF;
        box.min_y = 0x7FFFFFFF;
        box.max_y = -0x7FFFFFFF;
        for (round = 0; round < 4; round++) {
            if (scene->emit_loaded) {
                gex_emit_output_free(&scene->emit);
                scene->emit_loaded = 0;
            }
            est = gex_level_emit(scene->container.image,
                                 scene->container.image_size,
                                 &scene->level.descriptor, &scene->leaves, &mat,
                                 &fog, 0, &scene->emit);
            if (est != GEX_EMIT_OK) {
                return GEX_SCENE_ERR_EMIT;
            }
            scene->emit_loaded = 1;
            scene->backdrop_in_emit = 0;
            scene->sky_in_emit = 0;
            scene_box_add(&box, &scene->emit);
            if (round < 3) {
                scene_frame_view(&mat, &box);
            }
        }
    }
    scene->stats.triangles = scene->emit.count;
    scene->stats.fog_triangles = scene->emit.fog_pass_count;
    scene->stats.view_cx = mat.cx;
    scene->stats.view_cy = mat.cy;
    scene->stats.view_scale = mat.m[0];
    scene->stats.camera_mode = 0;

    /* 5. Conversión a vértices e índices. */
    scene_apply_blend(scene);
    {
        gex_scene_status bdst = scene_apply_layers(scene);
        if (bdst != GEX_SCENE_OK) {
            return bdst;
        }
    }
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    scene->stats.skipped_clipped = scene->geometry.skipped_clipped;

    scene->loaded = 1;
    return GEX_SCENE_OK;
}

/*
 * Emision con la camara del juego: una pasada, sin encuadre automatico.
 *
 * `scene_camera_view` deja la matriz de emision de `cam+0xE0` y la niebla. El
 * BSP se recorre con la camara (prueba de esfera de los seis semiplanos de
 * A/B) y la emision usa esa matriz. No hay matrices sinteticas ni encuadre.
 *
 * La cadena de orientacion (O, M, A/B, a_cam/b_cam) se reconstruye aqui
 * sobre una copia: el original la ejecuta (0x46DD40 -> 0x46E643 -> 0x405C41)
 * antes de 0x401C00 y la escena no debe depender de que el llamante ya haya
 * llamado a `gex_cam_update`.
 *
 * Los bloques de la escena se liberan antes de volver a llenarlos: la
 * escena se puede re-emitir tantas veces como frames haga falta (es lo que
 * hace el juego en cada frame del vuelo).
 */
static void scene_strip_actors(gex_scene_level *scene);
static gex_scene_status scene_emit_actors(gex_scene_level *scene,
                                          const gex_emit_matrix *mat,
                                          uint32_t frame, int ufo);

static gex_scene_status scene_emit_with_camera(gex_scene_level *scene,
                                               const gex_camera *cam)
{
    gex_emit_matrix mat;
    gex_emit_fog fog;
    gex_bsp_status bst;
    gex_emit_status est;
    gex_geom_status gst;
    gex_camera cam_local;

    /* 1. Estado de camara derivado (posicion y angulos -> O, M, A/B,
     *    a_cam/b_cam). Es la misma cadena que usa el renderer. */
    cam_local = *cam;
    gex_cam_update(&cam_local);

    /* 2. Recorrido del BSP con la camara original: la prueba de esfera
     *    contra los seis semiplanos de A/B (0x00401C00) y el orden de
     *    apilado por plano. `cam_ctx` es la unica fuente de visibilidad:
     *    no hay predicado adicional (el original no lo tiene). */
    if (scene->leaves_loaded) {
        gex_bsp_walk_free(&scene->leaves);
        scene->leaves_loaded = 0;
    }
    bst = gex_bsp_walk(scene->container.image, scene->container.image_size,
                       scene->level.descriptor.root_bsp, NULL, NULL,
                       &cam_local, &scene->leaves);
    if (bst != GEX_BSP_OK) {
        return GEX_SCENE_ERR_BSP;
    }
    scene->leaves_loaded = 1;
    scene->stats.leaf_count = (uint32_t)scene->leaves.count;

    /* 3. Emision con la matriz de la camara. */
    if (scene->emit_loaded) {
        gex_emit_output_free(&scene->emit);
        scene->emit_loaded = 0;
    }
    scene_camera_view(&cam_local, &mat, &fog);
    est = gex_level_emit(scene->container.image, scene->container.image_size,
                         &scene->level.descriptor, &scene->leaves, &mat, &fog,
                         0, &scene->emit);
    if (est != GEX_EMIT_OK) {
        return GEX_SCENE_ERR_EMIT;
    }
    scene->emit_loaded = 1;
    scene->backdrop_in_emit = 0;
    scene->sky_in_emit = 0;
    /* La emision se acaba de reconstruir sin actores: el sufijo anterior ya
     * no existe y no se puede descontar. */
    scene->actor_triangles = 0u;
    scene->stats.actor_triangles = 0u;
    scene->stats.triangles = scene->emit.count;
    scene->stats.fog_triangles = scene->emit.fog_pass_count;
    scene->stats.view_cx = mat.cx;
    scene->stats.view_cy = mat.cy;
    scene->stats.view_scale = mat.m[0];
    scene->stats.camera_mode = 1;
    memcpy(scene->stats.emit_m, mat.m, sizeof(mat.m));
    scene->stats.emit_t[0] = mat.t[0];
    scene->stats.emit_t[1] = mat.t[1];
    scene->stats.emit_t[2] = mat.t[2];
    scene->stats.proj_focal = mat.focal;
    scene->stats.proj_near_z = mat.near_z;
    /* Matriz del fotograma: el cielo BG se proyecta con ella (misma vista
     * que el nivel, igual que el pase de fondo original). */
    scene->emit_matrix = mat;
    scene->emit_matrix_valid = 1;

    /* S-18: la capa de actores se anade al final, con la misma matriz y el
     * reloj de actores de este fotograma. Antes de la primera muestra
     * medida del OVNI (frame 414) no se emite nada: el vuelo sigue siendo
     * exactamente el de S-17. */
    {
        gex_scene_status ast = scene_emit_actors(scene, &mat,
                                                 scene->actor_frame, 1);
        if (ast != GEX_SCENE_OK) {
            return ast;
        }
    }

    /* 4. Conversion a vertices e indices. */
    if (scene->geometry_loaded) {
        gex_geometry_free(&scene->geometry);
        scene->geometry_loaded = 0;
    }
    scene_apply_blend(scene);
    {
        gex_scene_status sst = scene_sky_rebuild(scene);
        if (sst != GEX_SCENE_OK) {
            return sst;
        }
    }
    {
        gex_scene_status bdst = scene_apply_layers(scene);
        if (bdst != GEX_SCENE_OK) {
            return bdst;
        }
    }
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    scene->stats.skipped_clipped = scene->geometry.skipped_clipped;

    return GEX_SCENE_OK;
}

/* Reconstruye la matriz de emisión que dejó la última carga de la escena.
 * La escena guarda sus componentes en `stats`, así que el menú se proyecta
 * exactamente con la misma vista que el nivel. */
static void scene_matrix_from_stats(const gex_scene_level *scene,
                                    gex_emit_matrix *mat)
{
    memset(mat, 0, sizeof(*mat));
    memcpy(mat->m, scene->stats.emit_m, sizeof(mat->m));
    mat->t[0] = scene->stats.emit_t[0];
    mat->t[1] = scene->stats.emit_t[1];
    mat->t[2] = scene->stats.emit_t[2];
    mat->focal = scene->stats.proj_focal;
    mat->cx = scene->stats.view_cx;
    mat->cy = scene->stats.view_cy;
    mat->near_z = scene->stats.proj_near_z;
}

/* ------------------------------------------------------------------ */
/* Actores dinamicos (S-18)                                            */
/* ------------------------------------------------------------------ */

/* Retira el sufijo de actores de la ultima emision. La capa se anade
 * siempre al final de `emit` (despues del nivel y del menu), asi que el
 * sufijo se localiza por su cuenta. */
static void scene_strip_actors(gex_scene_level *scene)
{
    if (scene->actor_triangles == 0u) {
        return;
    }
    if (scene->emit_loaded && scene->actor_triangles <= scene->emit.count) {
        scene->emit.count -= scene->actor_triangles;
    }
    scene->actor_triangles = 0u;
    scene->stats.actor_triangles = 0u;
}

/* Emite la capa de actores al final de `emit`. `frame` cuenta updates desde
 * el menu y `ufo` permite el OVNI (su muestreo decide si estaba visible). */
static gex_scene_status scene_emit_actors(gex_scene_level *scene,
                                          const gex_emit_matrix *mat,
                                          uint32_t frame, int ufo)
{
    size_t before;
    gex_emit_status est;

    if (!scene->actors_loaded || scene->actors == NULL) {
        return GEX_SCENE_OK;
    }
    scene_strip_actors(scene);
    /* Antes de la primera muestra medida del OVNI no hay actores: el vuelo
     * queda identico a S-17. */
    if (frame < GEX_ACTOR_SCENE_UFO_START_FRAME) {
        return GEX_SCENE_OK;
    }
    before = scene->emit.count;
    est = gex_actor_scene_emit(scene->actors, mat, frame, ufo, &scene->emit);
    if (est != GEX_EMIT_OK) {
        return (est == GEX_EMIT_ERR_NOMEM) ? GEX_SCENE_ERR_NOMEM
                                           : GEX_SCENE_ERR_EMIT;
    }
    /* S-19/S-35: el anfitrion se emite con su propia ruta (culling de caras
     * traseras por det2d y orden por buckets de profundidad descendentes,
     * LIFO; ver emit_host en actor_scene.c). El orden del modelo de S-19 se
     * conserva solo en las variantes de diagnostico A/B. El nivel, el panel,
     * los rotulos, las lamparas, las antorchas y el OVNI no cambian. */
    scene->actor_triangles = scene->emit.count - before;
    scene->stats.actor_triangles = scene->actor_triangles;
    return GEX_SCENE_OK;
}

/* Reconstruye la geometria tras cambiar solo la capa de actores. */
static gex_scene_status scene_rebuild_geometry(gex_scene_level *scene)
{
    gex_geom_status gst;

    if (scene->geometry_loaded) {
        gex_geometry_free(&scene->geometry);
        scene->geometry_loaded = 0;
    }
    scene_apply_blend(scene);
    {
        gex_scene_status bdst = scene_apply_layers(scene);
        if (bdst != GEX_SCENE_OK) {
            return bdst;
        }
    }
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    {
        size_t layers = scene_layer_prefix(scene);
        scene->stats.triangles =
            scene->emit.count >= layers ? scene->emit.count - layers : 0u;
    }
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    scene->stats.skipped_clipped = scene->geometry.skipped_clipped;
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_level_enable_actors(gex_scene_level *scene)
{
    if (scene == NULL || !scene->loaded || !scene->container_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    if (scene->actors_loaded) {
        return GEX_SCENE_OK;
    }
    scene->actors = gex_actor_scene_create(scene->container.image,
                                           scene->container.image_size);
    if (scene->actors == NULL) {
        return GEX_SCENE_ERR_LOAD;
    }
    scene->actors_loaded = 1;
    return GEX_SCENE_OK;
}

size_t gex_scene_level_actor_textures(const gex_scene_level *scene,
                                      uint16_t *dst, size_t capacity)
{
    if (scene == NULL || !scene->actors_loaded || scene->actors == NULL) {
        return 0;
    }
    return gex_actor_scene_textures(scene->actors, dst, capacity);
}

gex_scene_status gex_scene_level_add_actors(gex_scene_level *scene,
                                            uint32_t frame, int ufo)
{
    gex_emit_matrix mat;
    gex_scene_status ast;

    if (scene == NULL || !scene->loaded || !scene->emit_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    if (!scene->actors_loaded || scene->actors == NULL) {
        return GEX_SCENE_OK;
    }
    if (scene->emit_matrix_valid) {
        mat = scene->emit_matrix;
    } else {
        scene_matrix_from_stats(scene, &mat);
    }
    ast = scene_emit_actors(scene, &mat, frame, ufo);
    if (ast != GEX_SCENE_OK) {
        return ast;
    }
    return scene_rebuild_geometry(scene);
}

gex_scene_status gex_scene_level_actors_tick(gex_scene_level *scene,
                                             uint32_t frame)
{
    if (scene == NULL || !scene->loaded || !scene->emit_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    return gex_scene_level_add_actors(scene, frame, scene->menu_added ? 1 : 0);
}

gex_scene_status gex_scene_level_set_actor_host_mode(
    gex_scene_level *scene, gex_actor_host_mode mode)
{
    if (scene == NULL || !scene->actors_loaded || scene->actors == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (!gex_actor_scene_set_host_mode(scene->actors, mode)) {
        return GEX_SCENE_ERR_ARG;
    }
    return GEX_SCENE_OK;
}

gex_actor_host_mode gex_scene_level_actor_host_mode(
    const gex_scene_level *scene)
{
    if (scene == NULL || !scene->actors_loaded || scene->actors == NULL) {
        return GEX_ACTOR_HOST_MODE_D;
    }
    return gex_actor_scene_host_mode(scene->actors);
}

gex_scene_status gex_scene_level_add_menu(gex_scene_level *scene, int selected)
{
    gex_menu_scene menu;
    gex_emit_matrix mat;
    gex_emit_status est;
    gex_geom_status gst;

    if (scene == NULL || !scene->loaded || !scene->emit_loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    /* S-18: el sufijo de actores se retira antes de ordenar el nivel (si no,
     * entraria en el ordenado del panel) y se vuelve a anadir al final. */
    scene_strip_actors(scene);
    if (!gex_menu_scene_measured(&menu, selected)) {
        return GEX_SCENE_ERR_NOMEM;
    }
    scene_matrix_from_stats(scene, &mat);

    /* S-6: el menú NO se dibuja por encima de la escena. El original usa dos
     * rutas distintas (§ 11.1): el panel sin textura (`0x4718CF`) y los
     * rótulos texturados (`0x470F96`). Medido en MAP7:
     *
     *   - el panel queda **tapado por el nivel**: sus claves de bucket
     *     (585..1166 -> 146..291; en la zona visible 1108..1166 -> 277..291)
     *     son mayores que las de los polígonos que lo cubren (103..242) y el
     *     original muestra suelo en toda su proyección;
     *   - los rótulos quedan **por encima**: el original muestra su color
     *     sobre `poly#116` (clave 25..39).
     *
     * Por eso el panel entra en el ordenado del nivel y los rótulos se añaden
     * después. Antes de este cambio el menú entero se añadía tras el ordenado
     * y el panel tapaba el tercio inferior derecho de la pantalla. */
    est = gex_menu_emit_part(&menu, &mat, &scene->emit, GEX_MENU_PART_PANEL);
    if (est != GEX_EMIT_OK) {
        gex_menu_scene_free(&menu);
        return (est == GEX_EMIT_ERR_NOMEM) ? GEX_SCENE_ERR_NOMEM
                                           : GEX_SCENE_ERR_EMIT;
    }
    {
        /* `push_tri` numera `seq` con el orden de inserción, así que el
         * desempate LIFO del original deja el panel detrás de los polígonos
         * del nivel que comparten clave.
         *
         * La capa 2D de fondo (si la hay) y el cielo ocupan las primeras
         * posiciones y no entran en el ordenado: con `z = 0` su clave es la
         * mínima y quedarían las últimas, es decir delante de la escena. Se
         * ordena solo el tramo del nivel. */
        size_t bg = scene_layer_prefix(scene);
        gex_emit_status sst;

        if (bg > scene->emit.count) {
            bg = 0u;
        }
        sst = gex_emit_sort(scene->emit.tris + bg, scene->emit.count - bg);
        if (sst != GEX_EMIT_OK) {
            gex_menu_scene_free(&menu);
            return GEX_SCENE_ERR_EMIT;
        }
    }
    est = gex_menu_emit_part(&menu, &mat, &scene->emit, GEX_MENU_PART_LABELS);
    gex_menu_scene_free(&menu);
    if (est != GEX_EMIT_OK) {
        return (est == GEX_EMIT_ERR_NOMEM) ? GEX_SCENE_ERR_NOMEM
                                           : GEX_SCENE_ERR_EMIT;
    }

    /* S-18: con el menu ya colocado, los actores se anaden al final con el
     * reloj que trae la trayectoria (428 al terminar): el OVNI conserva la
     * fase medida y el flipbook sigue su curso. */
    {
        gex_emit_matrix amat;
        gex_scene_status ast;
        if (scene->emit_matrix_valid) {
            amat = scene->emit_matrix;
        } else {
            scene_matrix_from_stats(scene, &amat);
        }
        scene->menu_added = 1;
        ast = scene_emit_actors(scene, &amat, scene->actor_frame, 1);
        if (ast != GEX_SCENE_OK) {
            return ast;
        }
    }

    if (scene->geometry_loaded) {
        gex_geometry_free(&scene->geometry);
        scene->geometry_loaded = 0;
    }
    /* Los triángulos del menú conservan ALPHA (no son comandos de nivel); la
     * llamada es idempotente y vuelve a marcar los del nivel. */
    scene_apply_blend(scene);
    {
        gex_scene_status bdst = scene_apply_layers(scene);
        if (bdst != GEX_SCENE_OK) {
            return bdst;
        }
    }
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    /* `stats.triangles` mide el nivel (y el menu), no las capas de fondo:
     * el cielo y el backdrop se cuentan aparte. */
    {
        size_t layers = scene_layer_prefix(scene);
        scene->stats.triangles =
            scene->emit.count >= layers ? scene->emit.count - layers : 0u;
    }
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_level_load_camera(gex_scene_level *scene,
                                             const char *path,
                                             const gex_camera *cam) {
    gex_dfx_status dst;
    gex_scene_status st;

    if (scene == NULL || path == NULL || path[0] == '\0' || cam == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (scene->loaded) {
        return GEX_SCENE_ERR_ARG;
    }

    /* 1. Contenedor .DFX y descriptor del nivel (igual que en el modo
     *    diagnostico). */
    dst = gex_dfx_load(path, &scene->container);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LOAD;
    }
    scene->container_loaded = 1;
    scene->stats.container_entries = scene->container.count;

    dst = gex_dfx_load_level(&scene->container, &scene->level);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LEVEL;
    }
    scene->level_loaded = 1;
    scene->stats.descriptor_vertices = scene->level.descriptor.vertex_count;
    scene->stats.descriptor_polygons = scene->level.descriptor.polygon_count;

    /* Cielo BG: se carga antes de la primera emision. */
    (void)scene_load_sky(scene);

    st = scene_emit_with_camera(scene, cam);
    if (st != GEX_SCENE_OK) {
        return st;
    }

    scene->loaded = 1;
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_level_load_camera_path(gex_scene_level *scene,
                                                  const char *path,
                                                  const gex_camera *cam) {
    gex_dfx_status dst;
    gex_scene_status st;

    if (scene == NULL || path == NULL || path[0] == '\0' || cam == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (scene->loaded) {
        return GEX_SCENE_ERR_ARG;
    }

    /* 1. Contenedor .DFX y descriptor del nivel. */
    dst = gex_dfx_load(path, &scene->container);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LOAD;
    }
    scene->container_loaded = 1;
    scene->stats.container_entries = scene->container.count;

    dst = gex_dfx_load_level(&scene->container, &scene->level);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_LEVEL;
    }
    scene->level_loaded = 1;
    scene->stats.descriptor_vertices = scene->level.descriptor.vertex_count;
    scene->stats.descriptor_polygons = scene->level.descriptor.polygon_count;

    /* Cielo BG: se carga antes de la primera emision. */
    (void)scene_load_sky(scene);

    /* 2. Trayectoria de camara del propio nivel: la cadena de punteros
     *    documentada (0x5FC -> actor -> entidad -> objeto -> registros). */
    dst = gex_dfx_load_camera_path(&scene->container, &scene->dfx_path);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_PATH;
    }
    scene->path_loaded = 1;
    /* Nodo en el estado original: indice 0, fraccion 0. */
    gex_camera_path_init_node(&scene->path_node);
    scene->path_frames = 0;
    scene->path_finished = 0;

    /* 2b. Segunda trayectoria: el punto de mira del look-at (slot 1,
     *     actor 0x961C -> ... -> array 0xC39C). */
    dst = gex_dfx_load_camera_path_slot(&scene->container,
                                         GEX_DFX_SLOT_CAMERA_LOOKAT,
                                         &scene->dfx_lookat_path);
    if (dst != GEX_DFX_OK) {
        return GEX_SCENE_ERR_PATH;
    }
    scene->lookat_loaded = 1;
    gex_camera_path_init_node(&scene->lookat_node);
    scene->lookat_finished = 0;
    scene->lookat_last[0] = scene->dfx_lookat_path.path.keys[0].point[0];
    scene->lookat_last[1] = scene->dfx_lookat_path.path.keys[0].point[1];
    scene->lookat_last[2] = scene->dfx_lookat_path.path.keys[0].point[2];

    /* 3. Emision inicial con la camara de referencia. */
    st = scene_emit_with_camera(scene, cam);
    if (st != GEX_SCENE_OK) {
        return st;
    }

    scene->loaded = 1;
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_camera_path_final_texture_usage(
    const char *level_path,
    const gex_camera *cam,
    uint32_t *counts,
    size_t counts_len,
    size_t *distinct)
{
    gex_scene_level scan;
    gex_camera cam_local;
    size_t seen = 0;
    size_t v;
    int frames = 0;

    if (level_path == NULL || counts == NULL || counts_len == 0u) {
        return GEX_SCENE_ERR_ARG;
    }
    memset(counts, 0, counts_len * sizeof(uint32_t));
    if (distinct != NULL) {
        *distinct = 0;
    }

    memset(&scan, 0, sizeof(scan));
    if (cam != NULL) {
        cam_local = *cam;
    } else {
        gex_scene_reference_camera(&cam_local);
    }
    if (gex_scene_level_load_camera_path(&scan, level_path, &cam_local) !=
        GEX_SCENE_OK) {
        gex_scene_level_free(&scan);
        return GEX_SCENE_ERR_PATH;
    }

    /* Avanzar hasta el centinela. La geometria se re-emite en cada paso y la
     * ultima emision es la que se queda: al terminar, `scan.geometry` es el
     * fotograma final (la pose de reposo de la camara). */
    for (frames = 0; frames < 4096; frames++) {
        int step = gex_scene_level_camera_path_step(&scan, &cam_local);
        if (step <= 0) {
            break;
        }
    }

    for (v = 0; v < scan.geometry.vertex_count; v++) {
        uint32_t idx = scan.geometry.vertices[v].texture & 0x3FFFu;
        if ((size_t)idx >= counts_len) {
            continue;
        }
        if (counts[idx] == 0u) {
            seen++;
        }
        counts[idx]++;
    }
    gex_scene_level_free(&scan);

    if (distinct != NULL) {
        *distinct = seen;
    }
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_camera_path_texture_usage(const char *level_path,
                                                     const gex_camera *cam,
                                                     uint32_t *counts,
                                                     size_t counts_len,
                                                     size_t *distinct)
{
    gex_scene_level scan;
    gex_camera cam_local;
    size_t seen = 0;
    int frames = 0;

    if (level_path == NULL || counts == NULL || counts_len == 0u) {
        return GEX_SCENE_ERR_ARG;
    }
    memset(counts, 0, counts_len * sizeof(uint32_t));
    if (distinct != NULL) {
        *distinct = 0;
    }

    /* Escena propia: la del llamante no se toca. */
    memset(&scan, 0, sizeof(scan));
    if (cam != NULL) {
        cam_local = *cam;
    } else {
        gex_scene_reference_camera(&cam_local);
    }
    if (gex_scene_level_load_camera_path(&scan, level_path, &cam_local) !=
        GEX_SCENE_OK) {
        gex_scene_level_free(&scan);
        return GEX_SCENE_ERR_PATH;
    }

    /* Se recorre el vuelo entero. El limite de 428 frames es el de la
     * trayectoria medida; si el nivel tuviera otra, el centinela la corta. */
    for (frames = 0; frames < 4096; frames++) {
        size_t v;
        int step = gex_scene_level_camera_path_step(&scan, &cam_local);
        if (step <= 0) {
            break;
        }
        for (v = 0; v < scan.geometry.vertex_count; v++) {
            uint32_t idx = scan.geometry.vertices[v].texture & 0x3FFFu;
            if ((size_t)idx >= counts_len) {
                continue;
            }
            if (counts[idx] == 0u) {
                seen++;
            }
            counts[idx]++;
        }
    }
    gex_scene_level_free(&scan);

    if (distinct != NULL) {
        *distinct = seen;
    }
    return GEX_SCENE_OK;
}

int gex_scene_level_camera_path_step(gex_scene_level *scene, gex_camera *cam) {
    int16_t sample[3];
    int16_t target[3];
    gex_scene_status st;

    if (scene == NULL || cam == NULL) {
        return -1;
    }
    if (!scene->path_loaded || !scene->lookat_loaded || !scene->loaded) {
        return -1;
    }
    if (scene->path_finished) {
        /* Tras el centinela no se escribe nada mas. */
        return 0;
    }

    /* 1. Trayectoria de posicion: avance + evaluacion (0x53E98C). */
    if (gex_camera_path_step(&scene->dfx_path.path, &scene->path_node,
                             sample) == 0) {
        scene->path_finished = 1;
        return 0;
    }

    cam->pos[0] = sample[0];
    cam->pos[1] = sample[1];
    cam->pos[2] = sample[2];

    /* 2. Trayectoria de mira: nodo independiente, un avance por update
     *    (0x411C87). Si su centinela llega antes que el de la posicion, se
     *    conserva el ultimo objetivo; no se inventa una orientacion. */
    if (!scene->lookat_finished) {
        if (gex_camera_path_step(&scene->dfx_lookat_path.path,
                                 &scene->lookat_node, target) == 0) {
            scene->lookat_finished = 1;
        } else {
            scene->lookat_last[0] = target[0];
            scene->lookat_last[1] = target[1];
            scene->lookat_last[2] = target[2];
        }
    }

    /* 3. Orientacion: look-at entero desde la posicion al punto de mira
     *    (0x406515 -> 0x40AE51 -> 0x40534F + 0x464181). Sustituye los
     *    angulos fijos por los calculados en este update. */
    gex_cam_look_at(cam->euler, cam->pos, scene->lookat_last);

    /* 4. Matrices derivadas (O, M, A/B, a_cam/b_cam): dependen de la
     *    posicion y de la orientacion, asi que se recalculan con la misma
     *    cadena que usa el renderer D3D11. */
    gex_cam_update(cam);

    /* S-18: el reloj de actores avanza con la trayectoria. La capa se emite
     * con este contador; a partir de 414 incluye el OVNI. */
    scene->actor_frame++;

    /* 5. Re-emision con la nueva camara: el BSP se vuelve a recorrer (la
     *    visibilidad depende de la camara) y la emision se rehace con la
     *    matriz nueva. */
    st = scene_emit_with_camera(scene, cam);
    if (st != GEX_SCENE_OK) {
        return -1;
    }

    scene->path_frames++;
    return 1;
}

gex_scene_status gex_scene_level_set_alpha_textures(gex_scene_level *scene,
                                                    const uint16_t *indices,
                                                    size_t count)
{
    uint16_t *copy = NULL;
    gex_geom_status gst;

    if (scene == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (count > 0 && indices == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (count > SIZE_MAX / sizeof(*copy)) {
        return GEX_SCENE_ERR_NOMEM;
    }
    if (count > 0) {
        copy = (uint16_t *)malloc(count * sizeof(*copy));
        if (copy == NULL) {
            return GEX_SCENE_ERR_NOMEM;
        }
        memcpy(copy, indices, count * sizeof(*copy));
    }

    free(scene->alpha_textures);
    scene->alpha_textures = copy;
    scene->alpha_texture_count = count;

    /* Sin emisión todavía: la lista se aplicará en la próxima construcción. */
    if (!scene->emit_loaded) {
        return GEX_SCENE_OK;
    }
    scene_apply_blend(scene);
    if (!scene->geometry_loaded) {
        return GEX_SCENE_OK;
    }

    gex_geometry_free(&scene->geometry);
    scene->geometry_loaded = 0;
    {
        gex_scene_status bdst = scene_apply_layers(scene);
        if (bdst != GEX_SCENE_OK) {
            return bdst;
        }
    }
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    scene->stats.skipped_clipped = scene->geometry.skipped_clipped;
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_level_set_backdrop(gex_scene_level *scene,
                                              const gex_emit_output *backdrop)
{
    gex_emit_status est;

    if (scene == NULL) {
        return GEX_SCENE_ERR_ARG;
    }
    if (backdrop == NULL || backdrop->count == 0) {
        if (scene->backdrop_loaded) {
            gex_emit_output_free(&scene->backdrop);
            scene->backdrop_loaded = 0;
        }
        /* S-15: quitar el fondo no puede llevarse el cielo por delante. Se
         * reconstruye el prefijo de capas, que ahora solo contiene el cielo. */
        if (scene->emit_loaded) {
            if (scene_apply_layers(scene) != GEX_SCENE_OK) {
                return GEX_SCENE_ERR_NOMEM;
            }
        } else {
            scene_strip_layers(scene);
        }
        return GEX_SCENE_OK;
    }
    scene_strip_layers(scene);
    if (scene->backdrop_loaded) {
        gex_emit_output_free(&scene->backdrop);
        scene->backdrop_loaded = 0;
    }
    est = gex_emit_output_copy(&scene->backdrop, backdrop);
    if (est != GEX_EMIT_OK) {
        return GEX_SCENE_ERR_NOMEM;
    }
    scene->backdrop_loaded = 1;

    /* Si ya hay emision, se aplica ahora (como `set_alpha_textures`): el
     * llamador debe volver a subir la geometria a la GPU. */
    if (!scene->emit_loaded) {
        return GEX_SCENE_OK;
    }
    if (scene_apply_layers(scene) != GEX_SCENE_OK) {
        return GEX_SCENE_ERR_NOMEM;
    }
    if (scene->geometry_loaded) {
        gex_geom_status gst;

        gex_geometry_free(&scene->geometry);
        scene->geometry_loaded = 0;
        gst = gex_geometry_build(&scene->emit, &scene->geometry);
        if (gst != GEX_GEOM_OK) {
            return GEX_SCENE_ERR_GEOMETRY;
        }
        scene->geometry_loaded = 1;
        scene->stats.vertices = scene->geometry.vertex_count;
        scene->stats.indices = scene->geometry.index_count;
    }
    return GEX_SCENE_OK;
}

gex_scene_status gex_scene_level_set_sky(gex_scene_level *scene, int enabled)
{
    gex_scene_status sst;
    gex_geom_status gst;

    if (scene == NULL || !scene->loaded) {
        return GEX_SCENE_ERR_ARG;
    }
    if (enabled != 0 && (!scene->sky_loaded || scene->sky.panel_count == 0u)) {
        return GEX_SCENE_ERR_ARG;
    }
    scene->sky_enabled = enabled ? 1 : 0;
    if (!scene->emit_loaded) {
        return GEX_SCENE_OK;
    }

    scene_strip_layers(scene);
    sst = scene_sky_rebuild(scene);
    if (sst != GEX_SCENE_OK) {
        return sst;
    }
    sst = scene_apply_layers(scene);
    if (sst != GEX_SCENE_OK) {
        return sst;
    }
    if (!scene->geometry_loaded) {
        return GEX_SCENE_OK;
    }
    gex_geometry_free(&scene->geometry);
    scene->geometry_loaded = 0;
    gst = gex_geometry_build(&scene->emit, &scene->geometry);
    if (gst != GEX_GEOM_OK) {
        return GEX_SCENE_ERR_GEOMETRY;
    }
    scene->geometry_loaded = 1;
    scene->stats.vertices = scene->geometry.vertex_count;
    scene->stats.indices = scene->geometry.index_count;
    scene->stats.skipped_clipped = scene->geometry.skipped_clipped;
    return GEX_SCENE_OK;
}

void gex_scene_level_free(gex_scene_level *scene)
{
    if (scene == NULL) {
        return;
    }
    if (scene->geometry_loaded) {
        gex_geometry_free(&scene->geometry);
        scene->geometry_loaded = 0;
    }
    if (scene->emit_loaded) {
        gex_emit_output_free(&scene->emit);
        scene->emit_loaded = 0;
    }
    if (scene->backdrop_loaded) {
        gex_emit_output_free(&scene->backdrop);
        scene->backdrop_loaded = 0;
    }
    if (scene->sky_layer_loaded) {
        gex_emit_output_free(&scene->sky_layer);
        scene->sky_layer_loaded = 0;
    }
    memset(&scene->sky, 0, sizeof(scene->sky));
    scene->sky_loaded = 0;
    scene->sky_in_emit = 0;
    scene->sky_enabled = 0;
    scene->emit_matrix_valid = 0;
    scene->backdrop_in_emit = 0;
    if (scene->leaves_loaded) {
        gex_bsp_walk_free(&scene->leaves);
        scene->leaves_loaded = 0;
    }
    if (scene->path_loaded) {
        gex_dfx_release_camera_path(&scene->dfx_path);
        scene->path_loaded = 0;
    }
    if (scene->lookat_loaded) {
        gex_dfx_release_camera_path(&scene->dfx_lookat_path);
        scene->lookat_loaded = 0;
    }
    if (scene->level_loaded) {
        gex_dfx_release_level(&scene->level);
        scene->level_loaded = 0;
    }
    if (scene->container_loaded) {
        gex_dfx_release_container(&scene->container);
        scene->container_loaded = 0;
    }
    free(scene->alpha_textures);
    scene->alpha_textures = NULL;
    scene->alpha_texture_count = 0;
    if (scene->actors_loaded) {
        gex_actor_scene_destroy(scene->actors);
        scene->actors = NULL;
        scene->actors_loaded = 0;
    }
    scene->actor_triangles = 0;
    scene->actor_frame = 0;
    scene->menu_added = 0;
    memset(&scene->stats, 0, sizeof(scene->stats));
    scene->loaded = 0;
}

const char *gex_scene_status_name(gex_scene_status status)
{
    switch (status) {
    case GEX_SCENE_OK:
        return "ok";
    case GEX_SCENE_ERR_ARG:
        return "bad argument";
    case GEX_SCENE_ERR_LOAD:
        return "level file could not be loaded";
    case GEX_SCENE_ERR_LEVEL:
        return "level descriptor could not be read";
    case GEX_SCENE_ERR_BSP:
        return "BSP traversal failed";
    case GEX_SCENE_ERR_EMIT:
        return "polygon emission failed";
    case GEX_SCENE_ERR_GEOMETRY:
        return "geometry conversion failed";
    case GEX_SCENE_ERR_PATH:
        return "level has no camera path";
    case GEX_SCENE_ERR_NOMEM:
        return "out of memory";
    }
    return "unknown";
}
