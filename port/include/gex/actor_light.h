/*
 * gex/actor_light.h - iluminacion Q12 por vertice del anfitrion (S-31).
 *
 * Reproduce la rama de sombreado de actores del ejecutable original:
 *
 *   - tabla de 244 normales unitarias Q12 (0x558800) indexada por el byte +6
 *     de cada vertice de 12 B;
 *   - formula entera de 0x46AA14 / 0x46ACD0 (un color base por triangulo y
 *     tres normales -> tres colores finales por vertice);
 *   - reconstruccion del juego de luces del registro del nodo (0x45FAE0):
 *     luces L en 0x646860, matriz de color M en 0x646880, ambiente en
 *     0x646BC0/0x647568/0x64755C, atmosfera 0x6468A0/0x647574/0x647560 y
 *     fade 0x646854.
 *
 * Formula (S-29, confirmada al 100 % en S-30 sobre 506 844 sombreados):
 *
 *   d_k   = max(0, sar12(dot(L_k, n)))
 *   i_c   = min(0x1000, amb_c + sar12(sum_k M[c][k] * d_k))
 *   lit_c = sar12(base_c * i_c)
 *   out_c = clamp(lit_c + sar12((atm_c - lit_c) * fade), 0, 255)
 *
 * Todo es aritmetica entera; sar12 es el desplazamiento aritmetico a la
 * derecha con redondeo hacia -infinito (equivalente al `sar $0xc` de x86).
 * No hay flotantes, ni se transforman las normales: se usan las de la tabla.
 *
 * Formato del registro de luz del .DFX (64 B, MAP7 imagen+0x748):
 *   +0x00  9 x int16  luces L0,L1,L2 (x,y,z) Q12
 *   +0x20  9 x int16  matriz M por filas: M[3*c + k], c=R,G,B, k=luz 0..2
 * La cabecera de luces de la imagen esta en +0x73C:
 *   +0x73C  uint8 bytes de ambiente (r,g,b) -> ((byte>>1)<<4)
 *   +0x740  uint32 numero de registros
 *   +0x744  uint32 offset de la tabla de registros
 * La atmosfera del paso de actores es imagen+0x48 (en MAP7 = (8,6,36)); no
 * es la de nivel imagen+0x40 (20,20,90).
 *
 * Limitaciones documentadas (S-31):
 *   - El estado de luz adjunta del nodo (+0xA0 != 0: direccion en +0xA4..+0xA8,
 *     escala +0xAA y color del registro +8..+0xA) se toma del valor capturado
 *     en S-30 para el anfitrion en el fotograma 428. El port no reimplementa
 *     los escritores dinamicos 0x4614FC/0x461833: la reconstruccion usa la
 *     direccion/escala/color dados y cambia si estos cambian.
 *   - La transformacion 0x46D75F de M cuando el nodo lleva +0x10 & 0x200000 no
 *     se aplica: el nodo del anfitrion medido no la activa (M coincide exacto
 *     con la captura de S-30).
 *   - La base texturada real del original en [UV+0xC] es 0x808080; el port lee
 *     y valida ese campo, pero la ruta visible del anfitrion conserva el tinte
 *     de camisa medido en S-28. El modulo no decide la base: recibe RGB.
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32.
 */

#ifndef GEX_ACTOR_LIGHT_H
#define GEX_ACTOR_LIGHT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GEX_ACTOR_LIGHT_NORMAL_COUNT  244u
#define GEX_ACTOR_LIGHT_TABLE_FNV1A   0x67AED074u

/* Offsets de la imagen del .DFX (MAP7.DFX). */
#define GEX_ACTOR_LIGHT_DFX_AMBIENT   0x73Cu
#define GEX_ACTOR_LIGHT_DFX_COUNT     0x740u
#define GEX_ACTOR_LIGHT_DFX_TABLE     0x744u
#define GEX_ACTOR_LIGHT_DFX_HEADER    0x748u
#define GEX_ACTOR_LIGHT_DFX_RECORD    64u
#define GEX_ACTOR_LIGHT_DFX_ATMOSPHERE 0x48u

