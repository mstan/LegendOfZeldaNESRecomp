#include "mod_runtime.h"
#include "cyc_mod.h"
#include "cyc_render.h"
#include <stdlib.h>
#include <string.h>

/* The artwork covers the life meter of its own game patch, which counts in
 * eighths of a heart with new tiles. The original cartridge has a full, a half
 * and an empty heart: the empty one is the same tile, so give the full and the
 * half heart the art of the patch's 8/8 and 4/8 tiles. A tile keeps its look on
 * every screen: play, room changes, caves, inventory, pause and file select,
 * and as a heart an enemy drops or the fairy calls up. */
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

/* The Triforce in the inventory: the pack has art for one slanted side of its
 * lower edge and none for the other, which is the same tile mirrored. Without it
 * the seventh piece shows a black notch. */
static const uint8_t *triforce_side(const uint8_t pattern[16])
{
    static const uint8_t without[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xfe, 0xfc, 0xf8, 0xf0, 0xe0, 0xc0, 0x80, 0x00 };
    static const uint8_t mirrored[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0x7f, 0x3f, 0x1f, 0x0f, 0x07, 0x03, 0x01, 0x00 };
    return memcmp(pattern, without, 16) ? NULL : mirrored;
}

/* The pack shows a dungeon's map and name while $10 holds its level. After Save
 * the game goes to the file select and clears $10 only when that is left; seen
 * from there no level is being played. */
static int no_level_in_menus(uint16_t address, uint8_t *value)
{
    enum { DEMO = 0, FILE_SELECT = 1, SAVE = 0x0d };
    if (address != 0x10)
        return 0;
    uint8_t mode = cyc_mod_peek(0x12);
    *value = 0;
    return mode == DEMO || mode == FILE_SELECT || mode == SAVE;
}

/* Link's art asks whether the first heart of the meter is empty, to show him
 * dead: without a shield, spinning. The patch fills the upper row first, the
 * original the lower one, so there the first heart is eight lines further down
 * and the pack's place holds the ninth: empty after every restart that gives a
 * Link with nine or more hearts three of them back. */
static void meter_position(int *x, int *y)
{
    if (*x == 176 && *y == 40)
        *y = 48;
}

/* When the overworld starts to scroll north, the game's picture first jumps up
 * five lines for four frames. The pack knows ($13, $ED) and holds its map still
 * until the jump is over, but a cave's black doorway is one of the game's own
 * tiles and jumped alone. These are the pack's conditions for that hold. When the
 * scroll ends (phases after 3) the tiles follow the layers: see room_change(). */
static int map_held(unsigned *first_row)
{
    enum { LEVEL = 0x10, MODE = 0x12, PHASE = 0x13, DIRECTION = 0xe7, STEP = 0xed };
    if (cyc_mod_peek(LEVEL) || cyc_mod_peek(MODE) != 7 || cyc_mod_peek(DIRECTION) != 8)
        return 0;
    *first_row = 64; /* below the status bar */
    if (cyc_mod_peek(PHASE) > 3)
        return 0;
    return cyc_mod_peek(PHASE) != 3 || cyc_mod_peek(STEP) == 0x15 || cyc_mod_peek(STEP) > 0xfd;
}

/* The overworld scrolls from room to room. The pack draws a cave's doorway by its
 * rim, 8 and 16 lines above, and in a way of its own in the first room ($EB):
 * right for a room that stands still. During the scroll $EB is already the new
 * room, and the rim may be behind the status bar. The game keeps the new room at
 * $6530 (columns of 22 tiles) with its palettes at $0530, before it brings them
 * row by row to the name table the picture moves into. */
enum { SUBMODE = 0x11, ROOM = 0xeb, NEXT_ROOM = 0xec, NORTH = 8, SOUTH = 4, EAST = 1, WEST = 2 };

