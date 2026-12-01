#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    if (CHAR_BIT != 8) {
        fprintf(stderr, "Host C byte has %d bits; USART tests require 8.\n", CHAR_BIT);
        return EXIT_FAILURE;
    }

    puts("Native build smoke check passed.");
    return EXIT_SUCCESS;
}
