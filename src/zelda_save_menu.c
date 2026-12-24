/* The save menu for one player: the original opens it while the item screen is
 * open and Up+A is held on controller 2 (UpdateMenuActive, bank 5). The patch
 * that comes with the Remastered pack reads controller 1 there instead, so with
 * the item screen open both hold it. This action presses the buttons that lead
 * there; every step is the game's own code. */
#include "zelda_save_menu.h"
#include "cyc_input.h"
#include "cyc_mod.h"
#include "logical_input.h"

enum {
    GAME_MODE = 0x12, PAUSED = 0xe0, MENU_STATE = 0xe1,
    BUTTONS_DOWN_1 = 0xfa, BUTTONS_DOWN_2 = 0xfb,
    SELECT = 0x20, START = 0x10, UP_A = 0x88,
    /* A and all four directions: the game tests only A and Up, and no pad can
     * send this. While controller 2 reads so, the request is under way, so it
     * lives in the machine and follows save states, rewind and replays. */
    REQUEST = 0x8f,
};

/* The modes that run UpdateMode5Play and with it the item screen: play,
 * cellar, unused A, cave and shortcut cave. */
static int item_screen_mode(uint8_t mode)
{
    return mode == 5 || (mode >= 9 && mode <= 12);
}

void zelda_save_menu_input(uint8_t buttons[2])
{
    int asked = (nes_input_game_buttons(1) & CYC_GAME_L) || cyc_mod_peek(BUTTONS_DOWN_2) == REQUEST;
    if (!asked || !item_screen_mode(cyc_mod_peek(GAME_MODE)))
        return;
    buttons[1] = REQUEST;
    /* The player's own Start and Select would close the screen or pause. */
    buttons[0] &= (uint8_t)~(START | SELECT);
    if (cyc_mod_peek(MENU_STATE)) { /* opening: the game takes Up+A once it is open */
        buttons[0] = UP_A;
        return;
    }
    uint8_t paused = cyc_mod_peek(PAUSED);
    if (paused > 1)
        return;                     /* the game's own pause ends by itself */
    /* The game acts on a new press: release first when it is already down. */
    uint8_t press = paused ? SELECT : START;
    if (!(cyc_mod_peek(BUTTONS_DOWN_1) & press))
        buttons[0] |= press;
}
