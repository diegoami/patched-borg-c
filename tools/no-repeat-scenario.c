/* Native C scenario: borg device commands must not auto-repeat (official 9e4fdff).
 *
 * Angband repeats a failed staff, rod, wand or activation command up to 99
 * times unless a repeat count was given.  The Borg decides one action per
 * game turn, so a repeated attempt hands the game's turns to the command
 * without the Borg looking at the situation again.  Official 9e4fdff
 * therefore sends "0", "1", Enter (a repeat count of one) before the use
 * keys.  This fixture queues the production borg_use_staff() or
 * borg_zap_rod() keys, lets the game's own text UI and main loop consume
 * them, and counts how many times the device was attempted.  A Human
 * Warrior at character level 1 fails often with a high-level device, so
 * the seed decides how long an unlimited repeat would run.
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
#include "game-event.h"
#include "game-world.h"
#include "init.h"
#include "object.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-util.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "ui-game.h"
#include "ui-input.h"
#include "ui-menu.h"
#include "ui-prefs.h"
#include "ui-term.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-item-use.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
static int failures;
static int sval;

static void message(game_event_type type, game_event_data *data, void *user)
{
    const char *text = data->message.msg;
    if (!text) return;
    printf("ENGINE: %s\n", text);
    if (strstr(text, "You failed to ")) ++failures;
    Term_erase(0, 0, 198);
    Term_putstr(0, 0, -1, COLOUR_WHITE, text);
}

static struct object *device(int tval, const char *name)
{
    struct object *obj = object_new();
    struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, name));

    if (!kind) quit("Missing device kind");
    sval = kind->sval;
    object_prep(obj, kind, 1, MAXIMISE);
    obj->known = object_new();
    object_set_base_known(player, obj);
    object_flavor_aware(player, obj);
    inven_carry(player, obj, false, false);
    object_touch(player, obj);
    player_know_object(player, obj);
    return obj;
}

int setup_tests(void **state)
{
    const char *profile = getenv("NOREPEAT_PROFILE");
    const char *kind = getenv("NOREPEAT_KIND");
    const char *seed = getenv("NOREPEAT_SEED");

    if (!profile || !kind || !seed) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER);
    ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE);
    ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_SCORES);
    ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE);
    ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    string_free(ANGBAND_DIR_PANIC);
    ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    if (!init_angband()) return 1;
    create_needed_dirs();
    Rand_quick = false;
    Rand_state_init(atoi(seed));
    if (!player_make_simple("Human", "Warrior", "NoRepeat")) return 1;
    term_init(&screen, 198, 66, 256);
    Term_activate(&screen);
    angband_term[0] = &screen;
    textui_prefs_init();
    textui_input_init();
    cmd_init();
    cave = t_build_arena(24, 24);
    player->cave = cave_new(24, 24);
    player_place(cave, player, loc(12, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    character_dungeon = true;
    if (streq(kind, "staff"))
        device(TV_STAFF, "Detect Evil");
    else
        device(TV_ROD, "Detection");
    player_learn_all_runes(player);
    calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_INVEN;
    update_stuff(player);
    borg_rand_local = atoi(seed);
    borg_init();
    if (borg_init_failure) return 1;
    borg_equipment();
    borg_inventory();
    borg_notice(true);
    borg.c = player->grid;
    borg.avoidance = 100;
    borg.status.active = true;
    borg_update_entrypoint(true);
    event_add_handler(EVENT_MESSAGE, message, NULL);
    return 0;
}

int teardown_tests(void *state)
{
    event_remove_handler(EVENT_MESSAGE, message, NULL);
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband();
    term_nuke(&screen);
    angband_term[0] = NULL;
    return 0;
}

static int use_device(void *state)
{
    const char *kind = getenv("NOREPEAT_KIND");
    keycode_t keys[8] = {0};
    int count = 0, rounds = 0;
    bool staff = streq(kind, "staff");
    int turns_before = player->total_energy / 100;

    borg_flush();
    require(staff ? borg_use_staff(sval) : borg_zap_rod(sval));
    while (count < 8 && borg_inkey(false))
        keys[count++] = borg_inkey(true);
    printf("QUEUE kind=%s keys=%d prefix=%d\n", kind, count,
           count >= 3 && keys[0] == '0' && keys[1] == '1' && keys[2] == KC_ENTER);
    for (int i = 0; i < count; ++i) borg_keypress(keys[i]);
    textui_process_command();
    run_game_loop();
    /* A repeated command keeps running until it is cancelled or done. */
    while (cmd_get_nrepeats() > 0 && rounds++ < 120)
        run_game_loop();
    printf("ATTEMPTS failures=%d repeats_left=%d game_turns=%d\n", failures,
           cmd_get_nrepeats(), player->total_energy / 100 - turns_before);
    ok;
}

const char *suite_name = "native-c/no-repeat";
struct test tests[] = {
    {"device_command_is_not_repeated", use_device}, {NULL, NULL}
};
