#ifndef CODELENS_REPORT_H
#define CODELENS_REPORT_H

#include <stdio.h>
#include "analyzer.h"

void print_keywords(FILE *out, const Analysis *result, size_t limit);
void print_report(FILE *out, const Analysis *result, int full_keywords);
/* Exclusive creation protects existing reports and source files from truncation. */
int export_report(const char *path, const Analysis *result, char *error, size_t error_size);

#endif
