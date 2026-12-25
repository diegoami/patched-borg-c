/**
 * \file  borg-cave-light.c
 * \brief handle lighted squares in the cave
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 * Copyright (c) 2007-9 Andi Sidwell, Chris Carr, Ed Graham, Erik Osheim
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband License":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#include "borg-cave-light.h"

#ifdef ALLOW_BORG

#include "borg.h"
#include "borg-cave-util.h"
#include "borg-cave-view.h"
#include "borg-cave.h"
#include "borg-projection.h"
#include "borg-trait.h"

/*
 * Maintain a set of grids marked as "BORG_LIGHT"
 */

int16_t borg_light_n = 0;
uint8_t borg_light_x[AUTO_LIGHT_MAX];
uint8_t borg_light_y[AUTO_LIGHT_MAX];

/*
 * Maintain a set of grids marked as "BORG_GLOW"
 */

int16_t borg_glow_n = 0;

uint8_t borg_glow_x[AUTO_LIGHT_MAX];
uint8_t borg_glow_y[AUTO_LIGHT_MAX];

/*
 * XXX XXX XXX
 *
 * This macro allows us to efficiently add a grid to the "lite" array,
 * note that we are never called for illegal grids, or for grids which
 * have already been placed into the "lite" array, and we are never
 * called when the "lite" array is full.
 */
#define borg_cave_light_hack(y, x)                                             \
    borg_grids[y][x].info |= BORG_LIGHT;                                       \
    borg_light_y[borg_light_n] = (y);                                          \
    borg_light_x[borg_light_n] = (x);                                          \
    borg_light_n++

bool borg_uses_unlight(void)
{
    return borg.trait[BI_CLASS] == CLASS_NECROMANCER
        && borg.light_strength <= 1;
}

/*
 * How many grids the player can see without the grid being lit.  The engine
 * lights one grid less than the light's strength.
 */
int borg_sight_radius(void)
{
    /* An unlit Necromancer sees further with level (update_view_one). */
    if (borg_uses_unlight())
        return MIN(1 + borg.trait[BI_CLEVEL] / 6 - borg.light_strength,
            z_info->max_sight);

    return MAX(borg.trait[BI_LIGHT] - 1, 0);
}

/*
 * Update the set of grids "illuminated" by the player's lite.
 *
 * See "update_LIGHT" in "cave.c" for complete documentation
 *
 * It is very important that the "player grid" be the first grid in the
 * array of "BORG_LIGHT" grids, since this is assumed in several places.
 */
void borg_update_light(void)
{
    int i, x, y, radius;

    /*** Clear old grids ***/

    /* Clear them all */
    for (i = 0; i < borg_light_n; i++) {
        y = borg_light_y[i];
        x = borg_light_x[i];

        /* Mark the grid as not "lite" */
        borg_grids[y][x].info &= ~BORG_LIGHT;
    }

    /* None left */
    borg_light_n = 0;

    /* Player has no lite */
    if (borg_items[INVEN_LIGHT].iqty <= 0 && !borg_uses_unlight())
        return;

    /*** Collect the new "lite" grids ***/

    /* Player grid */
    borg_cave_light_hack(borg.c.y, borg.c.x);

    /* The engine lights every grid with distance() no greater than the
     * radius which has line of sight from the player (see cave-view.c).
     * A larger radius made the borg expect to see monsters standing in
     * the dark ring just outside its real light, and forget them when
     * they were not on screen.  A smaller one made a Necromancer go on
     * believing in monsters it could see had left.
     */
    radius = borg_sight_radius();

    /* Only collect grids within sight. The coordinate list has fixed capacity. */
    radius = MIN(radius, z_info->max_sight);

    /* Scan the box around the player */
    for (y = borg.c.y - radius; y <= borg.c.y + radius; y++) {
        for (x = borg.c.x - radius; x <= borg.c.x + radius; x++) {
            /* Stay on the map */
            if (y < 0 || y >= AUTO_MAX_Y || x < 0 || x >= AUTO_MAX_X)
                continue;

            /* The player grid is already lit (and must stay first) */
            if (y == borg.c.y && x == borg.c.x)
                continue;

            /* The engine lights distance() <= radius */
            if (distance(borg.c, loc(x, y)) > radius)
                continue;

            /* Don't propagate the light through walls */
            if (!borg_los(borg.c.y, borg.c.x, y, x))
                continue;

            if (borg_light_n >= AUTO_LIGHT_MAX)
                return;

            borg_cave_light_hack(y, x);
        }
    }
}

#endif
