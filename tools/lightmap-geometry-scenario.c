/* Compare the Borg's personal light map with the engine on known floor. */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "game-world.h"
#include "init.h"
#include "player.h"
#include "player-birth.h"
#include "player-util.h"
#include "borg/borg-cave.h"
#include "borg/borg-cave-light.h"
#include "borg/borg-cave-view.h"
#include "borg/borg-item.h"
#include "borg/borg-trait.h"
#include "borg/borg.h"
#include <stdlib.h>

static borg_grid grids[AUTO_MAX_Y][AUTO_MAX_X];
static int traits[BI_MAX];
static const char *mode;

int setup_tests(void **state)
{
    mode = getenv("LIGHTMAP_GEOMETRY");
    if (!mode) return 1;
    set_file_paths();
    if (!init_angband()) return 1;
    if (!player_make_simple("Human", "Warrior", "LightGeometry")) return 1;
    cave = t_build_arena(60, 60);
    player->cave = cave_new(60, 60);
    player_place(cave, player, streq(mode, "edge") ? loc(1, 1) : loc(30, 30));
    player->depth = cave->depth = player->cave->depth = 5;
    character_dungeon = true;

    if (streq(mode, "wall"))
        square_set_feat(cave, loc(31, 30), FEAT_GRANITE);
    for (int y = 0; y < AUTO_MAX_Y; ++y) {
        borg_grids[y] = grids[y];
        for (int x = 0; x < AUTO_MAX_X; ++x) {
            struct loc grid = loc(x, y);
            grids[y][x].feat = square_in_bounds(cave, grid)
                ? square(cave, grid)->feat : FEAT_GRANITE;
        }
    }
    borg.trait = traits;
    borg.c = player->grid;
    borg_items = calloc(INVEN_TOTAL, sizeof(*borg_items));
    if (!borg_items) return 1;
    borg_items[INVEN_LIGHT].iqty = 1;
    return 0;
}

int teardown_tests(void *state)
{
    free(borg_items);
    borg_items = NULL;
    cleanup_angband();
    return 0;
}

static int compare_geometry(void *state)
{
    bool unlight = streq(mode, "unlight");
    bool capacity = streq(mode, "capacity");
    int strength = unlight ? 1 : streq(mode, "torch") ? 2 :
        streq(mode, "lantern") || streq(mode, "edge") ? 3 :
        streq(mode, "capacity") ? 40 : 7;
    int differences = 0;

    traits[BI_LIGHT] = strength;
    traits[BI_CLASS] = unlight ? CLASS_NECROMANCER : CLASS_WARRIOR;
    player->state.cur_light = strength;
    update_view(cave, player);
    borg_update_light();

    for (int y = 1; y < cave->height - 1; ++y) {
        for (int x = 1; x < cave->width - 1; ++x) {
            struct loc grid = loc(x, y);
            if (!square_isfloor(cave, grid)) continue;
            bool expected = unlight ? distance(borg.c, grid) <= 1
                                    : square_light(cave, grid) > 0;
            if (capacity && distance(borg.c, grid) > z_info->max_sight)
                expected = false;
            bool actual = (grids[y][x].info & BORG_LIGHT) != 0;
            if (expected != actual) ++differences;
        }
    }
    bool center_first = borg_light_n > 0 && borg_light_x[0] == borg.c.x
        && borg_light_y[0] == borg.c.y;
    printf("GEOMETRY mode=%s strength=%d differences=%d center_first=%d\n",
           mode, strength, differences, center_first);
    require(center_first && differences == 0 && borg_light_n <= AUTO_LIGHT_MAX);
    ok;
}

const char *suite_name = "native-c/lightmap-geometry";
struct test tests[] = {
    {"known_floor_matches_personal_light", compare_geometry}, {NULL, NULL}
};
