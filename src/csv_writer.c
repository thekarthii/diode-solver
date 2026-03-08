#include "csv_writer.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static const char *DEFAULT_SEPARATOR = ",";
static const int DEFAULT_PRECISION = 6;

int csv_writer_init(CSVWriter *writer, const char *filename)
{
    if (writer == NULL || filename == NULL) {
        return -1;
    }
    
    memset(writer, 0, sizeof(CSVWriter));
    
    writer->file = fopen(filename, "w");
    if (writer->file == NULL) {
        return -1;
    }
    
    writer->separator = DEFAULT_SEPARATOR;
    writer->precision = DEFAULT_PRECISION;
    writer->row_count = 0;
    
    return 0;
}

void csv_writer_set_precision(CSVWriter *writer, int precision)
{
    if (writer != NULL && precision > 0 && precision <= 15) {
        writer->precision = precision;
    }
}

void csv_writer_set_separator(CSVWriter *writer, const char *separator)
{
    if (writer != NULL && separator != NULL) {
        writer->separator = separator;
    }
}

int csv_writer_write_header(CSVWriter *writer, const char **headers, int count)
{
    if (writer == NULL || writer->file == NULL || headers == NULL) {
        return -1;
    }
    
    for (int i = 0; i < count; i++) {
        if (headers[i] == NULL) {
            return -1;
        }
        
        if (i > 0) {
            fprintf(writer->file, "%s", writer->separator);
        }
        fprintf(writer->file, "%s", headers[i]);
    }
    fprintf(writer->file, "\n");
    
    return 0;
}

int csv_writer_write_row(CSVWriter *writer, const double *values, int count)
{
    if (writer == NULL || writer->file == NULL || values == NULL) {
        return -1;
    }
    
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            fprintf(writer->file, "%s", writer->separator);
        }
        fprintf(writer->file, "%.*e", writer->precision, values[i]);
    }
    fprintf(writer->file, "\n");
    
    writer->row_count++;
    
    return 0;
}

int csv_writer_write_simulation_point(CSVWriter *writer, double time,
                                       double voltage, double current)
{
    if (writer == NULL || writer->file == NULL) {
        return -1;
    }
    
    fprintf(writer->file, "%.*e%s%.*e%s%.*e\n",
            writer->precision, time, writer->separator,
            writer->precision, voltage, writer->separator,
            writer->precision, current);
    
    writer->row_count++;
    
    return 0;
}

long csv_writer_get_row_count(const CSVWriter *writer)
{
    if (writer == NULL) {
        return 0;
    }
    return writer->row_count;
}

void csv_writer_close(CSVWriter *writer)
{
    if (writer == NULL) {
        return;
    }
    
    if (writer->file != NULL) {
        fflush(writer->file);
        fclose(writer->file);
        writer->file = NULL;
    }
    
    writer->row_count = 0;
}
