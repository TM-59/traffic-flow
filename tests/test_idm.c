/* The intelligent driver model against its equilibrium gap and the linear theory of small
 * deviations (S04-S05 of docs/theory/02-car-following.md). The closed forms are written out here,
 * independently of src/idm.c. */
#include "../src/idm.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

enum { CARS = 10 };

static const Idm CAR = {120 / 3.6, 1.6, 2, 0.73, 1.67, 4};

static double equilibrium(const Idm *p, double v)
{
    return (p->s0 + v * p->T) / sqrt(1 - pow(v / p->v0, p->delta));
}

static Idm random_driver(void)
{
    Idm p = {uniform(15, 40), uniform(0.8, 2.5), uniform(1, 4), uniform(0.5, 2), uniform(1, 3), uniform(1, 6)};
    return p;
}

/* S04: the terms of the acceleration, and no acceleration at the equilibrium gap. */
static void test_idm_acceleration(void)
{
    double err = 0, rest = 0;
    for (int k = 0; k < 10000; k++) {
        Idm p = random_driver();
        double v = uniform(0, 0.98) * p.v0, s = uniform(3, 200), dv = uniform(-5, 5);
        double want = p.s0 + v * p.T + v * dv / (2 * sqrt(p.a * p.b));
        double f = p.a * (1 - pow(v / p.v0, p.delta) - want * want / (s * s));
        err = worse(err, fabs(idm_acceleration(&p, s, v, dv) - f) / (p.a * (1 + want * want / (s * s))));
        double se = idm_equilibrium_gap(&p, v);
        rest = worse(rest, fabs(se / equilibrium(&p, v) - 1));
        rest = worse(rest, fabs(idm_acceleration(&p, se, v, 0)) / p.a);
    }
    CHECK_LE(err, 1e-12);
    CHECK_LE(rest, 1e-12);
}

/* S04: ten cars start with random gaps and speeds behind a leader of constant speed and end at the
 * equilibrium gap. */
static void test_idm_reaches_equilibrium(void)
{
    static const double speeds[5] = {2, 10, 20, 25, 30};
    for (int k = 0; k < 5; k++) {
        double gap[CARS], speed[CARS], gerr = 0, verr = 0, want = equilibrium(&CAR, speeds[k]);
        for (int i = 0; i < CARS; i++) {
            gap[i] = want * uniform(0.8, 1.6);
            speed[i] = fmax(0, speeds[k] + uniform(-2, 2));
        }
        int rc = idm_platoon(&CAR, speeds[k], CARS, 0.05, 80000, gap, speed);
        for (int i = 0; i < CARS; i++) {
            gerr = worse(gerr, rc == 0 ? fabs(gap[i] - want) : NAN);
            verr = worse(verr, rc == 0 ? fabs(speed[i] - speeds[k]) : NAN);
        }
        printf("  leader at %.0f m/s: equilibrium gap %.6f m, first car %.6f m\n", speeds[k], want,
               gap[0]);
        CHECK(rc == 0);
        CHECK_LE(gerr, 1e-6);
        CHECK_LE(verr, 1e-6);
    }
}

/* S05: the decay rates from the partial derivatives, and a deviation of 1 mm against the solution of
 * the linear equation y'' + g y' + w y = 0 at 60 times. */
static void test_idm_decay(void)
{
    static const double speeds[4] = {1, 5, 15, 30};
    int real = 0, complex_ = 0;
    for (int k = 0; k < 4; k++) {
        double v = speeds[k], s = equilibrium(&CAR, v), h = 1e-5, rate[2] = {NAN, NAN}, err = 0;
        /* central differences of the model written out above */
        double w = 2 * CAR.a * pow(CAR.s0 + v * CAR.T, 2) / pow(s, 3);
        double up = CAR.s0 + (v + h) * CAR.T + (v + h) * h / (2 * sqrt(CAR.a * CAR.b));
        double dn = CAR.s0 + (v - h) * CAR.T - (v - h) * h / (2 * sqrt(CAR.a * CAR.b));
        double g = -(CAR.a * (1 - pow((v + h) / CAR.v0, 4) - up * up / (s * s)) -
                     CAR.a * (1 - pow((v - h) / CAR.v0, 4) - dn * dn / (s * s))) / (2 * h);
        double disc = g * g / 4 - w, root = sqrt(fabs(disc)), eps = 1e-3;
        int n = idm_decay(&CAR, v, rate);
        printf("  v = %.0f m/s: %d real rates, %.6f and %.6f 1/s\n", v, n, rate[0], rate[1]);
        CHECK(n == (disc >= 0 ? 2 : 0));
        CHECK_REL(rate[0], disc >= 0 ? g / 2 - root : g / 2, 1e-7);
        CHECK_REL(rate[1], disc >= 0 ? g / 2 + root : root, 1e-7);
        real += n == 2;
        complex_ += n == 0;
        double gap = s + eps, speed = v;
        for (int i = 1; i <= 60; i++) {
            if (idm_platoon(&CAR, v, 1, 0.01, 100, &gap, &speed) != 0) {
                gap = NAN;
            }
            double t = i, r = g / 2;
            double y = disc >= 0 ? exp(-r * t) * (cosh(root * t) + r / root * sinh(root * t))
                                 : exp(-r * t) * (cos(root * t) + r / root * sin(root * t));
            err = worse(err, fabs((gap - s) / eps - y));
        }
        CHECK_LE(err, 1e-3);
    }
    CHECK(real > 0);
    printf("  %d speeds with real rates, %d with complex ones\n", real, complex_);
}

static void test_idm_refuses(void)
{
    Idm bad = CAR;
    double gap = 30, speed = 10, rate[2], none = 0;
    bad.a = 0;
    CHECK(isnan(idm_acceleration(&bad, 10, 10, 0)) && isnan(idm_acceleration(&CAR, 0, 10, 0)) &&
          isnan(idm_acceleration(&CAR, 10, -1, 0)));
    CHECK(isnan(idm_equilibrium_gap(&CAR, CAR.v0)) && isnan(idm_equilibrium_gap(&CAR, -1)) &&
          isnan(idm_equilibrium_gap(&bad, 10)));
    CHECK(idm_decay(&CAR, 0, rate) == -1 && idm_decay(&CAR, 40, rate) == -1);
    CHECK(idm_platoon(&CAR, 10, 0, 0.1, 1, &gap, &speed) == -1 &&
          idm_platoon(&CAR, 10, 1, 0, 1, &gap, &speed) == -1 &&
          idm_platoon(&CAR, 10, 1, 0.1, 1, &none, &speed) == -1 &&
          idm_platoon(&CAR, -1, 1, 0.1, 1, &gap, &speed) == -1);
    CHECK(idm_platoon(&CAR, 10, 1, 0.1, 1, &gap, &speed) == 0 && isfinite(gap));
}

int main(void)
{
    RUN(test_idm_acceleration);
    RUN(test_idm_reaches_equilibrium);
    RUN(test_idm_decay);
    RUN(test_idm_refuses);
    CHECK_DONE();
}
