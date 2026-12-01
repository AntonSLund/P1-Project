#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "p1.h"

static Bigram *existing_bigram(
    Bigram bigrams[], int bigrams_count, const char *word0, const char *word1);

int count_bigrams(Bigram bigrams[], int bigrams_cap, char *words[], int words_count) {
    int bigrams_count = 0;

    for (int i = 1; i < words_count; i++) {
        const char *word0 = words[i - 1];
        const char *word1 = words[i];
        assert(word0 && word1);

        Bigram *existing = existing_bigram(bigrams, bigrams_count, word0, word1);

        if (existing) {
            existing->occurrences += 1;
            continue;
        }

        assert(bigrams_count < bigrams_cap);

        bigrams[bigrams_count] = (Bigram) {
            .word0 = word0,
            .word1 = word1,
            .occurrences = 1,
        };
        bigrams_count += 1;
    }

    return bigrams_count;
}

static Bigram *existing_bigram(
    Bigram bigrams[], int bigrams_count, const char *word0, const char *word1) {
    for (int i = 0; i < bigrams_count; i++) {
        if (strcmp(word0, bigrams[i].word0) == 0 && strcmp(word1, bigrams[i].word1) == 0) {
            return &bigrams[i];
        }
    }
    return NULL;
}

static int bigram_words_cmp(const void *va, const void *vb);

void bigrams_sort(Bigram bigrams[], int bigrams_count) {
    qsort(bigrams, bigrams_count, sizeof(bigrams[0]), bigram_words_cmp);
}

static int bigram_words_cmp(const void *va, const void *vb) {
    const Bigram *a = va;
    const Bigram *b = vb;

    int word0_cmp = strcmp(a->word0, b->word0);
    if (word0_cmp != 0)
        return word0_cmp;

    int word1_cmp = strcmp(a->word1, b->word1);
    if (word1_cmp != 0)
        return word1_cmp;

    // Occurences in reverse order.
    return b->occurrences - a->occurrences;
}

void test_bigrams(void) {
    char *words[] = {
        // clang-format off
        "of", "this", "and", "that", "which", "means", "that",
        "things", "of", "this", "and", "this", "of", "that",
        // clang-format on
    };
    int words_count = sizeof(words) / sizeof(words[0]);

    Bigram bigrams[100];
    int bigrams_cap = sizeof(bigrams) / sizeof(bigrams[0]);

    int bigrams_count = count_bigrams(bigrams, bigrams_cap, words, words_count);

    assert(bigrams_count == 11);

    bigrams_sort(bigrams, bigrams_count);

    for (int i = 0; i < bigrams_count - 1; ++i)
        assert(strcmp(bigrams[i].word0, bigrams[i + 1].word0) <= 0);
}
