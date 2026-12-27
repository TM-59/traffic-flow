/* Flood routing through a river reach by the Muskingum method (docs/theory/06-flood-routing.md).
 * k is the travel time through the reach, x the weight of the inflow in the storage; k and dt share
 * one unit of time. */
#ifndef MUSKINGUM_H
#define MUSKINGUM_H

/* The coefficients c with out[i] = c[0] in[i] + c[1] in[i - 1] + c[2] out[i - 1]. They add up to 1,
 * and none is negative when 2 k x <= dt <= 2 k (1 - x). Returns 0, or -1 unless k > 0,
 * 0 <= x <= 1/2 and dt > 0. */
int muskingum_coefficients(double k, double x, double dt, double c[3]);

/* Route n inflows dt apart through the reach; first is the outflow at the time of in[0]. Returns 0,
 * or -1 for the same bad input or n < 1. */
int muskingum_route(double k, double x, double dt, const double *in, int n, double first, double *out);

/* The storage of the reach, k (x in + (1 - x) out). */
double muskingum_storage(double k, double x, double in, double out);

/* The factor by which the reach reduces an inflow that varies as a sine of angular frequency omega.
 * NaN unless k > 0, 0 <= x <= 1/2 and omega >= 0. */
double muskingum_gain(double k, double x, double omega);

#endif
