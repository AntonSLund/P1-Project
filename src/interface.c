#include "p1.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(A, B) ((A) >= (B) ? (A) : (B))
#define MIN(A, B) ((A) <= (B) ? (A) : (B))

static int generate_text(
    Bigram bigrams[],
    int bigrams_count,
    const char *last_word,
    const char *new_words[],
    int new_words_cap);
static int read_command_line(char line[], int line_cap, const char *prompt);
static char *duplicate_string(const char *str);

void interface_run(Bigram bigrams[], int bigrams_count) {
    // Expect at least 64 words on every run.
    int user_input_cap = 64;
    char **user_input_array = malloc(sizeof(char *) * user_input_cap);
    int amount_of_words = 0;

    while (true) {
        printf("\nWrite text (<Enter> when finished)\n> ");
        read_words_from_file(&user_input_array, &user_input_cap, &amount_of_words, stdin, true);

        bool quit = false;
        while (true) {
            const char *new_words[100];
            int new_word_count = generate_text(
                bigrams,
                bigrams_count,
                user_input_array[amount_of_words - 1],
                new_words,
                sizeof(new_words) / sizeof(new_words[0]));

            printf("\n");
            if (amount_of_words > 3) {
                printf("...");
            }
            for (int i = 0; i < MIN(3, amount_of_words); ++i) {
                printf("%s ", user_input_array[MAX(0, amount_of_words - 3) + i]);
            }
            printf("+");
            for (int i = 0; i < new_word_count; ++i) {
                printf(" %s", new_words[i]);
            }
            printf("\n\n");

            printf("Count of generated words to save (integer, 'r' = regenerate, 'q' = quit)?\n");
            int save_count;
            bool regenerate_text = false;
            while (true) {
                char line[100];
                int line_len = read_command_line(line, sizeof(line) / sizeof(line[0]), "? ");
                if (line_len == 0) {
                    printf("Error occured.\n");
                    exit(EXIT_FAILURE);
                }

                if (line[0] == 'r') {
                    regenerate_text = true;
                    break;
                } else if (line[0] == 'q') {
                    quit = true;
                    break;
                } else if (sscanf(line, " %d", &save_count) != 1) {
                    printf("Invalid input: malformed integer.\n");
                    continue;
                }

                break;
            }

            if (regenerate_text) {
                continue;
            } else if (quit) {
                break;
            }

            save_count = MIN(save_count, new_word_count);

            if (amount_of_words + save_count > user_input_cap) {
                // The rationale for doubling the capacity is that we want to balance the allocation
                // overhead (how much unusued memory we've allocated) and the amount of calls to
                // `realloc()`. On calls to `realloc()`, the runtime might have to  move the data to
                // new location with sufficient space. The larger the allocation, the slower this
                // is. By doubling the capacity, we ensure always to be within a factor 2 of the
                // amount memory we need with log_2(n) allocations for n elements.
                user_input_cap *= 2;

                user_input_array = realloc(user_input_array, sizeof(char *) * user_input_cap);
            }

            for (int i = 0; i < save_count; i++) {
                user_input_array[amount_of_words] = duplicate_string(new_words[i]);
                amount_of_words += 1;
            }

            printf("--- Current text ---\n");
            for (int i = 0; i < amount_of_words; i++) {
                printf("%s ", user_input_array[i]);
            }
            printf("\n--------------------\n");

            break;
        }

        if (quit) {
            break;
        }
    }

    printf("--- Final text ---\n");
    for (int i = 0; i < amount_of_words; i++) {
        printf("%s ", user_input_array[i]);
    }
    printf("\n------------------\n");

    for (int i = 0; i < amount_of_words; i++) {
        free(user_input_array[i]);
    }
    free(user_input_array);
}

static int generate_text(
    Bigram bigrams[],
    int bigrams_count,
    const char *last_word,
    const char *new_words[],
    int new_words_cap) {

    int new_word_count = 0;

    while (new_word_count < new_words_cap) {

        new_words[new_word_count] = bigrams_predict(bigrams, bigrams_count, last_word);
        last_word = new_words[new_word_count];
        new_word_count += 1;

        if (last_word[0] == '.') {
            break;
        }
    }
    return new_word_count;
}

// Reads a valid line of text from stdin.
//
// Valid means the line is non-empty and shorter than `line_cap`.
//
// Returns the count in characters written to `line`, or 0 on error/EOF.
static int read_command_line(char line[], int line_cap, const char *prompt) {
    while (true) {
        if (feof(stdin))
            return 0;
        printf("%s", prompt);
        // Reads at most `count - 1` characters, see docs.
        fgets(line, line_cap, stdin);
        int len = strlen(line);
        // Empty line is an error.
        if (len == 0 || line[0] == '\n') {
            return 0;
        }
        if (line[len - 1] != '\n') {
            // Line without '\n' means input was too long, which is invalid.
            printf("Invalid input: line too long.\n");

            // Skip until EOF or after next newline before trying again.
            int ch;
            while ((ch = fgetc(stdin)) != EOF && ch != '\n')
                ;
        }
        return len;
    }
}

/// Allocate new string and copy content.
///
/// The returned string should be free'd with `free()`.
///
/// @param str Null-terminated string to duplicate
/// @returns Null-terminated string allocated with `malloc()` with contents of `str
static char *duplicate_string(const char *str) {
    char *allocated_str = malloc((strlen(str) + 1) * sizeof(char));
    strcpy(allocated_str, str);
    return allocated_str;
}
