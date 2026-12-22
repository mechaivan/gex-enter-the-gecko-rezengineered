/*
 * gex/actor_scene.h - capa de actores dinamicos del menu de MAP7 (S-18).
 *
 * El nivel `.DFX` describe los actores, pero el menu del televisor los
 * **coloca en ejecucion**: el anfitrion Gex de esmoquin, las lamparas, las
 * antorchas y el OVNI que cruza el cielo no estan en la tabla de objetos del
 * nivel (o no con la transformacion con la que se dibujan). S-18 midio esas
 * transformaciones con el trazador del original; este modulo las reproduce.
 *
 * Datos medidos (ver docs/reports/scene/S18_MAP7_ACTORS.md):
 *
 *   anfitrion  clase `tuxgex2_` de MAP7.DFX (0xCD068): es el mismo esqueleto
 *              del Gex (334 vertices, 615 poligonos, 40 subpartes) con las
 *              texturas del traje en MAP7.VFX (319, 441, 444, 446, 463, 465).
 *              La pose es el array de 40 transformaciones volcado en
 *              ejecucion en el fotograma del menu (actor_pose_gex.h).
 *   lamparas   clase `slim____` (0xD2748), cuatro colocaciones medidas.
 *   antorchas  clase `tork____` (0xDBF20), dos colocaciones medidas; los dos
 *              quads de llama son el flipbook de 5 texturas de S-17
 *              (565..569 y 570..574), aditivo.
 *   OVNI       clase `dork____` (0xD0834), orbita medida (actor_orbit_dork.h),
 *              una muestra por actualizacion logica (misma convencion que la
 *              trayectoria de camara de S-3).
 *
 * Limitaciones documentadas:
 *   - S-33: el anfitrion reproduce la animacion original por subpartes con los
 *     clips idle reales de GEX.DFX y la planificacion medida en el original
 *     (BP 0..3224; despues se repite el bucle idle del clip 0, sin captura).
 *     La pose de `actor_pose_gex.h` es el fotograma 17 del clip 0 (BP 410 y
 *     443). Ver docs/reports/scene/S33_HOST_ACTOR_MATERIALS_SCALE_ANIM.md.
 *   - El billboard Householder (0x470C7B) de los quads de llama no se aplica:
 *     se usan los vertices del modelo. En el encuadre del menu las antorchas
 *     quedan fuera de pantalla; se documenta como pendiente.
 *   - El port no tiene z-buffer: los actores se anaden despues del nivel y del
 *     menu. S-35: el anfitrion `tuxgex2_` reproduce ademas la ruta del emisor
 *     original (0x425010): descarte de caras traseras por `det2d >= 0` y
 *     orden painter por buckets `(z0+z1+z2)/12 + layer*2` en una tabla de
 *     0xC00 entradas, LIFO dentro del bucket y recorrido de lejos a cerca
 *     (descendente). Las lamparas, antorchas y el OVNI conservan su ruta.
 *     Ver docs/reports/scene/S35_HOST_ACTOR_CULLING_BUCKETS.md.
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32.
 */

#ifndef GEX_ACTOR_SCENE_H
#define GEX_ACTOR_SCENE_H

#include <stddef.h>
#include <stdint.h>

#include "gex/emit.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Maximo de indices de textura distintos que publica la capa. Medido: 35. */
#define GEX_ACTOR_SCENE_MAX_TEXTURES 64u

/*
 * Centinela "sin textura" de los poligonos planos de la capa de actores
 * (S-19). El indice real es de 14 bits; 0x3FFF no existe en el .VFX de MAP7
 * y la aplicacion lo excluye del atlas, asi que el shader no lo modula. Con
 * el 0 anterior, el atlas incluia la textura 0 del .VFX (un muro de piedra)
 * y la multiplicaba sobre toda la piel del anfitrion.
 */
#define GEX_ACTOR_NO_TEXTURE 0x3FFFu

/*
 * Primer fotograma logico (contado desde el inicio de la trayectoria de
 * camara) en el que el trazador del original dibuja el OVNI: 414 de 428.
 * Antes de ese fotograma la capa de actores no emite nada, de modo que el
 * vuelo sigue siendo exactamente el de S-17. La muestra 0 de la orbita
 * medida corresponde a este fotograma.
 */
#define GEX_ACTOR_SCENE_UFO_START_FRAME 414u

typedef struct gex_actor_scene gex_actor_scene;

