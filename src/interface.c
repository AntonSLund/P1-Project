#include "p1.h"
#include <assert.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>



//int scan_data(/*char** words,*/ int* gCount, char usrInput[]);
static int read_word(char word[], int word_size);
static int put_word_in_array(char *words[], int* amountOfWords);
static int text_gen(Bigram bigrams[], int bigrams_count, char* word[], int gCount, int amountOfWords, const char* new_words[]);

static int read_integer_from_stdin(void) {
    int value;
    while (true)  {
        printf("> ");
        char line[64];
        fgets(line, 63, stdin);

        if (sscanf(line, " %d", &value) == 1)
            break;

        printf("Invalid input\n");
    }

    return value;
}

void interface_run(Bigram bigrams[], int bigrams_count) {
    int gCount = 0;
    int userInputCap = 10000;
    char** usrInput = malloc(sizeof(char*) * userInputCap);
    char yn = ' ';
    bool reGen = false;
    int amountOfWords = 0;
    char* new_words[100];


    while (true){
        printf("Please enter input words\nWhen finished, press enter.\n");
        //put_word_in_array(usrInput, &amountOfWords); //splits usrInput, into strings for each word and put them into array
        //amountOfWords = read_words(usrInput, , stdin, true); WRONG
        read_words_from_file(&usrInput, &userInputCap, &amountOfWords, stdin, true);

        if (strcmp(usrInput[amountOfWords - 1], "q") == 0) {
            break;
        }

        printf("how many words do you wish to be generated? (write a positive integer)\n");

        int val = read_integer_from_stdin();
        printf("val = %d\n", val);

        scanf(" %d", &gCount);
        while (gCount <= 0) {
            printf("You cannot generate negative amount of words write new integer\n");
            scanf(" %d", &gCount);
            if (gCount > 0) break;
        }

        //generates text using bigram
        text_gen(bigrams, bigrams_count, usrInput, gCount, amountOfWords, (const char **)new_words);

        //print usrInput + output fra bigrams_predict

        //checks whether user wishes to regenerate text
        do {
            printf("Do you wish to regenerate text (y/n)?\n"); //fix only recieve 1 char
            scanf(" %c", &yn); //use fgets(stdin) instead
        } while ((yn != 'y') && (yn != 'n'));
        if (yn == 'n') {
            usrInput = realloc(usrInput, 10000);
            //add generated word strings to words array at the end of it,
            for (int i = 0; i <= gCount; i++) {
                usrInput[amountOfWords + i] = new_words[i];
            }
            amountOfWords += gCount;
            for (int i = 0; i < amountOfWords; i++) {
                printf("%s ", usrInput[i]);
            }
            printf("\n");
            //first check if there is space for it otherwise reallocate room for it.

            //jump to generating more words or write additional text and then generate text.
        }
        yn = '_'; //"resets" yn
    }

    printf("Your final text is: \n");
    // prints final text
    for (int i=0; i < amountOfWords; i++) {
        printf(" %s ", usrInput[i]);
        free(usrInput[i]);
        if ((i % 6) > 1 ) {
            printf("  \n");
        }
    }
    free(usrInput);

}

static int read_word(char word[], int word_size) {
    int ch = fgetc(stdin);

    while (ch != EOF && isspace(ch)) {
        ch = fgetc(stdin);
    }
    int len = 0;
    while (ch != EOF && !isspace(ch)) {

        if (len >= word_size) {
            return -1;
        }

        //normaliser ch til lower case char

        word[len] = (char)ch;
        len += 1;

        ch = fgetc(stdin);
    }

    word[len] = '\0';

    return ch;
}

static int put_word_in_array(char *words[], int* amountOfWords){
    int wordArreySize = 100;
    char charac = ' ';

    while (charac != '\n'){

        char* word = malloc(sizeof(char)*wordArreySize);

        if (word == NULL) {
            printf("out of memory!");
            exit(EXIT_FAILURE);
        }

        charac = read_word(word, wordArreySize);
        words[*amountOfWords] = word;
        (*amountOfWords)++;
    }

    return *amountOfWords;
}

static int text_gen(Bigram bigrams[], int bigrams_count, char* word[], int gCount, int amountOfWords, const char* new_words[]) {
    new_words[0] = bigrams_predict(bigrams, bigrams_count, word[amountOfWords-1]);
    for (int i = 0; i < amountOfWords; i++) {
        printf("%s ", word[i]);
    }
    for (int i = 0; i < gCount; i++) {
        printf("%s ", new_words[i]);
        new_words[i+1] = bigrams_predict(bigrams, bigrams_count, new_words[i]);
    }
    printf("\n");
    return 0;
}
