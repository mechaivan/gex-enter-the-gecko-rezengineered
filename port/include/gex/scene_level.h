/*
 * gex/scene_level.h - carga de un nivel real (.DFX) hasta geometría
 * (portable).
 *
 * Es el módulo 5B: encadena los módulos que ya existen, sin duplicar
 * ninguna implementación:
 *
 *   gex_dfx_load / gex_dfx_load_level   -> contenedor y descriptor
 *   gex_bsp_walk                        -> hojas visibles del BSP
 *   gex_level_emit                      -> triángulos emitidos
 *   gex_geometry_build                  -> vértices e índices
 *
 * La conversión a buffers D3D11 no vive aquí (es Windows-only y ya existe en
 * `gex/render/d3d11_mesh.h`): este módulo se queda en la CPU.
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32.
 */

#ifndef GEX_SCENE_LEVEL_H
#define GEX_SCENE_LEVEL_H

#include <stddef.h>
#include <stdint.h>

#include "gex/asset/dfx.h"
#include "gex/actor_scene.h"
#include "gex/camera.h"
#include "gex/camera_path.h"
#include "gex/bsp.h"
#include "gex/emit.h"
#include "gex/geometry.h"
#include "gex/sky.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Estadísticas de la carga: lo que la aplicación imprime y las pruebas
 * comprueban. */
typedef struct gex_scene_stats {
    uint32_t container_entries;   /* entradas del contenedor .DFX */
    uint32_t descriptor_vertices;  /* vértices del descriptor del nivel */
    uint32_t descriptor_polygons;  /* polígonos del descriptor del nivel */
    uint32_t leaf_count;           /* hojas visibles del BSP */
    size_t   triangles;            /* triángulos emitidos */
    size_t   fog_triangles;        /* de ellos, pasadas de niebla */
    /* Cielo BG (S-15). `triangles` sigue siendo SOLO el nivel, para no
     * invalidar las comparaciones con el original; el cielo se mide aparte. */
    size_t   sky_triangles;        /* triángulos de cielo emitidos */
    size_t   sky_skipped;          /* descartados por profundidad/pantalla */
    size_t   sky_panels;           /* paneles del banco (16 en MAP7) */
    size_t   sky_textures;         /* índices de textura distintos del banco */
    size_t   vertices;             /* vértices de la geometría */
    size_t   indices;              /* índices de la geometría */
    size_t   actor_triangles;      /* triángulos de la capa de actores (S-18) */
    size_t   skipped_clipped;      /* descartados por profundidad */
    int32_t  view_cx;              /* centro de pantalla de la vista usada */
    int32_t  view_cy;
    int16_t  view_scale;
    /* Modo de vista: 1 = camara original del juego, 0 = vista diagnostica. */
    int      camera_mode;
    /* Matriz de emision usada (cam+0xE0): 9 int16 Q12 + traslacion. */
    int16_t  emit_m[9];
    int32_t  emit_t[3];
    /* Parametros de proyeccion usados. */
    int32_t  proj_focal;
    int32_t  proj_near_z;           /* escala Q12 de la vista (m[0] = m[4]) */
} gex_scene_stats;

typedef enum gex_scene_status {
    GEX_SCENE_OK = 0,
    GEX_SCENE_ERR_ARG,         /* ruta nula */
    GEX_SCENE_ERR_LOAD,        /* el .DFX no se pudo cargar */
    GEX_SCENE_ERR_LEVEL,       /* no se pudo obtener el descriptor */
    GEX_SCENE_ERR_BSP,         /* falló el recorrido del BSP */
    GEX_SCENE_ERR_EMIT,        /* falló la emisión de polígonos */
    GEX_SCENE_ERR_GEOMETRY,    /* falló la conversión a geometría */
    GEX_SCENE_ERR_PATH,        /* el nivel no tiene trayectoria de cámara */
    GEX_SCENE_ERR_NOMEM        /* falta memoria */
} gex_scene_status;

