#include "collections.h"
#include "p1.h"
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    /// Required, file path of training data file
    const char *train_data_filename;
    /// Optional, `true` if `--test` is present
    bool run_tests_and_exit;
    /// Optional, `true` if `--train-only` is present
    bool train_only_then_exit;
    /// Optional, `true` if `--evaluate` is present
    bool evaluate;
} Args;

static Args parse_args(int argc, char *argv[]);
static void test_integration(char *exec_name);

typedef struct {
    Bigram *bigrams;
    int bigrams_count;
    Trigram *trigrams;
    int trigrams_count;
} Model;

static void evaluate(char *words[], int words_count);
static Model train(char *words[], int words_count);

int main(int argc, char *argv[]) {
    printf("Writing Assistant (%s)\n", GIT_HASH);

    Args args = parse_args(argc, argv);

    if (args.run_tests_and_exit) {
        printf("Running tests...\n");
        clock_t time_begin = clock();
        test_tokenization();
        test_bigrams();
        test_trigrams();
        test_inference();
        test_interface();
        test_collections();
        test_integration(argv[0]);
        clock_t time_end = clock();
        printf(
            "All tests passed in %.3f ms!\n", (time_end - time_begin) / (CLOCKS_PER_SEC / 1000.0));
        return EXIT_SUCCESS;
    }

    srand(time(NULL));

    int words_cap = 1000;
    char **words = malloc(sizeof(char *) * words_cap);
    int words_count = 0;

    FILE *file = fopen(args.train_data_filename, "rb");
    if (!file) {
        printf(
            "Error: Could not open file \"%s\": %s\n", args.train_data_filename, strerror(errno));
        return EXIT_FAILURE;
    }
    printf("Loading training data...\n");
    clock_t begin = clock();
    read_words_from_file(&words, &words_cap, &words_count, file, false);
    clock_t end = clock();
    printf("Read %d words in %0.2f ms\n", words_count, (double)(end - begin) / CLOCKS_PER_SEC);

    fclose(file);

    if (args.evaluate) {
        evaluate(words, words_count);
        goto exit_free_words;
    }

    Model model = train(words, words_count);

    if (args.train_only_then_exit)
        goto exit_free_model;

    Interface interface = {
        .bigrams = model.bigrams,
        .bigrams_count = model.bigrams_count,
        .trigrams = model.trigrams,
        .trigrams_count = model.trigrams_count,
        .input_pipe = stdin,
        .output_pipe = stdout,
    };

    interface_run(&interface);

exit_free_model:
    free(model.bigrams);
    free(model.trigrams);
exit_free_words:
    for (int i = 0; i < words_count; ++i)
        free(words[i]);
    free(words);
}

static void evaluate_batch(
    int *samples, int *correct, Model *model, char *words[], int words_count);

static void evaluate(char *words[], int words_count) {
    int batch_count = 8;
    double train_split = 0.98;
    int batch_words_count = words_count / batch_count;

    int total_samples = 0;
    int total_correct = 0;
    double accuracy_sum = 0.0;
    double accuracy_min = 1.0;
    double accuracy_max = 0.0;

    clock_t total_train_time = 0;
    clock_t total_eval_time = 0;

    clock_t time_begin = clock();

    printf("Evaluating...\n");
    for (int batch_idx = 0; batch_idx < batch_count; ++batch_idx) {
        printf("Training batch %d/%d...\n", batch_idx + 1, batch_count);

        int train_words_idx = batch_words_count * batch_idx;
        int train_words_count = (int)(batch_words_count * train_split);
        int eval_words_idx = train_words_idx + train_words_count;
        int eval_words_count = batch_words_count - train_words_count;

        // Train model, and time it.
        clock_t train_time_begin = clock();
        Model model = train(&words[train_words_idx], train_words_count);
        clock_t train_time_end = clock();

        total_train_time += train_time_end - train_time_begin;

        printf("Evaluating batch %d/%d...\n", batch_idx + 1, batch_count);

        int batch_samples = 0;
        int batch_correct = 0;

        clock_t batch_time_begin = clock();
        evaluate_batch(
            &batch_samples, &batch_correct, &model, &words[eval_words_idx], eval_words_count);
        clock_t batch_time_end = clock();

        clock_t batch_duration = batch_time_end - batch_time_begin;
        total_eval_time += batch_duration;
        int batch_time_seconds = batch_duration / CLOCKS_PER_SEC;

        double batch_accuracy = (double)batch_correct / batch_samples;

        printf(
            "Batch %d/%d done %dm %ds. %d correct / %d samples = %.3f accuracy\n",
            batch_idx + 1,
            batch_count,
            batch_time_seconds / 60,
            batch_time_seconds % 60,
            batch_correct,
            batch_samples,
            batch_accuracy);

        total_samples += batch_samples;
        total_correct += batch_correct;
        accuracy_sum += batch_accuracy;
        if (batch_accuracy < accuracy_min)
            accuracy_min = batch_accuracy;
        if (batch_accuracy > accuracy_max)
            accuracy_max = batch_accuracy;

        free(model.bigrams);
        free(model.trigrams);
    }

    clock_t time_end = clock();
    int time_seconds = (time_end - time_begin) / CLOCKS_PER_SEC;
    int train_time_seconds = total_train_time / CLOCKS_PER_SEC;
    int eval_time_seconds = total_eval_time / CLOCKS_PER_SEC;

    double accuracy_average = accuracy_sum / batch_count;

    printf("\nEvaluation done in %dm %ds\n", time_seconds / 60, time_seconds % 60);
    printf(
        "Batch count = %d, batch size = %d, training/evaluation split = %.2f\n",
        batch_count,
        batch_words_count,
        train_split);
    printf(
        "%d total correct / %d total samples = %.3f accuracy\n",
        total_correct,
        total_samples,
        (double)total_correct / total_samples);
    printf(
        "Batch average = %.3f, batch min = %.3f, batch max = %.3f\n",
        accuracy_average,
        accuracy_min,
        accuracy_max);
    printf(
        "Time training = %dm %ds (%2.f%%), time evaluating = %dm %ds (%2.f%%)\n",
        train_time_seconds / 60,
        train_time_seconds % 60,
        (double)train_time_seconds / time_seconds * 100,
        eval_time_seconds / 60,
        eval_time_seconds % 60,
        (double)eval_time_seconds / time_seconds * 100);
}

