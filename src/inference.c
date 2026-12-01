#include <stdlib.h>
#include <string.h>

#include "p1.h"

const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0) {

    int start_index = 0;
    for (int i = 0; i < bigrams_count; i++) {
        if (strcmp(word0, bigrams[i].word0) == 0) {
            start_index = i;
        }
    }

    if (start_index == bigrams_count) return NULL;

    int end_index = 0;
    for (int i = start_index; i < bigrams_count; i++) {
        if (strcmp(word0, bigrams[i].word0) != 0) {
            end_index = i;
        }
    }

    int occurrences = 0;
    for (int i = start_index; i < end_index; i++) {
        occurrences += bigrams[i].occurrences;
    }

    int omega = rand() % occurrences;
    int index = start_index;

    for (; index < end_index; index++) {
        if (omega <= bigrams[index].occurrences) {
            break;
        }
        omega -= bigrams[index].occurrences;
    }

     return bigrams[index].word1;
}
