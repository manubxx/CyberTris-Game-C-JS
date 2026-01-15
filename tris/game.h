// game.h
#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <string.h>

// --- COSTANTI ---
#define MAX_CLIENTS 64
#define MAX_GAMES 64

// --- STRUTTURE ---
typedef enum { EMPTY, WAITING, PLAYING, FINISHED } GameState;

typedef struct {
    int id;
    char title[64];
    int creator;    // indice giocatore creatore
    int joiner;     // indice giocatore sfidante
    int current_turn; 
    char board[9];
    GameState state;
    char winner;    // 'X', 'O', 'D' (pareggio), 'N' (nessuno)
} Game;

typedef struct {
    int active;
    int fd;
    char name[32];
    int current_game;
} Player;

// --- PROTOTIPI ---
char check_winner(char b[]);
void init_game_slot(Game *g, int id, int creator, const char *title);
int is_valid_move(Game *g, int player_id, int pos);
void apply_move(Game *g, int player_id, int pos);

#endif