#include "solver.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define MAX_ITERATIONS 100
#define CONVERGENCE_THRESHOLD 1e-9
#define MIN_CONDUCTANCE 1e-12

int solver_init(Solver *solver) {
    if (solver == NULL) {
        return -1;
    }
    solver->iteration_count = 0;
    solver->converged = 0;
    solver->last_error = 0.0;
    return 0;
}

static double clamp_value(double value, double min_val, double max_val) {
    if (value < min_val) return min_val;
    if (value > max_val) return max_val;
    return value;
}

int solver_solve_circuit(Solver *solver, Circuit *circuit, double dt) {
    if (solver == NULL || circuit == NULL) {
        return -1;
    }
    
    if (dt <= 0.0) {
        fprintf(stderr, "Error: Invalid time step dt=%g\n", dt);
        return -1;
    }
    
    solver->iteration_count = 0;
    solver->converged = 0;
    
    double v_prev = circuit->v_out;
    
    for (int iter = 0; iter < MAX_ITERATIONS; iter++) {
        solver->iteration_count++;
        
        /* Update diode state based on current voltage across it */
        double v_diode = circuit->v_out; /* Voltage across diode (cathode grounded) */
        diode_update_state(&circuit->diode, v_diode);
        
        /* Get diode resistance based on state */
        double r_diode = diode_get_resistance(&circuit->diode);
        
        /* Ensure minimum conductance to avoid division issues */
        if (r_diode < 1.0) {
            r_diode = 1.0; /* Minimum 1 ohm */
        }
        
        /* Calculate equivalent parallel resistance of R and diode */
        double r_parallel;
        double g_r = 1.0 / circuit->resistance;
        double g_d = 1.0 / r_diode;
        double g_total = g_r + g_d;
        
        if (g_total < MIN_CONDUCTANCE) {
            g_total = MIN_CONDUCTANCE;
        }
        r_parallel = 1.0 / g_total;
        
        /* RC time constant with parallel combination */
        double tau = r_parallel * circuit->capacitance;
        
        /* Prevent numerical issues with very small tau */
        if (tau < dt * 1e-6) {
            tau = dt * 1e-6;
        }
        
        /* Calculate new output voltage using implicit Euler for stability */
        double alpha = dt / (tau + dt);
        
        /* Target voltage depends on diode state */
        double v_target;
        if (circuit->diode.state == DIODE_ON) {
            /* When diode is on, it clamps to approximately Vf */
            v_target = circuit->diode.vf;
        } else {
            /* When diode is off, normal RC charging toward input */
            v_target = circuit->v_in;
        }
        
        /* Update voltage with smoothing for stability */
        double v_new = circuit->v_out + alpha * (v_target - circuit->v_out);
        
        /* Clamp output voltage to reasonable range */
        v_new = clamp_value(v_new, -1000.0, 1000.0);
        
        /* Check convergence */
        double error = fabs(v_new - v_prev);
        solver->last_error = error;
        
        circuit->v_out = v_new;
        
        if (error < CONVERGENCE_THRESHOLD) {
            solver->converged = 1;
            break;
        }
        
        v_prev = v_new;
    }
    
    /* Calculate final currents */
    circuit->i_r = (circuit->v_in - circuit->v_out) / circuit->resistance;
    circuit->i_diode = diode_get_current(&circuit->diode, circuit->v_out);
    circuit->i_cap = circuit->i_r - circuit->i_diode;
    
    /* Verify current conservation (Kirchhoff's Current Law) */
    double current_error = fabs(circuit->i_r - circuit->i_cap - circuit->i_diode);
    if (current_error > 1e-6) {
        /* Adjust capacitor current to maintain KCL */
        circuit->i_cap = circuit->i_r - circuit->i_diode;
    }
    
    return solver->converged ? 0 : -1;
}

void solver_reset(Solver *solver) {
    if (solver != NULL) {
        solver->iteration_count = 0;
        solver->converged = 0;
        solver->last_error = 0.0;
    }
}
