/* Native fixture for official 6f414b6 (waste of Phase Door scrolls).
 * Built from the staledive-655 source fixture.  Not part of the game.
 *
 * A Warrior stands in a closed, fully known, empty room and has nothing to do.
 * The production borg_think_dungeon() is asked again and again.
 *
 *   poor    level 10, little gold: the first routine must not read Phase Door
 *   rich    level 10, over 10000 gold: it may (control)
 *   low     level 3, stuck more than three times: decides to leave the level
 *   grown   level 10, stuck as often: does not (control)
 *
 * "first_routine" says whether the first scroll came from the routine that
 * 6f414b6 changes.  Later in the same turn borg_twitchy() reads a scroll of its
 * own without looking at the gold, so "scrolls_read" is the same either way.
 *
 * Interventions: the level and pack are placed directly, and the fixture
 * carries out the steps.
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "monster.h"
#include "object.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-util.h"
#include "player.h"
#include "player-birth.h"
#include "obj-tval.h"
#include "player-calcs.h"
#include "player-timed.h"
#include "player-util.h"
#include "ui-term.h"
#include "ui-prefs.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-util.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-caution.h"
#include "borg/borg-danger.h"
#include "borg/borg-flow.h"
#include "borg/borg-flow-dark.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-flow-misc.h"
#include "borg/borg-flow-stairs.h"
#include "borg/borg-think-dungeon.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-power.h"
#include "borg/borg-prepared.h"
#include "borg/borg-think-dungeon-util.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
#define H 24
#define W 40
static const char *mode;

static struct object *known_item(int tval, const char *name, int number)
{
    struct object *obj = object_new();
    struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, name));
    if (!kind) quit("fixture item kind missing");
    object_prep(obj, kind, 50, MAXIMISE);
    obj->number = number;
    obj->known = object_new();
    object_set_base_known(player, obj);
    object_flavor_aware(player, obj);
    inven_carry(player, obj, false, false);
    object_touch(player, obj);
    player_know_object(player, obj);
    return obj;
}

/* The keys the borg has queued, as text. */
static const char *drain(void)
{
    static char buf[64];
    int n = 0;
    keycode_t k;
    while ((k = borg_inkey(true)) != 0)
        if (n < 60) buf[n++] = (k > 31 && k < 127) ? (char)k : '~';
    buf[n] = 0;
    return buf;
}

static void build_level(void)
{
}

int setup_tests(void **state)
{
    const char *profile = getenv("FIX_PROFILE");
    mode = getenv("FIX_MODE");
    if (!profile || !mode) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) return 1;
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(6414);
    if (!player_make_simple("Human", "Warrior", "PhaseTwitch")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    textui_prefs_init();
    cave = t_build_arena(H, W);
    build_level();
    player->cave = cave_new(H, W);
    player_place(cave, player, loc(18, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 1;
    player_exp_gain(player, player_exp[(streq(mode, "low") ? 3 : 10) - 2] * player->expfact / 100 + 1);
    character_dungeon = true;
    /* No starting kit: it holds armour to put on and a Word of Recall. */
    while (player->gear) {
        bool none_left;
        gear_object_for_use(player, player->gear, player->gear->number, false, &none_left);
    }
    struct object *spear = known_item(TV_POLEARM, "Spear", 1);
    inven_wield(spear, wield_slot(spear));
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    known_item(TV_FOOD, "Ration of Food", 8);
    known_item(TV_POTION, "Cure Light Wounds", 8);
    known_item(TV_SCROLL, "Phase Door", 8);
    player->au = streq(mode, "rich") ? 20000 : 100;
    player_learn_all_runes(player); update_player_object_knowledge(player);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = player->mhp;
    player_set_timed(player, TMD_FOOD, PY_FOOD_FULL - 1, false, false);
    borg_init();
    if (borg_init_failure) return 1;
    borg.c = player->grid;
    borg.status.active = true;
    borg.ready_morgoth = 0;
    borg.time.level = borg.time.town = borg.time.now;
    borg_equipment(); borg_inventory(); borg_notice(true);
    borg_alloc_detection();
    borg.avoidance = player->chp;
    borg_update();
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY;
    }
    track_less.num = track_more.num = 0;
    borg_notice(true);
    borg_update_entrypoint(true);
    borg_flush();
    return 0;
}

static int scenario_twitch(void *state)
{
    int phases = 0, calls = 0, left = 0, first = -1;
    bool stuck = streq(mode, "low") || streq(mode, "grown");
    char keys[400] = "";

    borg.goal.leaving = borg.goal.fleeing = false;
    borg_notice(true); borg.power = borg_power();
    borg.times_twitch = stuck ? 4 : 0;
    borg.time.level = borg.time.town = borg.time.now;
    for (calls = 0; calls < 40; calls++) {
        int stuck_before = borg.times_twitch, read_before = phases;
        borg_flush();
        /* What borg_think() does before each decision. */
        player->upkeep->update |= PU_UPDATE_VIEW; update_stuff(player);
        borg_find_all_items();
        borg_notice(true);
        borg.power = borg_power();
        borg.avoidance = player->chp;
        borg_think_dungeon();
        const char *k = drain();
        my_strcat(keys, k, sizeof(keys)); my_strcat(keys, "|", sizeof(keys));
        for (const char *r = strchr(k, 'r'); r; r = strchr(r + 1, 'r')) {
            int slot = r[1] - 'a';
            if (slot >= 0 && slot < z_info->pack_size && borg_items[slot].iqty
                && borg_items[slot].tval == TV_SCROLL
                && borg_items[slot].sval == lookup_sval(TV_SCROLL, "Phase Door"))
                phases++;
        }
        /* Each routine counts once; the first one leaves the count one higher. */
        if (first < 0 && phases > read_before) first = borg.times_twitch - stuck_before == 1;
        if (borg.goal.leaving) left = 1;
        /* Carry out a step. */
        for (const char *d = k; *d; d++) {
            struct loc to = loc_sum(player->grid, ddgrid[isdigit((unsigned char)*d) ? *d - '0' : 5]);
            if (!loc_eq(to, player->grid) && square_ispassable(cave, to)) {
                monster_swap(player->grid, to); borg.c = player->grid;
                break;
            }
        }
        if (getenv("FIX_NOTES")) for (int n = MIN(12, messages_num()) - 1; n >= 0; n--) printf("NOTE %d %s\n", calls, message_str(n));
        borg.time.now += 10;
    }
    bool good = streq(mode, "poor") ? first == 0
        : streq(mode, "rich") ? first == 1
        : streq(mode, "low") ? left : !left;
    printf("OUTCOME mode=%s level=%d gold=%d twitch=%d first_routine=%d scrolls_read=%d leaving=%d keys=\"%s\" %s\n", mode,
        borg.trait[BI_CLEVEL], (int)borg.trait[BI_GOLD], (int)borg.times_twitch, first, phases, left, keys, good ? "ok" : "WRONG");
    require(good);
    ok;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL;
    return 0;
}

const char *suite_name = "native-c/phase-twitch";
struct test tests[] = { { "twitch", scenario_twitch }, { NULL, NULL } };
