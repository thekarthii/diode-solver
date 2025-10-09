#ifndef DIODE_H
#define DIODE_H

/**
 * Piecewise-linear diode model parameters
 */
typedef struct {
    double v_forward;    /* Forward voltage threshold (typically 0.6-0.7V for Si) */
    double r_on;         /* On-state resistance (small, e.g., 10 ohms) */
    double r_off;        /* Off-state resistance (very large, e.g., 1e9 ohms) */
} DiodeModel;

/**
 * Initialize a diode model with default silicon diode parameters
 */
void diode_init_default(DiodeModel *diode);

/**
 * Initialize a diode model with custom forward voltage
 */
void diode_init(DiodeModel *diode, double v_forward);

/**
 * Compute diode current given voltage across diode (anode to cathode)
 * Uses piecewise-linear approximation:
 *   I = 0 for V < Vf
 *   I = (V - Vf) / R_on for V >= Vf
 */
double diode_current(const DiodeModel *diode, double voltage);

/**
 * Get effective diode resistance for nodal analysis
 * Returns R_off when reverse biased, R_on when forward biased
 */
double diode_resistance(const DiodeModel *diode, double voltage);

#endif /* DIODE_H */
