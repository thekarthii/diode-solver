#ifndef SOLVER_H
#define SOLVER_H

#include "circuit.h"

#define SOLVER_MAX_ITERATIONS 100
#define SOLVER_TOLERANCE 1e-9

typedef struct {
    int num_nodes;
    double *node_voltages;
    double *conductance_matrix;
    double *current_vector;
    double *delta_v;
} SolverState;

/* Initialize solver state for a circuit */
SolverState *solver_create(int num_nodes);

/* Free solver resources */
void solver_destroy(SolverState *state);

/* Reset matrices and vectors to zero */
void solver_reset(SolverState *state);

/* Stamp a resistor into the conductance matrix */
void solver_stamp_resistor(SolverState *state, int node1, int node2, double resistance);

/* Stamp a capacitor (companion model for transient) */
void solver_stamp_capacitor(SolverState *state, int node1, int node2, 
                            double capacitance, double dt, double v_prev);

/* Stamp a voltage source (node to ground) */
void solver_stamp_voltage_source(SolverState *state, int node, double voltage);

/* Stamp diode using piecewise linear model */
void solver_stamp_diode(SolverState *state, Diode *diode, int anode, int cathode,
                        double v_anode, double v_cathode);

/* Solve the system using Gaussian elimination */
int solver_solve(SolverState *state);

/* Perform Newton-Raphson iteration for nonlinear circuit */
int solver_newton_raphson(SolverState *state, Circuit *circuit, double dt,
                          double *v_capacitor_prev);

/* Get voltage at a node */
double solver_get_voltage(SolverState *state, int node);

#endif /* SOLVER_H */
