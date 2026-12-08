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
static void prompt_post_generation_command(
    int *save_count, bool *save_all, bool *regenerate_text, bool *quit);
static int read_command_line(char line[], int line_cap, const char *prompt);
static char *duplicate_string(const char *str);

void interface_run(Bigram bigrams[], int bigrams_count) {
    // Expect at least 64 words on every run.
    int user_input_cap = 64;
    char **user_input_array = malloc(sizeof(char *) * user_input_cap);
    int amount_of_words = 0;

    while (true) {
        // printf("\nWrite text (<Enter> when finished)\n> ");

        printf("\nWrite text (<Enter> to continue)\n\n> ");
        for (int i = 0; i < amount_of_words; i++) {
            printf("%s ", user_input_array[i]);
        }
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

            printf(
                "Count of generated words to save (integer) "
                "/ Save all (a) / Regenerate (r) / Quit (q)?\n");
            int save_count;
            bool save_all = false;
            bool regenerate_text = false;
            prompt_post_generation_command(&save_count, &save_all, &regenerate_text, &quit);

            if (regenerate_text) {
                continue;
            } else if (quit) {
                break;
            }

            if (save_all) {
                save_count = new_word_count;
            } else {
                save_count = MIN(save_count, new_word_count);
            }

            if (amount_of_words + save_count > user_input_cap) {
                // *= 2 is a smart engineering trick. Ask me if you're interested. -Simone
                user_input_cap *= 2;

                user_input_array = realloc(user_input_array, sizeof(char *) * user_input_cap);
            }

            for (int i = 0; i < save_count; i++) {
                // Duplicate string, to avoid mixing owned with non-owned data. Important for
                // knowing what to free.
                user_input_array[amount_of_words] = duplicate_string(new_words[i]);
                amount_of_words += 1;
            }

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

static void prompt_post_generation_command(
    int *save_count, bool *save_all, bool *regenerate_text, bool *quit) {
    while (true) {
        char line[100];
        int line_len = read_command_line(line, sizeof(line) / sizeof(line[0]), "? ");
        if (line_len == 0) {
            printf("Error occured.\n");
            exit(EXIT_FAILURE);
        }

        if (line[0] == 'a') {
            *save_all = true;
            break;
        } else if (line[0] == 'r') {
            *regenerate_text = true;
            break;
        } else if (line[0] == 'q') {
            *quit = true;
            break;
        } else if (sscanf(line, " %d", save_count) != 1) {
            printf("Invalid input: malformed integer.\n");
            continue;
        }

        break;
    }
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

void test_interface(void) {
    // When we speak of free software, we are referring to freedom, not price.

    Bigram bigrams[] = {
        { "of", "this", 2 },
        { "of", "that", 3 },
        { "this", "of", 2 },
    };
    int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);
}
