/* Open-channel flow: Manning's equation, normal depth and gradually varied flow. */
#include "channel.h"

#include <math.h>

static const double GRAVITY = 9.80665; /* m/s^2 */

static int good_channel(const Channel *c)
{
    return c && c->bottom >= 0 && c->side >= 0 && c->bottom + c->side > 0 && isfinite(c->bottom) &&
           isfinite(c->side) && c->n > 0 && isfinite(c->n) && c->slope > 0 && isfinite(c->slope);
}

static double section_area(const Channel *c, double y)
{
    return (c->bottom + c->side * y) * y;
}

double manning_flow(const Channel *channel, double y)
{
    if (!good_channel(channel) || !(y > 0) || !isfinite(y)) {
        return NAN;
    }
    double area = section_area(channel, y);
    double wetted = channel->bottom + 2 * y * sqrt(1 + channel->side * channel->side);
    return area * cbrt((area / wetted) * (area / wetted)) * sqrt(channel->slope) / channel->n;
}

double normal_depth(const Channel *channel, double q)
{
    if (!good_channel(channel) || !(q > 0) || !isfinite(q)) {
        return NAN;
    }
    double low = 1, high = 1;
    while (manning_flow(channel, low) > q) {
        low /= 2;
    }
    while (manning_flow(channel, high) < q) {
        high *= 2;
    }
    for (;;) { /* until no number lies between the two */
        double mid = low + (high - low) / 2;
        if (!(mid > low) || !(mid < high)) {
            return mid;
        }
        if (manning_flow(channel, mid) < q) {
            low = mid;
        } else {
            high = mid;
        }
    }
}

double froude_number(const Channel *channel, double q, double y)
{
    if (!good_channel(channel) || !(q > 0) || !(y > 0) || !isfinite(q) || !isfinite(y)) {
        return NAN;
    }
    double area = section_area(channel, y), top = channel->bottom + 2 * channel->side * y;
    return q / area * sqrt(top / (GRAVITY * area));
}

/* The change of depth per metre upstream; NaN unless the flow is subcritical. */
static double rise(const Channel *c, double q, double y)
{
    double fr = froude_number(c, q, y), ratio = q / manning_flow(c, y);
    return fr < 1 ? -c->slope * (1 - ratio * ratio) / (1 - fr * fr) : NAN;
}

double depth_upstream(const Channel *channel, double q, double y, double distance, int steps)
{
    if (!good_channel(channel) || !(distance >= 0) || !isfinite(distance) || steps < 1) {
        return NAN;
    }
    double h = distance / steps;
    for (int i = 0; i < steps; i++) {
        double k1 = rise(channel, q, y), k2 = rise(channel, q, y + h / 2 * k1);
        double k3 = rise(channel, q, y + h / 2 * k2), k4 = rise(channel, q, y + h * k3);
        y += h / 6 * (k1 + 2 * k2 + 2 * k3 + k4);
    }
    return y;
}
