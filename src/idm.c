/* The intelligent driver model of car following. */
#include "idm.h"

#include <math.h>
#include <stddef.h>

enum { MAXCARS = 256 };

static int good_driver(const Idm *p)
{
    return p && isfinite(p->v0) && isfinite(p->T) && isfinite(p->s0) && isfinite(p->a) &&
           isfinite(p->b) && isfinite(p->delta) && p->v0 > 0 && p->T > 0 && p->s0 > 0 && p->a > 0 &&
           p->b > 0 && p->delta > 0;
}

/* The acceleration without the checks. */
static double accelerate(const Idm *p, double s, double v, double dv)
{
    double want = p->s0 + v * p->T + v * dv / (2 * sqrt(p->a * p->b));
    return p->a * (1 - pow(v / p->v0, p->delta) - (want / s) * (want / s));
}

double idm_acceleration(const Idm *p, double s, double v, double dv)
{
    if (!good_driver(p) || !(s > 0) || !(v >= 0)) {
        return NAN;
    }
    return accelerate(p, s, v, dv);
}

double idm_equilibrium_gap(const Idm *p, double v)
{
    if (!good_driver(p) || !(v >= 0) || !(v < p->v0)) {
        return NAN;
    }
    return (p->s0 + v * p->T) / sqrt(1 - pow(v / p->v0, p->delta));
}

int idm_decay(const Idm *p, double v, double rate[2])
{
    double s = idm_equilibrium_gap(p, v);
    if (!rate || isnan(s) || v == 0) {
        return -1;
    }
    double star = p->s0 + v * p->T;
    double w = 2 * p->a * star * star / (s * s * s);
    double g = p->a * (p->delta * pow(v / p->v0, p->delta) / v + 2 * star * p->T / (s * s)) +
               star * v / (s * s) * sqrt(p->a / p->b);
    double disc = g * g / 4 - w;
    if (disc < 0) {
        rate[0] = g / 2;
        rate[1] = sqrt(-disc);
        return 0;
    }
    rate[1] = g / 2 + sqrt(disc);
    rate[0] = w / rate[1]; /* the product of the rates is w; no cancellation */
    return 2;
}

/* The time derivatives of the gaps and speeds. Returns -1 when two cars touch. */
static int derivatives(const Idm *p, double vl, int n, const double *gap, const double *speed,
                       double *dgap, double *dspeed)
{
    for (int i = 0; i < n; i++) {
        double front = i ? speed[i - 1] : vl;
        if (!(gap[i] > 0)) {
            return -1;
        }
        double v = speed[i] > 0 ? speed[i] : 0;
        dgap[i] = front - speed[i];
        dspeed[i] = accelerate(p, gap[i], v, v - front);
    }
    return 0;
}

int idm_platoon(const Idm *p, double vl, int n, double dt, long steps, double *gap, double *speed)
{
    if (!good_driver(p) || !(vl >= 0) || !isfinite(vl) || n < 1 || n > MAXCARS || !(dt > 0) ||
        !isfinite(dt) || steps < 0 || !gap || !speed) {
        return -1;
    }
    for (int i = 0; i < n; i++) {
        if (!(gap[i] > 0) || !(speed[i] >= 0)) {
            return -1;
        }
    }
    double kg[4][MAXCARS], kv[4][MAXCARS], g[MAXCARS], v[MAXCARS];
    static const double at[4] = {0, 0.5, 0.5, 1};
    for (long k = 0; k < steps; k++) {
        for (int m = 0; m < 4; m++) {
            for (int i = 0; i < n; i++) {
                g[i] = gap[i] + (m ? at[m] * dt * kg[m - 1][i] : 0);
                v[i] = speed[i] + (m ? at[m] * dt * kv[m - 1][i] : 0);
            }
            if (derivatives(p, vl, n, g, v, kg[m], kv[m]) != 0) {
                return -1;
            }
        }
        for (int i = 0; i < n; i++) {
            gap[i] += dt / 6 * (kg[0][i] + 2 * kg[1][i] + 2 * kg[2][i] + kg[3][i]);
            speed[i] += dt / 6 * (kv[0][i] + 2 * kv[1][i] + 2 * kv[2][i] + kv[3][i]);
            if (speed[i] < 0) {
                speed[i] = 0;
            }
        }
    }
    return 0;
}
