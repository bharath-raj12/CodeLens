#ifndef CODELENS_KEYWORDS_H
#define CODELENS_KEYWORDS_H

#include <stddef.h>

#define KEYWORD_COUNT 44
extern const char *const c_keywords[KEYWORD_COUNT];
int keyword_index(const char *token, size_t length);
void keyword_order(const size_t counts[KEYWORD_COUNT], size_t order[KEYWORD_COUNT]);

#endif
