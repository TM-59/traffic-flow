/* The intelligent driver model: a stub until the checks of tests/test_idm.c are in place. */
#include "idm.h"

#include <math.h>

double idm_acceleration(const Idm *p, double s, double v, double dv)
{
    (void)p;
    (void)s;
    (void)v;
    (void)dv;
    return NAN;
}

double idm_equilibrium_gap(const Idm *p, double v)
{
    (void)p;
    (void)v;
    return NAN;
}

int idm_decay(const Idm *p, double v, double rate[2])
{
    (void)p;
    (void)v;
    (void)rate;
    return -1;
}

int idm_platoon(const Idm *p, double vl, int n, double dt, long steps, double *gap, double *speed)
{
    (void)p;
    (void)vl;
    (void)n;
    (void)dt;
    (void)steps;
    (void)gap;
    (void)speed;
    return -1;
}
