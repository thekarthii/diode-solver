#include "transient.h"
#include "diode.h"
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

SimulationResults *transient_results_create(int initial_capacity) {
    SimulationResults *results = malloc(sizeof(SimulationResults));
    if (!results) return NULL;
    
    results->states = malloc(sizeof(SimulationState) * initial_capacity);
    if (!results->states) {
        free(results);
        return NULL;
    }
    
    results->num_points = 0;
    results->capacity = initial_capacity;
    return results;
}

void transient_results_free(SimulationResults *results) {
    if (results) {
        free(results->states);
        free(results);
    }
}

int transient_results_add(SimulationResults *results, const SimulationState *state) {
    if (results->num_points >= results->capacity) {
        int new_capacity = results->capacity * 2;
        SimulationState *new_states = realloc(results->states, 
                                               sizeof(SimulationState) * new_capacity);
        if (!new_states) return -1;
        results->states = new_states;
        results->capacity = new_capacity;
    }
    
    results->states[results->num_points++] = *state;
    return 0;
}

double transient_source_voltage(const TransientParams *params, double time) {
    if (params->frequency <= 0.0) {
        /* DC source */
        return params->v_source;
    }
    /* Sinusoidal source */
    return params->v_source * sin(2.0 * M_PI * params->frequency * time);
}

SimulationResults *transient_simulate(const Circuit *circuit, 
                                       const TransientParams *params) {
    int estimated_points = (int)((params->t_end - params->t_start) / params->dt) + 1;
    SimulationResults *results = transient_results_create(estimated_points);
    if (!results) return NULL;
    
    /* Initial conditions */
    double v_cap = 0.0;  /* Capacitor starts discharged */
    double time = params->t_start;
    
    while (time <= params->t_end) {
        double v_source = transient_source_voltage(params, time);
        
        /* Calculate node voltage (simplified: node between R and parallel D-C) */
        /* Using nodal analysis: (Vs - Vn)/R = Id + Ic */
        /* For forward Euler: Ic = C * dVc/dt ≈ C * (Vn - Vc_prev) / dt */
        
        /* Iterative solution for node voltage */
        double v_node = v_cap;  /* Initial guess */
        
        for (int iter = 0; iter < 20; iter++) {
            /* Current through resistor */
            double i_resistor = (v_source - v_node) / circuit->resistance;
            
            /* Diode current (cathode at ground, anode at v_node) */
            double i_diode = diode_current(&circuit->diode, v_node);
            
            /* Capacitor current: C * dV/dt */
            /* For implicit: i_cap = C * (v_node - v_cap) / dt */
            double i_cap = circuit->capacitance * (v_node - v_cap) / params->dt;
            
            /* KCL residual: i_resistor - i_diode - i_cap = 0 */
            double residual = i_resistor - i_diode - i_cap;
            
            /* Newton-Raphson update */
            /* d(residual)/d(v_node) = -1/R - dId/dV - C/dt */
            double g_diode = diode_conductance(&circuit->diode, v_node);
            double jacobian = -1.0/circuit->resistance - g_diode - circuit->capacitance/params->dt;
            
            double delta_v = -residual / jacobian;
            v_node += delta_v;
            
            if (fabs(delta_v) < 1e-9) break;
        }
        
        /* Calculate final currents */
        double i_diode = diode_current(&circuit->diode, v_node);
        double i_cap = circuit->capacitance * (v_node - v_cap) / params->dt;
        
        /* Record state */
        SimulationState state = {
            .time = time,
            .v_node = v_node,
            .i_diode = i_diode,
            .i_capacitor = i_cap,
            .v_capacitor = v_cap
        };
        
        if (transient_results_add(results, &state) != 0) {
            transient_results_free(results);
            return NULL;
        }
        
        /* Update capacitor voltage for next step */
        v_cap = v_node;
        time += params->dt;
    }
    
    return results;
}
