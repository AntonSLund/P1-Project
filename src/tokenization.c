#include "p1.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

int read_words(char *words[], int words_cap, FILE *file) {
    (void)file;

    // This is just mock code so that the function can be used by other code.
    // Whenever ready, replace this code with the actual implementation.

    char mock_words[] = "legal entity shall mean the union of the acting entity and all "
                        "other entities that control are controlled by or are under common "
                        "control with that entity. for the purposes of this definition "
                        "control means the power direct or indirect to cause the "
                        "direction or management of such entity whether by contract or "
                        "otherwise or ownership of fifty percent or more of the "
                        "outstanding shares or beneficial ownership of such entity.";

    int words_count = 0;
    char *word = strtok(mock_words, " ");
    while (word) {
        assert(words_count < words_cap);
        words[words_count] = calloc(strlen(word) + 1, sizeof(char));
        strcpy(words[words_count], word);
        words_count += 1;
        word = strtok(NULL, " ");
    }

    return words_count;
}

//hej men sejere
