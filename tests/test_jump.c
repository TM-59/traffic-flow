/* The hydraulic jump against the Belanger equation and the energy loss (S10-S11 of
 * docs/theory/05-hydraulic-jump.md), written out here independently of src/jump.c. */
#include "../src/jump.h"
#include "check.h"
#include "helpers.h"

#include <math.h>

static const double G = 9.80665;

/* S10: 1000 jumps with Froude numbers from 1.1 to 20. */
static void test_conjugate_depth(void)
{
    double err = 0, formula = 0, back = 0, balance = 0;
    for (int k = 0; k < 1000; k++) {
        double fr = 1.1 * pow(20 / 1.1, uniform(0, 1)), y1 = pow(10, uniform(-2, 0.5));
        double q = fr * sqrt(G * y1 * y1 * y1), want = (sqrt(1 + 8 * fr * fr) - 1) / 2;
        double y2 = conjugate_depth(q, y1);
        err = worse(err, fabs(y2 / y1 / want - 1));
        formula = worse(formula, fabs(belanger_ratio(fr) / want - 1));
        back = worse(back, fabs(conjugate_depth(q, y2) / y1 - 1));
        /* force on the water between the two sections against its change of momentum, per density */
        double force = G * (y1 * y1 - y2 * y2) / 2, change = q * (q / y2 - q / y1);
        balance = worse(balance, fabs(force / change - 1));
    }
    CHECK_LE(err, 1e-12);
    CHECK_LE(formula, 1e-14);
    CHECK_LE(back, 1e-11);
    CHECK_LE(balance, 1e-11);
}

/* S11: the energy lost, (y2 - y1)^3 / (4 y1 y2), from the specific energies of the two depths. */
static void test_energy_loss(void)
{
    double err = 0;
    int lost = 0;
    for (int k = 0; k < 1000; k++) {
        double fr = 1.1 * pow(20 / 1.1, uniform(0, 1)), y1 = pow(10, uniform(-2, 0.5));
        double q = fr * sqrt(G * y1 * y1 * y1), y2 = conjugate_depth(q, y1);
        double before = specific_energy(q, y1), loss = before - specific_energy(q, y2);
        err = worse(err, fabs(loss - pow(y2 - y1, 3) / (4 * y1 * y2)) / before);
        lost += loss > 0;
        if (k == 0) {
            CHECK_REL(before, y1 * (1 + fr * fr / 2), 1e-14);
        }
    }
    CHECK_LE(err, 1e-12);
    CHECK(lost == 1000);
    /* by hand: Fr = 3 gives y2 / y1 = (sqrt(73) - 1) / 2 = 3.7720 */
    CHECK(fabs(conjugate_depth(3 * sqrt(G), 1) - 3.7720) <= 5e-5);
}

static void test_jump_refuses(void)
{
    CHECK(isnan(conjugate_depth(0, 1)) && isnan(conjugate_depth(1, 0)) && isnan(conjugate_depth(NAN, 1)));
    CHECK(isnan(momentum_function(1, -1)) && isnan(specific_energy(-1, 1)) && isnan(belanger_ratio(-1)));
    /* at the critical depth there is no jump */
    CHECK_REL(conjugate_depth(sqrt(G), 1), 1, 1e-6);
    CHECK_REL(belanger_ratio(1), 1, 1e-15);
}

int main(void)
{
    RUN(test_conjugate_depth);
    RUN(test_energy_loss);
    RUN(test_jump_refuses);
    CHECK_DONE();
}
