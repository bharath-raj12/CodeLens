#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analyzer.h"

typedef enum { NORMAL, BLOCK_COMMENT, STRING_LITERAL, CHARACTER_LITERAL } ScanState;

static char *copy_text(const char *text, size_t length)
{
    char *copy;
    if (length == SIZE_MAX) return NULL;
    copy = malloc(length + 1);
    if (copy) {
        memcpy(copy, text, length);
        copy[length] = '\0';
    }
    return copy;
}

void analysis_init(Analysis *result)
{
    memset(result, 0, sizeof *result);
}

void analysis_free(Analysis *result)
{
    size_t i;
    free(result->source_path);
    free(result->longest_line);
    for (i = 0; i < result->include_count; ++i) free(result->headers[i]);
    free(result->headers);
    analysis_init(result);
}

int has_extension(const char *path, const char *extension)
{
    size_t n, m, i;
    if (!path || !extension) return 0;
    n = strlen(path);
    m = strlen(extension);
    if (n < m) return 0;
    for (i = 0; i < m; ++i) {
        if (tolower((unsigned char)path[n - m + i]) !=
            tolower((unsigned char)extension[i])) return 0;
    }
    return 1;
}

/* Grow the physical-line buffer without imposing a line-length limit. */
static int append_character(char **line, size_t *length, size_t *capacity, int c)
{
    if (*length + 1 >= *capacity) {
        size_t next;
        char *grown;
        if (*capacity > SIZE_MAX / 2) return 0;
        next = *capacity ? *capacity * 2 : 256;
        grown = realloc(*line, next);
        if (!grown) return 0;
        *line = grown;
        *capacity = next;
    }
    (*line)[(*length)++] = (char)c;
    (*line)[*length] = '\0';
    return 1;
}

static int identifier_start(unsigned char c)
{
    return isalpha(c) || c == '_';
}

static int identifier_part(unsigned char c)
{
    return isalnum(c) || c == '_';
}

/* Comments are already spaces in visible. Include operands stay uninterpreted. */
static int collect_include(char *visible, char *tokens, Analysis *result)
{
    char *p = visible, *start, *end, *header;
    char **grown;
    while (isspace((unsigned char)*p)) ++p;
    if (*p != '#' || tokens[p - visible] != '#') return 1;
    ++p;
    while (isspace((unsigned char)*p)) ++p;
    if (strncmp(p, "include", 7) != 0 || identifier_part((unsigned char)p[7])) return 1;
    p += 7;
    while (isspace((unsigned char)*p)) ++p;
    start = p;
    end = p + strlen(p);
    while (end > start && isspace((unsigned char)end[-1])) --end;
    header = copy_text(start, (size_t)(end - start));
    if (!header) return 0;
    if (result->include_count >= SIZE_MAX / sizeof *grown - 1) {
        free(header);
        return 0;
    }
    grown = realloc(result->headers, (result->include_count + 1) * sizeof *grown);
    if (!grown) { free(header); return 0; }
    result->headers = grown;
    result->headers[result->include_count++] = header;
    /* Header names such as <int.h> are not C keyword tokens. */
    memset(tokens + (start - visible), ' ', strlen(start));
    return 1;
}

