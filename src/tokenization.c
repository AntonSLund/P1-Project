#include "p1.h"
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Prototypes.
static int read_words(char *words[], int words_cap, FILE *file, bool catch_newline);
static int grab_word(char word[], int *current_char, FILE *file, bool catch_newline);
static bool whitespace(char char_check);
static bool sentence_ender(char char_check);

void read_words_from_file(
    char ***words, int *words_cap, int *words_count, FILE *file, bool catch_newline) {
    // Read continuously until completion (a manual break is hit) while expanding `words`.
    while (true) {
        // Tell `read_words()` to use only the last newly allocated part of `words`,
        // by using pointer addition with `words_count`.
        int read_count = read_words(
            *words + *words_count, *words_cap - *words_count, file, catch_newline);
        // Zero means we're done reading.
        if (read_count == 0)
            break;
        *words_count += read_count;
        // Reading less than word capacity means we're done.
        if (*words_count < *words_cap)
            break;

        *words_cap += 1000;
        *words = realloc(*words, sizeof(char *) * *words_cap);
    }
}

static int read_words(char *words[], int words_cap, FILE *file, bool catch_newline) {
    int word_count = 0;
    int current_char = fgetc(file);

    // Runs through the words until there are none left or it hits the cap.
    for (int i = 0; i < words_cap; i++) {
        // Allocates memory for an array for a word.
        // Some 'words' in the CUAD dataset are above 100, 200 seems to work.
        char *word = malloc(sizeof(char) * 200);
        // Saves length of the current word.
        int word_length = grab_word(word, &current_char, file, catch_newline);
        // Frees memory allocated above if no word is found/length = 0, breaks out of for loop.
        if (word_length == 0 || word[0] == '\n') {
            free(word);
            break;
        }
        // Reallocates memory to be correct size as found above.
        word = realloc(word, word_length + 1);
        // Saves the word in our "words" array and increases by 1 to get ready for next word.
        words[word_count] = word;
        word_count += 1;
    }

    // Returns the count/amount of words in our "words" array.
    return word_count;
}

// Grabs words from file, saves it and returns the length.
static int grab_word(char word[], int *current_char, FILE *file, bool catch_newline) {
    int word_length = 0;

    // Skips character if whitespace is true.
    while (whitespace(*current_char) || (!catch_newline && *current_char == '\n')) {
        *current_char = fgetc(file);
    }

    // If input is from main, bool is false, if from interface bool true and ends
    if (*current_char == '\n' && catch_newline) {
        word[word_length] = *current_char;
        word_length++;
        word[word_length] = '\0';
        return word_length;
    }

    // Uses sentence_ender to check if line/sentence is ended, while loop runs if multiple dots in a
    // row, adds null-termination (\O) at end of word array and returns length.
    if (sentence_ender(*current_char)) {
        while (sentence_ender(*current_char)) {
            word[word_length] = '.';
            *current_char = fgetc(file);
            word_length++;
        }
        word[word_length] = '\0';
        return word_length;
    }

    // Saves characters in the "word" array, done after all the above = only letters are saved.
    while (*current_char != EOF && !sentence_ender(*current_char) && !whitespace(*current_char) && *current_char != '\n') {

        // Uses tolower to normalize (makes sure the same word is stored as the same token,
        // capitalization messes with it).
        word[word_length] = tolower(*current_char);
        *current_char = fgetc(file);
        word_length++;
    }

    // Closes off the array with a null-termination and returns the length.
    word[word_length] = '\0';
    return word_length;
}

// Checks if char is whitespace/needs to be skipped.
static bool whitespace(char ch) {
    return (isspace(ch) && ch != '\n')
        // Check if the string contains the char, if found turns it to "!= NULL" meaning true for
        // the bool.
        || (ch != '\0' && strchr("-_()[]:;,\"", ch) != NULL)
        || (ch >= '0' && ch <= '9');
}

// Checks if line/sentence has ended with a dot.
static bool sentence_ender(char ch) {

    return ch != '\0' && strchr(".!?", ch) != NULL;
}

void test_tokenization(void) {
    const char *text
        = "Hello world. This is\n"
          "(one or more) test.\n";

    const char *valid_words[] = {
        "hello",
        "world",
        ".",
        "this",
        "is",
        "one",
        "or",
        "more",
        "test",
        ".",
    };
    int valid_words_count = sizeof(valid_words) / sizeof(valid_words[0]);

    FILE *file = tmpfile();

    fputs(text, file);
    rewind(file);

    int words_cap = 1000;
    char **words = malloc(sizeof(char *) * words_cap);
    int words_count = 0;
    read_words_from_file(&words, &words_cap, &words_count, file, false);

    fclose(file);

    assert(words_count == valid_words_count);
    for (int i = 0; i < valid_words_count; ++i)
        assert(strcmp(words[i], valid_words[i]) == 0);

    for (int i = 0; i < words_count; ++i)
        free(words[i]);
    free(words);
}
