# diode-solver

A simple nodal analysis tool for simulating transient behavior in basic diode circuits. Helps electronics students and hobbyists understand how diodes behave over time in simple RC circuits.

## Features

- Piecewise-linear diode model with configurable forward voltage drop
- RC-diode circuit transient simulation using iterative nodal analysis
- CSV output of voltage/current over time for easy plotting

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

- `-r <ohms>` : Resistance value (default: 1000 Ω)
- `-c <farads>` : Capacitance value (default: 1e-6 F)
- `-v <volts>` : Input voltage step (default: 5.0 V)
- `-d <volts>` : Diode forward voltage (default: 0.7 V)
- `-t <seconds>` : Total simulation time (default: 5e-3 s)
- `-s <seconds>` : Time step (default: 1e-5 s)
- `-o <file>` : Output CSV filename (default: output.csv)

### Example

Simulate a 5V step input through a 1kΩ resistor, 1µF capacitor, and diode:

```bash
./diode_solver -r 1000 -c 1e-6 -v 5.0 -t 0.01 -o simulation.csv
```

The output CSV contains columns: `time,v_capacitor,v_diode,i_resistor,i_diode`

### Plotting Results

Using gnuplot:

```bash
gnuplot -e "set datafile separator ','; set xlabel 'Time (s)'; \
  set ylabel 'Voltage (V)'; plot 'output.csv' using 1:2 with lines title 'V_cap'"
```

Or import the CSV into your preferred plotting tool (Excel, Python/matplotlib, etc.).

## Circuit Topology

```
    R
Vin ---/\/\/\---+----->|----+
               |    Diode  |
              === C       GND
               |
              GND
```

## License

MIT License
