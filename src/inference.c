#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "p1.h"

static const char *pick_from_unknown(Bigram bigrams[], int bigrams_count);

const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0) {

    int begin_index = 0;
    for (; begin_index < bigrams_count; begin_index++) {
        if (strcmp(word0, bigrams[begin_index].word0) == 0) {
            break;
        }
    }

    if (begin_index == bigrams_count) {
        // No bigram found
        return pick_from_unknown(bigrams, bigrams_count);
    }

    int end_index = begin_index;
    for (; end_index < bigrams_count; end_index++) {
        if (strcmp(word0, bigrams[end_index].word0) != 0) {
            break;
        }
    }

    int occurrences = 0;
    for (int i = begin_index; i < end_index; i++) {
        occurrences += bigrams[i].occurrences;
    }

    assert(occurrences < RAND_MAX);
    int omega = rand() % occurrences;
    int index = begin_index;

    for (; index < end_index; index++) {
        if (omega <= bigrams[index].occurrences) {
            break;
        }
        omega -= bigrams[index].occurrences;
    }

    return bigrams[index].word1;
}

const char *trigrams_predict(
    Trigram trigrams[],
    int trigrams_count,
    Bigram bigrams[],
    int bigrams_count,
    const char *word0,
    const char *word1) {

    int begin_index = 0;
    for (; begin_index < trigrams_count; begin_index++) {
        if (strcmp(word0, trigrams[begin_index].word0) == 0
            && strcmp(word1, trigrams[begin_index].word1) == 0) {
            break;
        }
    }

    if (begin_index == trigrams_count) {
        // No trigram found
        return bigrams_predict(bigrams, bigrams_count, word1);
    }

    int end_index = begin_index;
    for (; end_index < trigrams_count; end_index++) {
        if (strcmp(word1, trigrams[end_index].word1) != 0) {
            break;
        }
    }

    int occurrences = 0;
    for (int i = begin_index; i < end_index; i++) {
        occurrences += trigrams[i].occurrences;
    }

    assert(occurrences < RAND_MAX);
    int omega = rand() % occurrences;
    int index = begin_index;

    for (; index < end_index; index++) {
        if (omega <= trigrams[index].occurrences) {
            break;
        }
        omega -= trigrams[index].occurrences;
    }

    return trigrams[index].word2;
}

static const char *pick_from_unknown(Bigram bigrams[], int bigrams_count) {
    // Only calculate once. The calculated value is 'memoized' on `bigrams_count`. This means
    // `total_occurrences` will be updated only when `pick_from_unknown()` is called with a different
    // `bigrams_count`.
    //_
    // WARN: This breaks if `pick_from_unknown()` is called with a different `bigrams`
    // array, unless array has different size.
    static int total_occurrences = 0;
    static int memoized_bigrams_count = 0;
    if (total_occurrences == 0 || memoized_bigrams_count != bigrams_count) {
        memoized_bigrams_count = bigrams_count;

        total_occurrences = 0;
        for (int i = 1; i < bigrams_count; ++i) {
            total_occurrences += bigrams[i].occurrences;
        }
    }

    assert(total_occurrences < RAND_MAX);
    int omega = rand() % total_occurrences;

    int index = 0;
    for (; index < bigrams_count; ++index) {
        if (omega <= bigrams[index].occurrences) {
            break;
        }
        omega -= bigrams[index].occurrences;
    }

    return bigrams[index].word0;
}

void test_inference(void) {
    {
        Bigram bigrams[] = {
            { "of", "this", 2 },
            { "of", "that", 3 },
            { "this", "of", 2 },
        };
        Trigram trigrams[] = {
            { "of", "this", "and", 2 },
            { "of", "this", "then", 3 },
            { "this", "of", "that", 2 },
        };

        int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);
        int trigrams_count = sizeof(trigrams) / sizeof(trigrams[0]);

        const char *word = bigrams_predict(bigrams, bigrams_count, "of");
        assert(word && (strcmp(word, "this") == 0 || strcmp(word, "that") == 0));

        word = trigrams_predict(trigrams, trigrams_count, bigrams, bigrams_count, "of", "this");
        assert(word && (strcmp(word, "and") == 0 || strcmp(word, "then") == 0));

        word = bigrams_predict(bigrams, bigrams_count, "whenceforth");
        assert(word); // Should pick from unknown

        word = trigrams_predict(
            trigrams, trigrams_count, bigrams, bigrams_count, "whenceforth", "thus");
        assert(word); // Should pick from unknown
    }
    {
        Bigram bigrams[] = {
            { "to", "protect", 1 },
            { "protect", "your", 1 },
            { "your", "rights", 1 },
        };
        Trigram trigrams[] = {
            { "to", "protect", "your", 1 },
            { "protect", "your", "rights", 1 },
            { "your", "rights", "we", 1 },
            { "rights", "we", "need", 1 },
        };

        int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);
        int trigrams_count = sizeof(trigrams) / sizeof(trigrams[0]);

        const char *word = trigrams_predict(
            trigrams, trigrams_count, bigrams, bigrams_count, "protect", "your");
        assert(strcmp(word, "rights") == 0);

        word = trigrams_predict(
            trigrams, trigrams_count, bigrams, bigrams_count, "whenceforth", "thus");
        assert(word); // Should pick from unknown
    }
}
