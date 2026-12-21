/* A multiline comment:
   int, while and return here are ignored.

   End of the comment. */

#include <stdio.h>
int main(void) /* first */ /* second */
{
    const char *text = "// not a comment; /* neither is this */";
    const char *quote = "An escaped quote: \" and the word int";
    char apostrophe = '\''; // Real single-line comment.
    printf("%s %s %c\n", text, quote, apostrophe);
    return 0;
}
