/* The LWR traffic flow model against the Greenshields fundamental diagram, the shock speed and the
 * rarefaction fan (S01-S03 of docs/theory/01-lwr.md). The closed forms are written out here,
 * independently of src/lwr.c. */
#include "../src/lwr.h"
#include "check.h"

#include <math.h>

enum { MAXN = 1600, SAMPLES = 91 };

static const Greenshields road = {100.0, 120.0};
static const double LENGTH = 20.0, X0 = 10.0, CFL = 0.9;

/* The larger of m and d, and NaN when either is NaN (fmax would drop it and let a NaN pass). */
static double worse(double m, double d)
{
    return (isnan(m) || isnan(d)) ? NAN : (d <= m ? m : d);
}

/* The flow of the test road, written out. */
static double flow(double k)
{
    return 100.0 * k * (1 - k / 120.0);
}

static double vehicles(const double *k, int n, double dx)
{
    double sum = 0;
    for (int i = 0; i < n; i++) {
        sum += k[i] * dx;
    }
    return sum;
}

/* The position where the density first rises through level, between cell centres; NaN if never. */
static double crossing(const double *k, int n, double dx, double level)
{
    for (int i = 0; i + 1 < n; i++) {
        if (k[i] < level && k[i + 1] >= level) {
            return (i + 0.5) * dx + dx * (level - k[i]) / (k[i + 1] - k[i]);
        }
    }
    return NAN;
}

/* S01: the parabola, its capacity, the wave speed and uniform flow. */
static void test_fundamental_diagram(void)
{
    const double qmax = 100.0 * 120.0 / 4;
    double ferr = 0, werr = 0, best = -1, at = NAN;
    for (int i = 0; i <= 1200; i++) {
        double k = 120.0 * i / 1200, q = greenshields_flow(road, k), want = flow(k);
        ferr = worse(ferr, want != 0 ? fabs(q - want) / want : fabs(q) / qmax);
        double h = 1e-3, slope = (flow(k + h) - flow(k - h)) / (2 * h);
        werr = worse(werr, fabs(greenshields_wave(road, k) - slope) / road.vf);
    }
    for (int i = 0; i <= 12000; i++) {
        double k = 120.0 * i / 12000, q = greenshields_flow(road, k);
        if (q > best) {
            best = q;
            at = k;
        }
    }
    CHECK_LE(ferr, 1e-12);
    CHECK_REL(best, qmax, 1e-12);
    CHECK_LE(fabs(at - 60.0), 120.0 / 12000);
    CHECK_LE(werr, 1e-6);

    static const double levels[3] = {15, 60, 100};
    static double k[200];
    int solved = 0;
    for (int c = 0; c < 3; c++) {
        double in = NAN, out = NAN, t = 0.1;
        for (int i = 0; i < 200; i++) {
            k[i] = levels[c];
        }
        int rc = lwr_godunov(road, LENGTH / 200, 200, k, t, CFL, &in, &out);
        double kerr = rc == 0 ? 0 : NAN;
        for (int i = 0; i < 200; i++) {
            kerr = worse(kerr, fabs(k[i] - levels[c]) / levels[c]);
        }
        printf("  uniform road at %g veh/km: q(k) t = %.6f vehicles\n", levels[c], flow(levels[c]) * t);
        CHECK_LE(kerr, 1e-12);
        CHECK_REL(in, flow(levels[c]) * t, 1e-12);
        CHECK_REL(out, flow(levels[c]) * t, 1e-12);
        solved += rc == 0 && isfinite(in) && isfinite(out);
    }
    CHECK(solved == 3);
}

/* S02: three shocks on three grids move at (q2 - q1) / (k2 - k1) and conserve vehicles. */
static void test_shock_speed(void)
{
    static const double cases[3][2] = {{20, 60}, {30, 110}, {50, 100}};
    static const int grids[3] = {400, 800, 1600};
    static double k[MAXN];
    int solved = 0;
    for (int c = 0; c < 3; c++) {
        double k1 = cases[c][0], k2 = cases[c][1], s = (flow(k2) - flow(k1)) / (k2 - k1);
        double mid = (k1 + k2) / 2;
        printf("  %g -> %g veh/km: s = %.6f km/h\n", k1, k2, s);
        for (int g = 0; g < 3; g++) {
            int n = grids[g], found = 0, ok = 1;
            double dx = LENGTH / n, now = 0, in = 0, out = 0, dev = 0;
            double st = 0, sx = 0, stt = 0, stx = 0;
            for (int i = 0; i < n; i++) {
                k[i] = (i + 0.5) * dx < X0 ? k1 : k2;
            }
            double start = vehicles(k, n, dx);
            for (int j = 0; j < SAMPLES; j++) {
                double t = 0.02 + 0.002 * j, a = NAN, b = NAN;
                ok = ok && lwr_godunov(road, dx, n, k, t - now, CFL, &a, &b) == 0;
                now = t;
                in += a;
                out += b;
                double x = ok ? crossing(k, n, dx, mid) : NAN;
                found += isfinite(x) != 0;
                dev = worse(dev, fabs(x - (X0 + s * t)) / dx);
                st += t;
                sx += x;
                stt += t * t;
                stx += t * x;
            }
            double fit = (SAMPLES * stx - st * sx) / (SAMPLES * stt - st * st);
            double cons = fabs(vehicles(k, n, dx) - (start + in - out)) / start;
            printf("  %d cells, %d of %d crossings found\n", n, found, SAMPLES);
            CHECK_REL(fit, s, 0.01);
            CHECK_LE(dev, 3);
            CHECK_LE(cons, 1e-10);
            solved += ok && found == SAMPLES;
        }
    }
    CHECK(solved == 9);
}

