#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
#include "cmds.h"
#include "game-event.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "monster.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "option.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-spell.h"
#include "player-timed.h"
#include "player-util.h"
#include "ui-input.h"
#include "ui-menu.h"
#include "ui-term.h"
#include "borg/borg.h"
#include "borg/borg-caution.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-danger.h"
#include "borg/borg-fight-attack.h"
#include "borg/borg-fight-defend.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-flow.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item-use.h"
#include "borg/borg-item.h"
#include "borg/borg-messages.h"
#include "borg/borg-magic.h"
#include "borg/borg-think-dungeon-util.h"
#include "borg/borg-think.h"
#include "borg/borg-trait.h"
#include <stdio.h>
#include <stdlib.h>

static term screen;

/* Native C scenario: how the Borg reads the character's speed while a
 * speed-changing timed effect is active, and whether it lets go when the
 * effect ends.
 *
 * Contract (official 2512255): the Borg's speed trait follows the game's own
 * speed rules for a timed effect: haste and sprint +10, terror +10, slow -10,
 * stone skin -5.  The Borg learns that an effect ended from the game's
 * on-end message, so each of those messages must clear what the effect set;
 * a flag left set after the effect has ended keeps the Borg counting a haste
 * it no longer has.
 *
 * HASTE_CASE is none, fast, sprint, terror, slow or stone (one timed effect
 * each).  The engine's own speed is read from player->state.speed after
 * calc_bonuses, so the expectation is the game's, not the author's: with no
 * load carried the Borg's speed trait must equal it, while the effect lasts
 * and after it ends.  After the end message the temp.fast flag must be clear.
 */
static const char *haste_case;

int setup_tests(void **state)
{
    const char *profile = getenv("HASTE_PROFILE");
    haste_case = getenv("HASTE_CASE");
    if (!profile || !haste_case) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) { printf("SETUPFAIL init\n"); return 1; }
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(2512);
    if (!player_make_simple("Human", "Warrior", "HasteCase")) { printf("SETUPFAIL birth\n"); return 1; }
    term_init(&screen, 255, 60, 256); Term_activate(&screen);
    angband_term[0] = &screen;
    cave = t_build_arena(40, 40); player->cave = cave_new(40, 40);
    player->depth = player->max_depth = cave->depth = player->cave->depth = 10;
    character_dungeon = true;
    for (int y = 1; y < 39; ++y) for (int x = 1; x < 39; ++x)
        sqinfo_on(square(cave, loc(x, y))->info, SQUARE_GLOW);
    player_place(cave, player, loc(11, 11));
    player_exp_gain(player, player_exp[18] * player->expfact / 100);
    player_learn_all_runes(player); calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_HP;
    update_stuff(player);
    player->chp = player->mhp; player->chp_frac = 0;
    if (streq(haste_case, "fast")) player->timed[TMD_FAST] = 50;
    else if (streq(haste_case, "sprint")) player->timed[TMD_SPRINT] = 50;
    else if (streq(haste_case, "terror")) player->timed[TMD_TERROR] = 50;
    else if (streq(haste_case, "slow")) player->timed[TMD_SLOW] = 50;
    else if (streq(haste_case, "stone")) player->timed[TMD_STONESKIN] = 50;
    player->upkeep->update |= PU_BONUS;
    update_stuff(player);
    borg_init();
    if (borg_init_failure) { printf("SETUPFAIL borg\n"); return 1; }
    borg_equipment(); borg_inventory();
    borg.c = player->grid; borg.avoidance = player->chp; borg.ready_morgoth = 0;
    for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY | BORG_VIEW;
    }
    update_view(cave, player);
    return 0;
}

int teardown_tests(void *state)
{
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

static const char *end_message(void)
{
    if (streq(haste_case, "fast")) return "You feel yourself slow down.";
    if (streq(haste_case, "sprint")) return "You suddenly stop sprinting.";
    if (streq(haste_case, "terror")) return "The urge to run dissipates.";
    if (streq(haste_case, "slow")) return "You feel yourself speed up.";
    if (streq(haste_case, "stone")) return "A fleshy shade returns to your skin.";
    return NULL;
}

static int notice_haste(void *state)
{
    char msg[80];
    borg_notice(true);
    int engine = player->state.speed;
    int speed = borg.trait[BI_SPEED];

    /* The effect ends: the game clears it and says so. */
    player->timed[TMD_FAST] = player->timed[TMD_SPRINT] = player->timed[TMD_TERROR] = 0;
    player->timed[TMD_SLOW] = player->timed[TMD_STONESKIN] = 0;
    player->upkeep->update |= PU_BONUS;
    update_stuff(player);
    if (end_message()) {
        strnfmt(msg, sizeof(msg), "%s", end_message());
        borg_parse(msg);
        borg_parse(NULL); /* the parser holds a message until the next one */
    }
    borg_notice(true);
    int engine_after = player->state.speed;
    int speed_after = borg.trait[BI_SPEED];
    int stale = borg.temp.fast ? 1 : 0;

    printf("CASE %s during: engine=%d borg=%d after: engine=%d borg=%d stale_fast=%d\n",
        haste_case, engine, speed, engine_after, speed_after, stale);
    int right = speed == engine && speed_after == engine_after && !stale;
    printf("OUTCOME right=%d\n", right);
    require(right);
    ok;
}

const char *suite_name = "native-c/haste-2512255";
struct test tests[] = {
    {"speed_trait_follows_the_game", notice_haste}, {NULL, NULL}
};
