/* The intelligent driver model of car following (docs/theory/02-car-following.md). SI units. */
#ifndef IDM_H
#define IDM_H

typedef struct {
    double v0;    /* desired speed (m/s) */
    double T;     /* time headway (s) */
    double s0;    /* gap at standstill (m) */
    double a;     /* maximum acceleration (m/s^2) */
    double b;     /* comfortable deceleration (m/s^2) */
    double delta; /* acceleration exponent */
} Idm;

/* The acceleration of a car at speed v with the gap s to the car in front, which it approaches at
 * the speed dv = v - v_front. NaN when s <= 0, v < 0 or a parameter is not a positive number. */
double idm_acceleration(const Idm *p, double s, double v, double dv);

/* The gap at which a car following at the constant speed v neither accelerates nor brakes. NaN
 * unless 0 <= v < v0. */
double idm_equilibrium_gap(const Idm *p, double v);

/* The two rates r1, r2 at which a small deviation of the gap from equilibrium at speed v decays
 * behind a leader of constant speed: the deviation is a sum of exp(-r1 t) and exp(-r2 t), or
 * exp(-re t) times a sine of frequency im when they are complex. Returns the number of real rates (2 or 0), storing
 * r1 <= r2 or re, im; -1 for input idm_equilibrium_gap refuses and for v = 0. */
int idm_decay(const Idm *p, double v, double rate[2]);

/* Integrate n cars behind a leader of constant speed vl by the fourth-order Runge-Kutta method:
 * steps steps of dt seconds. gap[i] and speed[i] of car i (car 0 follows the leader) are replaced by
 * their final values. Returns 0, or -1 for bad input or when two cars touch. */
int idm_platoon(const Idm *p, double vl, int n, double dt, long steps, double *gap, double *speed);

#endif
