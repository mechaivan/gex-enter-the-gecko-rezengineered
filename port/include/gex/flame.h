/*
 * gex/flame.h - secuencia de fotogramas de la llama de un actor (portable).
 *
 * S-17 midió en la grabación del ejecutable original (ventana 640x480, 30 fps
 * de captura) que la llama de las antorchas del menú de MAP7 **no** es un
 * color de vértice ni una animación de geometría: es un **flipbook de 5
 * texturas** que avanza **un fotograma por fotograma dibujado**. Sobre 60
 * fotogramas consecutivos la secuencia de índices es
 *
 *     0 1 2 3 4 4 1 1 2 3 4 0 0 1 2 3 4 0 0 1 2 3 4 ...
 *
 * es decir, un ciclo estricto `0 -> 1 -> 2 -> 3 -> 4 -> 0` de longitud 5, sin
 * interpolación y sin temporizador independiente.
 *
 * El modelo `tork____` de MAP7.DFX aporta la prueba estructural: son 23
 * vértices y 38 polígonos repartidos en 3 subpartes, y las dos últimas
 * subpartes son **quad billboard aditivos** (`mode = 1`) con las texturas
 * **565** y **570**. Esos dos índices están separados exactamente 5, que es la
 * longitud del ciclo medido: cada quad consume su ventana de 5 texturas
 * consecutivas del `.VFX` (`565..569` y `570..574`), y el `.VFX` contiene
 * justamente esa familia de llamas de 8x16.
 *
 * Este módulo no dibuja nada y no coloca ningún actor: solo codifica la ley
 * medida para que el emisor de actores la use cuando tenga la colocación del
 * actor. La colocación de las antorchas **no** está en el `.DFX` (ver
 * `docs/reports/scene/S17_MAP7_DYNAMIC_ACTORS.md`); se obtiene en ejecución.
 *
 * Portable C11: sin Windows, sin D3D11, sin Win32.
 */

#ifndef GEX_FLAME_H
#define GEX_FLAME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Longitud del ciclo medido: 5 fotogramas. */
#define GEX_FLAME_FRAME_COUNT   5u

/* Primer fotograma de cada uno de los dos quad aditivos de `tork____`. */
#define GEX_FLAME_FIRST_TEXTURE  565u
#define GEX_FLAME_SECOND_TEXTURE 570u

/* Ventana de texturas de un flipbook. */
typedef struct gex_flame_sequence {
    uint16_t first_texture;  /* índice VFX del fotograma 0 */
    uint8_t  frame_count;    /* 5 en las llamas de MAP7; 1 = sin animación */
} gex_flame_sequence;

/*
 * Ventana a la que pertenece `texture`.
 *
 *   565..569 -> { 565, 5 }
 *   570..574 -> { 570, 5 }
 *   resto    -> { texture, 1 }   (no es una llama: un solo fotograma)
 */
gex_flame_sequence gex_flame_sequence_for(uint16_t texture);

/* Fotograma `frame` de la ventana: `first + frame % count`.
 *
 * Devuelve `first_texture` si la ventana no es válida (no se inventa un
 * índice fuera de rango). El llamador pasa el contador de fotogramas
 * dibujados, no milisegundos: el original avanza uno por fotograma. */
uint16_t gex_flame_texture_at(gex_flame_sequence sequence, uint32_t frame);

/* ¿La ventana cabe en los 14 bits útiles y tiene al menos un fotograma? */
int gex_flame_sequence_valid(gex_flame_sequence sequence);

#ifdef __cplusplus
}
#endif

#endif /* GEX_FLAME_H */
