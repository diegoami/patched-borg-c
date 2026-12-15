/* Diagnostic observer for the Crush check changed in official commit
 * 84bf248d3 (src/borg/borg-danger.c, borg_danger_one_kill()).
 *
 * Before the carry both Crush blocks test
 *     (kill->power * (100 - kill->injury)) / 100 < borg.trait[BI_CLEVEL] * 4
 * kill->power is already the current estimated hp from the health bar, so
 * the wound is applied twice.  Angband's Crush
 * (project_monster_handler_MON_CRUSH) kills exactly when hp < 4 * level and
 * otherwise leaves the monster unharmed, while the caster still pays the
 * turn, 6 mana and 1d(2 * level) hit points.
 *
 * The carry tests kill->power < 4 * level instead.  The health bar rounds
 * hp up, so this is a trade and not a one-way repair:
 *  - before, Crush is cast at monsters it cannot kill (the defect);
 *  - after, every Crush cast kills, but a monster whose tracked hp is
 *    rounded to the limit or above is no longer crushed although Crush
 *    would kill it; Crush is then used one health-bar step lower.
 *
 * Level-26 Necromancer (Crush limit 104, seed 84).  Modes:
 *   ranged-band    dark dwarven lord (dist 5) at hp 110: tracked hp at or
 *                  above the limit, double-wounded value below it.  Crush is
 *                  cast and the monster is unharmed before; not cast after.
 *   melee-band     hill giant (dist 1) at hp 120: same.
 *   late-band      hill giant (dist 1) at hp 95, below the limit: tracked hp
 *                  is rounded to 106.  Crush is cast and kills before; not
 *                  cast after.
 *   below-band     hill giant (dist 1) at hp 79: tracked 79, one health-bar
 *                  step lower.  Cast and kill in both.
 *   ranged-below   dark dwarven lord (dist 5) at hp 70: tracked 79.  Cast
 *                  and kill in both.
 *   ranged-full    dark dwarven lord (dist 5) at full hp: no Crush in both.
 *   melee-full     hill giant (dist 1) at full hp: no Crush in both.
 *   sweep          hill giant (dist 1): no cast is performed.  The record is
 *                  refreshed by the production update at every hp from the
 *                  maximum down to 0, and the chooser is asked at each.
 *   sweep-big      Eog golem (rolled maxhp 1159 at seed 84, dist 1, no
 *                  spells): same.  Above ten times the limit the carried
 *                  test never casts.
 *
 * The cases above drive borg_attack(), the chooser of the normal and brave
 * think.  Munchkin mode picks its attacks in borg_munchkin_mage(), which is
 * entered only below character level 12, so it needs a lower-level
 * Necromancer: level 11 (Crush limit 44), standing on a staircase, with a
 * stone golem 2 grids away.  (The Necromancer sees 2 + level / 6 grids
 * without a light, so 3 at that level; and the munchkin attack refuses an
 * adjacent monster.)  Munchkin mode is switched on for these.
 *   munchkin-band  stone golem at hp 50: tracked 52 or more, double-wounded
 *                  below 44.  Crush is cast and the golem is unharmed
 *                  before; borg_munchkin_mage() finds nothing to do after.
 *   munchkin-below stone golem at hp 30: tracked below 44.  Cast and kill in
 *                  both.
 * These two use seed 2 (see mode_spec).
 *
 * Env: CRUSHINJ_PROFILE (user dir with borg.txt),
 *      CRUSHINJ_MODE (ranged-band|melee-band|late-band|below-band|
 *                    ranged-below|ranged-full|melee-full|sweep|sweep-big|
 *                    munchkin-band|munchkin-below).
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
#include "borg/borg-attack-munchkin.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-danger.h"
#include "borg/borg-fight-attack.h"
#include "borg/borg-flow-kill.h"
#include "borg/borg-flow.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-io.h"
#include "borg/borg-item-use.h"
#include "borg/borg-item.h"
#include "borg/borg-magic.h"
#include "borg/borg-think.h"
#include "borg/borg-update.h"
#include "borg/borg-trait.h"
#include <stdio.h>
#include <stdlib.h>

static term screen;
static struct monster *mon;
static struct object *rituals;
static struct loc mon_pos;

static void print_message(game_event_type type, game_event_data *data, void *user)
{
    if (data && data->message.msg) printf("MSG %s\n", data->message.msg);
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

/* mode -> monster, its hp (-1: the rolled maximum), where it stands, the
 * character level, whether the munchkin attack routine is asked, and the
 * fixed seed. */