/*
 * Estado de una escena cargada. Cada bloque tiene su propia bandera para que
 * `gex_scene_level_free` libere exactamente lo que se llegó a crear, incluso
 * si la carga falló a mitad.
 */
typedef struct gex_scene_level {
    gex_dfx_container container;
    int container_loaded;
    gex_dfx_level level;
    int level_loaded;
    gex_bsp_walk_result leaves;
    int leaves_loaded;
    gex_emit_output emit;
    int emit_loaded;
    /* Capa 2D de fondo (S-13), delante de `emit` en el orden de dibujo. Se
     * copia con `gex_scene_level_set_backdrop` y se prepende cada vez que la
     * escena re-emite su geometria, porque `gex_level_emit` la vacia. */
    gex_emit_output backdrop;
    int backdrop_loaded;
    /* Cielo BG del nivel (S-15): lista de paneles de la cabecera +0x20/+0x24.
     * Se carga con la imagen y se emite en cada re-emisión con la matriz de
     * emisión del fotograma (la misma que el nivel). `sky_layer` es la capa
     * proyectada, que se antepone delante del nivel y detrás del fondo
     * diagnóstico: [backdrop][cielo][nivel]. */
    gex_sky sky;
    int sky_loaded;
    gex_emit_output sky_layer;
    int sky_layer_loaded;
    int sky_in_emit;
    int sky_enabled;         /* 1 = aplicar el cielo (por defecto) */
    gex_emit_matrix emit_matrix; /* última matriz de emisión usada */
    int emit_matrix_valid;
    /* 1 si los primeros `backdrop.count` triángulos de `emit` son la capa de
     * fondo (los puso `gex_emit_output_prepend`). Se limpia cada vez que la
     * escena reconstruye `emit` desde el nivel. Sirve para no prepender dos
     * veces (p. ej. al añadir el menú o al cambiar texturas alfa) y para poder
     * retirar la capa antes de sustituirla. */
    int backdrop_in_emit;
    gex_geometry geometry;
    int geometry_loaded;
    /* Texturas ARGB_4444 del .VFX del nivel (S-7): son las únicas que el
     * original considera con alfa al elegir la mezcla por comando. */
    uint16_t *alpha_textures;
    size_t alpha_texture_count;
    /* Trayectoria de camara del nivel (S-3), si la tiene. */
    gex_dfx_camera_path dfx_path;
    int path_loaded;
    gex_camera_path_node path_node;
    uint32_t path_frames;   /* muestras producidas hasta ahora */
    int path_finished;      /* el centinela ya se alcanzo */
    /* Segunda trayectoria del nivel: el punto de mira del look-at. */
    gex_dfx_camera_path dfx_lookat_path;
    int lookat_loaded;
    gex_camera_path_node lookat_node;
    int lookat_finished;    /* su centinela ya se alcanzo */
    int16_t lookat_last[3]; /* ultimo objetivo valido (se conserva) */
    /* Actores dinamicos del menu (S-18): anfitrion, lamparas, antorchas y
     * OVNI. Se crean con `gex_scene_level_enable_actors`; mientras no se
     * pidan, la escena no cambia respecto a S-17. `actor_triangles` es el
     * numero de triangulos que la capa anadio al final de `emit` en la
     * ultima emision (sufijo que se retira antes de re-emitir).
     * `actor_frame` cuenta actualizaciones desde que se anadio el menu: es
     * el reloj del flipbook y de la orbita del OVNI. */
    gex_actor_scene *actors;
    int actors_loaded;
    size_t actor_triangles;
    uint32_t actor_frame;
    int menu_added;
    gex_scene_stats stats;
    int loaded;
} gex_scene_level;

