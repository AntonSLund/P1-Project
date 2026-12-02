#include "p1.h"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    /// Required, file path of training data file
    const char *train_data_filename;
    /// Optional, `true` if `--test` is present
    bool run_tests_and_exit;
    /// Optional, `true` if `--train-only` is present
    bool train_only_then_exit;
} Args;

static Args parse_args(int argc, char *argv[]);

/// Read file into array of words.
///
/// @param train_data_filename File path of training data text file
/// @param[out] out_words Array of words as null-terminated strings
/// @param[out] out_words_count Count of words in `*out_words`
/// @returns EXIT_SUCCESS, or EXIT_FAILURE on error
///
/// Each strings in the `*out_words` array is allocated with `malloc()` and should be free'd with
/// `free()`. The `*out_word` array itself is also allocated with `malloc()`, and should likewise
/// also be free'd with `free()`.
static int read_words_from_file(
    const char *train_data_filename, char ***out_words, int *out_words_count);

int main(int argc, char *argv[]) {
    printf("Writing Assistant (%s)\n", GIT_HASH);

    Args args = parse_args(argc, argv);

    if (args.run_tests_and_exit) {
        printf("Running tests...\n");
        test_tokenization();
        test_bigrams();
        test_inference();
        printf("All tests passed!\n");
        return EXIT_SUCCESS;
    }

    char **words;
    int words_count;
    if (read_words_from_file(args.train_data_filename, &words, &words_count) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    // The theoretical limit is `words_cap - 1` bigrams.
    //`words_cap` is beyond good enough.
    int bigrams_cap = words_count;
    Bigram *bigrams = malloc(sizeof(Bigram) * bigrams_cap);
    int bigrams_count = count_bigrams(bigrams, bigrams_cap, words, words_count);
    printf("Counted %d unique bigrams\n", bigrams_count);

    bigrams_sort(bigrams, bigrams_count);

    if (args.train_only_then_exit)
        goto leave_with_cleanup;

    interface_run(bigrams, bigrams_count);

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
            // Anormal execution; skip checks.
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

static int read_words_from_file(
    const char *train_data_filename, char ***out_words, int *out_words_count) {
    // Open file in reading mode (r), and in byte mode (b).
    // Byte mode makes reading more reliable on Windows, no effect on Linux.
    FILE *file = fopen(train_data_filename, "rb");

    if (!file) {
        printf("Error: Could not open file \"%s\": %s\n", train_data_filename, strerror(errno));
        return EXIT_FAILURE;
    }

    int words_cap = 1000;
    char **words = malloc(sizeof(char *) * words_cap);
    int words_count = 0;

    // Read continously until completion while expanding `words`.
    while (true) {
        // Tell `read_words()` to use only the last newly allocated part of `words`,
        // by using pointer addition with `words_count`.
        int read_count = read_words(words + words_count, words_cap - words_count, file, true);
        // Zero means we're done reading.
        if (read_count == 0)
            break;
        words_count += read_count;
        // Reading less than word capacity means we're done.
        if (words_count < words_cap)
            break;

        words_cap += 1000;
        words = realloc(words, sizeof(char *) * words_cap);
    }
    printf("Read %d words\n", words_count);

    fclose(file);

    *out_words = words;
    *out_words_count = words_count;

    return EXIT_SUCCESS;
}
