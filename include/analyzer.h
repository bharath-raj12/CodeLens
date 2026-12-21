#ifndef CODELENS_ANALYZER_H
#define CODELENS_ANALYZER_H

#include <stddef.h>
#include <time.h>
#include "keywords.h"

typedef struct {
    char *source_path;
    time_t analyzed_at;
    size_t total_lines, code_lines, comment_lines, blank_lines;
    size_t single_comments, block_comments, include_count;
    size_t total_characters, line_characters;
    size_t longest_length, longest_number;
    char *longest_line;
    char **headers;
    size_t keyword_counts[KEYWORD_COUNT], total_keywords;
    int unterminated_construct;
} Analysis;

/* Initialize before first use. Free once finished; free also resets the object. */
void analysis_init(Analysis *result);
void analysis_free(Analysis *result);
/* Failure preserves the previous result. Errors are written to error when possible. */
int analyze_file(const char *path, Analysis *result, char *error, size_t error_size);
int has_extension(const char *path, const char *extension);

#endif
