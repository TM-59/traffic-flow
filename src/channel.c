/* Open-channel flow: a stub until the checks of tests/test_channel.c are in place. */
#include "channel.h"

#include <math.h>

double manning_flow(const Channel *channel, double y)
{
    (void)channel;
    (void)y;
    return NAN;
}

double normal_depth(const Channel *channel, double q)
{
    (void)channel;
    (void)q;
    return NAN;
}

double froude_number(const Channel *channel, double q, double y)
{
    (void)channel;
    (void)q;
    (void)y;
    return NAN;
}

double depth_upstream(const Channel *channel, double q, double y, double distance, int steps)
{
    (void)channel;
    (void)q;
    (void)y;
    (void)distance;
    (void)steps;
    return NAN;
}