static int scan_line(const char *line, size_t length, ScanState *state, Analysis *result)
{
    size_t i;
    int has_code = 0, has_comment = *state == BLOCK_COMMENT;
    char *visible = malloc(length + 1), *tokens = malloc(length + 1);
    if (!visible || !tokens) { free(visible); free(tokens); return 0; }
    memset(visible, ' ', length);
    memset(tokens, ' ', length);
    visible[length] = tokens[length] = '\0';
    ++result->total_lines;
    result->line_characters += length;
    if (result->total_lines == 1 || length > result->longest_length) {
        char *copy = copy_text(line, length);
        if (!copy) { free(visible); free(tokens); return 0; }
        free(result->longest_line);
        result->longest_line = copy;
        result->longest_length = length;
        result->longest_number = result->total_lines;
    }
    for (i = 0; i < length; ++i) {
        char c = line[i], next = i + 1 < length ? line[i + 1] : '\0';
        if (*state == BLOCK_COMMENT) {
            has_comment = 1;
            if (c == '*' && next == '/') { *state = NORMAL; ++i; }
        } else if (*state == STRING_LITERAL || *state == CHARACTER_LITERAL) {
            has_code = 1;
            visible[i] = c;
            if (c == '\\' && i + 1 < length) {
                ++i;
                visible[i] = line[i];
            } else if ((*state == STRING_LITERAL && c == '"') ||
                       (*state == CHARACTER_LITERAL && c == '\'')) {
                *state = NORMAL;
            }
        } else if (c == '/' && next == '/') {
            ++result->single_comments;
            has_comment = 1;
            break;
        } else if (c == '/' && next == '*') {
            ++result->block_comments;
            has_comment = 1;
            *state = BLOCK_COMMENT;
            ++i;
        } else {
            visible[i] = c;
            if (!isspace((unsigned char)c)) has_code = 1;
            if (c == '"') *state = STRING_LITERAL;
            else if (c == '\'') *state = CHARACTER_LITERAL;
            else tokens[i] = c;
        }
    }
    if (has_code) ++result->code_lines;
    else if (has_comment) ++result->comment_lines;
    else ++result->blank_lines;
    if (!collect_include(visible, tokens, result)) {
        free(visible); free(tokens); return 0;
    }
    for (i = 0; i < length;) {
        size_t start = i;
        if (identifier_start((unsigned char)tokens[i])) {
            int index;
            while (i < length && identifier_part((unsigned char)tokens[i])) ++i;
            index = keyword_index(tokens + start, i - start);
            if (index >= 0) {
                ++result->keyword_counts[index];
                ++result->total_keywords;
            }
        } else if (isdigit((unsigned char)tokens[i]) ||
                   (tokens[i] == '.' && i + 1 < length && isdigit((unsigned char)tokens[i + 1]))) {
            /* Skip preprocessing numbers, including suffixes such as 1int. */
            ++i;
            while (i < length) {
                char c = tokens[i], previous = tokens[i - 1];
                if (identifier_part((unsigned char)c) || c == '.' ||
                    ((c == '+' || c == '-') && strchr("eEpP", previous))) ++i;
                else break;
            }
        } else ++i;
    }
    free(visible);
    free(tokens);
    return 1;
}

int analyze_file(const char *path, Analysis *result, char *error, size_t error_size)
{
    FILE *input;
    Analysis temporary;
    ScanState state = NORMAL;
    char *line = NULL;
    size_t length = 0, capacity = 0;
    int c, success = 1;
    const char *message = "Out of memory while analyzing the file.";
    if (error && error_size) error[0] = '\0';
    if (!has_extension(path, ".c")) {
        if (error && error_size) snprintf(error, error_size, "Please select a .c source file.");
        return 0;
    }
    input = fopen(path, "rb");
    if (!input) {
        if (error && error_size) snprintf(error, error_size, "Cannot open source file: %s", path);
        return 0;
    }
    analysis_init(&temporary);
    temporary.source_path = copy_text(path, strlen(path));
    temporary.analyzed_at = time(NULL);
    if (!temporary.source_path) success = 0;
    while (success && (c = fgetc(input)) != EOF) {
        ++temporary.total_characters;
        if (c == 0) { message = "Embedded NUL byte: input is not a supported text file."; success = 0; }
        else if (c == '\n') {
            /* CRLF is one line ending; neither byte belongs to line content. */
            if (length && line[length - 1] == '\r') --length;
            success = scan_line(line ? line : "", length, &state, &temporary);
            length = 0;
        } else success = append_character(&line, &length, &capacity, c);
    }
    if (success && ferror(input)) { message = "Error reading source file."; success = 0; }
    if (success && length) success = scan_line(line, length, &state, &temporary);
    if (fclose(input) != 0) { message = "Error closing source file."; success = 0; }
    free(line);
    if (!success) {
        analysis_free(&temporary);
        if (error && error_size) snprintf(error, error_size, "%s", message);
        return 0;
    }
    temporary.unterminated_construct = state != NORMAL;
    analysis_free(result);
    *result = temporary;
    return 1;
}
