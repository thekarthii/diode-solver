#include "diode.h"

void diode_init_default(DiodeModel *model)
{
    if (model == NULL) {
        return;
    }
    
    model->vf = 0.7;      /* Typical silicon diode forward voltage */
    model->ron = 10.0;    /* Small on-resistance */
    model->roff = 1.0e9;  /* Very high off-resistance */
}

void diode_init(DiodeModel *model, double vf, double ron, double roff)
{
    if (model == NULL) {
        return;
    }
    
    model->vf = vf;
    model->ron = ron > 0.0 ? ron : 10.0;
    model->roff = roff > 0.0 ? roff : 1.0e9;
}

double diode_current(const DiodeModel *model, double voltage)
{
    if (model == NULL) {
        return 0.0;
    }
    
    if (voltage >= model->vf) {
        /* Diode is on: I = (V - Vf) / Ron */
        return (voltage - model->vf) / model->ron;
    } else {
        /* Diode is off: small leakage current */
        return voltage / model->roff;
    }
}

double diode_resistance(const DiodeModel *model, double voltage)
{
    if (model == NULL) {
        return 1.0e9;
    }
    
    if (voltage >= model->vf) {
        return model->ron;
    } else {
        return model->roff;
    }
}

DiodeState diode_get_state(const DiodeModel *model, double voltage)
{
    if (model == NULL) {
        return DIODE_OFF;
    }
    
    return (voltage >= model->vf) ? DIODE_ON : DIODE_OFF;
}
