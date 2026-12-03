#include "p1.h"
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Prototypes.
static void read_words_from_file( //
    char ***words,
    int *words_cap,
    int *words_count,
    FILE *file,
    bool break_on_newline);
static int read_words(char *words[], int words_cap, FILE *file);
static int grab_word(char word[], int *current_char, FILE *file);
static bool whitespace(char char_check);
static bool sentence_ender(char char_check);

void read_file_as_words(char ***out_words, int *out_words_count, FILE *file) {
    int words_cap = 1000;
    int words_count = 0;
    char **words = malloc(sizeof(char *) * words_cap);

    read_words_from_file(&words, &words_cap, &words_count, file, false);

    *out_words = words;
    *out_words_count = words_count;
}

void read_line_as_words(char ***words, int *words_cap, int *words_count, FILE *file) {
    read_words_from_file(words, words_cap, words_count, file, true);
}

static void read_words_from_file( //
    char ***words,
    int *words_cap,
    int *words_count,
    FILE *file,
    bool break_on_newline) {

    // Read continously until completion while expanding `words`.
    while (true) {
        // Tell `read_words()` to use only the last newly allocated part of `words`,
        // by using pointer addition with `words_count`.
        int read_count = read_words(*words + *words_count, *words_cap - *words_count, file);
        // Zero means we're done reading.
        if (read_count == 0)
            break;
        *words_count += read_count;

        // Check if `read_words()` has yielded because of a newline.
        // We know that a newline is always the character
        // at index 0 in the last string in `words`.
        if ((*words)[*words_count - 1][0] == '\n') {
            free((*words)[*words_count - 1]);
            *words_count -= 1;

            // When reading from the command line, i.e.
            // from stdin, we need to break when reaching
            // a newline. We do that here.
            if (break_on_newline)
                break;
        }

        // Only expand allocation when needed.
        // Reading might have been break'd by a newline,
        // meaning we haven't used the capacity yet.
        if (*words_count >= *words_cap) {
            *words_cap += 1000;
            *words = realloc(*words, sizeof(char *) * *words_cap);
        }
    }
}

/// Read file, separate words, add each word to `word`.
///
/// Each word is a null-terminated string allocated with `malloc()`,
/// that should be freed with `free()`.
///
/// Returns when reaching EOF or newline. A return value of `0`
/// means that EOF is reached. A call might return less than `count`
/// without reaching EOF, in which case another call should be made.
///
/// Reads up to amount given by `count`. Might return a count
/// less than `count`, if EOF or newline is reached.
static int read_words(char *words[], int count, FILE *file) {
    int word_count = 0;

    // HACK: Save last character always. Relevant when
    // calling `read_line_as_words()`. A proper fix would be to
    // move the storage of `current_char` out to `read_line_as_words()`'s callor
    //
    // 'static' means save between functions calls, basically a global variable.
    static int current_char = '\0';
    // `ftell()` returns the file positition. `0` means we're reading
    // the first character. If `stdin` is passed,`ftell()` fails, but
    // assume we're always reading the first character here.
    if (file == stdin || ftell(file) == 0) {
        current_char = fgetc(file);
    }

    // Runs through the words until there are none left or it hits the cap.
    for (int i = 0; i < count; i++) {
        // Allocates memory for an array for a word.
        char *word = malloc(sizeof(char) * 100);
        // Saves length of the current word.
        int word_length = grab_word(word, &current_char, file);
        // Frees memory allocated above if no word is found/length = 0, breaks out of for loop.
        if (word_length == 0) {
            free(word);
            break;
        }
        // Reallocates memory to be correct size as found above.
        word = realloc(word, word_length + 1);
        // Saves the word in our "words" array and increases by 1 to get ready for next word.
        words[word_count] = word;
        word_count += 1;

        // Break on newline, after inserting it as a word.
        if (word_length == 1 && word[0] == '\n')
            break;
    }

    // Returns the count/amount of words in our "words" array.
    return word_count;
}

// Grabs words from file, saves it and returns the length.
// Each newlines is treated as an individual word.
static int grab_word(char word[], int *current_char, FILE *file) {
    int word_length = 0;

    // Skips character if whitespace is true, except break on newline.
    while (whitespace(*current_char) && *current_char != '\n') {
        *current_char = fgetc(file);
    }
    // Break on newlines so we can handle them separately.
    // Check after skipping whitspace to handle "foo\n" and "foo   \n" equally.
    if (*current_char == '\n') {
        word[word_length] = *current_char;
        *current_char = fgetc(file);
        word_length++;
        word[word_length] = '\0';
        return word_length;
    }

    // Uses sentence_ender to check if line/sentence is ended, while loop runs if multiple dots in a
    // row, adds null-termination (\O) at end of word array and returns length.
    if (sentence_ender(*current_char)) {
        while (sentence_ender(*current_char)) {
            word[word_length] = *current_char;
            *current_char = fgetc(file);
            word_length++;
        }
        word[word_length] = '\0';
        return word_length;
    }

    // Saves characters in the "word" array, done after all the above = only letters are saved.
    while (*current_char != EOF && !sentence_ender(*current_char) && !whitespace(*current_char)) {
        // Uses tolower to normalize (makes sure the same word is stored as the same token,
        // capitalization messes with it).
        word[word_length] = tolower(*current_char);
        *current_char = fgetc(file);
        word_length++;
    }

    // TODO: Use 'central exit cleanup' design pattern.

    // Closes off the array with a null-termination and returns the length.
    word[word_length] = '\0';
    return word_length;
}

// TODO: Instead black-listing with 'whitespace()', we
// should white-list with a 'word_char()' or similar.

// Checks if char is whitespace/needs to be skipped.
static bool whitespace(char ch) {

    return isspace(ch)
        // Check if the string contains the char
        || strchr("()[],\"", ch) != NULL;
}

// Checks if line/sentence has ended with a dot.
static bool sentence_ender(char ch) {

    return ch == '.';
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

    {
        // Test `read_file_as_words()`

        char **words;
        int words_count;
        read_file_as_words(&words, &words_count, file);

        // Expect to read entire file
        assert(words_count == valid_words_count);

        for (int i = 0; i < words_count; ++i)
            assert(strcmp(words[i], valid_words[i]) == 0);

        for (int i = 0; i < words_count; ++i)
            free(words[i]);
        free(words);
    }

    rewind(file);

    {
        // Test `read_line_as_words()`

        int words_cap = 5;
        char **words = malloc(sizeof(char *) * words_cap);
        int words_count = 0;

        // Read first line, 5 words
        read_line_as_words(&words, &words_cap, &words_count, file);
        // Expect to read only up to the first newline
        assert(words_count == 5);

        // Read second line, 5 words
        read_line_as_words(&words, &words_cap, &words_count, file);
        assert(words_count == 10);

        // Read EOF
        read_line_as_words(&words, &words_cap, &words_count, file);
        assert(words_count == 10);

        for (int i = 0; i < words_count; ++i)
            assert(strcmp(words[i], valid_words[i]) == 0);

        for (int i = 0; i < words_count; ++i)
            free(words[i]);
        free(words);
    }

    fclose(file);
}
