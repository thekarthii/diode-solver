# Diode Solver

A simple nodal analysis tool for simulating transient behavior in basic diode circuits.

## Features

- Piecewise-linear diode model with configurable forward voltage drop
- Simple RC-diode circuit transient simulation
- CSV output of voltage/current over time for plotting
- Newton-Raphson solver for nonlinear circuit equations

## Building

### Using Make

```bash
make
```

### Using CMake

```bash
mkdir build && cd build
cmake ..
make
```

## Usage

```bash
./diode_solver [options]
```

### Options

- `-r <value>`: Resistance in ohms (default: 1000)
- `-c <value>`: Capacitance in farads (default: 1e-6)
- `-v <value>`: Source voltage in volts (default: 5.0)
- `-t <value>`: Simulation time in seconds (default: 0.01)
- `-d <value>`: Time step in seconds (default: 1e-6)
- `-o <file>`: Output CSV filename (default: output.csv)

### Example

```bash
# Simulate a 1k resistor, 10uF capacitor circuit for 50ms
./diode_solver -r 1000 -c 10e-6 -v 5.0 -t 0.05 -o results.csv
```

## Output Format

The CSV output contains the following columns:

| Column | Description |
|--------|-------------|
| time | Simulation time (seconds) |
| v_capacitor | Voltage across capacitor (volts) |
| v_diode | Voltage across diode (volts) |
| i_diode | Current through diode (amps) |
| i_capacitor | Current through capacitor (amps) |

## Plotting Results

Using gnuplot:

```gnuplot
set datafile separator ','
set xlabel 'Time (s)'
set ylabel 'Voltage (V)'
plot 'output.csv' using 1:2 with lines title 'V_capacitor'
```

Using Python:

```python
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv('output.csv')
plt.plot(df['time'], df['v_capacitor'])
plt.xlabel('Time (s)')
plt.ylabel('Voltage (V)')
plt.show()
```

## Documentation

- [API Documentation](docs/API.md) - Detailed function reference
- [Theory](docs/THEORY.md) - Mathematical background

## Project Structure

```
diode-solver/
├── src/
│   ├── main.c          # Entry point and CLI
│   ├── diode.c/h       # Diode model
│   ├── circuit.c/h     # Circuit definition
│   ├── transient.c/h   # Time-stepping control
│   ├── solver.c/h      # Nodal analysis solver
│   └── csv_writer.c/h  # Output generation
├── docs/
│   ├── API.md          # API reference
│   └── THEORY.md       # Theoretical background
├── Makefile
├── CMakeLists.txt
└── README.md
```

## License

MIT License
