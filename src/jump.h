/* The hydraulic jump in a level rectangular channel (docs/theory/05-hydraulic-jump.md). SI units:
 * depths in metres, flow per unit of width in m^2/s. */
#ifndef JUMP_H
#define JUMP_H

/* The momentum function q^2 / (g y) + y^2 / 2 of the flow q at the depth y, in m^2. NaN unless
 * q > 0 and y > 0. */
double momentum_function(double q, double y);

/* The specific energy y + q^2 / (2 g y^2), in metres. NaN unless q > 0 and y > 0. */
double specific_energy(double q, double y);

/* The other depth with the same momentum function, found numerically: the depth behind a jump for a
 * supercritical y, the depth ahead of it for a subcritical one. NaN unless q > 0 and y > 0. */
double conjugate_depth(double q, double y);

/* The Belanger equation: the ratio (sqrt(1 + 8 Fr^2) - 1) / 2 of the depths behind and ahead of a
 * jump for the Froude number fr ahead of it. NaN unless fr >= 0. */
double belanger_ratio(double fr);

#endif
