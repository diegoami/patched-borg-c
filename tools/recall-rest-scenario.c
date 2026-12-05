/* Native C scenario: no Recall rest while poisoned or cut (official f514618).
 *
 * Contract: while waiting for Word of Recall on a safe grid, borg_caution()
 * rests ("Resting for Recall") whenever the Borg is safe, well fed and below
 * town.  Every rested turn while poisoned or cut costs hit points, so a Borg
 * with no cure to hand rested until it died.  The correction rests only when
 * the Borg is neither poisoned nor cut.
 *
 * The fixture drives one production borg_caution() decision at a safe grid
 * (Dwarf Ranger, DL21, recall read, well fed).  Affected cases: poisoned or
 * cut, with no cure in the pack, both calm and fleeing.  Controls: a healthy
 * Borg still rests, a poisoned Borg with Cure Critical Wounds and Herbal
 * Curing still tends the poison first (the fleeing-heal path of improvement
 * I-002), and real danger at the grid never reaches the rest.  The old
 * build rests in the four affected cases; the controls are identical across
 * builds.
 */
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
#include "borg/borg-magic.h"
#include "borg/borg-think-dungeon-util.h"
#include "borg/borg-think.h"
#include "borg/borg-trait.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
static struct monster *giant;
static int engine_messages;

static void message(game_event_type type, game_event_data *data, void *user)
{
    const char *text = data->message.msg;
    if (!text) return;
    ++engine_messages;
    printf("ENGINE: %s\n", text);
    /* Headless message renderer; no borg turn is driven here. */
    Term_erase(0, 0, 255);
    Term_putstr(0, 0, -1, COLOUR_WHITE, text);
}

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

static int observe(struct monster *mon, const char *tag)
{
    mflag_on(mon->mflag, MFLAG_AWARE); update_mon(mon, cave, true);
    if (!mflag_has(mon->mflag, MFLAG_VISIBLE)) { printf("SETUPFAIL %s visible\n", tag); return 1; }
    if (!observe_kill_diff(mon->grid.y, mon->grid.x, 0, 0)) { printf("SETUPFAIL %s observe\n", tag); return 1; }
    int k = borg_grids[mon->grid.y][mon->grid.x].kill;
    if (k <= 0) { printf("SETUPFAIL %s kill_index\n", tag); return 1; }
    borg_kills[k].awake = 1;
    return 0;
}


static bool affliction(const char *mode, const char *which)
{
    return strstr(mode, which) != NULL;
}

