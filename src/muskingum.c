/* The Muskingum method: a stub until the checks of tests/test_muskingum.c are in place. */
#include "muskingum.h"

#include <math.h>

int muskingum_coefficients(double k, double x, double dt, double c[3])
{
    (void)k;
    (void)x;
    (void)dt;
    (void)c;
    return -1;
}

int muskingum_route(double k, double x, double dt, const double *in, int n, double first, double *out)
{
    (void)k;
    (void)x;
    (void)dt;
    (void)in;
    (void)n;
    (void)first;
    (void)out;
    return -1;
}

double muskingum_storage(double k, double x, double in, double out)
{
    (void)k;
    (void)x;
    (void)in;
    (void)out;
    return NAN;
}

double muskingum_gain(double k, double x, double omega)
{
    (void)k;
    (void)x;
    (void)omega;
    return NAN;
}
