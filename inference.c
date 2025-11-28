#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_EMBEDDING_LENGTH 27132
#define MAX_PAIR_COUNT 200
#define MAX_SENTENCE_LENGTH 300
#define MAX_WORD_LENGTH 30
#define MAX_WORD_COUNT 100
#define CHARSET_LENGTH 76

const char charset[] = {
    'A','B','C','D','E','F','G','H','I','J','K','L','M',
    'N','O','P','Q','R','S','T','U','V','W','X','Y','Z',
    'a','b','c','d','e','f','g','h','i','j','k','l','m',
    'n','o','p','q','r','s','t','u','v','w','x','y','z',
    '0','1','2','3','4','5','6','7','8','9',
    '.', ',', '?', '!', '\'', '\"', ';', ':', '-', '(', ')', '/', '\n', ' '
};

char *embed_sentence(char sentence[][MAX_WORD_LENGTH], int word_count, int max_word_length, int max_words_per_sentence) {
    int embedding_length = max_words_per_sentence * max_word_length * CHARSET_LENGTH;
    char *embedding = (char *)malloc(embedding_length + 1);
    if (!embedding) {
        printf("Memory allocation failed\n");
        return NULL;
    }
    int pos = 0;
    for (int word_index = 0; word_index < max_words_per_sentence; word_index++) {
        if (word_index < word_count) {
            int word_len = strlen(sentence[word_index]);
            for (int char_index = 0; char_index < max_word_length; char_index++) {
                if (char_index < word_len) {
                    char ch = sentence[word_index][char_index];
                    for (int j = 0; j < CHARSET_LENGTH; j++) {
                        embedding[pos++] = (charset[j] == ch) ? '1' : '0';
                    }
                } else {
                    for (int j = 0; j < CHARSET_LENGTH; j++) {
                        embedding[pos++] = '0';
                    }
                }
            }
        } else {
            for (int j = 0; j < max_word_length * CHARSET_LENGTH; j++) {
                embedding[pos++] = '0';
            }
        }
    }
    embedding[pos] = '\0';
    return embedding;
}

double compute_similarity(const char *e1, const char *e2) {
    int match = 0;
    for (int i = 0; i < MAX_EMBEDDING_LENGTH; i++) {
        if (e1[i] == e2[i])
            match++;
    }
    return (double)match / MAX_EMBEDDING_LENGTH;
}

void tokenize_sentence(const char *input, char output[][MAX_WORD_LENGTH], int *word_count) {
    char buffer[MAX_SENTENCE_LENGTH];
    strcpy(buffer, input);
    *word_count = 0;
    char *token = strtok(buffer, " \n");
    while (token != NULL && *word_count < MAX_WORD_COUNT) {
        strncpy(output[*word_count], token, MAX_WORD_LENGTH - 1);
        output[*word_count][MAX_WORD_LENGTH - 1] = '\0';
        (*word_count)++;
        token = strtok(NULL, " \n");
    }
}

void binary_to_string(const char *binary, char *output, int output_size) {
    int bit_len = 0;
    int out_pos = 0;
    int total_bits = strlen(binary);

    while (bit_len + CHARSET_LENGTH <= total_bits && out_pos < output_size - 1) {

        int index = -1;
        for (int i = 0; i < CHARSET_LENGTH; i++) {
            if (binary[bit_len + i] == '1') {
                if (index == -1) {
                    index = i;
                } else {
                    break;
                }
            }
        }
        if (index == -1) {
            output[out_pos++] = ' ';
        } else {
            output[out_pos++] = charset[index];
        }
        bit_len += CHARSET_LENGTH;
    }
    output[out_pos] = '\0';
}

int main() {
    FILE *file = fopen("embeddings.txt", "r");
    if (!file) {
        printf("Cannot open embeddings.txt\n");
        return 1;
    }

    char *questions[MAX_PAIR_COUNT];
    char *answers[MAX_PAIR_COUNT];
    int pair_count = 0;

    char line[MAX_EMBEDDING_LENGTH + 10];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "Q: ", 3) == 0) {
            questions[pair_count] = strdup(line + 3);
            questions[pair_count][strcspn(questions[pair_count], "\n")] = 0;
        } else if (strncmp(line, "A: ", 3) == 0) {
            answers[pair_count] = strdup(line + 3);
            answers[pair_count][strcspn(answers[pair_count], "\n")] = 0;
            pair_count++;
        }
    }
    fclose(file);

    if (pair_count == 0) {
        printf("No pairs found in embeddings.txt\n");
        return 1;
    }

    printf("Enter your question:\n");
    char user_input[MAX_SENTENCE_LENGTH];
    if (!fgets(user_input, sizeof(user_input), stdin)) {
        printf("Error reading input.\n");
        return 1;
    }

    char tokenized[MAX_WORD_COUNT][MAX_WORD_LENGTH] = {{0}};
    int word_count = 0;
    tokenize_sentence(user_input, tokenized, &word_count);

    char *user_embedding = embed_sentence(tokenized, word_count, 17, 21);
    if (!user_embedding) {
        return 1;
    }

    int best_index = -1;
    double best_score = -1.0;

    for (int i = 0; i < pair_count; i++) {
        double score = compute_similarity(user_embedding, questions[i]);
        if (score > best_score) {
            best_score = score;
            best_index = i;
        }
    }

    free(user_embedding);

    if (best_index == -1) {
        printf("No matching question found.\n");
        return 0;
    }

    printf(">> Best match found! Score: %.4f\n", best_score);

    char decoded_answer[MAX_SENTENCE_LENGTH * 2] = {0};
    binary_to_string(answers[best_index], decoded_answer, sizeof(decoded_answer));

    printf("Answer:\n%s\n", decoded_answer);

    for (int i = 0; i < pair_count; i++) {
        free(questions[i]);
        free(answers[i]);
    }

    return 0;
}