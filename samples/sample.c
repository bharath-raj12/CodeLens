#include <stdio.h>

/* Print the sum of the first five integers. */
int main(void)
{
    int total = 0;
    for (int i = 1; i <= 5; ++i) {
        total += i; // Accumulate each number.
    }
    printf("Total: %d\n", total);
    return 0;
}