/* The row of the new room at a place, or -1 in the old one. */
static int new_room_row(unsigned x, unsigned y)
{
    unsigned direction = cyc_mod_peek(0xe7), top = direction == SOUTH ? 240 : 64;
    if (cyc_mod_peek(SUBMODE) != 1 || cyc_mod_peek(0x13) < 3)
        return -1; /* still loading */
    if (direction == EAST || direction == WEST ? x < 256 : x >= 256)
        return -1;
    return y >= top && y < top + 22 * 8 ? (int)(y - top) / 8 : -1;
}
static uint8_t room_at(unsigned x, unsigned y)
{
    uint8_t room = cyc_mod_peek(ROOM), next = cyc_mod_peek(NEXT_ROOM);
    unsigned first_row;
    if (room != next || (new_room_row(x, y) >= 0 && !(cyc_mod_peek(0x13) == 3 && map_held(&first_row))))
        return room;
    switch (cyc_mod_peek(0xe7)) { /* the room it came from */
    case NORTH: return room + 16;
    case SOUTH: return room - 16;
    case EAST: return room - 1;
    case WEST: return room + 1;
    }
    return room;
}
static int coming_tile(unsigned x, unsigned y, uint8_t *tile, uint8_t *palette)
{
    int row = new_room_row(x, y), column = (int)(x & 255) / 8;
    if (row < 0)
        return 0;
    *tile = cyc_mod_peek((uint16_t)(0x6530 + column * 22 + row));
    *palette = cyc_mod_peek((uint16_t)(0x0530 + row / 4 * 8 + column / 4)) >> ((row & 2) * 2 + (column & 2)) & 3;
    return 1;
}
/* The pack places its map by the scroll register, as if that row showed right
 * under the status bar, and still at rest before and after. The game sets the
 * register three lines earlier, and ends each scroll five lines off for a few
 * frames, so its own tiles (stairs, doorways) stood beside their place. */
static void place_layers(NESModHdRoomChange *change)
{
    enum { ROOM_TOP = 64, SOUTH_ROOM_TOP = 240 };
    unsigned mode = cyc_mod_peek(0x12), phase = cyc_mod_peek(0x13), direction = cyc_mod_peek(0xe7), first_row;
    if (map_held(&first_row))
        return;
    change->layers = NES_MOD_HD_LAYERS_ROW;
    change->layers_row = ROOM_TOP;
    if (mode != 7)
        change->layers_row = cyc_render_line_scroll_y(ROOM_TOP) < SOUTH_ROOM_TOP ? ROOM_TOP : SOUTH_ROOM_TOP;
    else if (direction == NORTH || direction == SOUTH) {
        if (phase == 3)
            change->layers = NES_MOD_HD_LAYERS_SCROLL;
        else if (phase > 3 && direction == SOUTH)
            change->layers_row = SOUTH_ROOM_TOP;
    }
}

/* The inventory pushes the room down and off the screen. The pack tells a shut or
 * locked door from others by the floor beside it and by the room's corner, which
 * leave their places; without them the door loses its raised art. */
static int inventory_drop(NESModHdRoomChange *change)
{
    enum { PLAY = 5, CELLAR = 9, CAVE = 0x0b, SHORTCUT = 0x0c, ROOM_TOP = 64 };
    unsigned mode = cyc_mod_peek(0x12);
    if (mode != PLAY && mode != CELLAR && mode != CAVE && mode != SHORTCUT)
        return 0;
    unsigned down = (unsigned)(239 + 480 - cyc_render_line_scroll_y(239)) % 480;
    if (!down || down > 240 - ROOM_TOP)
        return 0;
    change->moved_down = down;
    change->rest_row = ROOM_TOP;
    change->first_row = ROOM_TOP + down < 240 ? ROOM_TOP + down : 239;
    return 1;
}
static int room_change(NESModHdRoomChange *change)
{
    unsigned mode = cyc_mod_peek(0x12);
    if (inventory_drop(change))
        return 1;
    /* After the scroll, mode 4 shows its last picture until the new room rests. */
    if (cyc_mod_peek(0x10) || (mode != 7 && (mode != 4 || cyc_render_line_scroll_y(64) == 64)))
        return 0;
    change->first_row = 64;
    change->room_address = ROOM;
    change->room = room_at;
    change->coming_tile = coming_tile;
    place_layers(change);
    return 1;
}

NES_MOD_CONSTRUCTOR(register_remastered_artwork)
{
    static const NESModHdArtworkProvider provider = {
        .id = "legend-of-zelda.remastered.artwork",
        .game_id = "legend-of-zelda-us",
        .rom_crc32 = "3fe272fb",
        .rules_sha1 = "e1547cb505407c9ede3000c84d99d06a58136945",
        .art_pattern = heart_art,
        .tile_position = meter_position,
        .held_background = map_held,
        .room_change = room_change,
        .mirrored_art = triforce_side,
        .condition_memory = no_level_in_menus,
    };
    if (!nes_mod_register_hd_artwork_provider(&provider))
        abort();
}
