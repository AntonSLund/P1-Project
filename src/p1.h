#ifndef P1_H
#define P1_H

#include <stdbool.h>
#include <stdio.h>

// Tokenization

/// Reads file, separates words, adds each word to `word`.
/// Each word is a null-terminated string allocated with `malloc()`,
/// that should be freed with `free()`.
///
/// @param words Empty array of null-terminated strings that
/// will be filled with words
/// @param words_cap The allocated capacity in elements of `words`
/// @param file File opened with `fopen` that will be read
/// @param catch_newline boolean value determines if \n ends loop
/// @returns The count of words inserted into `words`
int read_words(char *words[], int words_cap, FILE *file, bool catch_newline);

// Bigrams

/// Represents a unique bigram and the count of occurrences in the training set.
typedef struct {
    /// Non-owning null-terminated string, representing first word in bigram
    const char *word0;
    /// Non-owning null-terminated string, representing first word in bigram
    const char *word1;
    /// The count of occurrences in the training set
    int occurrences;
} Bigram;

/// Find all unique bigrams of words and count each occurrences.
///
/// @param bigrams Empty array that will be filled with unique bigrams.
/// @param bigrams_cap The allocated capacity in elements of `bigrams`
/// @param words Array of null-terminated strings representing words
/// @param words_count Count of elements of array
int count_bigrams(Bigram bigrams[], int bigrams_cap, char *words[], int words_count);

/// Sorts bigrams array. Bigrams are sorted in the order of `word0`, `word1`, then `occurrences`.
///
/// @param bigrams Array of bigrams
/// @param bigrams_count Count of bigrams in `bigrams`
void bigrams_sort(Bigram bigrams[], int bigrams_count);

// Inference

/// Predicts a probable succeeding word based on the counted bigrams.
///
/// @param bigrams Array of bigrams, sorted with `bigrams_sort()`
/// @param bigrams_count Count of bigrams in `bigrams`
/// @param word0 Null-terminated string of word that the predicted word will succeed
/// @returns The predicted word as a non-owning null-terminated
/// string, or NULL if none is found
const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0);

// Interface

/// Starts user-interface loop.
///
/// @param bigrams Array of bigrams
/// @param bigrams_count Count of bigrams in `bigrams`
void interface_run(Bigram bigrams[], int bigrams_count);

void test_tokenization(void);
void test_bigrams(void);
void test_inference(void);

#endif
