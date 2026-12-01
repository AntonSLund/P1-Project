#include "p1.h"
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>

// Prototypes.
static int grab_word(char word[], FILE* file);
static bool whitespace(char char_check);
static bool EOL(char char_check);

// Reads words from the data set, puts them in the array "words", returns the count/amount of words.
int read_words(char *words[], int word_cap, FILE *file) {

    int word_count = 0;

    // Runs through the words until there are none left or it hits the cap.
    for (int i = 0; i < word_cap; i++) {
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

    // Uses EOL to check if line/sentence is ended, while loop runs if multiple dots in a row, adds null-termination (\O) at end of word array and returns length.
    if (EOL(current_char)) {
        while (EOL(current_char)) {
            word[word_length] = current_char;
            current_char = fgetc(file);
            word_length++;
        }
        word[word_length] = '\0';
        return word_length;
    }

    // Saves characters in the "word" array, done after all the above = only letters are saved.
    while (current_char != EOL(current_char) && !whitespace(current_char) && !EOF) {
        // Uses tolower to normalize (makes sure the same word is stored as the same token, capitalization messes with it).
        word[word_length] = tolower(current_char);
        current_char = fgetc(file);
        word_length++;
    }

    // Closes off the array with a null-termination and returns the length.
    word[word_length] = '\0';
    return word_length;
}

// Function checks if char is whitespace/needs to be skipped.
static bool whitespace(char char_check) {

    return isspace(char_check)
        || char_check == '('
        || char_check == ')'
        || char_check == '['
        || char_check == ']';
        // , og " 
}

// Function to check if line/sentence has ended with a dot.
static bool EOL(char char_check) {

    return (char_check == '.');
}
















 /*
    (void)file;

    // This is just mock code so that the function can be used by other code.
    // Whenever ready, replace this code with the actual implementation.

    char mock_words[] = "legal entity shall mean the union of the acting entity and all "
                        "other entities that control are controlled by or are under common "
                        "control with that entity. for the purposes of this definition "
                        "control means the power direct or indirect to cause the "
                        "direction or management of such entity whether by contract or "
                        "otherwise or ownership of fifty percent or more of the "
                        "outstanding shares or beneficial ownership of such entity.";

    int words_count = 0;
    char *word = strtok(mock_words, " ");
    while (word) {
        assert(words_count < words_cap);
        words[words_count] = calloc(strlen(word) + 1, sizeof(char));
        strcpy(words[words_count], word);
        words_count += 1;
        word = strtok(NULL, " ");
    }

    return words_count;
*/