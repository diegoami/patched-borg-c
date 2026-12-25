/*
 * Run the game and its fixtures with the clock set back.
 *
 * From 24 to 26 December the game adds seasonal monsters, which changes the
 * random numbers of a level.  Four "knockout" matrix cases then miss their
 * recorded counts.  This needs neither root nor faketime:
 *
 *   cc -shared -fPIC -o /tmp/clock-offset.so tools/clock-offset.c -ldl
 *   LD_PRELOAD=/tmp/clock-offset.so python3 tools/regression-matrix.py ...
 *
 * CLOCK_DAYS_BACK sets the number of days; the default is 14.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <time.h>

time_t time(time_t *p)
{
    static time_t (*real)(time_t *);
    const char *days = getenv("CLOCK_DAYS_BACK");
    time_t t;

    if (!real) real = (time_t (*)(time_t *))dlsym(RTLD_NEXT, "time");
    t = real(NULL) - (time_t)(days ? atoi(days) : 14) * 86400;
    if (p) *p = t;
    return t;
}
