#ifndef TRANSIENT_H
#define TRANSIENT_H

#include "circuit.h"

/* Transient simulation parameters */
typedef struct {
    double t_start;      /* Start time (seconds) */
    double t_end;        /* End time (seconds) */
    double dt;           /* Time step (seconds) */
    double v_source;     /* Source voltage amplitude */
    double frequency;    /* Source frequency (Hz), 0 for DC */
} TransientParams;

/* Simulation state at a given time point */
typedef struct {
    double time;
    double v_node;       /* Voltage at the circuit node */
    double i_diode;      /* Current through diode */
    double i_capacitor;  /* Current through capacitor */
    double v_capacitor;  /* Voltage across capacitor */
} SimulationState;

/* Results container for entire simulation */
typedef struct {
    SimulationState *states;
    int num_points;
    int capacity;
} SimulationResults;

/* Initialize simulation results container */
SimulationResults *transient_results_create(int initial_capacity);

/* Free simulation results */
void transient_results_free(SimulationResults *results);

/* Add a state to results (grows if needed) */
int transient_results_add(SimulationResults *results, const SimulationState *state);

/* Run transient simulation using forward Euler integration */
SimulationResults *transient_simulate(const Circuit *circuit, 
                                       const TransientParams *params);

/* Calculate source voltage at given time */
double transient_source_voltage(const TransientParams *params, double time);

#endif /* TRANSIENT_H */
