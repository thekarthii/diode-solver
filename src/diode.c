#include "diode.h"

/* Default resistance values for piecewise-linear model */
#define DEFAULT_R_ON    10.0      /* 10 ohms when conducting */
#define DEFAULT_R_OFF   1.0e9    /* 1 gigaohm when off */
#define DEFAULT_VF      0.7      /* Silicon diode forward voltage */

void diode_init_default(DiodeModel *diode)
{
    diode->v_forward = DEFAULT_VF;
    diode->r_on = DEFAULT_R_ON;
    diode->r_off = DEFAULT_R_OFF;
}

void diode_init(DiodeModel *diode, double v_forward)
{
    diode->v_forward = v_forward;
    diode->r_on = DEFAULT_R_ON;
    diode->r_off = DEFAULT_R_OFF;
}

double diode_current(const DiodeModel *diode, double voltage)
{
    if (voltage < diode->v_forward) {
        /* Reverse biased or below threshold - negligible current */
        return voltage / diode->r_off;
    }
    /* Forward biased - current flows */
    return (voltage - diode->v_forward) / diode->r_on;
}

double diode_resistance(const DiodeModel *diode, double voltage)
{
    if (voltage < diode->v_forward) {
        return diode->r_off;
    }
    return diode->r_on;
}
