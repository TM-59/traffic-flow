/* The LWR traffic flow model. Not yet implemented: every function refuses its input. */
#include "lwr.h"

#include <math.h>

double greenshields_flow(Greenshields g, double k)
{
    (void)g;
    (void)k;
    return NAN;
}

double greenshields_wave(Greenshields g, double k)
{
    (void)g;
    (void)k;
    return NAN;
}

double godunov_flux(Greenshields g, double up, double down)
{
    (void)g;
    (void)up;
    (void)down;
    return NAN;
}

int lwr_godunov(Greenshields g, double dx, int n, double *k, double t, double cfl, double *in,
                double *out)
{
    (void)g;
    (void)dx;
    (void)n;
    (void)k;
    (void)t;
    (void)cfl;
    (void)in;
    (void)out;
    return -1;
}
