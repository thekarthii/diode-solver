/**
 * diode-solver: Transient analysis tool for RC-diode circuits
 * 
 * Simulates the transient behavior of a simple RC circuit with a diode
 * using iterative nodal analysis and a piecewise-linear diode model.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include "circuit.h"
#include "csv_writer.h"

/* Default simulation parameters */
#define DEFAULT_R       1000.0      /* 1 kΩ */
#define DEFAULT_C       1.0e-6      /* 1 µF */
#define DEFAULT_VIN     5.0         /* 5 V step input */
#define DEFAULT_VD      0.7         /* 0.7 V diode drop */
#define DEFAULT_TEND    5.0e-3      /* 5 ms */
#define DEFAULT_DT      1.0e-5      /* 10 µs */
#define DEFAULT_OUTPUT  "output.csv"

static void print_usage(const char *prog_name)
{
    printf("Usage: %s [options]\n", prog_name);
    printf("\nOptions:\n");
    printf("  -r <ohms>     Resistance value (default: %.0f)\n", DEFAULT_R);
    printf("  -c <farads>   Capacitance value (default: %.2e)\n", DEFAULT_C);
    printf("  -v <volts>    Input voltage step (default: %.1f)\n", DEFAULT_VIN);
    printf("  -d <volts>    Diode forward voltage (default: %.1f)\n", DEFAULT_VD);
    printf("  -t <seconds>  Total simulation time (default: %.2e)\n", DEFAULT_TEND);
    printf("  -s <seconds>  Time step (default: %.2e)\n", DEFAULT_DT);
    printf("  -o <file>     Output CSV filename (default: %s)\n", DEFAULT_OUTPUT);
    printf("  -h            Show this help message\n");
}

int main(int argc, char *argv[])
{
    /* Circuit parameters with defaults */
    double resistance = DEFAULT_R;
    double capacitance = DEFAULT_C;
    double v_input = DEFAULT_VIN;
    double v_diode = DEFAULT_VD;
    double t_end = DEFAULT_TEND;
    double dt = DEFAULT_DT;
    const char *output_file = DEFAULT_OUTPUT;
    
    /* Parse command line arguments */
    int opt;
    while ((opt = getopt(argc, argv, "r:c:v:d:t:s:o:h")) != -1) {
        switch (opt) {
            case 'r':
                resistance = atof(optarg);
                break;
            case 'c':
                capacitance = atof(optarg);
                break;
            case 'v':
                v_input = atof(optarg);
                break;
            case 'd':
                v_diode = atof(optarg);
                break;
            case 't':
                t_end = atof(optarg);
                break;
            case 's':
                dt = atof(optarg);
                break;
            case 'o':
                output_file = optarg;
                break;
            case 'h':
            default:
                print_usage(argv[0]);
                return (opt == 'h') ? 0 : 1;
        }
    }
    
    /* Validate parameters */
    if (resistance <= 0 || capacitance <= 0 || dt <= 0 || t_end <= 0) {
        fprintf(stderr, "Error: All parameters must be positive\n");
        return 1;
    }
    
    /* Initialize circuit and simulation */
    Circuit ckt;
    SimState state;
    SimParams params;
    
    circuit_init(&ckt, resistance, capacitance, v_input, v_diode);
    sim_state_init(&state);
    sim_params_init(&params, dt, t_end);
    
    /* Open output file */
    FILE *csv = csv_open(output_file);
    if (csv == NULL) {
        fprintf(stderr, "Error: Cannot open output file '%s'\n", output_file);
        return 1;
    }
    
    /* Print simulation info */
    printf("Diode-Solver: RC-Diode Transient Simulation\n");
    printf("============================================\n");
    printf("R = %.2e Ω, C = %.2e F\n", resistance, capacitance);
    printf("Vin = %.2f V, Vf(diode) = %.2f V\n", v_input, v_diode);
    printf("Time: 0 to %.2e s, dt = %.2e s\n", t_end, dt);
    printf("Output: %s\n\n", output_file);
    
    /* Write initial state */
    csv_write_row(csv, &state);
    
    /* Run simulation */
    int step_count = 0;
    int convergence_failures = 0;
    
    while (state.time < t_end) {
        int iters = circuit_step(&ckt, &params, &state);
        
        if (iters < 0) {
            convergence_failures++;
        }
        
        csv_write_row(csv, &state);
        step_count++;
        
        /* Progress indicator every 10% */
        if (step_count % (int)(t_end / dt / 10) == 0) {
            printf("Progress: %.0f%%\n", (state.time / t_end) * 100);
        }
    }
    
    /* Close file and report */
    csv_close(csv);
    
    printf("\nSimulation complete!\n");
    printf("Total steps: %d\n", step_count);
    if (convergence_failures > 0) {
        printf("Warning: %d steps had convergence issues\n", convergence_failures);
    }
    printf("Final capacitor voltage: %.4f V\n", state.v_capacitor);
    printf("Results saved to: %s\n", output_file);
    
    return 0;
}