int setup_tests(void **state)
{
    const char *profile = getenv("RECALLREST_PROFILE");
    const char *mode = getenv("RECALLREST_MODE");
    if (!profile || !mode) return 1;
    printf("SETUPSTEP profile\n");
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) { printf("SETUPFAIL init\n"); return 1; }
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(1000);
    if (!player_make_simple("Dwarf", "Ranger", "Measure")) { printf("SETUPFAIL birth\n"); return 1; }
    term_init(&screen, 255, 60, 256); Term_activate(&screen);
    angband_term[0] = &screen;
    cave = t_build_arena(40, 40); player->cave = cave_new(40, 40);
    player->depth = player->max_depth = cave->depth = player->cave->depth = 21;
    character_dungeon = true;
    for (int y = 1; y < 39; ++y) for (int x = 1; x < 39; ++x)
        sqinfo_on(square(cave, loc(x, y))->info, SQUARE_GLOW);
    bool cured = affliction(mode, "cure");
    if (cured) {
        known_item(TV_NATURE_BOOK, "[Lesser Charms]", 1);
        known_item(TV_POTION, "Cure Critical Wounds", 9);
    }
    /* Rations: borg_check_rest() refuses to rest with fewer than two food
     * items, and Cure Critical Wounds potions would otherwise count. */
    known_item(TV_FOOD, "Ration of Food", 5);
    struct object *torch = known_item(TV_LIGHT, "Wooden Torch", 1);
    torch->timeout = 2000;
    inven_wield(torch, wield_slot(torch));
    player_place(cave, player, loc(11, 11));
    player_exp_gain(player, player_exp[24] * player->expfact / 100);
    player_learn_all_runes(player); calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_TORCH | PU_HP | PU_MANA | PU_SPELLS;
    update_stuff(player);
    if (cured) {
        int spell_index = -1;
        for (int i = 0; i < player->class->magic.total_spells; ++i) {
            if (streq(spell_by_index(player, i)->name, "Herbal Curing")) {
                spell_learn(i); spell_index = i;
            }
        }
        if (spell_index < 0) { printf("SETUPFAIL spell\n"); return 1; }
    }
    /* Well fed: the recall wait requires it, and hunger must not add noise. */
    player->timed[TMD_FOOD] = 4000;
    player->chp = affliction(mode, "healthy") ? player->mhp : player->mhp / 2;
    player->chp_frac = 0;
    if (affliction(mode, "poison")) player->timed[TMD_POISONED] = 485;
    if (affliction(mode, "cut")) player->timed[TMD_CUT] = 200;
    player->csp = 19; player->csp_frac = 0; player->msp = 42;
    borg_init();
    if (borg_init_failure || borg_cfg[BORG_CHEAT_DEATH] || OPT(player, cheat_live)) { printf("SETUPFAIL borg\n"); return 1; }
    borg_equipment(); borg_inventory(); borg_do_spell = true;
    borg.c = player->grid; borg.avoidance = player->chp; borg.ready_morgoth = 0;
    borg.escapes = 0;
    borg_cheat_spells();
    for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY | BORG_VIEW;
    }
    update_view(cave, player);
    if (affliction(mode, "danger")) {
        giant = t_add_monster(cave, loc(12, 11), "Hill giant");
        if (!giant) { printf("SETUPFAIL giant\n"); return 1; }
        if (observe(giant, "giant")) return 1;
    }
    borg_notice(true);
    borg.goal.fleeing = affliction(mode, "fleeing");
    borg.goal.recalling = 1;
    borg.goal.leaving = false;
    borg.status.active = true;
    borg_update_entrypoint(true);
    event_add_handler(EVENT_MESSAGE, message, NULL);
    printf("SETUP seed=1000 mode=%s class=%s level=%d depth=%d hp=%d/%d "
           "poisoned=%d cut=%d fleeing=%d recalling=%d cure_in_pack=%d\n",
        mode, player->class->name, player->lev, player->depth,
        player->chp, player->mhp, player->timed[TMD_POISONED] > 0,
        player->timed[TMD_CUT] > 0, borg.goal.fleeing ? 1 : 0,
        borg.goal.recalling ? 1 : 0, cured ? 1 : 0);
    return 0;
}

int teardown_tests(void *state)
{
    event_remove_handler(EVENT_MESSAGE, message, NULL);
    borg_update_entrypoint(false);
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

static int drain_keys(keycode_t *keys, int max)
{
    int len = 0; keycode_t key;
    while ((key = borg_inkey(true)) != 0 && len < max) keys[len++] = key;
    return len;
}

static int scenario(void *state)
{
    const char *mode = getenv("RECALLREST_MODE");
    keycode_t keys[64];
    int len;
    printf("MODE %s\n", mode);

    /* One production caution decision at the safe grid. */
    bool acted = borg_caution();
    len = drain_keys(keys, 64);
    printf("DECISION acted=%d keys=%d sequence=", acted ? 1 : 0, len);
    for (int i = 0; i < len; ++i) {
        if (keys[i] == ESCAPE) printf("<Escape>"); else printf("%c", (char)keys[i]);
    }
    putchar('\n');
    /* rest: caution queued the "Resting for Recall" command (R...).
     * heal: caution queued some other action first (a cure or a quaff). */
    int rest = len > 0 && keys[0] == 'R';
    int heal = acted && len > 0 && keys[0] != 'R';
    printf("OUTCOME rest=%d heal=%d\n", rest, heal);

    if (affliction(mode, "danger")) {
        /* Real danger: the rest is never reached, on every build. */
        eq(rest, 0);
    } else if (affliction(mode, "cure")) {
        /* Cures in the pack: the borg tends the poison before any rest. */
        eq(rest, 0);
        eq(heal, 1);
    } else if (affliction(mode, "poison") || affliction(mode, "cut")) {
        /* Hurt and nothing to cure it with: resting only loses hit points. */
        eq(rest, 0);
    } else {
        /* Healthy: straight to the recall rest. */
        eq(rest, 1);
    }
    ok;
}
const char *suite_name = "native-c/recallrest-f514618";
struct test tests[] = {{"recall_wait_does_not_rest_over_an_affliction", scenario}, {NULL, NULL}};