/* S03: a queue at jam density released at X0 spreads into the fan (kj/2)(1 - (x - X0)/(vf t)). */
static void test_rarefaction_fan(void)
{
    static const int grids[3] = {400, 800, 1600};
    static double k[MAXN];
    const double t = 0.08, scale = 120.0 * 2 * 100.0 * t;
    double err[3];
    int solved = 0;
    for (int g = 0; g < 3; g++) {
        int n = grids[g];
        double dx = LENGTH / n, in = NAN, out = NAN;
        for (int i = 0; i < n; i++) {
            k[i] = (i + 0.5) * dx < X0 ? 120.0 : 0.0;
        }
        double start = vehicles(k, n, dx);
        int rc = lwr_godunov(road, dx, n, k, t, CFL, &in, &out);
        double l1 = rc == 0 ? 0 : NAN;
        for (int i = 0; i < n; i++) {
            double xi = ((i + 0.5) * dx - X0) / t;
            double want = xi <= -100 ? 120.0 : (xi >= 100 ? 0.0 : 60.0 * (1 - xi / 100.0));
            l1 += fabs(k[i] - want) * dx;
        }
        err[g] = l1 / scale;
        double cons = fabs(vehicles(k, n, dx) - (start + in - out)) / start;
        printf("  %d cells\n", n);
        CHECK_LE(err[g], 0.01);
        CHECK_LE(cons, 1e-12);
        solved += rc == 0 && isfinite(in) && isfinite(out);
    }
    CHECK(err[1] < err[0] && err[2] < err[1]);
    CHECK(solved == 3);
}

/* Bad input is refused, and the refusals count only together with a good run being solved. */
static void test_rejects_bad_input(void)
{
    double k[4] = {10, 20, 30, 40}, in, out;
    const Greenshields slow = {0, 120}, odd = {100, NAN};
    int refused = 0, bad = 0;
#define BAD(call)                                                                                  \
    do {                                                                                           \
        bad++;                                                                                     \
        refused += (call) == -1;                                                                   \
    } while (0)
    BAD(lwr_godunov(road, 0.1, 0, k, 0.01, CFL, &in, &out));
    BAD(lwr_godunov(road, 0, 4, k, 0.01, CFL, &in, &out));
    BAD(lwr_godunov(road, 0.1, 4, k, -0.01, CFL, &in, &out));
    BAD(lwr_godunov(road, 0.1, 4, k, 0.01, 0, &in, &out));
    BAD(lwr_godunov(road, 0.1, 4, k, 0.01, 1.5, &in, &out));
    BAD(lwr_godunov(slow, 0.1, 4, k, 0.01, CFL, &in, &out));
    BAD(lwr_godunov(odd, 0.1, 4, k, 0.01, CFL, &in, &out));
    k[3] = -1;
    BAD(lwr_godunov(road, 0.1, 4, k, 0.01, CFL, &in, &out));
    k[3] = 121;
    BAD(lwr_godunov(road, 0.1, 4, k, 0.01, CFL, &in, &out));
    BAD(lwr_godunov(road, 0.1, 4, NULL, 0.01, CFL, &in, &out));
#undef BAD
    k[3] = 40;
    in = out = NAN;
    int solved = lwr_godunov(road, 0.1, 4, k, 0.01, CFL, &in, &out) == 0 && isfinite(in) &&
                 isfinite(out);
    printf("  %d of %d bad calls refused, %d of 1 good call solved\n", refused, bad, solved);
    CHECK(refused == bad && bad == 10 && solved == 1);
}

int main(void)
{
    RUN(test_fundamental_diagram);
    RUN(test_shock_speed);
    RUN(test_rarefaction_fan);
    RUN(test_rejects_bad_input);
    CHECK_DONE();
}
