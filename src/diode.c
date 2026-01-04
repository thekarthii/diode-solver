#include "diode.h"
#include <math.h>

void diode_init(Diode *diode, double vf, double ron, double roff) {
    if (diode == NULL) {
        return;
    }
    diode->vf = vf;
    diode->ron = ron;
    diode->roff = roff;
    diode->state = DIODE_OFF;
}

void diode_init_default(Diode *diode) {
    diode_init(diode, DEFAULT_VF, DEFAULT_RON, DEFAULT_ROFF);
}

DiodeState diode_update_state(Diode *diode, double voltage) {
    if (diode == NULL) {
        return DIODE_OFF;
    }
    
    /* Add hysteresis to prevent oscillation at threshold */
    double threshold = diode->vf;
    if (diode->state == DIODE_ON) {
        threshold -= 0.01; /* Small hysteresis band */
    }
    
    if (voltage >= threshold) {
        diode->state = DIODE_ON;
    } else {
        diode->state = DIODE_OFF;
    }
    return diode->state;
}

double diode_get_resistance(const Diode *diode) {
    if (diode == NULL) {
        return DEFAULT_ROFF;
    }
    return (diode->state == DIODE_ON) ? diode->ron : diode->roff;
}

double diode_get_current(const Diode *diode, double voltage) {
    if (diode == NULL) {
        return 0.0;
    }
    
    double current;
    if (diode->state == DIODE_ON) {
        /* When on, current flows if voltage exceeds forward voltage */
        double effective_voltage = voltage - diode->vf;
        if (effective_voltage > 0.0) {
            current = effective_voltage / diode->ron;
        } else {
            /* Diode is on but voltage dropped below Vf - return small current */
            current = 0.0;
        }
    } else {
        /* When off, very small leakage current (can be negative for reverse bias) */
        if (voltage > 0.0) {
            current = voltage / diode->roff;
        } else {
            /* Reverse bias - limit reverse current */
            current = voltage / diode->roff;
            /* Clamp reverse current to prevent numerical issues */
            if (current < -1e-9) {
                current = -1e-9;
            }
        }
    }
    
    return current;
}

const char* diode_state_string(DiodeState state) {
    switch (state) {
        case DIODE_ON:
            return "ON";
        case DIODE_OFF:
            return "OFF";
        default:
            return "UNKNOWN";
    }
}
