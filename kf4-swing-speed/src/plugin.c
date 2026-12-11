/* Swing Speed: faster melee swings and a faster refilling attack gauge.

   - Player_SwingWeapon runs one frame of a melee swing (motion step, hit check, sounds, weapon magic). While a swing
     is under way it is run again in the same game frame, as many extra times as the speed asks (fractions carried
     over), with no new button presses. Each run checks its own frame, so no hit window is skipped; an enemy hit can't
     be hit again for 15 game frames (Entity.hit_cooldown_frames), as in the original.
   - Player_UpdateStatus refills the attack gauge (PlayerState.power_gauge) after power_gauge_delay frames: what it
     adds is scaled and the delay counted down faster.

   Linked to nothing of the game's: its state is found by name (api->symbol) and its functions hooked by name. */
#include <stddef.h>

#include "holyland_mod.h"
#include "common.h"
#include "player/player.h"

#define GAUGE_FULL 5000

static const HlApi *api;
static HlMod *self;
static PlayerState *player;

static void (*swing_weapon)(u16 held, u16 pressed);
static void (*update_status)(void);

static int swing_carry;    /* hundredths of a swing frame carried to the next game frame */
static int recovery_carry; /* the same for the gauge's wait */

/* the choices of mod.json's speed settings, in percent, by index */
static const int speeds[] = {100, 125, 150, 175, 200, 250, 300, 400};

/* a speed setting in percent; 100 while the mod's Enabled toggle is off */
static int percent(const char *key) {
    int index = api->setting(self, key);

    if (!api->setting(self, "enabled") || index < 0 || index >= (int)(sizeof(speeds) / sizeof(speeds[0]))) {
        return 100;
    }
    return speeds[index];
}

static void fast_swing_weapon(u16 held, u16 pressed) {
    int mid_swing = player->item_action_step != 0;
    int extra;

    swing_weapon(held, pressed);
    if (!mid_swing) {
        swing_carry = 0; /* (the frame a swing starts runs as it was) */
        return;
    }
    swing_carry += percent("swing_speed") - 100;
    extra = swing_carry / 100;
    swing_carry %= 100;
    while (extra-- > 0 && player->item_action_step != 0) {
        swing_weapon(held, 0);
    }
}

static void fast_update_status(void) {
    s32 gauge = player->power_gauge;
    s32 delay = player->power_gauge_delay;
    int speed;

    update_status();
    if (player->item_action_step != 0) {
        return;
    }
    speed = percent("recovery_speed");
    if (player->power_gauge > gauge && player->power_gauge < GAUGE_FULL) {
        player->power_gauge += (player->power_gauge - gauge) * (speed - 100) / 100;
        if (player->power_gauge > GAUGE_FULL) {
            player->power_gauge = GAUGE_FULL;
        }
    }
    if (player->power_gauge_delay > 0 && player->power_gauge_delay < delay) {
        recovery_carry += speed - 100;
        player->power_gauge_delay -= recovery_carry / 100;
        recovery_carry %= 100;
        if (player->power_gauge_delay < 0) {
            player->power_gauge_delay = 0;
        }
    } else if (player->power_gauge_delay <= 0) {
        recovery_carry = 0;
    }
}

/* the game interface this was built for (the build passes Holyland's modding/game_interface.txt) */
HL_EXPORT const char hl_mod_game_interface[] = GAME_INTERFACE;

HL_EXPORT int hl_mod_init(const HlApi *given, HlMod *mod) {
    if (given->major != HL_API_MAJOR || given->size < sizeof(HlApi)) {
        return 0;
    }
    api = given;
    self = mod;
    player = (PlayerState *)api->symbol("player_state");
    if (player == NULL) {
        api->log(mod, "player_state not found: the mod steps aside");
        return 0;
    }
    if (!api->hook(mod, "Player_SwingWeapon", (void *)fast_swing_weapon, (void **)&swing_weapon)) {
        api->log(mod, "could not hook Player_SwingWeapon: swings are at their own speed");
    }
    if (!api->hook(mod, "Player_UpdateStatus", (void *)fast_update_status, (void **)&update_status)) {
        api->log(mod, "could not hook Player_UpdateStatus: the gauge refills at its own speed");
    }
    api->log(mod, "swing %d%%, gauge recovery %d%%", percent("swing_speed"), percent("recovery_speed"));
    return HL_API_MAJOR;
}
