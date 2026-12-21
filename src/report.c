#include <string.h>
#include <time.h>
#include "report.h"

static double percentage(size_t count, size_t total)
{
    return total ? 100.0 * (double)count / (double)total : 0.0;
}

static void bar(FILE *out, const char *label, size_t count, size_t total)
{
    int i, filled = (int)(percentage(count, total) * 30.0 / 100.0 + 0.5);
    fprintf(out, " %-9s [", label);
    for (i = 0; i < 30; ++i) fputc(i < filled ? '#' : '.', out);
    fprintf(out, "] %6.2f%%\n", percentage(count, total));
}

void print_keywords(FILE *out, const Analysis *result, size_t limit)
{
    size_t order[KEYWORD_COUNT], i, shown = 0;
    keyword_order(result->keyword_counts, order);
    fprintf(out, " %-20s %s\n", "Keyword", "Frequency");
    for (i = 0; i < KEYWORD_COUNT && shown < limit; ++i) {
        size_t k = order[i];
        if (!result->keyword_counts[k]) break;
        fprintf(out, " %-20s %zu\n", c_keywords[k], result->keyword_counts[k]);
        ++shown;
    }
    if (!shown) fprintf(out, " No C11 keywords detected.\n");
}

void print_report(FILE *out, const Analysis *result, int full_keywords)
{
    size_t i;
    char timestamp[64] = "Unavailable";
    struct tm *local = localtime(&result->analyzed_at);
    if (local && !strftime(timestamp, sizeof timestamp, "%Y-%m-%d %H:%M:%S (local time)", local))
        strcpy(timestamp, "Unavailable");
    fprintf(out, "\n==================================================\n"
                 "                 ANALYSIS REPORT\n"
                 "==================================================\n"
                 " Source File         : %s\n Analysis Time       : %s\n\n",
            result->source_path, timestamp);
    fprintf(out, " Total Lines         : %zu\n Code Lines          : %zu\n"
                 " Comment-only Lines  : %zu\n Blank Lines         : %zu\n"
                 " Single-line Comments: %zu\n Block Comments      : %zu\n"
                 " Header Includes     : %zu\n Total Characters    : %zu bytes\n"
                 " Total Keywords      : %zu\n Average Line Length : %.2f bytes\n"
                 " Longest Line Length : %zu bytes\n Longest Line Number : %zu\n"
                 " Longest Line Content:\n%s\n",
            result->total_lines, result->code_lines, result->comment_lines,
            result->blank_lines, result->single_comments, result->block_comments,
            result->include_count, result->total_characters, result->total_keywords,
            result->total_lines ? (double)result->line_characters / (double)result->total_lines : 0.0,
            result->longest_length, result->longest_number,
            result->longest_line ? result->longest_line : "(empty file)");
    fprintf(out, "\n Included Headers / Operands:\n");
    if (!result->include_count) fprintf(out, " (none)\n");
    for (i = 0; i < result->include_count; ++i)
        fprintf(out, " %zu. %s\n", i + 1, result->headers[i][0] ? result->headers[i] : "(missing operand)");
    fprintf(out, "\n--------------------------------------------------\n %s\n"
                 "--------------------------------------------------\n",
            full_keywords ? "ALL DETECTED C11 KEYWORDS" : "MOST USED C11 KEYWORDS (TOP FIVE)");
    print_keywords(out, result, full_keywords ? KEYWORD_COUNT : 5);
    fprintf(out, "\n--------------------------------------------------\n"
                 "                CODE DISTRIBUTION\n"
                 "--------------------------------------------------\n");
    bar(out, "Code", result->code_lines, result->total_lines);
    bar(out, "Comments", result->comment_lines, result->total_lines);
    bar(out, "Blank", result->blank_lines, result->total_lines);
    if (result->unterminated_construct)
        fprintf(out, "\n Note: file ends inside a comment or literal; statistics are best effort.\n");
    fprintf(out, "==================================================\n"
                 "           Analysis Completed Successfully\n"
                 "==================================================\n");
}

int export_report(const char *path, const Analysis *result, char *error, size_t error_size)
{
    FILE *out;
    int failed;
    if (error && error_size) error[0] = '\0';
    if (!result->source_path || !has_extension(path, ".txt")) {
        if (error && error_size) snprintf(error, error_size, "Analyze a file first and choose a .txt report path.");
        return 0;
    }
    /* C11 'x' mode refuses any existing destination, including aliases to source. */
    out = fopen(path, "wx");
    if (!out) {
        if (error && error_size) snprintf(error, error_size,
            "Cannot create report. Choose a new .txt filename in an existing writable folder.");
        return 0;
    }
    print_report(out, result, 1);
    failed = ferror(out);
    if (fclose(out) != 0) failed = 1;
    if (failed) {
        if (error && error_size) snprintf(error, error_size, "Report write failed; a partial report may exist.");
        return 0;
    }
    return 1;
}
