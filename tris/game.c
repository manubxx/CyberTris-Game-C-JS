// game.c
#include "game.h"

// Controlla se c'è un vincitore sulla scacchiera
char check_winner(char b[]) {
    int w[8][3]={{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    for (int i=0; i<8; i++)
        if (b[w[i][0]]!=' ' && b[w[i][0]]==b[w[i][1]] && b[w[i][1]]==b[w[i][2]])
            return b[w[i][0]];
    for(int i=0; i<9; i++) if(b[i]==' ') return 'N'; 
    return 'D'; 
}

// Inizializza una partita vuota o riciclata
void init_game_slot(Game *g, int id, int creator, const char *title) {
    g->id = id;
    g->creator = creator;
    g->joiner = -1;
    g->current_turn = creator;
    g->state = WAITING;
    g->winner = 'N';
    
    memset(g->board, ' ', 9);
    
    if (title && strlen(title) > 0) strncpy(g->title, title, 63);
    else strcpy(g->title, "Partita");
    g->title[63] = '\0'; 
}

// Verifica se una mossa è legale
int is_valid_move(Game *g, int player_id, int pos) {
    if (g->state != PLAYING) return 0;
    if (g->current_turn != player_id) return 0;
    if (pos < 0 || pos > 8) return 0;
    if (g->board[pos] != ' ') return 0;
    return 1;
}

// Applica la mossa e aggiorna il turno
void apply_move(Game *g, int player_id, int pos) {
    char mark = (player_id == g->creator ? 'X' : 'O');
    g->board[pos] = mark;
    
    // Controlla subito se la mossa ha decretato un vincitore
    char w = check_winner(g->board);
    if (w != 'N') {
        g->state = FINISHED;
        g->winner = w;
    } else {
        // Passa il turno
        g->current_turn = (g->current_turn == g->creator ? g->joiner : g->creator);
    }
}