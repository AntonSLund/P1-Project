#include "p1.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX(A, B) ((A) >= (B) ? (A) : (B))
#define MIN(A, B) ((A) <= (B) ? (A) : (B))

static int generate_text(
    Interface *interface, const char *word0, const char *word1, const char *new_words[], int new_words_cap);
static void prompt_post_generation_command(
    Interface *interface, int *save_count, bool *save_all, bool *regenerate_text, bool *quit);
static int read_command_line(
    char line[], int line_cap, const char *prompt, FILE *input_pipe, FILE *output_pipe);
static char *duplicate_string(const char *str);
static void print_array(const char **word_array, int amount_of_words, FILE *output_pipe, bool less_than_3);

void interface_run(Interface *interface) {
    FILE *out = interface->output_pipe;

    // Expect at least 64 words on every run.
    int user_input_cap = 64;
    char **user_input_array = malloc(sizeof(char *) * user_input_cap);
    int amount_of_words = 0;

    while (true) {
        bool less_than_3;
        fprintf(out, "\nWrite text (<Enter> to continue)\n\n> ");
        print_array((const char**)user_input_array, amount_of_words, out, false);

        read_words_from_file(
            &user_input_array, &user_input_cap, &amount_of_words, interface->input_pipe, true);

        bool quit = false;
        while (true) {
            const char *new_words[100];
            int new_word_count = generate_text(
                interface,
                user_input_array[amount_of_words - 2],
                user_input_array[amount_of_words - 1],
                new_words,
                sizeof(new_words) / sizeof(new_words[0]));

            fprintf(out, "\n");
            if (amount_of_words > 3) {
                fprintf(out, "...");
            }
            print_array((const char**)user_input_array, amount_of_words, out, true);

            fprintf(out, " + ");
            print_array(new_words, new_word_count, out, false);

            fprintf(out, "\n\n");

            fprintf(
                out,
                "Count of generated words to save (integer) "
                "/ Save all (a) / Regenerate (r) / Quit (q)?\n");
            int save_count;
            bool save_all = false;
            bool regenerate_text = false;
            prompt_post_generation_command(
                interface, &save_count, &save_all, &regenerate_text, &quit);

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

    fprintf(out, "--- Final text ---\n");
    print_array((const char**)user_input_array, amount_of_words, out, false);
    fprintf(out, "\n------------------\n");

    for (int i = 0; i < amount_of_words; i++) {
        free(user_input_array[i]);
    }
    free(user_input_array);
}

static int generate_text(
    Interface *interface,
    const char *word0,
    const char *word1,
    const char *new_words[],
    int new_words_cap) {

    int new_word_count = 0;

    while (new_word_count < new_words_cap) {
        new_words[new_word_count] = trigrams_predict(
            interface->trigrams,
            interface->trigrams_count,
            interface->bigrams,
            interface->bigrams_count,
            word0,
            word1);
        word0 = word1;
        word1 = new_words[new_word_count];
        new_word_count += 1;

        if (word1[0] == '.') {
            break;
        }
    }
    return new_word_count;
}

/// Asks user how many words to save, or to save all, regenerate, or quit.
static void prompt_post_generation_command(
    Interface *interface, int *save_count, bool *save_all, bool *regenerate_text, bool *quit) {
    while (true) {
        char line[100];
        int line_len = read_command_line(
            line,
            sizeof(line) / sizeof(line[0]),
            "? ",
            interface->input_pipe,
            interface->output_pipe);
        if (line_len == 0) {
            fprintf(interface->output_pipe, "Error occured.\n");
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
            fprintf(interface->output_pipe, "Invalid input: malformed integer.\n");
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
static int read_command_line(
    char line[], int line_cap, const char *prompt, FILE *input_pipe, FILE *output_pipe) {
    while (true) {
        if (feof(stdin))
            return 0;
        fprintf(output_pipe, "%s", prompt);
        // Reads at most `count - 1` characters, see docs.
        fgets(line, line_cap, input_pipe);
        int len = strlen(line);
        // Empty line is an error.
        if (len == 0 || line[0] == '\n') {
            return 0;
        }
        if (line[len - 1] != '\n') {
            // Line without '\n' means input was too long, which is invalid.
            fprintf(output_pipe, "Invalid input: line too long.\n");

            // Skip until EOF or after next newline before trying again.
            int ch;
            while ((ch = fgetc(input_pipe)) != EOF && ch != '\n')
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
    {
        Bigram bigrams[] = {
            { "when", "we", 1 },
            { "we", "speak", 1 },
            { "speak", "of", 1 },
            { "of", "free", 1 },
            { "free", "software", 1 },
            { "software", "we", 1 },
            { "we", "are", 1 },
            { "are", "referring", 1 },
            { "referring", "to", 1 },
            { "to", "freedom", 1 },
            { "freedom", "not", 1 },
            { "not", "price", 1 },
            { "price", ".", 1 },
        };
        Trigram trigrams[] = {
            { "when", "we", "speak", 1 },
            { "we", "speak", "of", 1 },
            { "speak", "of", "free", 1 },
            { "of", "free", "software", 1 },
            { "free", "software", "we", 1 },
            { "software", "we", "are", 1 },
            { "we", "are", "referring", 1 },
            { "are", "referring", "to", 1 },
            { "referring", "to", "freedom", 1 },
            { "to", "freedom", "not", 1 },
            { "freedom", "not", "price", 1 },
            { "not", "price", ".", 1 },
        };
        int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);
        int trigrams_count = sizeof(trigrams) / sizeof(trigrams[0]);

        FILE *input = tmpfile();
        FILE *output = tmpfile();

        fputs("speak of free\n2\n\nq\n", input);
        rewind(input);

        Interface interface = { trigrams, trigrams_count, bigrams, bigrams_count, input, output };

        interface_run(&interface);

        rewind(output);
        char text[10000];
        fread(text, 1, 10000, output);

        char *final_text = strstr(text, "--- Final text ---") + 19;
        char *final_text_end = strstr(final_text, "------------------") - 1;
        *final_text_end = '\0';

        char *v = strtok(final_text, " ");
        int words_count = 1;
        while ((v = strtok(NULL, " "))) {
            words_count += 1;
        }

        assert(words_count == 5);

        fclose(input);
        fclose(output);
    }
    {
        Bigram bigrams[] = {
            { "when", "we", 1 },
            { "we", "speak", 1 },
        };
        Trigram trigrams[] = {
            { "when", "we", "speak", 1 },
            { "we", "when", "running", 1 },
        };
        int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);
        int trigrams_count = sizeof(trigrams) / sizeof(trigrams[0]);

        FILE *input = tmpfile();
        FILE *output = tmpfile();

        fputs("when we\n1\n\nq\n", input);
        rewind(input);

        Interface interface = { trigrams, trigrams_count, bigrams, bigrams_count, input, output };

        interface_run(&interface);

        rewind(output);
        char text[10000];
        fread(text, 1, 10000, output);

        char *final_text = strstr(text, "--- Final text ---") + 19;
        char *final_text_end = strstr(final_text, "------------------") - 1;
        *final_text_end = '\0';

        const char* user_text = "when we ";
        const char* generated_text = "speak";
        const char* user = strstr(final_text, user_text);
        const char* generated = user + strlen(user_text);
        assert(strncmp(generated, generated_text, strlen(generated_text)) == 0);

        fclose(input);
        fclose(output);
    }
}

static void print_array(const char **word_array, int amount_of_words, FILE *output_pipe, bool less_than_3) {
    if (less_than_3 == false) {
        for (int i = 0; i < amount_of_words; ++i) {
            if (i != 0 && strcmp(word_array[i], ".") != 0)
                fprintf(output_pipe, " ");
            fprintf(output_pipe, "%s", word_array[i]);
        }
    }else {
        for (int i = 0; i < MIN(3, amount_of_words); ++i) {
            if (i != 0 && strcmp(word_array[MAX(0, amount_of_words - 3) + i], ".") != 0)
                fprintf(output_pipe, " ");
            fprintf(output_pipe, "%s", word_array[MAX(0, amount_of_words - 3) + i]);
        }
    }
}