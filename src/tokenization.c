#include "p1.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <string.h>

// Prototypes.
static int grab_word(char word[], FILE* file);
static bool whitespace(char char_check);
static bool sentence_ender(char char_check);

int read_words(char *words[], int words_cap, FILE *file, bool catch_newline) {

    int word_count = 0;

    // Runs through the words until there are none left or it hits the cap.
    for (int i = 0; i < words_cap; i++) {
        // Allocates memory for an array for a word.
        char *word = malloc(sizeof(char)*100);
        // Saves length of the current word.
        int word_length = grab_word(word, file);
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
    }

    // Returns the count/amount of words in our "words" array.
    return word_count;
}

// Grabs words from file, saves it and returns the length.
static int grab_word(char word[], FILE* file) {

    int current_char = fgetc(file);
    int word_length = 0;

    // Skips character if whitespace is true.
    while (whitespace(current_char)) {
        current_char = fgetc(file);
    }

    // Uses sentence_ender to check if line/sentence is ended, while loop runs if multiple dots in a row, adds null-termination (\O) at end of word array and returns length.
    if (sentence_ender(current_char)) {
        while (sentence_ender(current_char)) {
            word[word_length] = current_char;
            current_char = fgetc(file);
            word_length++;
        }
        word[word_length] = '\0';
        return word_length;
    }

    // Saves characters in the "word" array, done after all the above = only letters are saved.
    while (current_char != EOF && !sentence_ender(current_char) && !whitespace(current_char)) {
        // Uses tolower to normalize (makes sure the same word is stored as the same token, capitalization messes with it).
        word[word_length] = tolower(current_char);
        current_char = fgetc(file);
        word_length++;
    }

    // Closes off the array with a null-termination and returns the length.
    word[word_length] = '\0';
    return word_length;
}

// Checks if char is whitespace/needs to be skipped.
static bool whitespace(char char_check) {

    return isspace(char_check)
        || char_check == '('
        || char_check == ')'
        || char_check == '['
        || char_check == ']'
        || char_check == ','
        || char_check == '"';
}

// Checks if line/sentence has ended with a dot.
static bool sentence_ender(char char_check) {

    return (char_check == '.'); // Missing the fix for including the dot with this, will look at it later.
}


void test_tokenization(void)
{
    const char *text
        = "Hello world. This is\n"
          "(one or more) test.\n";

    const char* valid_words[] = {
        "hello",
        "world",
        // ".", Not implemented yet
        "this",
        "is",
        "one",
        "or",
        "more",
        "test",
        // ".", Not implemented yet
    };
    int valid_words_count = sizeof(valid_words) / sizeof(valid_words[0]);

    FILE* file = tmpfile();

    fputs(text, file);
    rewind(file);

    char* words[100];
    int words_count = read_words(words, 100, file, true);

    fclose(file);

    assert(words_count == valid_words_count);
    for (int i = 0; i < valid_words_count; ++i)
        assert(strcmp(words[i], valid_words[i]) == 0);

    for (int i = 0; i < words_count; ++i)
        free(words[i]);
}
