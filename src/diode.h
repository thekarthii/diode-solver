#ifndef DIODE_SOLVER_DIODE_H
#define DIODE_SOLVER_DIODE_H

/**
 * @file diode.h
 * @brief Piecewise-linear diode model interface
 */

/**
 * @brief Diode model parameters for piecewise-linear approximation
 */
typedef struct {
    double vf;          /**< Forward voltage threshold (V) */
    double ron;         /**< On-state resistance (Ohms) */
    double roff;        /**< Off-state resistance (Ohms) */
} DiodeModel;

/**
 * @brief Diode operating state
 */
typedef enum {
    DIODE_OFF = 0,      /**< Diode is reverse-biased or below threshold */
    DIODE_ON = 1        /**< Diode is forward-biased and conducting */
} DiodeState;

/**
 * @brief Initialize a diode model with default parameters
 * @param model Pointer to diode model structure
 */
void diode_init_default(DiodeModel *model);

/**
 * @brief Initialize a diode model with custom parameters
 * @param model Pointer to diode model structure
 * @param vf Forward voltage threshold
 * @param ron On-state resistance
 * @param roff Off-state resistance
 */
void diode_init(DiodeModel *model, double vf, double ron, double roff);

/**
 * @brief Calculate diode current using piecewise-linear model
 * @param model Pointer to diode model (const)
 * @param voltage Voltage across the diode (anode to cathode)
 * @return Current through the diode
 */
double diode_current(const DiodeModel *model, double voltage);

/**
 * @brief Get the dynamic resistance of the diode
 * @param model Pointer to diode model (const)
 * @param voltage Voltage across the diode
 * @return Dynamic resistance at the operating point
 */
double diode_resistance(const DiodeModel *model, double voltage);

/**
 * @brief Determine the diode operating state
 * @param model Pointer to diode model (const)
 * @param voltage Voltage across the diode
 * @return DIODE_ON if conducting, DIODE_OFF otherwise
 */
DiodeState diode_get_state(const DiodeModel *model, double voltage);

#endif /* DIODE_SOLVER_DIODE_H */
