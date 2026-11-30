#include <assert.h>
#include <string.h>

#include "p1.h"

static Bigram* existing_bigram(Bigram bigrams[], int number_of_bigrams, const char* word0, const char* word1);

int count_bigrams(Bigram bigrams[], int bigrams_cap, char *words[], int words_count) {
    int number_of_bigrams = 0;
    for ( int i = 0; i < words_count; i++) {
        const char* word0 = words[i - 1];
        const char* word1 = words[i];
        assert (word0 && word1);

        Bigram* existing = existing_bigram(bigrams, number_of_bigrams, word0, word1);
    }
}

static Bigram* existing_bigram(Bigram bigrams[], int number_of_bigrams, const char* word0, const char* word1) {
    for (int i = 0; i < number_of_bigrams; i++) {
        if (strcmp(word0, bigrams[i].word0) == 0 && strcmp(word1, bigrams[i].word1) == 0) {
            return &bigrams[i];
        }
    }
    return NULL;
}

void bigrams_sort(Bigram bigrams[], int bigrams_count);