static int mode_spec(const char *mode, const char **race, int *hp, struct loc *pos,
    int *level, bool *munchkin, int *seed)
{
    *level = 26; *munchkin = false; *seed = 84;
    if (streq(mode, "ranged-band"))  { *race = "dark dwarven lord"; *hp = 110; *pos = loc(11, 16); return 0; }
    if (streq(mode, "melee-band"))   { *race = "hill giant";        *hp = 120; *pos = loc(11, 12); return 0; }
    if (streq(mode, "late-band"))    { *race = "hill giant";        *hp = 95;  *pos = loc(11, 12); return 0; }
    if (streq(mode, "below-band"))   { *race = "hill giant";        *hp = 79;  *pos = loc(11, 12); return 0; }
    if (streq(mode, "ranged-below")) { *race = "dark dwarven lord"; *hp = 70;  *pos = loc(11, 16); return 0; }
    if (streq(mode, "ranged-full"))  { *race = "dark dwarven lord"; *hp = -1;  *pos = loc(11, 16); return 0; }
    if (streq(mode, "melee-full"))   { *race = "hill giant";        *hp = -1;  *pos = loc(11, 12); return 0; }
    if (streq(mode, "sweep"))        { *race = "hill giant";        *hp = -1;  *pos = loc(11, 12); return 0; }
    if (streq(mode, "sweep-big"))    { *race = "Eog golem";         *hp = -1;  *pos = loc(11, 12); return 0; }
    /* Crush fails its cast roll at seed 84 for a level-11 caster; at seed 2
     * the cast succeeds in both cases. */
    if (streq(mode, "munchkin-band"))  { *race = "stone golem"; *hp = 50; *pos = loc(11, 13); *level = 11; *munchkin = true; *seed = 2; return 0; }
    if (streq(mode, "munchkin-below")) { *race = "stone golem"; *hp = 30; *pos = loc(11, 13); *level = 11; *munchkin = true; *seed = 2; return 0; }
    return -1;
}

int setup_tests(void **state)
{
    const char *profile = getenv("CRUSHINJ_PROFILE");
    const char *mode = getenv("CRUSHINJ_MODE");
    const char *race = NULL;
    int hp = 0, level = 26, seed = 84;
    bool munchkin = false;
    if (!profile || !mode || mode_spec(mode, &race, &hp, &mon_pos, &level, &munchkin, &seed) < 0) return 1;
    set_file_paths();
    string_free(ANGBAND_DIR_USER); ANGBAND_DIR_USER = string_make(profile);
    string_free(ANGBAND_DIR_SAVE); ANGBAND_DIR_SAVE = string_make(format("%s/save", profile));
    string_free(ANGBAND_DIR_PANIC); ANGBAND_DIR_PANIC = string_make(format("%s/panic", profile));
    string_free(ANGBAND_DIR_SCORES); ANGBAND_DIR_SCORES = string_make(format("%s/scores", profile));
    string_free(ANGBAND_DIR_ARCHIVE); ANGBAND_DIR_ARCHIVE = string_make(format("%s/archive", profile));
    if (!init_angband()) { printf("SETUPFAIL init\n"); return 1; }
    create_needed_dirs();
    Rand_quick = false; Rand_state_init(seed);
    if (!player_make_simple("Human", "Necromancer", "CrushInjury")) { printf("SETUPFAIL birth\n"); return 1; }
    term_init(&screen, 255, 60, 256); Term_activate(&screen); angband_term[0] = &screen;
    cave = t_build_arena(40, 40); player->cave = cave_new(40, 40);
    player->depth = player->max_depth = cave->depth = player->cave->depth = 20;
    character_dungeon = true;
    rituals = known_item(TV_SHADOW_BOOK, "[Dark Rituals]", 1);
    player_place(cave, player, loc(11, 11));
    /* player_exp[i] is the experience for level i + 2. */
    player_exp_gain(player, player_exp[level - 2] * player->expfact / 100);
    while (player_stat_inc(player, STAT_INT)) {}
    /* The munchkin attack refuses spells that would leave the caster near
     * 50 hp, so its caster needs the hit points a high constitution gives. */
    if (munchkin) while (player_stat_inc(player, STAT_CON)) {}
    player_learn_all_runes(player); calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_TORCH | PU_HP | PU_MANA | PU_SPELLS;
    update_stuff(player);
    for (int i = 0; i < player->class->magic.total_spells; ++i)
        if (streq(spell_by_index(player, i)->name, "Crush")) spell_learn(i);
    player->chp = player->mhp; player->csp = player->msp;
    borg_init();
    if (borg_init_failure || borg_cfg[BORG_CHEAT_DEATH] || OPT(player, cheat_live)) { printf("SETUPFAIL borg\n"); return 1; }
    borg_equipment(); borg_inventory(); borg_do_spell = true; borg_notice(true);
    borg.c = player->grid; borg.avoidance = player->chp; borg.ready_morgoth = 0;
    borg_cheat_spells();
    for (int y = 0; y < 40; ++y) for (int x = 0; x < 40; ++x) {
        borg_grids[y][x].feat = square(cave, loc(x, y))->feat;
        borg_grids[y][x].info |= BORG_OKAY | BORG_VIEW;
    }
    if (munchkin) {
        /* borg_munchkin_mage() acts only from a staircase.  The view is
         * computed below, after the feature is set. */
        square_set_feat(cave, player->grid, FEAT_MORE);
        borg_grids[player->grid.y][player->grid.x].feat = FEAT_MORE;
    }
    update_view(cave, player);
    if (streq(mode, "sweep") || streq(mode, "sweep-big")) {
        /* The sweep refreshes the record with the production update, whose
         * first call takes the new-level reset. */
        borg_alloc_detection();
        borg_update();
    }
    mon = t_add_monster(cave, mon_pos, race);
    if (!mon) { printf("SETUPFAIL monster\n"); return 1; }
    if (hp >= 0) mon->hp = hp;
    mflag_on(mon->mflag, MFLAG_AWARE); update_mon(mon, cave, true);
    if (!mflag_has(mon->mflag, MFLAG_VISIBLE)) { printf("SETUPFAIL visible\n"); return 1; }
    if (!observe_kill_diff(mon->grid.y, mon->grid.x, 0, 0)) { printf("SETUPFAIL observe\n"); return 1; }
    int k = borg_grids[mon->grid.y][mon->grid.x].kill;
    if (k <= 0) { printf("SETUPFAIL kill_index\n"); return 1; }
    borg_kills[k].awake = 1;
    borg.status.active = true;
    borg_update_entrypoint(true);
    /* borg_think_dungeon() sets this before it calls the munchkin attacks. */
    if (munchkin) borg.munchkin_mode = true;
    printf("SETUP mode=%s class=%s level=%d crush_limit=%d hp=%d/%d mana=%d/%d\n",
        mode, player->class->name, player->lev, borg.trait[BI_CLEVEL] * 4,
        player->chp, player->mhp, player->csp, player->msp);
    return 0;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    cleanup_angband(); term_nuke(&screen); angband_term[0] = NULL; return 0;
}