/*
 * Vista diagnóstica determinista para ver la geometría de un nivel.
 *
 * **NO es la cámara del juego.** Es una matriz de emisión sintética y
 * reproducible (escala 0,25 en los tres ejes y traslación de profundidad
 * +0x1000) más una niebla generada con el mismo generador 0x461895 que usa
 * la prueba de emisión. Sirve para producir una imagen estable y auditable
 * del nivel; no sustituye a la cámara original. En este modo el BSP se
 * recorre **sin cámara** (todas las hojas), para poder auditar la geometría
 * completa del nivel; no es el recorrido del juego.
 */
/*
 * Cámara de referencia del juego para el escenario MAP7.
 *
 * Estado capturado del objeto de cámara del GEX3D.EXE (0x0065CD80) en el
 * frame 0 del escenario `map7.dfx`, el mismo nivel que carga el original:
 * posición (2341, 4071, 3074), ángulos Euler (-397, 0, 2802) en Q12 de
 * vuelta, focal 0x140 (320), ancho 0x180 (384) y escalas de fila 0x1000.
 * Los parámetros de proyección (centro 256/192 y plano cercano 160) son
 * los que el juego fija una vez en 0x4636DD..0x4636FB.
 *
 * Deja la cámara lista para usar (marco local, O, M, A/B, a_cam y b_cam).
 */
void gex_scene_reference_camera(gex_camera *cam);

void gex_scene_diagnostic_view(gex_emit_matrix *mat, gex_emit_fog *fog);

/*
 * Fondo de pantalla del original (S-11).
 *
 * El original no limpia a un color arbitrario: durante el vuelo de MAP7 el
 * fondo visible es **plano** y vale (8,9,40). Esta medido en la grabacion del
 * ejecutable original (640x480, 60 fotogramas a 5 fps y 48 a 30 fps) en las
 * esquinas y en las bandas de cielo, y coincide con el tile plano 325 del
 * `MAP7.VFX` (media (8,8,41), sin gradiente). El port limpiaba a
 * `{0.2f,0.2f,0.8f}` = (51,51,204), que es el azul de marca y no aparece en
 * ninguna captura del original.
 *
 * En el menu el original sigue dibujando un fondo, pero **no** es un color
 * plano: es el fondo 2D de la interfaz montado con los tiles 325..365 del
 * `.VFX` (gradiente morado/azul con estrellas). Ese fondo no esta en la lista
 * de poligonos del nivel (16292 poligonos, ninguno referencia 325..365), asi
 * que el port no lo puede emitir con el BSP; el color plano medido es la
 * aproximacion documentada mientras no se reconstruya el fondo de la
 * interfaz (docs/D3D11_FIRST_SCENE_PLAN.md, seccion 27).
 */
#define GEX_SCENE_BACKGROUND_R 0x08u /* 8  */
#define GEX_SCENE_BACKGROUND_G 0x09u /* 9  */
#define GEX_SCENE_BACKGROUND_B 0x28u /* 40 */

/* Escribe el fondo medido como RGBA normalizado (0..1) para el clear. */
void gex_scene_background_rgba(float out[4]);

/*
 * Carga un nivel completo: `.DFX` -> descriptor -> BSP -> emisión ->
 * geometría. En éxito, `scene->geometry` es la geometría lista para
 * `gex_d3d11_mesh_create`.
 *
 * Ante un error devuelve el estado correspondiente y deja la escena
 * liberable con `gex_scene_level_free` (que es idempotente).
 */
gex_scene_status gex_scene_level_load(gex_scene_level *scene, const char *path);

/*
 * Carga un nivel con la camara original del juego:
 *   .DFX -> descriptor -> BSP con la prueba de esfera de la camara ->
 *   emision con la matriz de emision de `cam+0xE0` -> geometria.
 *
 * No hay matriz sintetica ni encuadre automatico: la geometria queda donde
 * la deja el original, con la misma proyeccion (focal, centro y plano
 * cercano) y el mismo split de emisor.
 */
