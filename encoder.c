#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 2000
#define MAX_LEN 1024
#define MAX_CHARSET 256

typedef struct {
    char question[MAX_LEN];
    char answer[MAX_LEN];
} QA_Pair;

int read_dataset(const char *filename, QA_Pair *pairs) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return -1;

    char line[MAX_LEN];
    int pair_index = 0;
    int state = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "---", 3) == 0) {
            if (strlen(pairs[pair_index].question) > 0 && strlen(pairs[pair_index].answer) > 0) {
                pair_index++;
            }
            state = 0;
            continue;
        }
        if (strncmp(line, "Q:", 2) == 0) {
            strncpy(pairs[pair_index].question, line + 3, MAX_LEN - 1);
            pairs[pair_index].question[MAX_LEN - 1] = '\0';
            pairs[pair_index].question[strcspn(pairs[pair_index].question, "\n")] = 0;
            state = 1;
        } else if (strncmp(line, "A:", 2) == 0 && state == 1) {
            strncpy(pairs[pair_index].answer, line + 3, MAX_LEN - 1);
            pairs[pair_index].answer[MAX_LEN - 1] = '\0';
            pairs[pair_index].answer[strcspn(pairs[pair_index].answer, "\n")] = 0;
        }
    }

    fclose(fp);
    return pair_index + 1;
}

void build_charset(QA_Pair *pairs, int count, char *charset, int *charset_size) {
    int flags[MAX_CHARSET] = {0};
    for (int i = 0; i < count; i++) {
        char *texts[] = {pairs[i].question, pairs[i].answer};
        for (int j = 0; j < 2; j++) {
            for (int k = 0; texts[j][k] != '\0'; k++) {
                flags[(unsigned char)texts[j][k]] = 1;
            }
        }
    }
    *charset_size = 0;
    for (int i = 0; i < MAX_CHARSET; i++) {
        if (flags[i]) {
            charset[(*charset_size)++] = (char)i;
        }
    }
}

int find_char_index(char ch, char *charset, int charset_size) {
    static int char_map[MAX_CHARSET] = {-1};
    static int initialized = 0;
    if (!initialized) {
        for (int i = 0; i < MAX_CHARSET; i++) char_map[i] = -1;
        initialized = 1;
    }
    for (int i = 0; i < charset_size; i++) {
        char_map[(unsigned char)charset[i]] = i;
    }
    return char_map[(unsigned char)ch];
}

int tokenize_and_encode(const char *sentence, char *charset, int charset_size, int ***embedding) {
    int total_len = 0;
    int capacity = 10;
    *embedding = malloc(capacity * sizeof(int *));
    if (!*embedding) return -1;

    char temp[MAX_LEN];
    strncpy(temp, sentence, MAX_LEN);
    temp[MAX_LEN - 1] = '\0';

    for (int i = 0; temp[i] != '\0'; i++) {
        if (total_len >= capacity) {
            capacity *= 2;
            *embedding = realloc(*embedding, capacity * sizeof(int *));
            if (!*embedding) return -1;
        }
        (*embedding)[total_len] = calloc(charset_size, sizeof(int));
        int index = find_char_index(temp[i], charset, charset_size);
        if (index != -1) {
            (*embedding)[total_len][index] = 1;
        }
        total_len++;
    }
    return total_len;
}

void write_embeddings(const char *filename, QA_Pair *pairs, int count, char *charset, int charset_size) {
    FILE *fp = fopen(filename, "w");
    if (!fp) return;

    int ***q_embeddings = malloc(count * sizeof(int **));
    int ***a_embeddings = malloc(count * sizeof(int **));
    int *q_lens = malloc(count * sizeof(int));
    int *a_lens = malloc(count * sizeof(int));
    int max_len = 0;

    for (int i = 0; i < count; i++) {
        q_lens[i] = tokenize_and_encode(pairs[i].question, charset, charset_size, &q_embeddings[i]);
        a_lens[i] = tokenize_and_encode(pairs[i].answer, charset, charset_size, &a_embeddings[i]);
        if (q_lens[i] > max_len) max_len = q_lens[i];
        if (a_lens[i] > max_len) max_len = a_lens[i];
    }

    fprintf(fp, "# Metadata Section\n");
    fprintf(fp, "MaxEmbeddingLength: %d\n", max_len);
    fprintf(fp, "EmbeddingDimension: %d\n", charset_size);
    fprintf(fp, "NumberOfQAPairs: %d\n", count);
    fprintf(fp, "#####\n\n");

    for (int i = 0; i < count; i++) {
        int pad_q = max_len - q_lens[i];
        fprintf(fp, "Question: ");
        for (int j = 0; j < max_len; j++) {
            if (j < pad_q) {
                for (int k = 0; k < charset_size; k++) fprintf(fp, "0");
            } else {
                for (int k = 0; k < charset_size; k++) fprintf(fp, "%d", q_embeddings[i][j - pad_q][k]);
            }
        }
        fprintf(fp, "\n");

        int pad_a = max_len - a_lens[i];
        fprintf(fp, "Answer: ");
        for (int j = 0; j < max_len; j++) {
            if (j < pad_a) {
                for (int k = 0; k < charset_size; k++) fprintf(fp, "0");
            } else {
                for (int k = 0; k < charset_size; k++) fprintf(fp, "%d", a_embeddings[i][j - pad_a][k]);
            }
        }
        fprintf(fp, "\n---\n");
    }

    for (int i = 0; i < count; i++) {
        for (int j = 0; j < q_lens[i]; j++) free(q_embeddings[i][j]);
        for (int j = 0; j < a_lens[i]; j++) free(a_embeddings[i][j]);
        free(q_embeddings[i]);
        free(a_embeddings[i]);
    }
    free(q_embeddings);
    free(a_embeddings);
    free(q_lens);
    free(a_lens);
    fclose(fp);
}

int main() {
    QA_Pair pairs[MAX_LINES];
    char charset[MAX_CHARSET];
    int charset_size;
    int count = read_dataset("dataset.txt", pairs);
    if (count < 0) return 1;
    build_charset(pairs, count, charset, &charset_size);
    write_embeddings("embeddings.txt", pairs, count, charset, charset_size);
    return 0;
}