/* Estado de luces para el sombreado Q12. */
typedef struct gex_actor_light {
    int16_t L[9];    /* 0x646860: 3 luces x (x,y,z) rotadas al objeto, Q12 */
    int16_t M[9];    /* 0x646880: por filas M[3*c + k]; c=R,G,B; k=luz */
    int16_t amb[3];  /* 0x646BC0/0x647568/0x64755C: ambiente Q12 R,G,B */
    int16_t atm[3];  /* 0x6468A0/0x647574/0x647560: atmosfera 0..255 R,G,B */
    int16_t fade;    /* 0x646854: mezcla con la atmosfera en Q12 */
} gex_actor_light;

/* Luz adjunta del nodo (+0xA0 != 0) usada por la rama 0x45FEBA. */
typedef struct gex_actor_attached_light {
    int     present;      /* 0 = rama node+0xA0 == 0 (L2 y M3 salen del registro) */
    int16_t direction[3]; /* +0xA4/+0xA6/+0xA8: direccion negada en Q12 */
    int16_t scale;        /* +0xAA: escala Q12 (0x1000 = 4096) */
    uint8_t color[3];     /* registro de luz +8/+9/+0xA: R,G,B */
} gex_actor_attached_light;

/* Tabla de normales Q12: devuelve el puntero a 3 int16 o NULL si index >= 244. */
const int16_t *gex_actor_light_normal(uint32_t index);

/* FNV-1a de la tabla (244 entradas x 3 int16 little-endian), 0x67AED074. */
uint32_t gex_actor_light_normal_fnv1a(void);

/* sar 12 aritmetico (redondeo hacia -infinito) sobre 64 bits. */
int32_t gex_actor_light_sar12(int64_t v);

/*
 * Sombrea un vertice: normal Q12 y color base RGB (sin alfa) -> RGB final.
 * Devuelve 1 en exito, 0 si algun argumento es nulo.
 */
int gex_actor_light_shade_vertex(const gex_actor_light *light,
                                 const int16_t normal[3],
                                 const uint8_t base[3],
                                 uint8_t out[3]);

/*
 * Contrato 0x46ACD0: un color base y tres normales Q12 -> tres colores
 * finales independientes (uno por vertice). Cada salida usa solo su normal.
 */
int gex_actor_light_shade(const gex_actor_light *light,
                          const int16_t n0[3], const int16_t n1[3],
                          const int16_t n2[3],
                          const uint8_t base[3],
                          uint8_t out[3][3]);

/*
 * Rotacion de luces R[c][j] a partir de la matriz m de la pose (row-major
 * en la malla): R[c][j] = pose_m[j*3 + c] (traspuesta), como se verifico en
 * S-31. `rot_out` recibe 9 int16 por filas [c*3 + j].
 */
void gex_actor_light_rotation_from_pose(const int16_t pose_m[9],
                                        int16_t rot_out[9]);

/*
 * Estado capturado del anfitrion en el fotograma 428 (S-30):
 * luz adjunta presente, direccion (-3042,549,2913), escala 4096 y color
 * (255,123,43). No es una constante universal: solo describe el estado
 * medido que se pasa a gex_actor_light_load.
 */
void gex_actor_light_host_attached(gex_actor_attached_light *out);

/*
 * Atmosfera del paso de actores desde imagen+0x48 (con signo: devuelve 1) o
 * el respaldo documentado (8,6,36) si la imagen no cubre la cabecera
 * (devuelve 0).
 */
int gex_actor_light_atmosphere(const uint8_t *image, size_t image_size,
                               uint8_t atm[3]);

/*
 * Reconstruye L, M, ambiente, atmosfera y fade desde la imagen del .DFX:
 *   - registro `light_index` de la tabla en imagen+0x744;
 *   - rotacion `rot` (9 int16 por filas [c*3+j]) sobre cada luz;
 *   - si `attached != NULL && attached->present`, la tercera luz se forma con
 *     direction * scale >> 12 y la tercera columna de M con color*16; si no,
 *     L2 y la tercera columna de M quedan tomadas del registro.
 *   - atm = imagen+0x48, fade = 0.
 * Valida todos los offsets contra `image_size` antes de leer. Devuelve 1 en
 * exito y 0 ante argumentos nulos, cabecera/tabla fuera de rango o indice
 * inexistente.
 */
int gex_actor_light_load(const uint8_t *image, size_t image_size,
                         uint32_t light_index, const int16_t rot[9],
                         const gex_actor_attached_light *attached,
                         gex_actor_light *out);

#ifdef __cplusplus
}
#endif

#endif /* GEX_ACTOR_LIGHT_H */
