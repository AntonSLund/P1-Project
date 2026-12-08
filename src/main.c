#include "collections.h"
#include "p1.h"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    /// Required, file path of training data file
    const char *train_data_filename;
    /// Optional, `true` if `--test` is present
    bool run_tests_and_exit;
    /// Optional, `true` if `--train-only` is present
    bool train_only_then_exit;
} Args;

static Args parse_args(int argc, char *argv[]);

int main(int argc, char *argv[]) {
    printf("Writing Assistant (%s)\n", GIT_HASH);

    Args args = parse_args(argc, argv);

    if (args.run_tests_and_exit) {
        printf("Running tests...\n");
        test_tokenization();
        test_bigrams();
        test_inference();
        test_interface();
        test_collections();
        printf("All tests passed!\n");
        return EXIT_SUCCESS;
    }

    srand(time(NULL));
    int words_cap = 1000;
    char **words = malloc(sizeof(char *) * words_cap);
    int words_count = 0;
    FILE *file = fopen(args.train_data_filename, "rb");

    if (!file) {
        printf(
            "Error: Could not open file \"%s\": %s\n", args.train_data_filename, strerror(errno));
        return EXIT_FAILURE;
    }
    read_words_from_file(&words, &words_cap, &words_count, file, false);
    printf("Read %d words\n", words_count);

    fclose(file);

    // The theoretical limit is `words_cap - 1` bigrams.
    //`words_cap` is beyond good enough.
    int bigrams_cap = words_count;
    Bigram *bigrams = malloc(sizeof(Bigram) * bigrams_cap);
    int bigrams_count = count_bigrams(bigrams, bigrams_cap, words, words_count);
    printf("Counted %d unique bigrams\n", bigrams_count);

    bigrams_sort(bigrams, bigrams_count);

    if (args.train_only_then_exit)
        goto leave_with_cleanup;

    Interface interface = {
        .bigrams = bigrams,
        .bigrams_count = bigrams_count,
        .input_pipe = stdin,
        .output_pipe = stdout,
    };

    interface_run(&interface);

leave_with_cleanup:
    free(bigrams);
    for (int i = 0; i < words_count; ++i)
        free(words[i]);
    free(words);
}

static char *help_msg
    = "Usage: ./p1 <training data file> [options]\n"
      "Options:\n"
      "    --help          Print help message and exit\n"
      "    --test          Execute unit tests and exit\n"
      "    --train-only    Read words, count bigrams, then exit\n";

static Args parse_args(int argc, char *argv[]) {
    Args args = { 0 };

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0) {
            printf("%s", help_msg);
            exit(EXIT_SUCCESS);
        } else if (strcmp(argv[i], "--test") == 0) {
            args.run_tests_and_exit = true;
            // A normal execution; skip checks.
            return args;
        } else if (strcmp(argv[i], "--train-only") == 0) {
            args.train_only_then_exit = true;
        } else {
            if (args.train_data_filename) {
                printf("Error: Argument for training data already specified\n");
                exit(EXIT_FAILURE);
            }
            args.train_data_filename = argv[i];
        }
    }

    if (!args.train_data_filename) {
        printf("Error: No argument for training data specified\n");
        printf("Usage: ./p1 <training data filename>\n");
        exit(EXIT_FAILURE);
    }

    return args;
}