gex_scene_status gex_scene_level_load_camera(gex_scene_level *scene,
                                             const char *path,
                                             const gex_camera *cam);

/*
 * Carga un nivel con la camara original **y las dos trayectorias** que el
 * propio nivel trae en su `.DFX` (MAP7: 26 + 26 registros de 32 B).
 *
 * La trayectoria de posicion se lee del slot 0 (array 0xC034) y la de mira
 * del slot 1 (array 0xC39C), ambas con `gex_dfx_load_camera_path_slot`, que
 * sigue la cadena de punteros documentada (S3_MENU_CAMERA_SEQUENCE.md 4.5).
 * Los registros quedan en la escena (`scene->dfx_path` y
 * `scene->dfx_lookat_path`) y cada nodo se inicializa en el estado original
 * (indice 0, fraccion 0).
 *
 * Si el nivel no tiene esas estructuras, devuelve GEX_SCENE_ERR_PATH: no se
 * inventa una trayectoria.
 */
gex_scene_status gex_scene_level_load_camera_path(gex_scene_level *scene,
                                                  const char *path,
                                                  const gex_camera *cam);

/*
 * Avanza **una actualizacion logica** de las dos trayectorias y actualiza la
 * camara.
 *
 * Hace exactamente lo que hace el original por frame:
 *   1. un paso de `gex_camera_path` en la trayectoria de posicion y otro en
 *      la de mira (nodos independientes, cada uno con su avance);
 *   2. escribe la posicion en `cam` y calcula la orientacion con el look-at
 *      entero (`gex_cam_look_at`, 0x406515 -> 0x40AE51) desde esa posicion
 *      al punto de mira;
 *   3. recalcula las matrices derivadas (O, M, A/B, a_cam/b_cam) con
 *      `gex_cam_update`;
 *   4. vuelve a emitir el nivel con la camara nueva (BSP + emision +
 *      geometria), de modo que la imagen refleje el movimiento.
 *
 * Devuelve 1 si hubo muestra nueva, 0 si la trayectoria de posicion ya
 * termino (el centinela) y -1 si fallo la re-emision. Tras el centinela no
 * se escribe nada mas: la ultima posicion y la ultima orientacion se
 * conservan.
 */
int gex_scene_level_camera_path_step(gex_scene_level *scene, gex_camera *cam);

/*
 * Recorre **toda** la trayectoria en una escena propia y cuenta quantas
 * veces aparece cada indice de textura (14 bits) en la geometria emitida.
 *
 * Motivo: el atlas de texturas tiene un maximo de entradas
 * (`GEX_D3D11_TEXTURE_MAX_ENTRIES`) y el vuelo de MAP7 toca mas texturas
 * distintas que las que caben. Esta funcion permite elegir las mas usadas
 * **sin tocar el modulo de texturas ni el shader**: el llamador decide que
 * indices pide al banco del `.VFX`.
 *
 * `counts` recibe un contador por indice de 14 bits (`counts_len` entradas,
 * 16384 para el rango completo). Devuelve el numero de indices distintos
 * vistos, o 0 si no se pudo recorrer la trayectoria.
 *
 * No toca la escena del llamante: usa la suya propia y la libera.
 */
gex_scene_status gex_scene_camera_path_texture_usage(const char *level_path,
                                                     const gex_camera *cam,
                                                     uint32_t *counts,
                                                     size_t counts_len,
                                                     size_t *distinct);

/*
 * Igual que `gex_scene_camera_path_texture_usage`, pero cuenta solo la
 * geometria del **ultimo** fotograma de la trayectoria (la pose en la que la
 * camara se detiene: el encuadre del menu).
 *
 * En MAP7 ese fotograma usa 65 indices distintos, uno mas que el maximo del
 * atlas (`GEX_D3D11_TEXTURE_MAX_ENTRIES`, 64): quedarse con los 64 mas usados
 * de ese fotograma texturiza el encuadre final completo salvo una superficie
 * de 3 vertices, sin ampliar el atlas ni cambiar el shader. El vuelo entero
 * toca mas, por eso la seleccion "mas usadas" deja fuera texturas que solo
 * aparecen al final (la pantalla del televisor).
 *
 * Devuelve el numero de indices distintos del fotograma final, o 0 si no se
 * pudo recorrer la trayectoria. No toca la escena del llamante.
 */
