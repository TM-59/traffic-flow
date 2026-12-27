/* Open-channel flow against Manning's equation and the backwater integral (S08-S09 of
 * docs/theory/04-open-channel.md), both written out here independently of src/channel.c. */
#include "../src/channel.h"
#include "check.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

static const double G = 9.80665;

/* Manning's equation from the section geometry. */
static double flow(Channel c, double y)
{
    double area = c.bottom * y + c.side * y * y, wetted = c.bottom + 2 * y * sqrt(1 + c.side * c.side);
    return area * pow(area / wetted, 2.0 / 3) * sqrt(c.slope) / c.n;
}

static Channel random_channel(void)
{
    return (Channel){uniform(0.5, 50), uniform(0, 3), uniform(0.01, 0.08), pow(10, uniform(-4.5, -2))};
}

/* S08: 500 random channels, and the two sections whose depth has a closed form. */
static void test_normal_depth(void)
{
    double forward = 0, residual = 0, back = 0, triangle = 0, wide = 0;
    for (int k = 0; k < 500; k++) {
        Channel c = random_channel();
        double y = pow(10, uniform(-1.5, 1.2)), q = flow(c, y);
        forward = worse(forward, fabs(manning_flow(&c, y) / q - 1));
        residual = worse(residual, fabs(flow(c, normal_depth(&c, q)) / q - 1));
        back = worse(back, fabs(normal_depth(&c, q) / y - 1));
        Channel v = {0, uniform(0.3, 3), c.n, c.slope};
        double z = v.side, r = q * c.n / sqrt(c.slope);
        double closed = pow(r * pow(2 * sqrt(1 + z * z), 2.0 / 3) / pow(z, 5.0 / 3), 3.0 / 8);
        triangle = worse(triangle, fabs(normal_depth(&v, q) / closed - 1));
        Channel w = {1e8, 0, c.n, c.slope};
        wide = worse(wide, fabs(normal_depth(&w, 1e8 * q) / pow(r, 3.0 / 5) - 1));
    }
    CHECK_LE(forward, 1e-12);
    CHECK_LE(residual, 1e-12);
    CHECK_LE(back, 1e-12);
    CHECK_LE(triangle, 1e-12);
    CHECK_LE(wide, 1e-5);
}

static double froude_squared(Channel c, double q, double y)
{
    double area = c.bottom * y + c.side * y * y, top = c.bottom + 2 * c.side * y;
    return q * q * top / (G * area * area * area);
}

/* S09: near the normal depth a small deviation decays by the factor e over the length
 * (1 - Fr^2) / (2 S (5 T / (3 A) - 2 P' / (3 P))) upstream. */
static void test_backwater_decay(void)
{
    double err = 0;
    int compared = 0;
    for (int k = 0; k < 500; k++) {
        Channel c = random_channel();
        double y = uniform(0.3, 5), q = flow(c, y), f = froude_squared(c, q, y);
        if (f < 0.64) {
            double root = 2 * sqrt(1 + c.side * c.side), area = c.bottom * y + c.side * y * y;
            double growth = 5.0 / 3 * (c.bottom + 2 * c.side * y) / area - 2.0 / 3 * root / (c.bottom + root * y);
            double length = (1 - f) / (2 * c.slope * growth);
            double left = depth_upstream(&c, q, y * (1 + 1e-6), length, 200) - y;
            err = worse(err, fabs(left / (1e-6 * y) * exp(1) - 1));
            compared++;
        }
    }
    printf("  %d subcritical channels\n", compared);
    CHECK(compared >= 200);
    CHECK_LE(err, 1e-4);
}

/* S09: behind a dam that raises the water to 1.5 or 3 times its normal depth, the distance between
 * two depths is the integral of (1 - Fr^2) / (S - Sf) over the depth. */
static void test_backwater_distance(void)
{
    static const Channel c = {10, 2, 0.03, 0.001};
    double yn = 2, q = flow(c, yn);
    for (int k = 0; k < 2; k++) {
        double dam = (k ? 3 : 1.5) * yn, away = 3000;
        double y = depth_upstream(&c, q, dam, away, 3000), h = (dam - y) / 2000, sum = 0;
        for (int i = 0; i <= 2000; i++) { /* Simpson's rule */
            double d = y + h * i, ratio = q / flow(c, d);
            double f = (1 - froude_squared(c, q, d)) / (c.slope * (1 - ratio * ratio));
            sum += (i == 0 || i == 2000 ? 1 : i % 2 ? 4 : 2) * f;
        }
        printf("  %.1f m at the dam, %.6f m at 3 km\n", dam, y);
        CHECK(y > yn && y < dam);
        CHECK_REL(sum * h / 3, away, 1e-6);
    }
}

static void test_channel_refuses(void)
{
    static const Channel good = {10, 2, 0.03, 0.001}, slot = {0, 0, 0.03, 0.001}, flat = {10, 2, 0.03, 0},
                         smooth = {10, 2, 0, 0.001}, steep = {10, 2, 0.01, 0.1};
    CHECK(isnan(manning_flow(&good, 0)) && isnan(manning_flow(&slot, 1)) && isnan(manning_flow(NULL, 1)));
    CHECK(isnan(normal_depth(&flat, 1)) && isnan(normal_depth(&smooth, 1)) && isnan(normal_depth(&good, 0)));
    CHECK(isnan(froude_number(&good, 0, 1)) && isnan(froude_number(&good, 1, 0)));
    CHECK(isnan(depth_upstream(&good, 1, 1, -1, 10)) && isnan(depth_upstream(&good, 1, 1, 1, 0)) &&
          isnan(depth_upstream(&steep, 100, 0.8, 1, 10))); /* supercritical */
    CHECK_REL(froude_number(&good, 30, 2), sqrt(froude_squared(good, 30, 2)), 1e-12);
}

int main(void)
{
    RUN(test_normal_depth);
    RUN(test_backwater_decay);
    RUN(test_backwater_distance);
    RUN(test_channel_refuses);
    CHECK_DONE();
}
