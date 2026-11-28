/* Exercise the backup swap's real key queue and the game's wield command. */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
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
#include "borg/borg-item-wear.h"
#include "borg/borg-trait.h"
#include "borg/borg-trait-swap.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static term screen;
static struct object *backup;
static int ring_slots[2];

static struct object *ring(const char *name)
{
    struct object *obj = object_new();
    struct object_kind *kind = lookup_kind(TV_RING, lookup_sval(TV_RING, name));

    if (!kind) quit("Missing ring kind");
    object_prep(obj, kind, 1, MINIMISE);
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
    const char *profile = getenv("BACKUP_RING_PROFILE");
    const char *layout = getenv("BACKUP_RING_LAYOUT");
    int ring_count = 0;

    if (!profile || !layout) return 1;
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
    Rand_state_init(6831);
    if (!player_make_simple("Human", "Warrior", "BackupRing")) return 1;
    term_init(&screen, 198, 66, 256);
    Term_activate(&screen);
    angband_term[0] = &screen;
    textui_prefs_init();
    textui_input_init();
    cmd_init();
    cave = t_build_arena(24, 24);
    player->cave = cave_new(24, 24);
    player_place(cave, player, loc(12, 12));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 50;
    character_dungeon = true;
    for (int i = 0; i < player->body.count; ++i) {
        if (player->body.slots[i].type != EQUIP_RING) continue;
        if (ring_count >= 2) return 1;
        ring_slots[ring_count++] = i;
    }
    if (ring_count != 2) return 1;
    if (!streq(layout, "left"))
        inven_wield(ring("See Invisible"), ring_slots[0]);
    if (!streq(layout, "right"))
        inven_wield(ring("Feather Falling"), ring_slots[1]);
    backup = ring("Ice");
    player_learn_all_runes(player);
    calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_INVEN;
    update_stuff(player);
    borg_rand_local = 6831;
    borg_init();
    if (borg_init_failure) return 1;
    borg_equipment();
    borg_inventory();
    borg_notice(true);
    memcpy(safe_items, borg_items, QUIVER_END * sizeof(borg_item));
    borg.c = player->grid;
    borg.avoidance = 100;
    borg.status.active = true;
    borg_update_entrypoint(true);
    return 0;
}

int teardown_tests(void *state)
{
    borg_update_entrypoint(false);
    textui_prefs_free();
    cleanup_angband();
    term_nuke(&screen);
    angband_term[0] = NULL;
    return 0;
}

static int wield_backup(void *state)
{
    const char *layout = getenv("BACKUP_RING_LAYOUT");
    bool both = streq(layout, "both");
    int target = streq(layout, "left") ? 0 : 1;
    struct object *keep = player->body.slots[ring_slots[1 - target]].obj;
    int index = 0;
    keycode_t keys[4] = {0};
    int count = 0;

    while (index < z_info->pack_size && player->upkeep->inven[index] != backup)
        ++index;
    require(index < z_info->pack_size);

    require(armour_swap == index + 1);
    require(!weapon_swap);

    /* Supply a high danger estimate and exercise the real swap evaluation. */
    borg_flush();
    require(borg_backup_swap(100));
    while (count < 4 && borg_inkey(false))
        keys[count++] = borg_inkey(true);
    printf("QUEUE layout=%s keys=%d selection=%d munchkin=%d lunal=%d\n",
           layout, count, count > 2 ? keys[2] : 0,
           borg_cfg[BORG_MUNCHKIN_START], borg.lunal_mode);
    require(count >= 2);
    require(keys[0] == 'w' && keys[1] == all_letters_nohjkl[index]);
    if (both) require(count == 3 && keys[2] == all_letters_nohjkl[ring_slots[1]]);
    for (int i = 0; i < count; ++i) borg_keypress(keys[i]);
    textui_process_command();
    run_game_loop();
    printf("WIELD new=%d keep=%d pending=%d\n",
           player->body.slots[ring_slots[target]].obj == backup,
           player->body.slots[ring_slots[1 - target]].obj == keep,
           borg_inkey(false) != 0);
    require(player->body.slots[ring_slots[target]].obj == backup);
    require(keep && player->body.slots[ring_slots[1 - target]].obj == keep);
    require(count == (both ? 3 : 2) && !borg_inkey(false));
    ok;
}

const char *suite_name = "native-c/backup-ring";
struct test tests[] = {
    {"backup_ring_matches_the_wield_prompt", wield_backup}, {NULL, NULL}
};
