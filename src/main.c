#include "p1.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[]) {
    printf("Writing Assistant 1.0\n");

    if (argc >= 2 && strcmp(argv[1], "--test") == 0) {
        printf("Running tests...\n");
        test_bigrams();
        test_inference();
        printf("All tests passed!\n");
        return 0;
    }

    Bigram bigrams[] = {
        { "of", "this", 2 },
        { "of", "that", 3 },
        { "this", "of", 2 },
    };
    int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);

    bigrams_sort(bigrams, bigrams_count);
    interface_run(bigrams, bigrams_count);
}
