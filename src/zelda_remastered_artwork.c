#include "mod_runtime.h"
#include <stdlib.h>
#include <string.h>

/* The artwork covers the life meter of its own game patch, which counts in
 * eighths of a heart with new tiles. The original cartridge has a full, a half
 * and an empty heart: the empty one is the same tile, so give the full and the
 * half heart the art of the patch's 8/8 and 4/8 tiles. A tile keeps its look on
 * every screen: play, room changes, caves, inventory, pause and file select. */
static const uint8_t *heart_art(const uint8_t pattern[16])
{
    enum { FULL, HALF, HEARTS };
    static const uint8_t original[HEARTS][16] = {
        { 0x6c, 0xfe, 0xfe, 0xfe, 0xfe, 0x7c, 0x38, 0x10 },
        { 0x6c, 0xfe, 0xfe, 0xfe, 0xfe, 0x7c, 0x38, 0x10, 0x0c, 0x0e, 0x1e, 0x0e, 0x1e, 0x0c, 0x18, 0x00 },
    };
    static const uint8_t patched[HEARTS][16] = {
        { 0x6c, 0xfe, 0xfe, 0xfe, 0xfe, 0x7c, 0x38, 0x10, 0x6c, 0x92, 0x82, 0x82, 0x82, 0x44, 0x28, 0x10 },
        { 0x6c, 0xee, 0xee, 0xee, 0xee, 0x6c, 0x38, 0x10, 0x6c, 0x9e, 0x9e, 0x9e, 0x9e, 0x5c, 0x28, 0x10 },
    };
    for (int i = 0; i < HEARTS; ++i)
        if (!memcmp(pattern, original[i], 16))
            return patched[i];
    return NULL;
}

NES_MOD_CONSTRUCTOR(register_remastered_artwork)
{
    static const NESModHdArtworkProvider provider = {
        .id = "legend-of-zelda.remastered.artwork",
        .game_id = "legend-of-zelda-us",
        .rom_crc32 = "3fe272fb",
        .rules_sha1 = "e1547cb505407c9ede3000c84d99d06a58136945",
        .art_pattern = heart_art,
    };
    if (!nes_mod_register_hd_artwork_provider(&provider))
        abort();
}
