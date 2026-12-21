#include <assert.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASH_SIZE 10007

typedef struct Node {
    int key[26];
    int count;
    struct Node *next;
} Node;

char* readline();
char* ltrim(char*);
char* rtrim(char*);

int parse_int(char*);

/*
 * Complete the 'sherlockAndAnagrams' function below.
 *
 * The function is expected to return an INTEGER.
 * The function accepts STRING s as parameter.
 */
 
 int hash_function(int key[]) {
    int hash = 0;

    for (int i = 0; i < 26; i++) {
        hash = (hash * 31 + key[i]) % HASH_SIZE;
    }

    return hash;
}

int sherlockAndAnagrams(char* s) {
    Node *hashmap[HASH_SIZE] = {NULL};

    int length = strlen(s);
    int result = 0;

    for (int i = 0; i < length; i++) {
        int frequency[26] = {0};

        for (int j = i; j < length; j++) {
            frequency[s[j] - 'a']++;

            int key[26];

            for (int k = 0; k < 26; k++) {
                key[k] = frequency[k];
            }

            int index = hash_function(key);

            Node *current = hashmap[index];

            while (current != NULL) {
                int match = 1;

                for (int k = 0; k < 26; k++) {
                    if (current->key[k] != key[k]) {
                        match = 0;
                        break;
                    }
                }

                if (match) {
                    result += current->count;
                    current->count++;
                    break;
                }

                current = current->next;
            }

            if (current == NULL) {
                Node *new_node = malloc(sizeof(Node));

                if (new_node == NULL) {
                    exit(EXIT_FAILURE);
                }

                for (int k = 0; k < 26; k++) {
                    new_node->key[k] = key[k];
                }

                new_node->count = 1;
                new_node->next = hashmap[index];
                hashmap[index] = new_node;
            }
        }
    }

    for (int i = 0; i < HASH_SIZE; i++) {
        Node *current = hashmap[i];

        while (current != NULL) {
            Node *temp = current;
            current = current->next;
            free(temp);
        }
    }

    return result;
}

int main()
{
    FILE* fptr = fopen(getenv("OUTPUT_PATH"), "w");

    int q = parse_int(ltrim(rtrim(readline())));

    for (int q_itr = 0; q_itr < q; q_itr++) {
        char* s = readline();

        int result = sherlockAndAnagrams(s);

        fprintf(fptr, "%d\n", result);
    }

    fclose(fptr);

    return 0;
}

char* readline() {
    size_t alloc_length = 1024;
    size_t data_length = 0;

    char* data = malloc(alloc_length);

    while (true) {
        char* cursor = data + data_length;
        char* line = fgets(cursor, alloc_length - data_length, stdin);

        if (!line) {
            break;
        }

        data_length += strlen(cursor);

        if (data_length < alloc_length - 1 || data[data_length - 1] == '\n') {
            break;
        }

        alloc_length <<= 1;

        data = realloc(data, alloc_length);

        if (!data) {
            data = '\0';

            break;
        }
    }

    if (data[data_length - 1] == '\n') {
        data[data_length - 1] = '\0';

        data = realloc(data, data_length);

        if (!data) {
            data = '\0';
        }
    } else {
        data = realloc(data, data_length + 1);

        if (!data) {
            data = '\0';
        } else {
            data[data_length] = '\0';
        }
    }

    return data;
}

char* ltrim(char* str) {
    if (!str) {
        return '\0';
    }

    if (!*str) {
        return str;
    }

    while (*str != '\0' && isspace(*str)) {
        str++;
    }

    return str;
}

char* rtrim(char* str) {
    if (!str) {
        return '\0';
    }

    if (!*str) {
        return str;
    }

    char* end = str + strlen(str) - 1;

    while (end >= str && isspace(*end)) {
        end--;
    }

    *(end + 1) = '\0';

    return str;
}

int parse_int(char* str) {
    char* endptr;
    int value = strtol(str, &endptr, 10);

    if (endptr == str || *endptr != '\0') {
        exit(EXIT_FAILURE);
    }

    return value;
}
