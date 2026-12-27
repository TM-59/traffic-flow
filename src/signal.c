/* Traffic signals: uniform delay, Webster's cycle length and a vehicle-by-vehicle simulation. */
#include "signal.h"

#include <math.h>

double uniform_delay(double cycle, double green, double q, double s)
{
    if (!(green > 0) || !(green <= cycle) || !(q > 0) || !(q < s) || !(q * cycle <= s * green)) {
        return NAN;
    }
    double red = 1 - green / cycle;
    return cycle * red * red / (2 * (1 - q / s));
}

double webster_cycle(double lost, double y)
{
    return lost > 0 && y > 0 && y < 1 ? (1.5 * lost + 5) / (1 - y) : NAN;
}

/* splitmix64, as a uniform number in (0, 1). */
static double random01(uint64_t *state)
{
    uint64_t z = (*state += 0x9e3779b97f4a7c15u);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebu;
    return ((double)((z ^ (z >> 31)) >> 11) + 0.5) * 0x1.0p-53;
}

/* The seconds of green up to time t. A cycle is red first and green for its last green seconds, so that
 * the queue of every cycle, the first one included, starts from nothing. */
static double green_time(double cycle, double green, double t)
{
    double k = floor(t / cycle);
    return k * green + fmax(t - k * cycle - (cycle - green), 0);
}

/* The time at which x seconds of green are over. */
static double clock_time(double cycle, double green, double x)
{
    double k = ceil(x / green) - 1;
    return k * cycle + (cycle - green) + (x - k * green);
}

double signal_delay(double cycle, double green, double q, double s, long cars, uint64_t seed)
{
    if (!(green > 0) || !(green <= cycle) || !(q > 0) || !(q * cycle < s * green) || cars < 1 ||
        !isfinite(cycle) || !isfinite(s)) {
        return NAN;
    }
    uint64_t state = seed;
    double now = 0, served = 0, total = 0; /* served: green time used when the last car has left */
    for (long i = 0; i < cars; i++) {
        now = seed ? now - log(random01(&state)) / q : (double)(i + 1) / q;
        double from = green_time(cycle, green, now);
        served = (from > served ? from : served) + 1 / s;
        total += clock_time(cycle, green, served) - now - 1 / s;
    }
    return total / (double)cars;
}