/* Is the queued command a cast of Crush?  (The chooser's keys are read,
 * not performed.) */
static int queued_crush(const keycode_t *keys, int len)
{
    int crush = 0;
    if (len >= 3 && keys[0] == 'm' && gear_to_label(player, rituals) == (char)keys[1]) {
        int *spells = NULL;
        int n = spell_collect_from_book(player, rituals, &spells);
        int pos = (int)keys[2] - 'a';
        if (pos >= 0 && pos < n)
            crush = streq(spell_by_index(player, spells[pos])->name, "Crush");
        mem_free(spells);
    }
    return crush;
}

static int sweep(void)
{
    /* Walk the monster's hp from its maximum to 0.  At each value the
     * production update refreshes the record and the production attack
     * chooser is asked what it would do. */
    int full = mon->maxhp, limit = borg.trait[BI_CLEVEL] * 4;
    int highest = -1, lowest = -1, count = 0;
    keycode_t keys[64];
    for (int hp = full; hp >= 0; --hp) {
        int len = 0;
        keycode_t key;
        mon->hp = hp;
        borg_update();
        borg_notice(true);
        (void)borg_attack(false);
        while ((key = borg_inkey(true)) != 0 && len < 64) keys[len++] = key;
        if (queued_crush(keys, len)) {
            if (highest < 0) highest = hp;
            lowest = hp;
            ++count;
        }
    }
    printf("SWEEP race=%s maxhp=%d limit=%d crush_hp_max=%d crush_hp_min=%d "
        "crush_hp_count=%d hp_values=%d\n",
        mon->race->name, full, limit, highest, lowest, count, full + 1);
    printf("OUTCOME sweep_crush_hp_max=%d sweep_crush_hp_min=%d sweep_crush_hp_count=%d "
        "sweep_hp_values=%d\n", highest, lowest, count, full + 1);
    /* Carried contract: Crush is chosen only where it kills (hp < limit). */
    require(highest < limit);
    ok;
}