gex_scene_status gex_scene_camera_path_final_texture_usage(
    const char *level_path,
    const gex_camera *cam,
    uint32_t *counts,
    size_t counts_len,
    size_t *distinct);

/*
 * Añade a la escena el menú principal del televisor (S-4): el panel del CRT
 * y los cuatro rótulos, proyectados con la **misma** matriz de emisión que
 * acaba de usar el nivel.
 *
 * Los triángulos del menú se empujan al buffer de emisión y se reconstruye la
 * geometría, de modo que la escena queda lista para subir a los buffers
 * D3D11 como cualquier otra. `selected` es el rótulo resaltado (0 = START).
 *
 * No toca el BSP ni la cámara: el menú se dibuja encima del encuadre que ya
 * haya. Devuelve GEX_SCENE_ERR_ARG si la escena no tiene emisión, y
 * GEX_SCENE_ERR_NOMEM / GEX_SCENE_ERR_GEOMETRY si falla la reconstrucción.
 */
gex_scene_status gex_scene_level_add_menu(gex_scene_level *scene, int selected);

/*
 * Actores dinamicos del menu de MAP7 (S-18).
 *
 * `gex_scene_level_enable_actors` crea la capa a partir de la imagen del
 * nivel ya cargado: el anfitrion `tuxgex2_` con la pose medida, las cuatro
 * lamparas `slim____`, las dos antorchas `tork____` y el OVNI `dork____`.
 * Es opcional: sin llamarla, la escena se comporta exactamente como en S-17.
 * Devuelve GEX_SCENE_ERR_LOAD si el nivel no contiene esas clases (no se
 * inventan actores) y GEX_SCENE_ERR_NOMEM si falta memoria.
 *
 * `gex_scene_level_actor_textures` copia los indices de textura del `.VFX`
 * que necesitan los actores (incluidos los cinco fotogramas de cada llama).
 *
 * `gex_scene_level_add_actors` sustituye el sufijo de actores de la emision
 * actual (los actores se dibujan despues del nivel y del menu, sin z-buffer;
 * el anfitrion se ordena internamente con su ruta de buckets S-35) y
 * reconstruye la geometria. `frame` cuenta actualizaciones desde que
 * aparecio el menu y `ufo` permite dibujar el OVNI; el muestreo medido
 * decide si en ese fotograma estaba visible.
 *
 * `gex_scene_level_actors_tick` es el atajo para el menu detenido: vuelve a
 * emitir solo la capa de actores con la ultima matriz de emision, sin tocar
 * el nivel ni el menu, y reconstruye la geometria. El llamador debe subir la
 * malla a la GPU despues.
 */
gex_scene_status gex_scene_level_enable_actors(gex_scene_level *scene);
size_t gex_scene_level_actor_textures(const gex_scene_level *scene,
                                      uint16_t *dst, size_t capacity);
gex_scene_status gex_scene_level_add_actors(gex_scene_level *scene,
                                            uint32_t frame, int ufo);
gex_scene_status gex_scene_level_actors_tick(gex_scene_level *scene,
                                             uint32_t frame);

/*
 * S-35: variante de emision del anfitrion (ver gex_actor_host_mode). La
 * normal es GEX_ACTOR_HOST_MODE_D (culling + buckets descendentes LIFO);
 * A, B y C son variantes de diagnostico para comparar capturas. Debe
 * llamarse con la capa de actores ya creada; el cambio se aplica en la
 * siguiente emision de actores (tick o paso de trayectoria).
 */
