// server.c
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include "game.h" 

// Variabili Globali
Player players[MAX_CLIENTS];
Game games[MAX_GAMES];
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

// Utility Networking
void pm(int fd, const char *msg) {
    if (fd > 0) send(fd, msg, strlen(msg), 0);
}

void broadcast(const char *msg) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (players[i].active) pm(players[i].fd, msg);
}

int find_free_game_slot() {
    for (int i = 0; i < MAX_GAMES; i++) {
        if (games[i].state == EMPTY || games[i].state == FINISHED) {
            return i;
        }
    }
    return -1;
}

void *client_thread(void *arg) {
    int id = (int)(long)arg;
    int fd = players[id].fd;
    char buf[256];

    pm(fd, "WELCOME Set name: NAME <name>\n");

    while (1) {
        int r = recv(fd, buf, sizeof(buf)-1, 0);
        if (r <= 0) break;
        buf[r] = 0;

        pthread_mutex_lock(&lock);

        if (strncmp(buf, "NAME", 4) == 0) {
            sscanf(buf, "NAME %31s", players[id].name);
            pm(fd, "OK Name set\n");
        }
        else if (strncmp(buf, "CREATE", 6) == 0) {
            // --- MODIFICA PER LA TRACCIA ---
            // Un giocatore può creare PIU' partite.
            // Il blocco avviene solo se sta effettivamente GIOCANDO (PLAYING).
            if (players[id].current_game != -1) {
                Game *cg = &games[players[id].current_game];
                // Se la partita precedente è finita, resettiamo l'indice
                if (cg->state == FINISHED) {
                    players[id].current_game = -1;
                }
                // Se sta GIOCANDO attivamente, non può creare altro (regola: una alla volta)
                else if (cg->state == PLAYING) {
                    pm(fd, "ERR You are playing a game. Finish it first.\n");
                    goto unlock;
                }
                // Se è in WAITING, può crearne un'altra (diventa proprietario di N partite)
            }

            int gid = find_free_game_slot();
            if (gid == -1) { pm(fd, "ERR No space\n"); goto unlock; }

            char *title_ptr = buf + 7;
            init_game_slot(&games[gid], gid, id, title_ptr);
            
            // Impostiamo il focus del giocatore sull'ultima creata
            players[id].current_game = gid;

            char msg[256];
            snprintf(msg, sizeof(msg), "INVITE %d %s Nuova Matrice: %s\n", 
                     games[gid].id, players[id].name, games[gid].title);
            broadcast(msg);
            pm(fd, "OK Game created\n");
        }
        else if (strncmp(buf, "LIST", 4) == 0) {
            char msg[256];
            for (int i = 0; i < MAX_GAMES; i++) {
                if (games[i].state != EMPTY) {
                    snprintf(msg, sizeof(msg), "GAME %d %d %s %s\n",
                             games[i].id, games[i].state, players[games[i].creator].name, games[i].title);
                    pm(fd, msg);
                }
            }
        }
        else if (strncmp(buf, "JOIN", 4) == 0) {
            int gid; sscanf(buf, "JOIN %d", &gid);
            if (gid < 0 || gid >= MAX_GAMES || games[gid].state == EMPTY) { pm(fd, "ERR Invalid id\n"); goto unlock; }
            
            // Chi si UNISCE può giocare solo una partita alla volta (come da traccia)
            if (players[id].current_game != -1) { 
                if (games[players[id].current_game].state == PLAYING) {
                    pm(fd, "ERR Already playing\n"); goto unlock; 
                }
                // Se è in waiting su un'altra, permettiamo il cambio di lobby
            }

            Game *g = &games[gid];
            if (g->state != WAITING) { pm(fd, "ERR Not joinable\n"); goto unlock; }
            if (g->creator == id) { pm(fd, "ERR Can't join your game\n"); goto unlock; }

            g->joiner = id;
            players[id].current_game = gid;

            char msg[128];
            snprintf(msg, sizeof(msg), "REQUEST %d From %s\n", gid, players[id].name);
            pm(players[g->creator].fd, msg);
            pm(fd, "OK Request sent\n");
        }
        else if (strncmp(buf, "ACCEPT", 6) == 0) {
            int gid; sscanf(buf, "ACCEPT %d", &gid);
            Game *g = &games[gid];
            
            // Controlli di sicurezza
            if (g->creator != id || g->joiner == -1) goto unlock;

            // --- MODIFICA PER LA TRACCIA ---
            // Se il creatore sta già GIOCANDO (PLAYING) su un altro tavolo, non può accettare
            if (players[id].current_game != -1 && players[id].current_game != gid) {
                if (games[players[id].current_game].state == PLAYING) {
                    pm(fd, "ERR You are busy playing another game!\n");
                    goto unlock;
                }
            }

            // Tutto OK: Inizia la partita
            g->state = PLAYING;
            g->current_turn = g->creator; 
            
            // IMPORTANTE: Forziamo il focus del creatore su QUESTA partita specifica
            // (visto che ne potrebbe aver create 10, ora deve giocare a questa)
            players[id].current_game = gid;

            pm(players[g->joiner].fd, "START You are O\n");
            pm(players[id].fd, "START You are X\n");
            char msg[256];
            snprintf(msg, sizeof(msg), "GAMESTART %d La partita %s e' iniziata!\n", gid, g->title);
            broadcast(msg);
        }
        else if (strncmp(buf, "REJECT", 6) == 0) {
            int gid; sscanf(buf, "REJECT %d", &gid);
            Game *g = &games[gid];
            if (g->creator != id || g->joiner == -1) goto unlock;

            pm(players[g->joiner].fd, "REJECTED\n");
            players[g->joiner].current_game = -1;
            g->joiner = -1;
            pm(fd, "OK Player rejected\n");
        }
        else if (strncmp(buf, "MOVE", 4) == 0) {
            int gid, pos;
            sscanf(buf, "MOVE %d %d", &gid, &pos);
            Game *g = &games[gid];

            // Sicurezza extra: verifica che il giocatore sia davvero in quella partita
            if (players[id].current_game != gid) {
                pm(fd, "ERR Not your active game\n");
                goto unlock;
            }

            if (!is_valid_move(g, id, pos)) {
                pm(fd, "ERR Invalid move\n");
                goto unlock;
            }

            apply_move(g, id, pos);
            
            char mark = (id == g->creator ? 'X' : 'O');
            char move_msg[64];
            snprintf(move_msg, sizeof(move_msg), "PLAYED %d %c\n", pos, mark);
            pm(players[g->creator].fd, move_msg);
            if (g->joiner != -1) pm(players[g->joiner].fd, move_msg);

            if (g->state == FINISHED) {
                char w = g->winner;
                if (w == 'D') {
                    pm(players[g->creator].fd, "DRAW\n");
                    pm(players[g->joiner].fd, "DRAW\n");
                } else {
                    pm(players[g->creator].fd, w=='X' ? "WIN\n" : "LOSE\n");
                    pm(players[g->joiner].fd, w=='O' ? "WIN\n" : "LOSE\n");
                }
                char msg[256];
                snprintf(msg, sizeof(msg), "GAMEOVER %d %s finita (Vincitore: %c)\n", gid, g->title, w);
                broadcast(msg);
            }
        }
        else if (strncmp(buf, "REMATCH", 7) == 0) {
            int gid = players[id].current_game;
            if (gid == -1) { pm(fd, "ERR No game\n"); goto unlock; }
            Game *g = &games[gid];
            if (g->state != FINISHED) { pm(fd, "ERR Not finished\n"); goto unlock; }
            
            int is_winner = 0;
            if (g->winner == 'D') is_winner = 1; 
            else if (g->winner == 'X' && g->creator == id) is_winner = 1;
            else if (g->winner == 'O' && g->joiner == id) is_winner = 1;
            
            if (!is_winner) { pm(fd, "ERR Not winner\n"); goto unlock; }

            int opponent = (g->creator == id) ? g->joiner : g->creator;
            if (opponent != -1 && players[opponent].current_game == gid) players[opponent].current_game = -1;

            char new_title[64];
            snprintf(new_title, sizeof(new_title), "Rivincita di %s", players[id].name);
            init_game_slot(g, gid, id, new_title);

            pm(fd, "OK Rematch started\n");
            char msg[256];
            snprintf(msg, sizeof(msg), "INVITE %d %s Rivincita pronta: %s\n", gid, players[id].name, g->title);
            broadcast(msg);
        }
        else if (strncmp(buf, "LEAVE", 5) == 0) {
            int gid = players[id].current_game;
            if (gid != -1) {
                Game *g = &games[gid];
                if (g->state == PLAYING) {
                    int opponent = (g->creator == id) ? g->joiner : g->creator;
                    if (opponent != -1 && players[opponent].active) pm(players[opponent].fd, "WIN Opponent left\n");
                    g->state = FINISHED;
                    g->winner = (id == g->creator) ? 'O' : 'X';
                    char msg[256];
                    snprintf(msg, sizeof(msg), "GAMEOVER %d %s terminata (Abbandono)\n", gid, g->title);
                    broadcast(msg);
                } else if (g->state == WAITING && g->creator == id) {
                    // Se abbandono una partita in attesa che ho creato, la cancello
                    g->state = EMPTY;
                    broadcast("UPDATE List updated\n"); // Avviso client di ricaricare la lista
                } else if (g->state == WAITING && g->joiner == id) {
                    g->joiner = -1;
                }
            }
            players[id].current_game = -1;
            pm(fd, "OK Left\n");
        }
        else if (strncmp(buf, "QUIT", 4) == 0) break;

unlock:
        pthread_mutex_unlock(&lock);
    }

    // Gestione Disconnessione 
    pthread_mutex_lock(&lock);
    int gid = players[id].current_game;
    if (gid != -1) {
        Game *g = &games[gid];
        if (g->state == PLAYING) {
            int opponent = (g->creator == id) ? g->joiner : g->creator;
            if (opponent != -1 && players[opponent].active) pm(players[opponent].fd, "WIN Opponent disconnected\n");
            g->state = FINISHED;
            g->winner = (id == g->creator) ? 'O' : 'X';
        } else if (g->state == WAITING && g->creator == id) {
            g->state = EMPTY;
        } else if (g->state == WAITING && g->joiner == id) {
            g->joiner = -1;
        }
    }
    players[id].active = 0;
    players[id].current_game = -1;
    pthread_mutex_unlock(&lock);
    close(fd);
    printf("Client %d disconnected.\n", id);
    return NULL;
}

int main(int argc, char** argv) {
    int port = (argc > 1 ? atoi(argv[1]) : 12345);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(port);
    srv.sin_addr.s_addr = INADDR_ANY;
    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(s, (struct sockaddr*)&srv, sizeof(srv)) < 0) { perror("Bind error"); return 1; }
    listen(s, 5);

    for(int i=0; i<MAX_CLIENTS; i++) players[i].active=0;
    for(int i=0; i<MAX_GAMES; i++) games[i].state=EMPTY;

    printf("Server running on port %d...\n", port);

    while(1) {
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        int idx = -1;
        for(int i=0; i<MAX_CLIENTS; i++) if(!players[i].active) { idx=i; break; }
        if (idx == -1) { close(c); continue; }

        players[idx].active = 1;
        players[idx].fd = c;
        players[idx].current_game = -1;
        sprintf(players[idx].name, "Guest%d", idx);

        pthread_t th;
        pthread_create(&th, NULL, client_thread, (void*)(long)idx);
        pthread_detach(th);
    }
}