/* Loads the built plugin with a stand-in for Holyland and the two game functions it hooks, and checks what the hooks
   do. It is not the game: how the mod feels in play is not tested here. */
#include "host.h"

static int swing_calls, swing_presses, swing_length;

static void game_swing(u16 held, u16 pressed) {
    (void)held;
    swing_calls++;
    swing_presses += pressed != 0;
    if (player.item_action_step == 0) {
        if (pressed) {
            player.item_action_step = 1;
            swing_length = 60;
        }
    } else if (--swing_length == 0) {
        player.item_action_step = 0;
    }
}

static void game_status(void) {
    if (player.item_action_step != 0) {
        return;
    }
    if (player.power_gauge_delay <= 0 && player.power_gauge < 5000) {
        player.power_gauge += 100;
    }
    if (player.power_gauge_delay > 0) {
        player.power_gauge_delay--;
    }
}

static int swing_frames(int enabled, int speed) {
    void (*swing)(u16, u16) = (void (*)(u16, u16))hooked("Player_SwingWeapon");
    int frames = 0;

    set("enabled", enabled);
    set("swing_speed", speed);
    swing_presses = 0;
    swing(0, 1);
    while (player.item_action_step != 0 && frames < 1000) {
        swing(0, 0);
        frames++;
    }
    CHECK(swing_presses == 1);
    return frames;
}

static int gauge_frames(int enabled, int speed) {
    void (*status)(void) = (void (*)(void))hooked("Player_UpdateStatus");
    int frames = 0;

    set("enabled", enabled);
    set("recovery_speed", speed);
    player.power_gauge = 0;
    player.power_gauge_delay = 20;
    while (player.power_gauge < 5000 && frames < 1000) {
        status();
        CHECK(player.power_gauge <= 5000 && player.power_gauge_delay >= 0);
        frames++;
    }
    return frames;
}

int main(int argc, char **argv) {
    int original;

    original_of("Player_SwingWeapon", (void *)game_swing);
    original_of("Player_UpdateStatus", (void *)game_status);
    load_mod(argc, argv);

    CHECK(swing_frames(1, 0) == 60);
    CHECK(swing_frames(0, 6) == 60); /* off: the original speed whatever the choice */
    CHECK(swing_frames(1, 2) == 40); /* 1.5x */
    CHECK(swing_frames(1, 4) == 30); /* 2x */
    CHECK(swing_frames(1, 6) == 20); /* 3x */
    CHECK(swing_frames(1, 99) == 60); /* a choice there is none of */

    original = gauge_frames(0, 7);
    CHECK(gauge_frames(1, 0) == original);
    CHECK(gauge_frames(1, 4) <= original / 2 + 1);
    CHECK(gauge_frames(1, 7) <= original / 4 + 2);
    return finish();
}
