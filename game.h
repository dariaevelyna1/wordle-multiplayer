//
// Created by Daria Evelyna on 27/10/2026.
//

#ifndef WORDLE_GAME_H
#define WORDLE_GAME_H

#endif //WORDLE_GAME_H

#define WORD_LEN 5
#define MAX_WORDS 20000

char* pick_secret_word();

int normalize_word(char* word);

void build_pattern(char* word, char* guess, char* pattern);

int load_possible_words(char* filename);

int load_allowed_words(char* filename);

int is_word_allowed(char* word);

