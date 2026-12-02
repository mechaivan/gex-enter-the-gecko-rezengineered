/*
 * flame.c - ventanas de flipbook de las llamas de actor (S-17, portable).
 *
 * Véase gex/flame.h. Los valores están medidos sobre MAP7.DFX/MAP7.VFX y sobre
 * la grabación del ejecutable original; no se extrapolan a otros niveles.
 */

#include "gex/flame.h"

/* Los índices de textura son de 14 bits (ver gex/actor.h). */
#define FLAME_TEXTURE_LIMIT 0x4000u

static int flame_in_window(uint16_t texture, uint16_t first)
{
    return texture >= first &&
           (uint32_t)texture < (uint32_t)first + GEX_FLAME_FRAME_COUNT;
}

gex_flame_sequence gex_flame_sequence_for(uint16_t texture)
{
    gex_flame_sequence sequence;

    if (flame_in_window(texture, GEX_FLAME_FIRST_TEXTURE)) {
        sequence.first_texture = GEX_FLAME_FIRST_TEXTURE;
        sequence.frame_count = GEX_FLAME_FRAME_COUNT;
        return sequence;
    }
    if (flame_in_window(texture, GEX_FLAME_SECOND_TEXTURE)) {
        sequence.first_texture = GEX_FLAME_SECOND_TEXTURE;
        sequence.frame_count = GEX_FLAME_FRAME_COUNT;
        return sequence;
    }
    sequence.first_texture = texture;
    sequence.frame_count = 1u;
    return sequence;
}

int gex_flame_sequence_valid(gex_flame_sequence sequence)
{
    if (sequence.frame_count == 0u) {
        return 0;
    }
    if (sequence.first_texture >= FLAME_TEXTURE_LIMIT) {
        return 0;
    }
    if ((uint32_t)sequence.first_texture + sequence.frame_count >
        FLAME_TEXTURE_LIMIT) {
        return 0;
    }
    return 1;
}

uint16_t gex_flame_texture_at(gex_flame_sequence sequence, uint32_t frame)
{
    if (!gex_flame_sequence_valid(sequence)) {
        return sequence.first_texture;
    }
    return (uint16_t)(sequence.first_texture + (frame % sequence.frame_count));
}
