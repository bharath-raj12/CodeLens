#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analyzer.h"
#include "report.h"

/* Dynamically sized console input: paths and spaces are never truncated. */
static char *read_input(void)
{
    size_t length = 0, capacity = 128;
    char *text = malloc(capacity);
    int c;
    if (!text) return NULL;
    while ((c = getchar()) != EOF && c != '\n') {
        if (length + 1 == capacity) {
            char *grown;
            if (capacity > SIZE_MAX / 2) { free(text); return NULL; }
            capacity *= 2;
            grown = realloc(text, capacity);
            if (!grown) { free(text); return NULL; }
            text = grown;
        }
        text[length++] = (char)c;
    }
    if (c == EOF && !length) { free(text); return NULL; }
    text[length] = '\0';
    return text;
}

static char *trim_input(char *text)
{
    size_t length;
    while (isspace((unsigned char)*text)) ++text;
    length = strlen(text);
    while (length && isspace((unsigned char)text[length - 1])) text[--length] = '\0';
    if (length >= 2 && text[0] == '"' && text[length - 1] == '"') {
        text[length - 1] = '\0';
        ++text;
    }
    return text;
}

static void menu(void)
{
    puts("\n==================================================\n"
         "                    CODELENS\n"
         "              C Source File Analyzer\n"
         "                     v1.0.0\n"
         "==================================================\n"
         " [1] Analyze C Source File\n"
         " [2] View Last Analysis Report\n"
         " [3] View Keyword Frequency\n"
         " [4] Export Analysis Report\n"
         " [5] About CodeLens\n"
         " [0] Exit\n"
         "==================================================");
    printf(" Enter your choice: ");
    fflush(stdout);
}

int main(void)
{
    Analysis result;
    char error[512];
    int running = 1;
    analysis_init(&result);
    while (running) {
        char *input, *choice;
        menu();
        input = read_input();
        if (!input) { puts("\nInput ended or memory unavailable. Goodbye."); break; }
        choice = trim_input(input);
        if (strlen(choice) != 1 || choice[0] < '0' || choice[0] > '5') {
            puts("Please enter one number from 0 to 5.");
            free(input);
            continue;
        }
        switch (choice[0]) {
        case '0': running = 0; puts("Thank you for using CodeLens."); break;
        case '1': {
            char *path;
            printf("Enter C source file path: "); fflush(stdout);
            path = read_input();
            if (!path) { running = 0; break; }
            if (analyze_file(trim_input(path), &result, error, sizeof error))
                print_report(stdout, &result, 0);
            else printf("Analysis failed: %s\n", error);
            free(path);
            break;
        }
        case '2':
            if (result.source_path) print_report(stdout, &result, 0);
            else puts("Please analyze a C source file first.");
            break;
        case '3':
            if (result.source_path) print_keywords(stdout, &result, KEYWORD_COUNT);
            else puts("Please analyze a C source file first.");
            break;
        case '4': {
            char *path;
            if (!result.source_path) { puts("Please analyze a C source file first."); break; }
            printf("Enter a new .txt report path (e.g. reports/analysis.txt): "); fflush(stdout);
            path = read_input();
            if (!path) { running = 0; break; }
            if (export_report(trim_input(path), &result, error, sizeof error))
                puts("Report exported successfully.");
            else printf("Export failed: %s\n", error);
            free(path);
            break;
        }
        case '5':
            puts("CodeLens v1.0.0 - C11 Source File Analyzer\n"
                 "An MCA academic project using modular, standard-library C.\n"
                 "Counts physical lines, comments, includes, and 44 C11 keywords.\n"
                 "A lexical statistics tool; see README.md for limitations.");
            break;
        default: break;
        }
        free(input);
    }
    analysis_free(&result);
    return 0;
}
