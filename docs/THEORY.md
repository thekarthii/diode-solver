# Theoretical Background

## Piecewise-Linear Diode Model

The diode is modeled using a piecewise-linear approximation:

```
        I
        |
        |          /
        |         /  slope = 1/Ron
        |        /
        |       /
        |------+------------ V
              Vf
        (slope = 1/Roff for V < Vf)
```

For voltage V across the diode:
- If V < Vf: I = V / Roff (essentially zero current)
- If V >= Vf: I = (V - Vf) / Ron

Typical values:
- Vf = 0.7V (silicon diode)
- Ron = 0.01Ω (very small)
- Roff = 1GΩ (very large)

## RC-Diode Circuit

The simulated circuit topology:

```
    +---[R]---+----->|-----+
    |         |            |
   (+)       [C]          GND
   Vs        [C]
   (-)        |
    +---------+------------+
```

## Nodal Analysis

Using Kirchhoff's Current Law (KCL) at the capacitor node:

```
I_resistor = I_capacitor + I_diode

(Vs - Vc) / R = C * dVc/dt + I_diode(Vc)
```

## Time Integration

Backward Euler method is used for stability:

```
dVc/dt ≈ (Vc[n] - Vc[n-1]) / dt
```

Substituting:

```
(Vs - Vc[n]) / R = C * (Vc[n] - Vc[n-1]) / dt + I_diode(Vc[n])
```

## Newton-Raphson Iteration

Since I_diode is nonlinear, we solve iteratively:

1. Guess initial Vc[n]
2. Compute residual: f(Vc) = (Vs - Vc)/R - C*(Vc - Vc[n-1])/dt - I_diode(Vc)
3. Compute Jacobian: f'(Vc) = -1/R - C/dt - dI_diode/dVc
4. Update: Vc_new = Vc - f(Vc) / f'(Vc)
5. Repeat until |f(Vc)| < tolerance

## Stability Considerations

- Backward Euler is unconditionally stable
- Time step should be small enough to capture transient behavior
- Rule of thumb: dt < RC/10 for accuracy
- Newton-Raphson typically converges in 2-5 iterations

## Output Quantities

- **V_capacitor**: Voltage across capacitor (node voltage)
- **V_diode**: Voltage across diode = V_capacitor (same node)
- **I_diode**: Current through diode (computed from diode model)
- **I_capacitor**: Current into capacitor = C * dVc/dt
