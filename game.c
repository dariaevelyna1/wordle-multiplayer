
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include <time.h>
static char words[MAX_WORDS][WORD_LEN + 1];
static int word_count = 0 ;
static char allowed[21000][WORD_LEN + 1];
static int allowed_count = 0;
int load_possible_words(char* filename){
    FILE* f = fopen(filename, "r");
    char line[64];
    int len;

    if(f == NULL) {
        return -1;
    }
    while(fgets(line, sizeof(line), f) != NULL && word_count < MAX_WORDS) {
        len = strlen(line);
        while(len > 0 &&(line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ')) {
            line[len - 1] = '\0';
            len --;
        }
        strcpy(words[word_count], line);
        word_count ++;
    }
    srand(time(NULL));
    return word_count;
}

int normalize_word(char* word) {
    if(strlen(word) != WORD_LEN) {
        return 0;
    }
    for(int i = 0; i < strlen(word); i ++) {
        if(word[i] >= 'A' && word[i] <= 'Z') {
            word[i] += 32;
        }
    }
    for(int i = 0; i < strlen(word); i ++) {
        if(word[i] < 'a' || word[i] > 'z') {
            return 0;
        }
    }
    return 1;
}

void build_pattern(char* word, char* guess, char* pattern) {
    int used[6] = {0};
    for(int i = 0; i < strlen(word); i ++) {
        pattern[i] = 'X';
    }
    for(int i = 0; i < strlen(word); i ++) {
        if(word[i] == guess[i]) {
            pattern[i] = 'G';
            used[i] = 1;
        }
    }
    for(int i = 0; i < strlen(word); i ++) {
        for(int j = 0; j < strlen(word); j ++) {
            if(pattern[i] != 'G' && i != j && guess[i] == word[j] && used[j] != 1) {
                pattern[i] = 'Y';
                used[j] = 1;
                break;
            }
        }
    }
    pattern[strlen(word)] = '\0';

}

int is_word_allowed(char* word) {
    if(normalize_word(word) == 0) {
        return 0;
    }
    int word_in_list = 0;
    for(int i = 0 ; i < allowed_count; i ++) {
        if(strcmp(allowed[i], word) == 0) {
            word_in_list = 1;
        }
    }
    return word_in_list;
}

int load_allowed_words(char* filename) {
    char line[16];
    int len;
    FILE* f = fopen(filename, "r");
    if(f == NULL) {
        return 0;
    }
    while(fgets(line, sizeof(line), f) != NULL && allowed_count < 21000) {
        len = strlen(line);
        while(len > 0 &&(line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ')) {
            line[len - 1] = '\0';
            len --;
        }
        strcpy(allowed[allowed_count], line);
        allowed_count ++;
    }
    return allowed_count;
}


char* pick_secret_word() {
    return words[rand() % word_count];
}