static void evaluate_batch(
    int *samples, int *correct, Model *model, char *words[], int words_count) {

    const char *word0 = "<s>";
    const char *word1 = "<s>";
    clock_t time_last_log = 0;

    for (int i = 0; i < words_count; ++i) {

        const char *predicted_word = trigrams_predict(
            model->trigrams,
            model->trigrams_count,
            model->bigrams,
            model->bigrams_count,
            word0,
            word1);

        const char *eval_word = words[i];

        bool equal = strcmp(eval_word, predicted_word) == 0;
        if (equal) {
            *correct += 1;
        }
        *samples += 1;

        word0 = word1;
        word1 = eval_word;

        clock_t now = clock();
        if (now - time_last_log > CLOCKS_PER_SEC * 5) {
            time_last_log = now;
            printf("Progress %d / %d = %.1f%%\n", i, words_count, (double)i / words_count * 100);
        }
    }
}

static Model train(char *words[], int words_count) {

    printf("Training...\n");
    clock_t training_time_begin = clock();

    // The theoretical limit is `words_cap - 1` bigrams.
    //`words_cap` is beyond good enough.
    int bigrams_cap = words_count;
    Bigram *bigrams = malloc(sizeof(Bigram) * bigrams_cap);
    clock_t bigram_time_begin = clock();
    int bigrams_count = count_bigrams(bigrams, bigrams_cap, words, words_count);
    clock_t bigram_time_end = clock();
    printf(
        "Counted %d unique bigrams in %.2f s\n",
        bigrams_count,
        (double)(bigram_time_end - bigram_time_begin) / CLOCKS_PER_SEC);

    bigrams_sort(bigrams, bigrams_count);

    int trigrams_cap = words_count;
    Trigram *trigrams = malloc(sizeof(Trigram) * trigrams_cap);
    clock_t trigram_time_begin = clock();
    int trigrams_count = count_trigrams(trigrams, trigrams_cap, words, words_count);
    clock_t trigram_time_end = clock();
    printf(
        "Counted %d unique trigrams in %.2f s\n",
        trigrams_count,
        (double)(trigram_time_end - trigram_time_begin) / CLOCKS_PER_SEC);

    trigrams_sort(trigrams, trigrams_count);

    clock_t training_time_end = clock();

    printf(
        "Training finished in %.2f s\n",
        (double)(training_time_end - training_time_begin) / CLOCKS_PER_SEC);

    return (Model) { bigrams, bigrams_count, trigrams, trigrams_count };
}

static char *help_msg
    = "Usage: ./p1 <training data file> [options]\n"
      "Options:\n"
      "    --help          Print help message and exit\n"
      "    --test          Execute unit tests and exit\n"
      "    --train-only    Read words, count bigrams, then exit\n"
      "    --evaluate      Train on split data set, evaluate on the rest\n";

