/* Delay at a fixed-time signal against the uniform delay, the M/D/1 queue and Webster's cycle length
 * (S06-S07 of docs/theory/03-signal-timing.md), written out here independently of src/signal.c. */
#include "../src/signal.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

/* S06: evenly spaced arrivals. The flows are 200 times those of a lane, so that single vehicles
 * hardly matter and the queue is close to the triangle of the derivation. */
static void test_uniform_delay(void)
{
    double err = 0, formula = 0;
    int compared = 0;
    for (int k = 0; k < 200; k++) {
        double cycle = uniform(30, 120), share = uniform(0.3, 0.7), s = 100;
        double q = s * share * uniform(0.3, 0.95), red = cycle * (1 - share);
        double want = red * red / (2 * cycle * (1 - q / s));
        formula = worse(formula, fabs(uniform_delay(cycle, share * cycle, q, s) / want - 1));
        double got = signal_delay(cycle, share * cycle, q, s, (long)(50 * q * cycle), 0);
        err = worse(err, fabs(got - want));
        compared++;
    }
    CHECK(compared == 200);
    CHECK_LE(formula, 1e-12);
    CHECK_LE(err, 0.05);
}

/* Poisson arrivals at a signal that is always green: an M/D/1 queue, mean wait x / (2 s (1 - x)). */
static void test_always_green(void)
{
    static const double loads[3] = {0.3, 0.6, 0.8};
    for (int k = 0; k < 3; k++) {
        double x = loads[k], s = 0.5;
        CHECK_REL(signal_delay(60, 60, x * s, s, 4000000, 7), x / (2 * s * (1 - x)), 0.02);
    }
}

/* The mean delay over two approaches whose greens share the cycle in proportion to their flows. */
static double intersection(double cycle, double lost, const double y[2])
{
    enum { CARS = 200000 };
    const double s = 0.5, sum = y[0] + y[1];
    double total = 0;
    for (int i = 0; i < 2; i++) {
        total += y[i] / sum * signal_delay(cycle, (cycle - lost) * y[i] / sum, y[i] * s, s, CARS,
                                           (uint64_t)(11 + i));
    }
    return total;
}

/* S07: the simulated delay over cycles from C0 / 2 to 2 C0 with the same arrivals. */
static void test_webster_cycle(void)
{
    static const struct {
        double lost, y[2];
    } cases[5] = {{8, {0.25, 0.25}}, {10, {0.3, 0.3}}, {10, {0.35, 0.35}}, {10, {0.4, 0.2}}, {12, {0.4, 0.4}}};
    for (int k = 0; k < 5; k++) {
        double lost = cases[k].lost, sum = cases[k].y[0] + cases[k].y[1];
        double c0 = (1.5 * lost + 5) / (1 - sum), best = INFINITY, at = NAN;
        int tried = 0;
        for (int i = 10; i <= 40; i++) {
            double cycle = c0 * i / 20;
            if (cycle > 1.05 * lost / (1 - sum)) {
                double d = intersection(cycle, lost, cases[k].y);
                tried++;
                if (!(d >= best)) { /* a NaN ends up in best and fails below */
                    best = d;
                    at = cycle;
                }
            }
        }
        double here = intersection(c0, lost, cases[k].y);
        printf("  L = %.0f s, Y = %.1f: C0 = %.1f s, delay %.3f s; least %.3f s at %.1f s (%d cycles)\n",
               lost, sum, c0, here, best, at, tried);
        CHECK_REL(webster_cycle(lost, sum), c0, 1e-12);
        CHECK(tried >= 25);
        CHECK(at >= 0.6 * c0 && at <= 1.5 * c0);
        CHECK_LE(here / best - 1, 0.10);
    }
}

static void test_signal_refuses(void)
{
    CHECK(isnan(uniform_delay(60, 0, 0.1, 0.5)) && isnan(uniform_delay(60, 70, 0.1, 0.5)) &&
          isnan(uniform_delay(60, 30, 0.3, 0.5)) && isnan(uniform_delay(60, 30, 0, 0.5)));
    CHECK(isnan(webster_cycle(0, 0.5)) && isnan(webster_cycle(10, 1)) && isnan(webster_cycle(10, 0)));
    CHECK(isnan(signal_delay(60, 30, 0.25, 0.5, 10, 1)) && isnan(signal_delay(60, 30, 0.1, 0.5, 0, 1)) &&
          isnan(signal_delay(60, NAN, 0.1, 0.5, 10, 1)));
    CHECK(signal_delay(60, 30, 0.1, 0.5, 10, 1) >= 0 && uniform_delay(60, 30, 0.25, 0.5) > 0);
}

int main(void)
{
    RUN(test_uniform_delay);
    RUN(test_always_green);
    RUN(test_webster_cycle);
    RUN(test_signal_refuses);
    CHECK_DONE();
}
