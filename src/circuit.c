#include "circuit.h"
#include <math.h>

#define DEFAULT_MAX_ITER    100
#define DEFAULT_TOLERANCE   1.0e-9

void circuit_init(Circuit *ckt, double r, double c, double v_in, double v_diode)
{
    ckt->resistance = r;
    ckt->capacitance = c;
    ckt->v_input = v_in;
    diode_init(&ckt->diode, v_diode);
}

void sim_state_init(SimState *state)
{
    state->v_capacitor = 0.0;
    state->v_diode = 0.0;
    state->i_resistor = 0.0;
    state->i_diode = 0.0;
    state->time = 0.0;
}

void sim_params_init(SimParams *params, double dt, double t_end)
{
    params->dt = dt;
    params->t_end = t_end;
    params->max_iterations = DEFAULT_MAX_ITER;
    params->tolerance = DEFAULT_TOLERANCE;
}

/**
 * Perform nodal analysis for RC-diode circuit
 * 
 * Node equation at capacitor/diode junction:
 *   (Vin - Vc) / R = C * dVc/dt + I_diode(Vd)
 * 
 * Where Vd = Vc (diode cathode grounded)
 * 
 * Using backward Euler for capacitor:
 *   C * dVc/dt ≈ C * (Vc_new - Vc_old) / dt
 */
int circuit_step(const Circuit *ckt, const SimParams *params, SimState *state)
{
    double v_cap_old = state->v_capacitor;
    double v_cap_new = v_cap_old;  /* Initial guess */
    double dt = params->dt;
    int iter;
    
    /* Iterative solution for nonlinear diode */
    for (iter = 0; iter < params->max_iterations; iter++) {
        /* Current through resistor: I_R = (Vin - Vc) / R */
        double i_r = (ckt->v_input - v_cap_new) / ckt->resistance;
        
        /* Diode current (Vc = Vd since cathode is grounded) */
        double i_d = diode_current(&ckt->diode, v_cap_new);
        
        /* Capacitor current from KCL: I_C = I_R - I_D */
        double i_c = i_r - i_d;
        
        /* Update capacitor voltage: dV = I_C * dt / C */
        double v_cap_calc = v_cap_old + (i_c * dt) / ckt->capacitance;
        
        /* Check convergence */
        double error = fabs(v_cap_calc - v_cap_new);
        v_cap_new = v_cap_calc;
        
        if (error < params->tolerance) {
            break;
        }
        
        /* Damping for stability with highly nonlinear diode */
        v_cap_new = 0.7 * v_cap_new + 0.3 * v_cap_old;
    }
    
    /* Update state */
    state->v_capacitor = v_cap_new;
    state->v_diode = v_cap_new;  /* Diode anode at cap, cathode at ground */
    state->i_resistor = (ckt->v_input - v_cap_new) / ckt->resistance;
    state->i_diode = diode_current(&ckt->diode, v_cap_new);
    state->time += dt;
    
    return (iter < params->max_iterations) ? iter : -1;
}
