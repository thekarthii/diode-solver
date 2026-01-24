# Diode Solver API Documentation

## Overview

The diode-solver library provides components for simulating transient behavior
in basic diode circuits using piecewise-linear diode models and nodal analysis.

## Components

### Diode Model (`diode.h`)

The diode module implements a piecewise-linear diode model.

#### Structures

```c
typedef struct {
    double vf;           // Forward voltage drop (typically 0.7V for silicon)
    double ron;          // On-state resistance (small value, e.g., 0.01 ohms)
    double roff;         // Off-state resistance (large value, e.g., 1e9 ohms)
} Diode;
```

#### Functions

- `void diode_init(Diode *d, double vf, double ron, double roff)`
  - Initialize a diode with specified parameters
  
- `double diode_current(const Diode *d, double voltage)`
  - Calculate current through diode given voltage across it
  
- `double diode_resistance(const Diode *d, double voltage)`
  - Get linearized resistance for nodal analysis

### Circuit Definition (`circuit.h`)

Defines the circuit topology and component values.

#### Structures

```c
typedef struct {
    double resistance;    // Series resistance (ohms)
    double capacitance;   // Capacitance (farads)
    Diode diode;          // Diode component
    double v_source;      // Source voltage (volts)
} Circuit;
```

#### Functions

- `void circuit_init(Circuit *c, double r, double cap, double vs)`
  - Initialize circuit with R, C values and source voltage
  
- `void circuit_set_diode(Circuit *c, double vf, double ron, double roff)`
  - Configure the diode parameters

### Transient Simulation (`transient.h`)

Controls the time-domain simulation.

#### Structures

```c
typedef struct {
    double dt;            // Time step (seconds)
    double t_end;         // End time (seconds)
    double t_current;     // Current simulation time
} TransientConfig;

typedef struct {
    double time;
    double v_capacitor;
    double v_diode;
    double i_diode;
    double i_capacitor;
} SimulationResult;
```

#### Functions

- `void transient_init(TransientConfig *tc, double dt, double t_end)`
  - Initialize transient configuration
  
- `int transient_step(TransientConfig *tc, Circuit *c, SimulationResult *result)`
  - Perform one simulation time step, returns 0 when complete

### Solver (`solver.h`)

Implements the nodal analysis solver.

#### Functions

- `void solver_init(void)`
  - Initialize the solver state
  
- `int solver_solve(Circuit *c, double v_cap_prev, double dt, double *v_cap, double *i_diode)`
  - Solve for node voltages at current time step
  - Returns number of Newton-Raphson iterations

### CSV Writer (`csv_writer.h`)

Handles output file generation.

#### Functions

- `int csv_open(const char *filename)`
  - Open CSV file and write header, returns handle or -1 on error
  
- `void csv_write_row(int handle, const SimulationResult *result)`
  - Write one row of simulation data
  
- `void csv_close(int handle)`
  - Close the CSV file

## Example Usage

```c
#include "circuit.h"
#include "transient.h"
#include "csv_writer.h"

int main(void) {
    Circuit circuit;
    TransientConfig transient;
    SimulationResult result;
    
    // Setup circuit: 1k resistor, 1uF capacitor, 5V source
    circuit_init(&circuit, 1000.0, 1e-6, 5.0);
    circuit_set_diode(&circuit, 0.7, 0.01, 1e9);
    
    // Simulate for 10ms with 1us time step
    transient_init(&transient, 1e-6, 10e-3);
    
    int csv = csv_open("output.csv");
    
    while (transient_step(&transient, &circuit, &result)) {
        csv_write_row(csv, &result);
    }
    
    csv_close(csv);
    return 0;
}
```

## Numerical Methods

The solver uses Newton-Raphson iteration to handle the nonlinear diode
characteristic within each time step. The capacitor is modeled using
backward Euler integration for stability.
