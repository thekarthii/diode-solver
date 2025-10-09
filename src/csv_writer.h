#ifndef CSV_WRITER_H
#define CSV_WRITER_H

#include <stdio.h>
#include "circuit.h"

/**
 * Open CSV file and write header row
 * Returns file pointer or NULL on error
 */
FILE *csv_open(const char *filename);

/**
 * Write one row of simulation data to CSV
 */
void csv_write_row(FILE *fp, const SimState *state);

/**
 * Close CSV file
 */
void csv_close(FILE *fp);

#endif /* CSV_WRITER_H */
