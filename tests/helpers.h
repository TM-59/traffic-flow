/* Helpers shared by the test programs: an error that keeps NaN and a fixed-seed generator. */
#ifndef HELPERS_H
#define HELPERS_H

#include <math.h>
#include <stdint.h>

/* The larger of m and d, and NaN when either is NaN (fmax would drop it and let a NaN pass). */
static inline double worse(double m, double d)
{
    return (isnan(m) || isnan(d)) ? NAN : (d <= m ? m : d);
}

/* splitmix64: a fixed-seed generator, uniform in [lo, hi). */
static uint64_t state = 0x9e3779b97f4a7c15u;

static inline double uniform(double lo, double hi)
{
    uint64_t z = (state += 0x9e3779b97f4a7c15u);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebu;
    z ^= z >> 31;
    return lo + (hi - lo) * (double)(z >> 11) / 9007199254740992.0;
}

#endif
