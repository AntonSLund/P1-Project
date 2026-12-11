#ifndef P1_H
#define P1_H

#include <stdbool.h>
#include <stdio.h>

// Tokenization

/// Read file into array of words.
///
/// @param train_data_filename File path of training data text file
/// @param[out] out_words Array of words as null-terminated strings
/// @param[out] out_words_count Count of words in `*out_words`
/// @returns EXIT_SUCCESS, or EXIT_FAILURE on error
///
/// Each strings in the `*out_words` array is allocated with `malloc()` and should be free'd with
/// `free()`. The `*out_word` array itself is also allocated with `malloc()`, and should likewise
/// also be free'd with `free()`.
void read_words_from_file(
    char ***words, int *words_cap, int *words_count, FILE *file, bool catch_newline);

// Bigrams

/// Represents a unique bigram and the count of occurrences in the training set.
typedef struct {
    /// Non-owning null-terminated string, representing first word in bigram
    const char *word0;
    /// Non-owning null-terminated string, representing second word in bigram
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

// Trigrams

/// Represents a unique trigram and the count of occurrences in the training set.
typedef struct {
    /// Non-owning null-terminated string, representing first word in trigram
    const char *word0;
    /// Non-owning null-terminated string, representing second word in trigram
    const char *word1;
    /// Non-owning null-terminated string, representing third word in trigram
    const char *word2;
    /// The count of occurrences in the training set
    int occurrences;
} Trigram;

/// Find all unique trigrams of words and count each occurrences.
///
/// @param trigrams Empty array that will be filled with unique trigrams.
/// @param trigrams_cap The allocated capacity in elements of `trigrams`
/// @param words Array of null-terminated strings representing words
/// @param words_count Count of elements of array
int count_trigrams(Trigram trigrams[], int trigrams_cap, char *words[], int words_count);

/// Sorts trigrams array. Bigrams are sorted in the order of `word0`, `word1`, then `occurrences`.
///
/// @param trigrams Array of trigrams
/// @param trigrams_count Count of trigrams in `trigrams`
void trigrams_sort(Trigram trigrams[], int trigrams_count);

// Inference

/// Predicts a probable succeeding word based on the counted bigrams.
///
/// @param bigrams Array of bigrams, sorted with `bigrams_sort()`
/// @param bigrams_count Count of bigrams in `bigrams`
/// @param word0 Null-terminated string of word that the predicted word will succeed
/// @returns The predicted word as a non-owning null-terminated
/// string, or NULL if none is found
const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0);

/// Predicts a probable succeeding word based on the counted trigrams.
///
/// @param trigrams Array of trigrams, sorted with `trigrams_sort()`
/// @param trigrams_count Count of trigrams in `trigrams`
/// @param word0 Null-terminated string of word that the predicted word will succeed
/// @returns The predicted word as a non-owning null-terminated
/// string, or NULL if none is found
const char *trigrams_predict(
    Trigram trigrams[],
    int trigrams_count,
    Bigram bigrams[],
    int bigrams_count,
    const char *word0,
    const char *word1);

// Interface

typedef struct {
    /// Array of trigrams
    Trigram *trigrams;
    /// Count of trigrams in 'trigrams'
    int trigrams_count;
    /// Array of bigrams
    Bigram *bigrams;
    /// Count of bigrams in `bigrams`
    int bigrams_count;
    /// File/pipe to read user input from (e.g. stdin)
    FILE *input_pipe;
    /// File/pipe to print output to (e.g. stdout)
    FILE *output_pipe;
} Interface;

/// Starts user-interface loop.
///
/// @param interface Initialized `Interface` object
void interface_run(Interface *interface);

void test_tokenization(void);
void test_bigrams(void);
void test_trigrams(void);
void test_inference(void);
void test_interface(void);


#endif
