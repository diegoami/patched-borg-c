/* Diagnostic observer for official commit eaf5912fd's unconverted
 * `d <= kill->power` checks in src/borg/borg-fight-attack.c.
 *
 * Official eaf5912fd defines `kill->power = kill->cur_hp + 1` ("damage needed
 * to kill"), converted one non-kill test in borg_attack_aux_leap_into_battle()
 * (line 3345 in 87994255b) to `d <= kill->cur_hp`, and left nine sibling
 * `d <= kill->power` checks unchanged across five attack routines.
 *
 * Setup: level-31 Human Warrior wielding a plain Broad Sword (2d5) (+0,+0)
 * adjacent to a Small kobold (8 hp).  borg_thrust_damage_one() scores exact
 * lethal damage d = 9 (= cur_hp + 1).
 *
 * Modes:
 *   awake    tests borg_attack_aux_thrust() partial-kill penalty (line 332):
 *            before eaf5912fd (57ec343de): kill->power = 8 -> d <= 8 false ->
 *            thrust = 9 + 10 = 19.
 *            with eaf5912fd (87994255b):   kill->power = 9 -> d <= 9 true  ->
 *            p = 10 / 10 = 1 -> thrust = 10.
 *   sleeping sets awake = 0 and avoidance = 1 (p_mon = 3 > 2 * avoidance,
 *            munchkin off) to test the sleeping-monster guard (line 316):
 *            before eaf5912fd: d <= 8 false -> thrust = 9 + 6 = 15.
 *            with eaf5912fd:   d <= 9 true  -> skipped -> thrust = 0.
 *
 * Env: WAKE_PROFILE (user dir with borg.txt), WAKE_MODE (awake|sleeping).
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
#include "player-calcs.h"
#include "player-util.h"
#include "ui-term.h"
#include "borg/borg.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-danger.h"
#include "borg/borg-fight-attack.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include <stdio.h>
#include <stdlib.h>

static term screen;
static struct monster *mon;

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

int setup_tests(void **state)
{
    const char *profile = getenv("WAKE_PROFILE");
    const char *mode = getenv("WAKE_MODE");
    if (!profile || !mode) return 1;
    if (!streq(mode, "awake") && !streq(mode, "sleeping")) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) return 1;
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(1000);
    if (!player_make_simple("Human", "Warrior", "WakeCheck")) return 1;
    term_init(&screen, 198, 66, 256); Term_activate(&screen); angband_term[0] = &screen;
    cave = t_build_arena(40, 40); player->cave = cave_new(40, 40);
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    player_place(cave, player, loc(11, 11));
    player_exp_gain(player, player_exp[29] * player->expfact / 100);
    character_dungeon = true;
    struct object *wep = known_item(TV_SWORD, "Broad Sword", 1);
    wep->to_h = 0; wep->to_d = 0;
    inven_wield(wep, wield_slot(wep));
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 4000;
    inven_wield(torch, wield_slot(torch));
    player->upkeep->update |= PU_BONUS | PU_HP | PU_TORCH | PU_INVEN | PU_UPDATE_VIEW | PU_MONSTERS;
    update_stuff(player);
    player->chp = player->mhp;
    borg_init();
    borg_update();
    borg_alloc_detection();
    if (borg_init_failure) return 1;
    borg_equipment(); borg_inventory(); borg_notice(true);
    borg.c = player->grid; borg.ready_morgoth = 0;
    borg.munchkin_mode = false;
    for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY | BORG_VIEW;
    }
    update_view(cave, player);
    mon = t_add_monster(cave, loc(12, 11), "Small kobold");
    if (!mon) return 1;
    update_mon(mon, cave, true);
    if (!observe_kill_diff(mon->grid.y, mon->grid.x, 0, 0)) return 1;
    int k = borg_grids[mon->grid.y][mon->grid.x].kill;
    if (k <= 0) return 1;
    borg_kills[k].awake = streq(mode, "awake") ? 1 : 0;
    borg.avoidance = streq(mode, "sleeping") ? 1 : player->chp;
    borg.status.active = true;
    borg_update_entrypoint(true);
    return 0;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

static int scenario(void *state)
{
    const char *mode = getenv("WAKE_MODE");
    int k = borg_grids[mon->grid.y][mon->grid.x].kill;
    borg_kill *kill = &borg_kills[k];
    int p1 = borg_danger_one_kill(mon->grid.y, mon->grid.x, 1, k, true, true);
    int p2 = borg_danger_one_kill(borg.c.y, borg.c.x, 2, k, true, true);
    borg_temp_x[0] = mon->grid.x; borg_temp_y[0] = mon->grid.y; borg_temp_n = 1;
    borg_simulate = true;
    int val = borg_calculate_attack_effectiveness(BF_THRUST);
    printf("\nMODE %s hp=%d power=%d awake=%d avoidance=%d p_mon=%d p_player=%d thrust=%d\n",
        mode, mon->hp, kill->power, kill->awake ? 1 : 0, borg.avoidance, p1, p2, val);
    printf("OUTCOME thrust=%d\n", val);
    if (streq(mode, "awake")) {
        eq(val, 19);
    } else {
        eq(val, 15);
    }
    ok;
}

const char *suite_name = "native-c/eaf5912-wake";
struct test tests[] = {{"exact_lethal_not_partial", scenario}, {NULL, NULL}};