static int scenario(void *state)
{
    const char *mode = getenv("CRUSHINJ_MODE");
    keycode_t keys[64];
    int len = 0;
    if (streq(mode, "sweep") || streq(mode, "sweep-big")) return sweep();
    const char *race = NULL;
    int hp = 0, level = 26, seed = 84;
    bool munchkin = false;
    (void)mode_spec(mode, &race, &hp, &mon_pos, &level, &munchkin, &seed);
    int k = borg_grids[mon->grid.y][mon->grid.x].kill;
    borg_kill *kill = &borg_kills[k];
    int limit = borg.trait[BI_CLEVEL] * 4;
    int double_wounded = (kill->power * (100 - kill->injury)) / 100;

    borg_crush_spell = false;
    int p1 = borg_danger(borg.c.y, borg.c.x, 4, true, false);
    int k1 = borg_danger_one_kill(borg.c.y, borg.c.x, 4, k, true, true);
    borg_crush_spell = true;
    int p2 = borg_danger(borg.c.y, borg.c.x, 4, true, false);
    int k2 = borg_danger_one_kill(borg.c.y, borg.c.x, 4, k, true, true);
    borg_crush_spell = false;

    printf("\nTRACK race=%s maxhp=%d game_hp=%d power=%d injury=%d limit=%d "
        "double_wounded=%d engine_kills=%d without_crush=%d with_crush=%d k1=%d k2=%d\n",
        mon->race->name, mon->maxhp, mon->hp, kill->power, kill->injury, limit,
        double_wounded, (mon->hp < limit) ? 1 : 0, p1, p2, k1, k2);

    if (munchkin) {
        /* The gates of borg_munchkin_mage(), as it reads them. */
        printf("MUNCHKIN mode=%d on_stair=%d danger=%d at_most=%d hp=%d at_least=%d "
            "kills=%d scary=%d\n",
            borg.munchkin_mode ? 1 : 0,
            borg_grids[borg.c.y][borg.c.x].feat == FEAT_MORE ? 1 : 0,
            borg_danger(borg.c.y, borg.c.x, 1, true, true), borg.avoidance * 7 / 10,
            borg.trait[BI_CURHP], borg.trait[BI_MAXHP] / 3, borg_kills_cnt,
            borg.mon.scary ? 1 : 0);
    }
    bool acted = munchkin ? borg_munchkin_mage() : borg_attack(false);
    keycode_t key;
    while ((key = borg_inkey(true)) != 0 && len < 64) keys[len++] = key;
    printf("DECISION acted=%d keys=%d sequence=", acted ? 1 : 0, len);
    for (int i = 0; i < len; ++i) {
        if (keys[i] == ESCAPE) printf("<Escape>"); else printf("%c", (char)keys[i]);
    }
    putchar('\n');

    int cast = 0, spell_index = -1, mon_hp_before = mon->hp, php_before = player->chp;
    const char *spell_name = "-";
    if (len >= 3 && keys[0] == 'm' && gear_to_label(player, rituals) == (char)keys[1]) {
        int *spells = NULL;
        int n = spell_collect_from_book(player, rituals, &spells);
        int pos = (int)keys[2] - 'a';
        if (pos >= 0 && pos < n) spell_index = spells[pos];
        mem_free(spells);
    }
    if (spell_index >= 0) {
        spell_name = spell_by_index(player, spell_index)->name;
        player->upkeep->energy_use = 0;
        event_add_handler(EVENT_MESSAGE, print_message, NULL);
        cmdq_push(CMD_CAST);
        cmd_set_arg_choice(cmdq_peek(), "spell", spell_index);
        cmdq_execute(CTX_GAME);
        event_remove_handler(EVENT_MESSAGE, print_message, NULL);
        cast = 1;
    }
    struct monster *after_mon = square_monster(cave, mon_pos);
    int alive = after_mon != NULL ? 1 : 0;
    int mon_hp_after = alive ? after_mon->hp : -1;
    int cast_crush = cast && streq(spell_name, "Crush");
    printf("ENGINE spell=%s cast=%d monster_alive=%d monster_hp=%d->%d "
        "player_hp=%d->%d energy_used=%d\n",
        spell_name, cast, alive, mon_hp_before, mon_hp_after, php_before,
        player->chp, (int)player->upkeep->energy_use);
    printf("OUTCOME without_crush=%d with_crush=%d cast_crush=%d monster_alive=%d "
        "player_hp_lost=%d\n",
        p1, p2, cast_crush, alive, php_before - player->chp);
    /* The carried contract.  On a build without the carry the two band
     * cases and the late case fail here, each by casting Crush. */
    if (streq(mode, "ranged-band") || streq(mode, "melee-band")
        || streq(mode, "munchkin-band")) {
        /* Crush cannot kill: it must not be cast. */
        require(p2 == p1);
        require(!cast_crush);
    } else if (streq(mode, "late-band")) {
        /* Crush would kill but the tracked hp is rounded to the limit. */
        require(p2 == p1);
        require(!cast_crush);
    } else if (streq(mode, "below-band") || streq(mode, "ranged-below")
        || streq(mode, "munchkin-below")) {
        /* Tracked hp below the limit: cast, and the monster dies. */
        require(p2 == 0);
        require(cast_crush && !alive);
    } else {
        require(p2 == p1);
        require(!cast_crush);
    }
    ok;
}

const char *suite_name = "native-c/crush-injury-84bf248";
struct test tests[] = {{"crush_judges_current_hp_once", scenario}, {NULL, NULL}};
