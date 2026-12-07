#include "p1.h"
#include <assert.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static int read_word(char word[], int word_size);
static int put_word_in_array(char *words[], int* amount_of_words);
static int generate_text(Bigram bigrams[], int bigrams_count, char* word[], int amount_of_words, const char* new_words[]);
static int read_integer_from_stdin(int new_word_count);
static char read_yn_char_from_stdin(void);

void interface_run(Bigram bigrams[], int bigrams_count) {
    int generative_count = 0;
    int user_input_cap = 10000;
    char** user_input_array = malloc(sizeof(char*) * user_input_cap);
    char y_or_n = ' ';
    bool regenerate_b = false;
    int amount_of_words = 0;
    char* new_words[100];


    while (true){
        // Reads user input via "stdin"
        printf("Please enter input words\nWhen finished, press enter.\n>");
        read_words_from_file(&user_input_array, &user_input_cap, &amount_of_words, stdin, true);
        printf("\n>");

        while (true) {
            // Generates text using bigram
            printf("Generated text:\n>");
            int new_word_count = generate_text(bigrams, bigrams_count, user_input_array, amount_of_words, (const char **)new_words);

            // TODO: print user_input_array + output fra bigrams_predict

            // Collects integer that decides how many words to keep
            printf("\nHow many words do you wish to keep (positive integer, 0 to cancel)?\n");
            generative_count = read_integer_from_stdin(new_word_count);

            // Ends program if user no longer wish to generate text
            if (generative_count == 0) {
                break;
            }

            // Print user_input_array + chosen output from generate_text
            for (int i = 0; i < amount_of_words; i++) {
                printf("%s ",user_input_array[i]);
            }
            for (int i = 0; i < generative_count; i++) {
                printf("%s ",new_words[i]);
            }
            printf("\n");

            // TODO: Don't ask to regenerate text that the user has already said yes to
            // by entering a number >0.

            //checks whether user wishes to regenerate text
            printf("\nDo you wish to regenerate text (y/n)?\n");
            y_or_n = read_yn_char_from_stdin();
            if (y_or_n == 'n') {
                // TODO: first check if there is space for it, otherwise reallocate room for it.
                user_input_array = realloc(user_input_array, sizeof(char*)*(amount_of_words + generative_count));
                // TODO: mby add generated word strings to words array at the end of it,
                for (int i = 0; i < generative_count; i++) {
                    user_input_array[amount_of_words + i] = new_words[i];
                }
                amount_of_words += generative_count;
                printf("Kept text: ");
                for (int i = 0; i < amount_of_words; i++) {
                    printf("%s ", user_input_array[i]);
                }
                printf("\nNew ");
                //jump to generating more words or write additional text and then generate text.
            }
            y_or_n = '_'; //"resets" y_or_n
        }
        break;
    }

    // Prints final text and frees array
    printf("Your final text is: \n");
    for (int i=0; i < amount_of_words; i++) {
        printf(" %s ", user_input_array[i]);
        free(user_input_array[i]);
        if ((i % 6) > 1 ) {
            printf("  \n");
        }
    }
    free(user_input_array);
}

static int generate_text(Bigram bigrams[], int bigrams_count, char* word[], int amount_of_words, const char* new_words[]) {
    new_words[0] = bigrams_predict(bigrams, bigrams_count, word[amount_of_words-1]);
    for (int i = 0; i < amount_of_words; i++) {
        printf("%s%s", i?" ":"", word[i]);
    }
    int new_word_count = 0;
    while (true) {
        printf(" %s", new_words[new_word_count]);
        new_words[new_word_count + 1] = bigrams_predict(bigrams, bigrams_count, new_words[new_word_count]);
        if (new_words[new_word_count + 1][0] == '.') {
            new_word_count += 1;
            printf("%s", new_words[new_word_count]);
            break;
        }
        new_word_count += 1;
    }
    printf("\n");
    return new_word_count;
}

// Failsafe for command line, used to only read integers.
// Array is used for scan. Standard scan in c without it would not skip previous input error when trying again.
static int read_integer_from_stdin(int new_word_count) {
    int value;
    while (true)  {
        printf("> ");
        char line[64];
        fgets(line, 63, stdin);

        if ((sscanf(line, " %d", &value) == 1 ) && (value <= new_word_count))
            break;

        printf("Invalid input\n");
    }

    return value;
}

// Failsafe for command line, used to only read chars.
// Array is used for scan. Standard scan in c without it would not skip previous input error when trying again.
static char read_yn_char_from_stdin(void) {
    char value;
    while (true)  {
        printf("> ");
        char line[64];
        fgets(line, 63, stdin);

        if (sscanf(line, " %c", &value) == 1)
            break;

        printf("Invalid input\n");
    }

    return value;
}
