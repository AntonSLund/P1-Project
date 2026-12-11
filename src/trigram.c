#include "collections.h"
#include "p1.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *word0;
    const char *word1;
    const char *word2;
} TrigramKey;

static int trigram_key_cmp(const void *va, const void *vb);

int count_trigrams(Trigram trigrams[], int trigrams_cap, char *words[], int words_count) {

    BTree trigram_tree;
    btree_init(&trigram_tree, sizeof(TrigramKey), trigram_key_cmp, sizeof(int));

    for (int i = 2; i < words_count; i++) {
        const char *word0 = words[i - 2];
        const char *word1 = words[i - 1];
        const char *word2 = words[i];
        assert(word0 && word1 && word2);
        TrigramKey key = { word0, word1, word2 };

        int *existing = btree_get(&trigram_tree, &key);
        if (existing) {
            *existing += 1;
            continue;
        }

        btree_set(&trigram_tree, &key, &(int[]) { 1 });
    }

    int trigrams_count = 0;

    BTreeIter iter= { 0 };
    while (btree_next(&trigram_tree, &iter)) {
        assert((trigrams_count < trigrams_cap));
        const TrigramKey *key = iter.key;

        trigrams[trigrams_count] = (Trigram) {
            .word0 = key->word0,
            .word1 = key->word1,
            .word2 = key->word2,
            .occurrences = *(int *)iter.value,
        };
        trigrams_count += 1;
    }

    btree_destroy(&trigram_tree);

    return trigrams_count;
}

static int trigram_key_cmp(const void *va, const void *vb) {
    const TrigramKey *a = va, *b = vb;
    int word0_cmp = strcmp(a->word0, b->word0);
    if (word0_cmp != 0) {
        return word0_cmp;
    }
    int word1_cmp = strcmp(a->word1, b->word1);
    if (word1_cmp != 0) {
        return word1_cmp;
    }
    return strcmp(a->word2, b->word2);
}

static int trigram_words_cmp(const void *va, const void *vb);

void trigrams_sort(Trigram trigrams[], int trigrams_count) {
    qsort(trigrams, trigrams_count, sizeof(trigrams[0]), trigram_words_cmp);
}

static int trigram_words_cmp(const void *va, const void *vb) {
    const Trigram *a = va, *b = vb;

    int word0_cmp = strcmp(a->word0, b->word0);
    if (word0_cmp != 0) {
        return word0_cmp;
    }
    int word1_cmp = strcmp(a->word1, b->word1);
    if (word1_cmp != 0) {
        return word1_cmp;
    }
    int word2_cmp = strcmp(a->word2, b->word2);
    if (word2_cmp != 0) {
        return word2_cmp;
    }
    return b->occurrences - a->occurrences;
}

void test_trigrams(void) {
    char *words[] = {
        // clang-format off
        "of", "this", "and", "that", "which", "means", "that",
        "things", "of", "this", "and", "this", "of", "that",
        // clang-format on
    };
    int words_count = sizeof(words) / sizeof(words[0]);

    Trigram trigrams[100];
    int trigrams_cap = sizeof(trigrams) / sizeof(trigrams[0]);

    int trigrams_count = count_trigrams(trigrams, trigrams_cap, words, words_count);

    assert(trigrams_count == 11);

    trigrams_sort(trigrams, trigrams_count);

    for (int i = 0; i < trigrams_count - 1; ++i)
        assert(strcmp(trigrams[i].word0, trigrams[i + 1].word0) <= 0);
}