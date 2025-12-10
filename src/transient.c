#include "transient.h"
#include "solver.h"
#include "diode.h"
#include <stdlib.h>
#include <math.h>

#define MAX_NR_ITERATIONS 50
#define NR_TOLERANCE 1e-6

void transient_init(TransientSim *sim, Circuit *circuit, double dt, double t_end) {
    sim->circuit = circuit;
    sim->dt = dt;
    sim->t_end = t_end;
    sim->current_time = 0.0;
    sim->num_steps = (int)(t_end / dt) + 1;
    
    // Allocate result storage
    sim->time_points = (double *)calloc(sim->num_steps, sizeof(double));
    sim->node_voltages = (double *)calloc(sim->num_steps * circuit->num_nodes, sizeof(double));
    sim->diode_currents = (double *)calloc(sim->num_steps, sizeof(double));
    
    // Initialize solver
    solver_init(&sim->solver, circuit->num_nodes);
}

void transient_free(TransientSim *sim) {
    free(sim->time_points);
    free(sim->node_voltages);
    free(sim->diode_currents);
    solver_free(&sim->solver);
}

static double get_source_voltage(TransientSim *sim, double time) {
    Circuit *c = sim->circuit;
    
    switch (c->source_type) {
        case SOURCE_DC:
            return c->source_amplitude;
        case SOURCE_SINE:
            return c->source_amplitude * sin(2.0 * M_PI * c->source_frequency * time);
        case SOURCE_PULSE:
            {
                double period = 1.0 / c->source_frequency;
                double t_mod = fmod(time, period);
                return (t_mod < period / 2.0) ? c->source_amplitude : 0.0;
            }
        default:
            return 0.0;
    }
}

static int solve_timestep(TransientSim *sim, double *v_prev, double *v_curr) {
    Circuit *c = sim->circuit;
    Solver *s = &sim->solver;
    double dt = sim->dt;
    
    // Copy previous solution as initial guess
    for (int i = 0; i < c->num_nodes; i++) {
        v_curr[i] = v_prev[i];
    }
    
    // Newton-Raphson iteration for nonlinear elements
    for (int iter = 0; iter < MAX_NR_ITERATIONS; iter++) {
        solver_clear(s);
        
        // Add resistor (between node 0 and node 1)
        double g_r = 1.0 / c->resistance;
        solver_add_conductance(s, 0, 1, g_r);
        
        // Add capacitor using trapezoidal integration
        // i_c = C * dv/dt ≈ C * (v_new - v_old) / dt
        // Using companion model: G_eq = 2*C/dt, I_eq = G_eq*v_old + i_old
        double g_c = 2.0 * c->capacitance / dt;
        solver_add_conductance(s, 1, -1, g_c);  // node 1 to ground
        
        // Historical current from capacitor
        double i_c_hist = g_c * v_prev[1];
        solver_add_current(s, 1, i_c_hist);
        
        // Add diode using Newton-Raphson linearization
        // Diode between node 0 (anode) and node 1 (cathode)
        double v_anode = v_curr[0];
        double v_cathode = v_curr[1];
        double g_d = diode_conductance(&c->diode, v_anode, v_cathode);
        double i_d = diode_current(&c->diode, v_anode, v_cathode);
        
        // Linearized diode: i = g_d * v_d + I_eq
        // where I_eq = i_d - g_d * v_d_operating
        double v_d_op = v_anode - v_cathode;
        double i_eq = i_d - g_d * v_d_op;
        
        solver_add_conductance(s, 0, 1, g_d);
        solver_add_current(s, 0, -i_eq);  // Current flows out of anode
        solver_add_current(s, 1, i_eq);   // Current flows into cathode
        
        // Add voltage source
        double v_source = get_source_voltage(sim, sim->current_time);
        solver_set_voltage(s, 0, v_source);
        
        // Solve the system
        if (solver_solve(s) != 0) {
            return -1;
        }
        
        // Check convergence
        double max_diff = 0.0;
        for (int i = 0; i < c->num_nodes; i++) {
            double diff = fabs(solver_get_voltage(s, i) - v_curr[i]);
            if (diff > max_diff) max_diff = diff;
            v_curr[i] = solver_get_voltage(s, i);
        }
        
        if (max_diff < NR_TOLERANCE) {
            return 0;  // Converged
        }
    }
    
    // Failed to converge but continue with best estimate
    return 0;
}

int transient_run(TransientSim *sim) {
    Circuit *c = sim->circuit;
    int n = c->num_nodes;
    
    double *v_prev = (double *)calloc(n, sizeof(double));
    double *v_curr = (double *)calloc(n, sizeof(double));
    
    // Initial conditions (all nodes at 0V)
    for (int i = 0; i < n; i++) {
        v_prev[i] = 0.0;
        v_curr[i] = 0.0;
    }
    
    int step = 0;
    sim->current_time = 0.0;
    
    while (sim->current_time <= sim->t_end && step < sim->num_steps) {
        // Store time point
        sim->time_points[step] = sim->current_time;
        
        // Solve this timestep
        if (solve_timestep(sim, v_prev, v_curr) != 0) {
            free(v_prev);
            free(v_curr);
            return -1;
        }
        
        // Store results
        for (int i = 0; i < n; i++) {
            sim->node_voltages[step * n + i] = v_curr[i];
        }
        
        // Calculate and store diode current
        double i_diode = diode_current(&c->diode, v_curr[0], v_curr[1]);
        sim->diode_currents[step] = i_diode;
        
        // Advance time
        for (int i = 0; i < n; i++) {
            v_prev[i] = v_curr[i];
        }
        sim->current_time += sim->dt;
        step++;
    }
    
    sim->num_steps = step;
    
    free(v_prev);
    free(v_curr);
    
    return 0;
}

double transient_get_voltage(TransientSim *sim, int step, int node) {
    if (step < 0 || step >= sim->num_steps) return 0.0;
    if (node < 0 || node >= sim->circuit->num_nodes) return 0.0;
    return sim->node_voltages[step * sim->circuit->num_nodes + node];
}

double transient_get_diode_current(TransientSim *sim, int step) {
    if (step < 0 || step >= sim->num_steps) return 0.0;
    return sim->diode_currents[step];
}

double transient_get_time(TransientSim *sim, int step) {
    if (step < 0 || step >= sim->num_steps) return 0.0;
    return sim->time_points[step];
}
