#ifndef P1_H
#define P1_H

#include <stdio.h>

// Tokenization

/// Reads file, separates words, adds each word to `word`.
///
/// @param words Empty array of null-terminated strings that
/// will be filled with words
/// @param words_cap The allocated capacity in elements of `words`
/// @param file File opened with `fopen` that will be read
/// @returns The count of words inserted into `words`
int read_words(char *words[], int words_cap, FILE *file);

// Bigrams

/// Represents a unique bigram and the count of occurences in the training set.
typedef struct {
    /// Non-owning null-terminated string, representing first word in bigram
    const char *word0;
    /// Non-owning null-terminated string, representing first word in bigram
    const char *word1;
    /// The count of occurences in the training set
    int occurences;
} Bigram;

/// Find all unique bigrams of words and count each occurence.
///
/// @param bigrams Empty array that will be filled with unique bigrams.
/// @param bigrams_cap The allocated capacity in elements of `bigrams`
/// @param words Array of null-terminated strings representing words
/// @param words_count Count of elements of array
int count_bigrams(Bigram bigrams[], int bigrams_cap, char *words[], int words_count);

///
void bigrams_sort(Bigram bigrams[], int bigrams_count);

// Inference

const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0);

// Interface

void interface_run(Bigram bigrams[], int bigrams_count);

#endif
