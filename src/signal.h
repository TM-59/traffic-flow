/* Delay at a fixed-time traffic signal and Webster's cycle length (docs/theory/03-signal-timing.md).
 * Times in seconds, flows in vehicles per second. */
#ifndef SIGNAL_H
#define SIGNAL_H

#include <stdint.h>

/* The mean delay of evenly spaced arrivals of flow q on an approach with an effective green of green
 * seconds in every cycle and the saturation flow s. NaN unless 0 < green <= cycle, 0 < q < s and
 * the green clears the arrivals of a cycle, q cycle <= s green. */
double uniform_delay(double cycle, double green, double q, double s);

/* Webster's cycle length (1.5 lost + 5) / (1 - y) for the lost time per cycle and the sum y of the
 * critical flow ratios q / s. NaN unless lost > 0 and 0 < y < 1. */
double webster_cycle(double lost, double y);

/* Simulate cars vehicles through the signal and return their mean delay. Every vehicle needs 1 / s
 * seconds of green after the one before it; its delay is the time beyond its own 1 / s. The arrivals
 * are evenly spaced when seed is 0 and a Poisson process with this seed otherwise. NaN unless
 * 0 < green <= cycle, 0 < q, q cycle < s green and cars > 0. */
double signal_delay(double cycle, double green, double q, double s, long cars, uint64_t seed);

#endif
