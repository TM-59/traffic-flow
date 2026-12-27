/* The Muskingum method for flood routing. */
#include "muskingum.h"

#include <math.h>

static int good_reach(double k, double x)
{
    return k > 0 && isfinite(k) && x >= 0 && x <= 0.5;
}

int muskingum_coefficients(double k, double x, double dt, double c[3])
{
    if (!good_reach(k, x) || !(dt > 0) || !isfinite(dt) || !c) {
        return -1;
    }
    double d = 2 * k * (1 - x) + dt;
    c[0] = (dt - 2 * k * x) / d;
    c[1] = (dt + 2 * k * x) / d;
    c[2] = (2 * k * (1 - x) - dt) / d;
    return 0;
}

int muskingum_route(double k, double x, double dt, const double *in, int n, double first, double *out)
{
    double c[3];
    if (!in || !out || n < 1 || muskingum_coefficients(k, x, dt, c) != 0) {
        return -1;
    }
    out[0] = first;
    for (int i = 1; i < n; i++) {
        out[i] = c[0] * in[i] + c[1] * in[i - 1] + c[2] * out[i - 1];
    }
    return 0;
}

double muskingum_storage(double k, double x, double in, double out)
{
    return k * (x * in + (1 - x) * out);
}

double muskingum_gain(double k, double x, double omega)
{
    if (!good_reach(k, x) || !(omega >= 0) || !isfinite(omega)) {
        return NAN;
    }
    return hypot(1, k * x * omega) / hypot(1, k * (1 - x) * omega);
}