gex_scene_status gex_scene_level_set_actor_host_mode(
    gex_scene_level *scene, gex_actor_host_mode mode);
gex_actor_host_mode gex_scene_level_actor_host_mode(
    const gex_scene_level *scene);

/*
 * Declara qué texturas del `.VFX` del nivel tienen formato ARGB_4444 (S-7).
 *
 * El original elige la mezcla por comando: un comando con `opcode & 2` y modo
 * de textura 0/1 usa mezcla aditiva si su textura NO tiene canal alfa, y
 * mezcla alfa si lo tiene. El port no adivina el formato: la aplicación pasa
 * aquí los índices de 14 bits cuyo `GrTexInfo.format` es ARGB_4444 (formato
 * 12) y la escena los guarda en una copia propia.
 *
 * Es idempotente: sustituye la lista anterior y, si ya hay emisión, vuelve a
 * asignar `blend` a cada triángulo y reconstruye la geometría (los tramos de
 * mezcla). El llamador debe volver a subir la geometría a la GPU después.
 *
 * `indices == NULL` con `count == 0` vacía la lista. Devuelve
 * GEX_SCENE_ERR_ARG con argumentos incoherentes y GEX_SCENE_ERR_NOMEM si no
 * puede copiar la lista.
 */
gex_scene_status gex_scene_level_set_alpha_textures(gex_scene_level *scene,
                                                    const uint16_t *indices,
                                                    size_t count);

/*
 * Fondo 2D de la escena (S-13).
 *
 * Guarda una **copia** de `backdrop` como capa de fondo y la prepende a cada
 * emisión, de modo que se dibuje detrás de la geometría del nivel (el pipeline
 * no tiene depth buffer: manda el orden del array). La copia es propia, así que
 * el llamador puede liberar la suya en cuanto vuelva de esta llamada.
 *
 * Es idempotente y acumulable solo por sustitución: una llamada nueva reemplaza
 * la anterior (retira del frente de la emisión la capa vieja si ya estaba
 * puesta) y `backdrop == NULL` con `count == 0` quita el fondo. La capa ocupa
 * siempre las primeras posiciones de `emit`; `gex_scene_level_add_menu` ordena
 * solo el tramo del nivel para no adelantarla. El orden final de capas es
 * `[backdrop][cielo][nivel]`: el fondo queda detrás del cielo (S-15), de modo
 * que el degradado de diagnóstico nunca oculta los paneles originales.
 *
 * Devuelve GEX_SCENE_ERR_ARG si la escena no está cargada o los argumentos son
 * incoherentes, y GEX_SCENE_ERR_NOMEM si no puede copiar.
 */
gex_scene_status gex_scene_level_set_backdrop(gex_scene_level *scene,
                                              const gex_emit_output *backdrop);

/*
 * Activa o desactiva el cielo original del nivel (S-15).
 *
 * El cielo se carga con el nivel (lista BG de la cabecera) y se aplica **por
 * defecto** en los modos con cámara original. En la vista diagnóstica no se
 * antepone: su matriz es sintética y no es la del juego. Al desactivarlo se
 * retira la capa del frente de `emit` y se reconstruye la geometría; al
 * activarlo se vuelve a proyectar con la última matriz de emisión.
 *
 * `enabled == 0` siempre es válido. `enabled != 0` devuelve
 * GEX_SCENE_ERR_ARG si la escena no está cargada o no tiene banco de cielo.
 * El llamador debe volver a subir la geometría a la GPU si cambia el estado.
 */
gex_scene_status gex_scene_level_set_sky(gex_scene_level *scene, int enabled);

/* Libera todo lo que la escena haya creado. Idempotente. */
void gex_scene_level_free(gex_scene_level *scene);

const char *gex_scene_status_name(gex_scene_status status);

#ifdef __cplusplus
}
#endif

#endif /* GEX_SCENE_LEVEL_H */
