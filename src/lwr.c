/* The LWR traffic flow model: the Greenshields fundamental diagram and the Godunov scheme. */
#include "lwr.h"

#include <math.h>

static int good_road(Greenshields g)
{
    return isfinite(g.vf) && isfinite(g.kj) && g.vf > 0 && g.kj > 0;
}

static int good_density(Greenshields g, double k)
{
    return k >= 0 && k <= g.kj; /* false for NaN */
}

double greenshields_flow(Greenshields g, double k)
{
    if (!good_road(g) || !good_density(g, k)) {
        return NAN;
    }
    return g.vf * k * (1 - k / g.kj);
}

double greenshields_wave(Greenshields g, double k)
{
    if (!good_road(g) || !good_density(g, k)) {
        return NAN;
    }
    return g.vf * (1 - 2 * k / g.kj);
}

double godunov_flux(Greenshields g, double up, double down)
{
    if (!good_road(g) || !good_density(g, up) || !good_density(g, down)) {
        return NAN;
    }
    double kc = g.kj / 2, qmax = g.vf * g.kj / 4;
    double demand = up <= kc ? greenshields_flow(g, up) : qmax;
    double supply = down <= kc ? qmax : greenshields_flow(g, down);
    return demand <= supply ? demand : supply;
}

int lwr_godunov(Greenshields g, double dx, int n, double *k, double t, double cfl, double *in,
                double *out)
{
    if (!k || n < 1 || !good_road(g) || !isfinite(dx) || dx <= 0 || !isfinite(t) || t < 0 ||
        !(cfl > 0 && cfl <= 1)) {
        return -1;
    }
    for (int i = 0; i < n; i++) {
        if (!good_density(g, k[i])) {
            return -1;
        }
    }
    /* The fastest wave travels at vf, so dt = cfl dx / vf keeps every wave within one cell per
     * step; the steps are shortened equally so that they end exactly at t. */
    long steps = (long)ceil(t / (cfl * dx / g.vf));
    double dt = steps > 0 ? t / (double)steps : 0, entered = 0, left = 0;
    for (long s = 0; s < steps; s++) {
        double upstream = godunov_flux(g, k[0], k[0]); /* the open upstream end */
        entered += upstream * dt;
        for (int i = 0; i < n; i++) {
            double downstream = godunov_flux(g, k[i], i + 1 < n ? k[i + 1] : k[i]);
            k[i] -= dt / dx * (downstream - upstream);
            upstream = downstream;
        }
        left += upstream * dt;
    }
    if (in) {
        *in = entered;
    }
    if (out) {
        *out = left;
    }
    return 0;
}
