/* The LWR traffic flow model with the Greenshields fundamental diagram (docs/theory/01-lwr.md). */
#ifndef LWR_H
#define LWR_H

/* A road: free-flow speed vf (km/h) and jam density kj (veh/km). */
typedef struct {
    double vf;
    double kj;
} Greenshields;

/* The flow q(k) = vf k (1 - k / kj) in veh/h. NaN when the road is not described by positive finite
 * numbers or k is outside [0, kj]. */
double greenshields_flow(Greenshields g, double k);

/* The wave speed q'(k) = vf (1 - 2 k / kj) in km/h. NaN under the same conditions. */
double greenshields_wave(Greenshields g, double k);

/* The Godunov flux between an upstream cell at density up and a downstream cell at density down:
 * the smaller of the demand of up and the supply of down. NaN under the same conditions. */
double godunov_flux(Greenshields g, double up, double down);

/* Advance the densities k[0..n-1] of n cells of length dx (km) by the time t (h) with the Godunov
 * scheme at Courant number cfl, the ends of the road open. When in or out is not NULL, it receives
 * the vehicles that entered through the upstream end or left through the downstream end during t.
 * Returns 0, or -1 when n < 1, dx is not a positive finite number, t is negative or not finite, cfl
 * is outside (0, 1], the road is not described by positive finite numbers, a density is outside
 * [0, kj] or k is NULL. */
int lwr_godunov(Greenshields g, double dx, int n, double *k, double t, double cfl, double *in,
                double *out);

#endif