static Args parse_args(int argc, char *argv[]) {
    Args args = { 0 };

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0) {
            printf("%s", help_msg);
            exit(EXIT_SUCCESS);
        } else if (strcmp(argv[i], "--test") == 0) {
            args.run_tests_and_exit = true;
            // A normal execution; skip checks.
            return args;
        } else if (strcmp(argv[i], "--train-only") == 0) {
            args.train_only_then_exit = true;
        } else if (strcmp(argv[i], "--evaluate") == 0) {
            args.evaluate = true;
        } else {
            if (args.train_data_filename) {
                printf("Error: Argument for training data already specified\n");
                exit(EXIT_FAILURE);
            }
            args.train_data_filename = argv[i];
        }
    }

    if (!args.train_data_filename) {
        printf("Error: No argument for training data specified\n");
        printf("Usage: ./p1 <training data filename>\n");
        exit(EXIT_FAILURE);
    }

    return args;
}

// Below is an integration test for the entire program.
// The test is only implemented for Linux. On Windows, `test_integration()` is an empty function.
#ifdef __unix__
// This test runs the entire program by starting a childprocess using that calls the program itself,
// using `fork()` and `execve()`. It then writes input and captures the output of the running
// program, using duplicated pipes for stdin and stdout with `pipe()`, `dup2()`, `read()` and
// `write()`. The test uses a temporary file as training data using `mkstemp()`.
//
// The implementation is really technical and should not be considered part of the project.
#include <sys/types.h>
#include <unistd.h>

static void test_integration(char *exec_name) {

    const char *data_text
        = "To protect your rights, we need to make restrictions that forbid"
          "anyone to deny you these rights or to ask you to surrender the rights.\n\n"
          "These restrictions translate to certain responsibilities for you if you"
          "distribute copies of the software, or if you modify it.\n";

    const char *input_text
        = "to protect your\n"
          "1\n"
          "we need to make\n"
          "r\n"
          "0\n"
          "\n"
          "1\n"
          "happen.\n"
          "q\n";

    // Make a temporary file.
    char data_filename[100] = "/tmp/data.txt.XXXXXX";
    int data_file = mkstemp(data_filename);
    assert(data_file);

    // Write data text to file.
    write(data_file, data_text, strlen(data_text));
    close(data_file);

    // Create pipes for stdin and stdout.
    int child_in[2];
    if (pipe(child_in) < 0)
        assert(false);
    int child_out[2];
    if (pipe(child_out) < 0)
        assert(false);

    // Fork process. Both parent and child process will appear to proceed from this exact point, but
    // `pid` will be 0 for the child process, and >0 for the parent process. By checking `pid` we
    // can make the child do one thing and the parent another.
    pid_t pid = fork();
    if (pid < 0)
        assert(false);

    if (pid == 0) {
        // We are in the child process.

        // Redirect stdin and stdout to our pipes.
        if (dup2(child_in[0], STDIN_FILENO) == -1)
            assert(false);
        if (dup2(child_out[1], STDOUT_FILENO) == -1)
            assert(false);

        // Close child's end of the pipes. Only parent uses the pipes directly. Child uses the
        // redirected stdin and stdout.
        close(child_in[0]);
        close(child_in[1]);
        close(child_out[0]);
        close(child_out[1]);

        // Replace this process with `p1 <data_filename>`, starting the program for the test.
        execve(exec_name, (char *const[]) { exec_name, data_filename, NULL }, NULL);
        assert(false); // Never return.
    }
    // We are in the parent process.

    // Close stdin for reading, and stdout for writing. They're unused.
    close(child_in[0]);
    close(child_out[1]);

    // Write input text to child's stdin.
    write(child_in[1], input_text, strlen(input_text));

    // Read child's stdout to buffer.
    int out_text_cap = 3000;
    char *out_text = calloc(out_text_cap, 1);
    ssize_t bytes_read = read(child_out[0], out_text, out_text_cap);
    assert(bytes_read > 0 && bytes_read < out_text_cap);

    // Find final text outputted by interface.
    char *final_text = strstr(out_text, "--- Final text ---");
    const char *final_text_ender = "------------------";
    char *final_text_end = strstr(final_text, final_text_ender) + strlen(final_text_ender);
    *final_text_end = '\0';

    // Check that final text contains various user inputted and generated words.
    bool test = strstr(final_text, "protect") && strstr(final_text, "rights")
        && strstr(final_text, "to make");

    if (!test) {
        fprintf(stderr, "Integration test failed. Final text was:\n%s\n", final_text);
    }
    assert(test);

    free(out_text);
    close(child_in[1]);
    close(child_out[0]);
}
#else
void test_integration(char *exec_name) {
    (void)exec_name;
    assert(true);
}
#endif
