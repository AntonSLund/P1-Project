#include "collections.h"
#include "p1.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *word0;
    const char *word1;
} BigramKey;

static int bigram_key_cmp(const void *va, const void *vb);

int count_bigrams(Bigram bigrams[], int bigrams_cap, char *words[], int words_count) {

    BTree bigram_tree;
    btree_init(&bigram_tree, sizeof(BigramKey), bigram_key_cmp, sizeof(int));

    for (int i = 1; i < words_count; i++) {
        const char *word0 = words[i - 1];
        const char *word1 = words[i];
        assert(word0 && word1);
        BigramKey key = { word0, word1 };

        int *existing = btree_get(&bigram_tree, &key);
        if (existing) {
            *existing += 1;
            continue;
        }

        btree_set(&bigram_tree, &key, &(int[]) { 1 });
    }

    int bigrams_count = 0;

    BTreeIter iter = { 0 };
    while (btree_next(&bigram_tree, &iter)) {
        assert(bigrams_count < bigrams_cap);
        const BigramKey *key = iter.key;

        bigrams[bigrams_count] = (Bigram) {
            .word0 = key->word0,
            .word1 = key->word1,
            .occurrences = *(int *)iter.value,
        };
        bigrams_count += 1;
    }

    btree_destroy(&bigram_tree);

    return bigrams_count;
}

static int bigram_key_cmp(const void *va, const void *vb) {
    const BigramKey *a = va, *b = vb;
    int word0_cmp = strcmp(a->word0, b->word0);
    if (word0_cmp != 0)
        return word0_cmp;
    return strcmp(a->word1, b->word1);
}

static int bigram_words_cmp(const void *va, const void *vb);

void bigrams_sort(Bigram bigrams[], int bigrams_count) {
    qsort(bigrams, bigrams_count, sizeof(bigrams[0]), bigram_words_cmp);
}

static int bigram_words_cmp(const void *va, const void *vb) {
    const Bigram *a = va, *b = vb;

    int word0_cmp = strcmp(a->word0, b->word0);
    if (word0_cmp != 0)
        return word0_cmp;

    int word1_cmp = strcmp(a->word1, b->word1);
    if (word1_cmp != 0)
        return word1_cmp;

    // Occurrences in reverse order.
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
