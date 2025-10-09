#ifndef CIRCUIT_H
#define CIRCUIT_H

#include "diode.h"

/**
 * RC-Diode circuit parameters
 * 
 * Circuit topology:
 *     R
 * Vin ---/\/\/\---+----->|----+
 *                |    Diode  |
 *               === C       GND
 *                |
 *               GND
 */
typedef struct {
    double resistance;    /* Series resistance (ohms) */
    double capacitance;   /* Capacitance (farads) */
    double v_input;       /* Input voltage (volts) */
    DiodeModel diode;     /* Diode model */
} Circuit;

/**
 * Simulation state variables
 */
typedef struct {
    double v_capacitor;   /* Voltage across capacitor */
    double v_diode;       /* Voltage across diode */
    double i_resistor;    /* Current through resistor */
    double i_diode;       /* Current through diode */
    double time;          /* Current simulation time */
} SimState;

/**
 * Simulation parameters
 */
typedef struct {
    double dt;            /* Time step (seconds) */
    double t_end;         /* End time (seconds) */
    int max_iterations;   /* Max Newton-Raphson iterations per step */
    double tolerance;     /* Convergence tolerance (volts) */
} SimParams;

/**
 * Initialize circuit with given parameters
 */
void circuit_init(Circuit *ckt, double r, double c, double v_in, double v_diode);

/**
 * Initialize simulation state (all zeros)
 */
void sim_state_init(SimState *state);

/**
 * Initialize simulation parameters with defaults
 */
void sim_params_init(SimParams *params, double dt, double t_end);

/**
 * Perform one time step of transient simulation
 * Uses iterative nodal analysis to handle diode nonlinearity
 * Returns number of iterations used (negative if failed to converge)
 */
int circuit_step(const Circuit *ckt, const SimParams *params, SimState *state);

#endif /* CIRCUIT_H */
