/* The hydraulic jump from the balance of momentum. */
#include "jump.h"

#include <math.h>

static const double GRAVITY = 9.80665; /* m/s^2 */

static int good_flow(double q, double y)
{
    return q > 0 && y > 0 && isfinite(q) && isfinite(y);
}

double momentum_function(double q, double y)
{
    return good_flow(q, y) ? q * q / (GRAVITY * y) + y * y / 2 : NAN;
}

double specific_energy(double q, double y)
{
    return good_flow(q, y) ? y + q * q / (2 * GRAVITY * y * y) : NAN;
}

double conjugate_depth(double q, double y)
{
    if (!good_flow(q, y)) {
        return NAN;
    }
    /* the momentum function falls down to the critical depth and grows above it */
    double critical = cbrt(q * q / GRAVITY), m = momentum_function(q, y);
    double inside = critical, outside = critical; /* M(inside) <= m <= M(outside) */
    do {
        outside = y < critical ? 2 * outside : outside / 2;
    } while (momentum_function(q, outside) < m);
    for (;;) { /* until no number lies between the two */
        double mid = inside + (outside - inside) / 2;
        if (mid == inside || mid == outside) {
            return mid;
        }
        if (momentum_function(q, mid) < m) {
            inside = mid;
        } else {
            outside = mid;
        }
    }
}

double belanger_ratio(double fr)
{
    return fr >= 0 && isfinite(fr) ? (sqrt(1 + 8 * fr * fr) - 1) / 2 : NAN;
}
