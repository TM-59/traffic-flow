/* Steady flow in an open channel with a trapezoidal section (docs/theory/04-open-channel.md).
 * SI units: metres and cubic metres per second. */
#ifndef CHANNEL_H
#define CHANNEL_H

typedef struct {
    double bottom; /* width of the bottom, >= 0 */
    double side;   /* horizontal run of the sides per unit of height, >= 0; 0 for vertical sides */
    double n;      /* Manning's roughness coefficient, s / m^(1/3), > 0 */
    double slope;  /* fall of the bottom per unit of length, > 0 */
} Channel;

/* The flow at the uniform depth y by Manning's equation. NaN for a bad channel (one with neither a
 * bottom nor sloping sides is bad too) or unless y > 0. */
double manning_flow(const Channel *channel, double y);

/* The depth at which the flow q is uniform. NaN for a bad channel or unless q > 0. */
double normal_depth(const Channel *channel, double q);

/* The Froude number of the flow q at the depth y. NaN for a bad channel or unless q > 0, y > 0. */
double froude_number(const Channel *channel, double q, double y);

/* The depth a distance upstream of a section where the flow q has the depth y, for gradually varied
 * subcritical flow, by steps Runge-Kutta steps. NaN for bad input or when the flow becomes
 * critical. */
double depth_upstream(const Channel *channel, double q, double y, double distance, int steps);

#endif
