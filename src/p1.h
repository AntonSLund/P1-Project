#ifndef P1_H
#define P1_H

#include <stdbool.h>
#include <stdio.h>

// Tokenization

/// Read file into array of words, stopping at EOF.
///
/// Use to read an entire file.
///
/// Each string in the `*out_words` array is allocated with `malloc()`, and
/// should be free'd with `free()`. The `*out_word` array itself is allocated
/// with `malloc()` and should likewise also be free'd with `free()`.
///
/// @param[out] out_words Empty array to be filled with words as null-terminated strings
/// @param[out] out_words_count Count of words inserted into `*out_words`
/// @param file File opened with `fopen()` to read
void read_file_as_words(char ***out_words, int *out_words_count, FILE *file);

/// Read file into array of words, stopping at EOF or newline.
///
/// Use to read user inputted text from `stdin`.
///
/// The `words` array should be initialized with a pointer allocated with `malloc()`,
/// with the capacity (in elements) specified by `words_cap` before a call.
///
/// `words`, `words_cap` and `words_count` are in-out parameters. Their values are used
/// internally, as well as the result being stored in `words` and `words_count`. This
/// allows subsequent calls for continous reads.
///
/// Each string in the `*words` array is allocated with `malloc()`, and
/// should be free'd with `free()`. The `*out_word` array itself is allocated
/// with `malloc()` and should likewise also be free'd with `free()`.
///
/// @param words Allocated array to be filled with words as null-terminated strings
/// @param words_cap Allocated capacity of in elements of `words`
/// @param words_count Count of words added to `words`
/// @param file File opened with `fopen()` to read
void read_line_as_words(char ***words, int *words_cap, int *words_count, FILE *file);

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
