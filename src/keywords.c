#include <string.h>
#include "keywords.h"

const char *const c_keywords[KEYWORD_COUNT] = {
    "auto", "break", "case", "char", "const", "continue", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if",
    "inline", "int", "long", "register", "restrict", "return", "short",
    "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
    "unsigned", "void", "volatile", "while", "_Alignas", "_Alignof",
    "_Atomic", "_Bool", "_Complex", "_Generic", "_Imaginary", "_Noreturn",
    "_Static_assert", "_Thread_local"
};

int keyword_index(const char *token, size_t length)
{
    size_t i;
    for (i = 0; i < KEYWORD_COUNT; ++i) {
        if (strlen(c_keywords[i]) == length &&
            strncmp(token, c_keywords[i], length) == 0) return (int)i;
    }
    return -1;
}

/* Insertion sort: frequency descending, alphabetical for ties. */
void keyword_order(const size_t counts[KEYWORD_COUNT], size_t order[KEYWORD_COUNT])
{
    size_t i;
    for (i = 0; i < KEYWORD_COUNT; ++i) {
        size_t j = i;
        while (j > 0 && (counts[i] > counts[order[j - 1]] ||
               (counts[i] == counts[order[j - 1]] &&
                strcmp(c_keywords[i], c_keywords[order[j - 1]]) < 0))) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = i;
    }
}
