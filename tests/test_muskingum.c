/* Muskingum routing against the exact solution of its storage equation and its frequency response
 * (S12-S13 of docs/theory/06-flood-routing.md). */
#include "../src/muskingum.h"
#include "check.h"
#include "helpers.h"

#include <math.h>
#include <stddef.h>

enum { MAXSTEPS = 40001 };

static double inflow[MAXSTEPS], outflow[MAXSTEPS];

/* The inflow (t / tp) e^(1 - t / tp), which peaks with 1 at tp. */
static double hydrograph(double tp, double t)
{
    return t / tp * exp(1 - t / tp);
}

/* The exact outflow for this inflow from a reach that starts empty. */
static double exact(double k, double x, double tp, double t)
{
    double a = 1 / (k * (1 - x)), r = 1 / tp, c = exp(1) / tp;
    double alpha = a * c * (1 + k * x * r) / (a - r), beta = -(a * k * x * c + alpha) / (a - r);
    return exp(-r * t) * (alpha * t + beta) - beta * exp(-a * t);
}

/* Route the hydrograph for 200 hours and return the largest error; store the peak of the outflow. */
static double route(double k, double x, double tp, double dt, double *peak)
{
    int n = (int)rint(200 / dt) + 1;
    double err = 0;
    *peak = 0;
    for (int i = 0; i < n; i++) {
        inflow[i] = hydrograph(tp, i * dt);
    }
    if (muskingum_route(k, x, dt, inflow, n, 0, outflow) != 0) {
        *peak = NAN;
        return NAN;
    }
    for (int i = 0; i < n; i++) {
        err = worse(err, fabs(outflow[i] - exact(k, x, tp, i * dt)));
        *peak = fmax(*peak, outflow[i]);
    }
    return err;
}

/* S12: the peak of the outflow and the whole hydrograph against the exact solution. */
static void test_peak_attenuation(void)
{
    static const struct {
        double k, x, tp;
    } cases[5] = {{12, 0.2, 24}, {12, 0, 24}, {24, 0.3, 18}, {6, 0.4, 10}, {30, 0.1, 12}};
    for (int j = 0; j < 5; j++) {
        double k = cases[j].k, x = cases[j].x, tp = cases[j].tp, want = 0, peak, half_peak;
        for (int i = 0; i <= 200000; i++) {
            want = fmax(want, exact(k, x, tp, 0.001 * i));
        }
        double err = route(k, x, tp, 0.1, &peak), half = route(k, x, tp, 0.05, &half_peak);
        printf("  K = %.0f h, x = %.1f, tp = %.0f h: peak %.6f, error ratio %.4f\n", k, x, tp, peak, err / half);
        CHECK_REL(1 - peak, 1 - want, 1e-3);
        CHECK(fabs(err / half - 4) <= 0.1); /* second order in dt */
    }
}

/* S12: what flows in and does not flow out is in storage, at every step and for any inflow. */
static void test_volume(void)
{
    double worst = 0, sums = 0;
    for (int r = 0; r < 200; r++) {
        double k = uniform(1, 50), x = uniform(0, 0.5), dt = uniform(0.1, 10), c[3], volume = 0;
        for (int i = 0; i < 200; i++) {
            inflow[i] = uniform(0, 1000);
        }
        int bad = muskingum_route(k, x, dt, inflow, 200, 500, outflow) | muskingum_coefficients(k, x, dt, c);
        sums = worse(sums, bad ? NAN : fabs(c[0] + c[1] + c[2] - 1));
        double stored = muskingum_storage(k, x, inflow[0], 500);
        for (int i = 1; i < 200; i++) {
            volume += dt * (inflow[i] + inflow[i - 1] - outflow[i] - outflow[i - 1]) / 2;
            double change = muskingum_storage(k, x, inflow[i], outflow[i]) - stored;
            worst = worse(worst, bad ? NAN : fabs(change - volume) / (1000 * (k + 200 * dt)));
        }
    }
    CHECK_LE(worst, 1e-12);
    CHECK_LE(sums, 1e-14);
}

/* S13: the outflow for a sine of 40 steps per period, after the start has died out. The method
 * replaces omega by (2 / dt) tan(omega dt / 2). */
static void test_sine_gain(void)
{
    enum { PERIOD = 40, N = 20000 };
    const double w = 2 * 3.14159265358979323846 / PERIOD;
    double err = 0, formula = 0;
    for (int r = 0; r < 100; r++) {
        double k = uniform(1, 100), x = r ? uniform(0, 0.5) : 0.5, cosine = 0, sine = 0;
        for (int i = 0; i < N; i++) {
            inflow[i] = 2 + sin(w * i);
        }
        int bad = muskingum_route(k, x, 1, inflow, N, 2, outflow);
        for (int i = N - PERIOD; i < N; i++) {
            cosine += 2.0 / PERIOD * outflow[i] * cos(w * i);
            sine += 2.0 / PERIOD * outflow[i] * sin(w * i);
        }
        double o = 2 * tan(w / 2), up = k * x * o, down = k * (1 - x) * o;
        double want = sqrt((1 + up * up) / (1 + down * down));
        err = worse(err, bad ? NAN : fabs(hypot(cosine, sine) - want));
        formula = worse(formula, fabs(muskingum_gain(k, x, o) - want));
    }
    CHECK_LE(err, 1e-10);
    CHECK_LE(formula, 1e-14);
    CHECK_REL(muskingum_gain(12, 0.5, 0.3), 1, 1e-15);
}

static void test_muskingum_refuses(void)
{
    double in[2] = {1, 1}, out[2], c[3];
    CHECK(muskingum_coefficients(0, 0.2, 1, c) == -1 && muskingum_coefficients(1, 0.6, 1, c) == -1 &&
          muskingum_coefficients(1, -0.1, 1, c) == -1 && muskingum_coefficients(1, 0.2, 0, c) == -1 &&
          muskingum_coefficients(1, 0.2, 1, NULL) == -1);
    CHECK(muskingum_route(1, 0.2, 1, in, 0, 1, out) == -1 && muskingum_route(1, 0.2, 1, NULL, 2, 1, out) == -1);
    CHECK(isnan(muskingum_gain(1, 0.6, 1)) && isnan(muskingum_gain(1, 0.2, -1)));
    CHECK(muskingum_route(1, 0.2, 1, in, 2, 1, out) == 0 && out[0] == 1 && fabs(out[1] - 1) <= 1e-15);
    /* no negative coefficient exactly when 2 k x <= dt <= 2 k (1 - x); here from 4 to 16 */
    CHECK(muskingum_coefficients(10, 0.2, 5, c) == 0 && c[0] > 0 && c[1] > 0 && c[2] > 0);
    CHECK(muskingum_coefficients(10, 0.2, 3, c) == 0 && c[0] < 0);
    CHECK(muskingum_coefficients(10, 0.2, 17, c) == 0 && c[2] < 0);
}

int main(void)
{
    RUN(test_peak_attenuation);
    RUN(test_volume);
    RUN(test_sine_gain);
    RUN(test_muskingum_refuses);
    CHECK_DONE();
}
