/* Native C scenario: which brand does the Borg think a wielded weapon has?
 *
 * Contract (official d6649b9): the Borg stores an item's brands in an array
 * indexed by the game's brand table, but the weapon-brand traits were read
 * through the element enumeration instead (item->brands[ELEM_FIRE] and so
 * on).  A weapon branded with weak cold was therefore read as fire-branded,
 * weak fire as cold, weak lightning as poison and strong brands as nothing.
 * The correction maps each brand by its resistance flag and multiplier to a
 * trait of its own, with weak and strong brands kept apart.
 *
 * The fixture wields a dagger carrying exactly one brand from the game's
 * table (case 1 to 10) or none (case 0), runs the production
 * borg_equipment() and borg_notice(), and lists every weapon-brand trait the
 * Borg then holds.  The expected list is derived from the brand's own table
 * entry: the single trait for its element and multiplier.  It does not name
 * traits by enumerator, so one source compiles against both builds; traits
 * are found by their prefix_pref names ("wep brand ...").
 */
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
#include "obj-slays.h"
#include "obj-util.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "z-virt.h"
#include "borg/borg-init.h"
#include "borg/borg-inventory.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg-update.h"
#include "borg/borg.h"
#include "ui-term.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int brand_case;
static term screen;

int setup_tests(void **state)
{
    const char *profile = getenv("BRAND_PROFILE");
    const char *which = getenv("BRAND_CASE");

    if (!profile || !which) return 1;
    brand_case = atoi(which);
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
    term_init(&screen, 198, 66, 256);
    Term_activate(&screen);
    angband_term[0] = &screen;
    create_needed_dirs();
    Rand_quick = false;
    Rand_state_init(240);
    if (!player_make_simple("Human", "Warrior", "BrandCase")) return 1;
    cave = t_build_arena(20, 20);
    player->cave = cave_new(20, 20);
    player_place(cave, player, loc(10, 10));
    player->depth = player->max_depth = cave->depth = player->cave->depth = 5;
    character_dungeon = true;
    return 0;
}

int teardown_tests(void *state)
{
    cleanup_angband();
    term_nuke(&screen);
    angband_term[0] = NULL;
    return 0;
}

static const char *element_word(const char *brand_name)
{
    if (streq(brand_name, "acid")) return "acid";
    if (streq(brand_name, "lightning")) return "elec";
    if (streq(brand_name, "fire")) return "fire";
    if (streq(brand_name, "cold")) return "cold";
    if (streq(brand_name, "poison")) return "poison";
    return "?";
}

static int notice_brand(void *state)
{
    struct object *obj = object_new();
    struct object_kind *kind = lookup_kind(TV_SWORD, lookup_sval(TV_SWORD, "Dagger"));
    char expect[64] = "";
    int listed = 0, exact = 0;

    require(kind);
    object_prep(obj, kind, 5, MINIMISE);
    obj->known = object_new();
    object_set_base_known(player, obj);
    object_flavor_aware(player, obj);
    if (brand_case > 0) {
        require(brand_case < z_info->brand_max);
        obj->brands = mem_zalloc(z_info->brand_max * sizeof(bool));
        obj->known->brands = mem_zalloc(z_info->brand_max * sizeof(bool));
        obj->brands[brand_case] = obj->known->brands[brand_case] = true;
        strnfmt(expect, sizeof(expect), "wep brand %s%d",
                element_word(brands[brand_case].name), brands[brand_case].multiplier);
    }
    inven_carry(player, obj, false, false);
    inven_wield(obj, wield_slot(obj));
    object_touch(player, obj);
    player_know_object(player, obj);
    player_learn_all_runes(player);
    calc_inventory(player);
    player->upkeep->update |= PU_BONUS | PU_HP | PU_INVEN;
    update_stuff(player);
    borg_rand_local = 240;
    borg_init();
    require(!borg_init_failure);
    borg_equipment();
    borg_inventory();
    borg_notice(true);

    printf("CASE %d brand=%s multiplier=%d expect=%s\n", brand_case,
           brand_case > 0 ? brands[brand_case].code : "none",
           brand_case > 0 ? brands[brand_case].multiplier : 0,
           brand_case > 0 ? expect : "(none)");
    printf("TRAITS");
    for (int i = 0; i < BI_MAX; ++i) {
        if (strncmp(prefix_pref[i], "wep brand", 9) != 0 || !borg.trait[i]) continue;
        printf(" [%s]", prefix_pref[i]);
        ++listed;
        if (brand_case > 0 && streq(prefix_pref[i], expect)) exact = 1;
    }
    printf("\n");
    /* Right: exactly the expected trait, or no brand trait without a brand. */
    int right = brand_case > 0 ? (listed == 1 && exact) : (listed == 0);
    printf("OUTCOME listed=%d right=%d\n", listed, right);
    require(right);
    ok;
}

const char *suite_name = "native-c/brand-d6649b9";
struct test tests[] = {
    {"weapon_brand_is_noticed_as_its_own_brand", notice_brand}, {NULL, NULL}
};
