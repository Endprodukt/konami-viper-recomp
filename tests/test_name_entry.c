/* The rankings' name entry (enhanced.c): the keyboard types the letters; a steering wheel picks
 * them by its position, as on the cabinet, and a key's letter stays until the wheel moves on. */
#include "../runtime/enhanced.c"
#include "fixtures/wheel_stubs.h"
#include <assert.h>
int frontend_stick_response(void) { return 2; }
void frontend_set_stick_response(int v) { (void)v; }
int frontend_crosshair_color(void) { return 0; }
int frontend_crosshair_size(void) { return 1; }
void frontend_set_crosshair(int c, int s) { (void)c; (void)s; }
int frontend_rumble_multiplier(void) { return 100; }
void frontend_set_rumble_multiplier(int v) { (void)v; }
uint8_t *g_ram;
void voodoo_set_scale(int n) { (void)n; }
void voodoo_set_filtering(int n) { (void)n; }
void voodoo_set_wide(int n) { (void)n; }
void voodoo_set_shot_flash(int n) { (void)n; }
void voodoo_add_black_fill(unsigned rgb) { (void)rgb; }
void rt_log(const char *s, ...) { (void)s; }
uint8_t *hw_nvram(void) { static uint8_t nv[8192]; return nv; }
uint64_t rt_now(void) { return 0; }
int net_game_halted(void) { return 0; }
void rt_mmio_w16(uint32_t ea, uint32_t v) { (void)ea; (void)v; }

static PPCContext c;
/* a frame of the name entry: the game has taken `game` from the steering; returns the letter shown */
static int frame(int game) {
    g_frame++;
    c.r[GAME_ENH_NAME_INDEX_REG] = (uint32_t)game;
    c.r[GAME_ENH_NAME_CONFIRM_REG] = 0;
    name_index_hook(&c);
    name_confirm_hook(&c);
    return (int)c.r[GAME_ENH_NAME_INDEX_REG];
}
static int confirmed(void) { return (int)c.r[GAME_ENH_NAME_CONFIRM_REG]; }

int main(void) {
    static uint8_t ram[0x1000];
    g_ram = ram;
    g_enhanced = 1;
    g_frame = 100;
    if (GAME_ENH_NAME_FIELD_REG >= 0) c.r[GAME_ENH_NAME_FIELD_REG] = 0x100;
    int n = name_count();
    assert(n > 10);

    /* no wheel: the entry starts on the game's letter and stays there, whatever the steering reads */
    enh_name_wheel(0);
    assert(frame(5) == 5 && enh_name_entry_active());
    assert(frame(9) == 5 && !confirmed());
    enh_name_step(1);
    assert(frame(9) == 6 && !confirmed());
    assert(enh_name_type('c'));
    assert(frame(9) == 2 && confirmed());        /* a typed letter is taken at once */
    assert(frame(9) == 2 && !confirmed());

    /* the attract hook during the entry (Code One Dispatch's corner credits): no menu over it */
    g_font = (uint8_t *)1;
    g_attract_frame = g_frame;
    frame(9);
    assert(!g_attract_frame && !enh_menu_active());

    /* a wheel: the game's own letter passes, every frame */
    enh_name_wheel(1);
    assert(frame(9) == 9 && !confirmed());
    assert(frame(12) == 12);
    assert(frame(n - 1) == n - 1);                /* END */
    /* a key steps from the letter shown and holds it while the wheel rests there */
    enh_name_step(-1);
    assert(frame(n - 1) == n - 2 && !confirmed());
    assert(frame(n - 1) == n - 2);
    assert(frame(20) == 20);                      /* the wheel moved on: it has the choice again */
    /* a typed letter is confirmed once, then the wheel's letter is back when it moves */
    assert(enh_name_type('Z'));
    assert(frame(20) == 25 && confirmed());
    assert(frame(20) == 25 && !confirmed());
    assert(frame(21) == 21 && !confirmed());
    /* an index the game's wheel does not have is not the wheel's: the last letter stays */
    assert(frame(n + 3) == 21);

    /* a new entry later starts from the game's letter again, the queue emptied */
    enh_name_step(1);
    g_frame += NAME_GRACE_FRAMES + 5;
    assert(!enh_name_entry_active());
    assert(frame(3) == 3);
    puts("name entry: keyboard, steering wheel, a key over the wheel, no menu over it: passed");
    return 0;
}