/*
 * Variante de emision del anfitrion `tuxgex2_` (S-35). Solo la D es el
 * comportamiento normal; A, B y C existen para diagnostico y comparacion
 * visual en las pruebas y en `--actor-host-mode` de `gexloop`:
 *
 *   D  culling (det2d >= 0 descarta) + orden por buckets descendente LIFO
 *      (ruta reconstruida del emisor original 0x425010; POR DEFECTO).
 *   A  sin culling y sin orden (orden del modelo; comportamiento S-33).
 *   B  culling, sin orden (orden del modelo).
 *   C  sin culling, con orden por buckets.
 *
 * El cambio de variante afecta a la siguiente emision; no re-emite por si
 * solo. Las lamparas, antorchas y el OVNI no dependen de esta variante.
 */
typedef enum gex_actor_host_mode {
    GEX_ACTOR_HOST_MODE_D = 0, /* normal: culling + buckets descendentes LIFO */
    GEX_ACTOR_HOST_MODE_A = 1, /* diagnostico: sin culling, sin orden */
    GEX_ACTOR_HOST_MODE_B = 2, /* diagnostico: culling, sin orden */
    GEX_ACTOR_HOST_MODE_C = 3, /* diagnostico: sin culling, con orden */
    GEX_ACTOR_HOST_MODE_COUNT = 4
} gex_actor_host_mode;

/* Estadisticas para las pruebas y el diagnostico. */
typedef struct gex_actor_scene_stats {
    size_t host_triangles;    /* poligonos del anfitrion (615) */
    size_t lamp_triangles;    /* suma de las cuatro lamparas (380) */
    size_t torch_triangles;   /* suma de las dos antorchas (76) */
    size_t ufo_triangles;     /* poligonos del OVNI (186) */
    size_t ufo_samples;       /* muestras de la orbita medida (280) */
    int    ufo_visible;       /* 1 si la ultima emision dibujo el OVNI */
    int16_t ufo_position[3];  /* posicion del OVNI en la ultima emision */
    /* S-35: contadores de la ultima emision del anfitrion. */
    size_t host_emitted;          /* poligonos empujados a la salida */
    size_t host_culled_back;      /* det2d > 0 (cara trasera) */
    size_t host_culled_degenerate;/* det2d == 0 (area proyectada nula) */
    size_t host_culled;           /* suma de los dos anteriores */
    size_t host_depth_clipped;    /* abandonados por recorte de profundidad */
    size_t host_bucket_dropped;   /* bucket fuera de [0, 0xC00) (modo C/D) */
    int32_t host_bucket_min;      /* min/max entre poligonos no clipeados; */
    int32_t host_bucket_max;      /* -1 si no hay ninguno */
    int    host_mode;             /* gex_actor_host_mode de la ultima emision */
} gex_actor_scene_stats;

/*
 * Crea la capa a partir de la imagen del nivel. Lee las clases por nombre y
 * valida los modelos; devuelve NULL si falta alguna clase o el modelo no
 * cumple el contrato de `gex/actor.h`.
 */
gex_actor_scene *gex_actor_scene_create(const uint8_t *image,
                                        size_t image_size);

void gex_actor_scene_destroy(gex_actor_scene *scene);

/*
 * Indices de textura del `.VFX` del nivel que necesitan los actores, sin
 * duplicados. Devuelve cuantos se escribieron (hasta `capacity`).
 */
size_t gex_actor_scene_textures(const gex_actor_scene *scene, uint16_t *dst,
                                size_t capacity);

/*
 * Emite los actores en el espacio de mundo con la matriz de emision dada.
 * `frame` es el contador de actualizaciones logicas **desde el inicio de la
 * trayectoria de camara** (el fotograma del menu es 428): selecciona la pose
 * original del anfitrion (S-33, planificacion BP 0..3224), avanza el flipbook
 * de las antorchas y la orbita del OVNI. Antes de
 * GEX_ACTOR_SCENE_UFO_START_FRAME no se emite el OVNI. `ufo` distinto de cero
 * permite dibujar el OVNI; el muestreo decide si en ese fotograma la captura
 * lo tenia dibujado (hueco de 14,6 s entre los dos tramos medidos). Los
 * triangulos se anaden a `out`.
 */
gex_emit_status gex_actor_scene_emit(gex_actor_scene *scene,
                                     const gex_emit_matrix *mat,
                                     uint32_t frame, int ufo,
                                     gex_emit_output *out);

/* S-35: variante de emision del anfitrion. El setter devuelve 1 si la
 * acepta; 0 con puntero nulo o modo fuera de rango. */
int gex_actor_scene_set_host_mode(gex_actor_scene *scene,
                                  gex_actor_host_mode mode);
gex_actor_host_mode gex_actor_scene_host_mode(const gex_actor_scene *scene);
const char *gex_actor_host_mode_name(gex_actor_host_mode mode);

int gex_actor_scene_get_stats(const gex_actor_scene *scene,
                              gex_actor_scene_stats *out);

#ifdef __cplusplus
}
#endif

#endif /* GEX_ACTOR_SCENE_H */
