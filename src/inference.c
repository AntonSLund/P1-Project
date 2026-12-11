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

const char *trigrams_predict(Trigram trigrams[], int trigrams_count, Bigram *bigrams[], int bigrams_count, const char *word0) {
    int begin_index = 0;
    for (; begin_index < trigrams_count; begin_index++) {
        if (strcmp(word0, trigrams[begin_index].word0) == 0) {
            break;
        }
    }

    if (begin_index == trigrams_count) {
        // No bigram found
        return bigrams_predict(*bigrams, bigrams_count, word0);
    }

    int end_index = begin_index;
    for (; end_index < trigrams_count; end_index++) {
        if (strcmp(word0, trigrams[end_index].word0) != 0) {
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

    return trigrams[index].word1;
}


static const char *pick_from_unknown(Bigram bigrams[], int bigrams_count) {
    // TODO: Memorize the value. It never changes.
    int total_occurences = 0;
    for (int i = 1; i < bigrams_count; ++i)
        total_occurences += bigrams[i].occurrences;

    assert(total_occurences < RAND_MAX);
    int omega = rand() % total_occurences;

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

    Bigram bigrams[] = {
        { "of", "this", 2 },
        { "of", "that", 3 },
        { "this", "of", 2 },
    };
    int bigrams_count = sizeof(bigrams) / sizeof(bigrams[0]);

    const char *word = bigrams_predict(bigrams, bigrams_count, "of");
    assert(word && (strcmp(word, "this") == 0 || strcmp(word, "that") == 0));

    word = bigrams_predict(bigrams, bigrams_count, "whenceforth");
    assert(word); // Should pick from unknown
}
