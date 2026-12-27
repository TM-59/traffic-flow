/* Traffic signals: a stub until the checks of tests/test_signal.c are in place. */
#include "signal.h"

#include <math.h>

double uniform_delay(double cycle, double green, double q, double s)
{
    (void)cycle;
    (void)green;
    (void)q;
    (void)s;
    return NAN;
}

double webster_cycle(double lost, double y)
{
    (void)lost;
    (void)y;
    return NAN;
}

double signal_delay(double cycle, double green, double q, double s, long cars, uint64_t seed)
{
    (void)cycle;
    (void)green;
    (void)q;
    (void)s;
    (void)cars;
    (void)seed;
    return NAN;
}
