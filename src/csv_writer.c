#include "csv_writer.h"

FILE *csv_open(const char *filename)
{
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return NULL;
    }
    
    /* Write header row */
    fprintf(fp, "time,v_capacitor,v_diode,i_resistor,i_diode\n");
    
    return fp;
}

void csv_write_row(FILE *fp, const SimState *state)
{
    if (fp == NULL) {
        return;
    }
    
    fprintf(fp, "%.9e,%.9e,%.9e,%.9e,%.9e\n",
            state->time,
            state->v_capacitor,
            state->v_diode,
            state->i_resistor,
            state->i_diode);
}

void csv_close(FILE *fp)
{
    if (fp != NULL) {
        fclose(fp);
    }
}
