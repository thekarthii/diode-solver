#include "solver.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

SolverState *solver_create(int num_nodes) {
    SolverState *state = malloc(sizeof(SolverState));
    if (!state) return NULL;
    
    state->num_nodes = num_nodes;
    state->node_voltages = calloc(num_nodes, sizeof(double));
    state->conductance_matrix = calloc(num_nodes * num_nodes, sizeof(double));
    state->current_vector = calloc(num_nodes, sizeof(double));
    state->delta_v = calloc(num_nodes, sizeof(double));
    
    if (!state->node_voltages || !state->conductance_matrix || 
        !state->current_vector || !state->delta_v) {
        solver_destroy(state);
        return NULL;
    }
    
    return state;
}

void solver_destroy(SolverState *state) {
    if (state) {
        free(state->node_voltages);
        free(state->conductance_matrix);
        free(state->current_vector);
        free(state->delta_v);
        free(state);
    }
}

void solver_reset(SolverState *state) {
    int n = state->num_nodes;
    memset(state->conductance_matrix, 0, n * n * sizeof(double));
    memset(state->current_vector, 0, n * sizeof(double));
}

static inline double *mat_elem(SolverState *state, int row, int col) {
    return &state->conductance_matrix[row * state->num_nodes + col];
}

void solver_stamp_resistor(SolverState *state, int node1, int node2, double resistance) {
    double g = 1.0 / resistance;
    
    if (node1 >= 0) {
        *mat_elem(state, node1, node1) += g;
        if (node2 >= 0) {
            *mat_elem(state, node1, node2) -= g;
        }
    }
    if (node2 >= 0) {
        *mat_elem(state, node2, node2) += g;
        if (node1 >= 0) {
            *mat_elem(state, node2, node1) -= g;
        }
    }
}

void solver_stamp_capacitor(SolverState *state, int node1, int node2,
                            double capacitance, double dt, double v_prev) {
    /* Companion model: G_eq = C/dt, I_eq = C/dt * v_prev */
    double g_eq = capacitance / dt;
    double i_eq = g_eq * v_prev;
    
    if (node1 >= 0) {
        *mat_elem(state, node1, node1) += g_eq;
        state->current_vector[node1] += i_eq;
        if (node2 >= 0) {
            *mat_elem(state, node1, node2) -= g_eq;
        }
    }
    if (node2 >= 0) {
        *mat_elem(state, node2, node2) += g_eq;
        state->current_vector[node2] -= i_eq;
        if (node1 >= 0) {
            *mat_elem(state, node2, node1) -= g_eq;
        }
    }
}

void solver_stamp_voltage_source(SolverState *state, int node, double voltage) {
    /* Use large conductance method for simplicity */
    double g_large = 1e12;
    if (node >= 0) {
        *mat_elem(state, node, node) += g_large;
        state->current_vector[node] += g_large * voltage;
    }
}

void solver_stamp_diode(SolverState *state, Diode *diode, int anode, int cathode,
                        double v_anode, double v_cathode) {
    double v_d = v_anode - v_cathode;
    double g_d, i_eq;
    
    diode_linearize(diode, v_d, &g_d, &i_eq);
    
    /* Stamp linearized diode model */
    if (anode >= 0) {
        *mat_elem(state, anode, anode) += g_d;
        state->current_vector[anode] -= i_eq;
        if (cathode >= 0) {
            *mat_elem(state, anode, cathode) -= g_d;
        }
    }
    if (cathode >= 0) {
        *mat_elem(state, cathode, cathode) += g_d;
        state->current_vector[cathode] += i_eq;
        if (anode >= 0) {
            *mat_elem(state, cathode, anode) -= g_d;
        }
    }
}

int solver_solve(SolverState *state) {
    int n = state->num_nodes;
    double *A = state->conductance_matrix;
    double *b = state->current_vector;
    double *x = state->delta_v;
    
    /* Copy b to x for in-place solution */
    memcpy(x, b, n * sizeof(double));
    
    /* Gaussian elimination with partial pivoting */
    for (int k = 0; k < n; k++) {
        /* Find pivot */
        int max_row = k;
        double max_val = fabs(A[k * n + k]);
        for (int i = k + 1; i < n; i++) {
            if (fabs(A[i * n + k]) > max_val) {
                max_val = fabs(A[i * n + k]);
                max_row = i;
            }
        }
        
        if (max_val < 1e-15) {
            return -1; /* Singular matrix */
        }
        
        /* Swap rows */
        if (max_row != k) {
            for (int j = 0; j < n; j++) {
                double tmp = A[k * n + j];
                A[k * n + j] = A[max_row * n + j];
                A[max_row * n + j] = tmp;
            }
            double tmp = x[k];
            x[k] = x[max_row];
            x[max_row] = tmp;
        }
        
        /* Eliminate */
        for (int i = k + 1; i < n; i++) {
            double factor = A[i * n + k] / A[k * n + k];
            for (int j = k; j < n; j++) {
                A[i * n + j] -= factor * A[k * n + j];
            }
            x[i] -= factor * x[k];
        }
    }
    
    /* Back substitution */
    for (int i = n - 1; i >= 0; i--) {
        for (int j = i + 1; j < n; j++) {
            x[i] -= A[i * n + j] * x[j];
        }
        x[i] /= A[i * n + i];
    }
    
    return 0;
}

int solver_newton_raphson(SolverState *state, Circuit *circuit, double dt,
                          double *v_capacitor_prev) {
    int iteration;
    double max_delta;
    
    for (iteration = 0; iteration < SOLVER_MAX_ITERATIONS; iteration++) {
        solver_reset(state);
        
        /* Stamp circuit elements */
        solver_stamp_resistor(state, 0, 1, circuit->resistor);
        solver_stamp_capacitor(state, 1, -1, circuit->capacitor, dt, *v_capacitor_prev);
        
        /* Stamp diode between node 1 and ground */
        double v_node1 = (state->num_nodes > 1) ? state->node_voltages[1] : 0.0;
        solver_stamp_diode(state, &circuit->diode, 1, -1, v_node1, 0.0);
        
        /* Stamp voltage source at node 0 */
        solver_stamp_voltage_source(state, 0, circuit->v_source);
        
        /* Build residual and solve */
        if (solver_solve(state) != 0) {
            return -1;
        }
        
        /* Update voltages and check convergence */
        max_delta = 0.0;
        for (int i = 0; i < state->num_nodes; i++) {
            double delta = state->delta_v[i] - state->node_voltages[i];
            if (fabs(delta) > max_delta) {
                max_delta = fabs(delta);
            }
            state->node_voltages[i] = state->delta_v[i];
        }
        
        if (max_delta < SOLVER_TOLERANCE) {
            return iteration + 1;
        }
    }
    
    return -1; /* Did not converge */
}

double solver_get_voltage(SolverState *state, int node) {
    if (node < 0) return 0.0;
    if (node >= state->num_nodes) return 0.0;
    return state->node_voltages[node];
}
