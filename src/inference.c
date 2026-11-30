#include <stdlib.h>
#include <string.h>

#include "p1.h"

const char *bigrams_predict(Bigram bigrams[], int bigrams_count, const char *word0) {

    int start_index = 0;
    printf("%s", word0);
    for (int i = 0; i < bigrams_count; i++) {
        if (strcmp(word0, bigrams[i].word0) == 0) {
            start_index = i;
        }
    }

    int end_index = 0;
    for (int i = start_index; i < bigrams_count; i++) {
        if (strcmp(word0, bigrams[i].word0) != 0) {
            end_index = i;
        }
    }
    // TODO: Handle if no bigrams are found, i.e. start_index == bigrams_count.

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

    word0 = bigrams[index].word1;
    printf("%s", word0);
}
