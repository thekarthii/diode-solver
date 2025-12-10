#include "diode.h"
#include <math.h>

void diode_init(Diode *d, double vf, double ron, double roff) {
    d->forward_voltage = vf;
    d->resistance_on = ron;
    d->resistance_off = roff;
    d->is_conducting = 0;
}

double diode_current(Diode *d, double v_anode, double v_cathode) {
    double v_diode = v_anode - v_cathode;
    double current;
    
    if (v_diode >= d->forward_voltage) {
        // Diode is conducting - use low resistance
        d->is_conducting = 1;
        // Current flows from anode to cathode (positive current)
        current = (v_diode - d->forward_voltage) / d->resistance_on;
    } else if (v_diode > 0) {
        // Transition region - smooth interpolation for numerical stability
        d->is_conducting = 0;
        double ratio = v_diode / d->forward_voltage;
        // Smooth transition using cubic interpolation
        double blend = ratio * ratio * (3.0 - 2.0 * ratio);
        double r_eff = d->resistance_off * (1.0 - blend) + d->resistance_on * blend;
        current = v_diode / r_eff;
    } else {
        // Diode is reverse biased - use high resistance
        d->is_conducting = 0;
        // Small reverse leakage current
        current = v_diode / d->resistance_off;
    }
    
    return current;
}

double diode_conductance(Diode *d, double v_anode, double v_cathode) {
    double v_diode = v_anode - v_cathode;
    
    if (v_diode >= d->forward_voltage) {
        return 1.0 / d->resistance_on;
    } else if (v_diode > 0) {
        // Smooth transition region
        double ratio = v_diode / d->forward_voltage;
        double blend = ratio * ratio * (3.0 - 2.0 * ratio);
        double r_eff = d->resistance_off * (1.0 - blend) + d->resistance_on * blend;
        return 1.0 / r_eff;
    } else {
        return 1.0 / d->resistance_off;
    }
}

int diode_is_on(Diode *d) {
    return d->is_conducting;
}
