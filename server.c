#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/types.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "game.h"

#define NAME_LEN 32
#define INBUF_LEN 512
#define MAX_GUESSES 6
#define MIN_PLAYERS 2
#define MAX_PLAYERS 6
struct Player{
    int connected;
    int joined;
    char inbuf[INBUF_LEN];
    char name[NAME_LEN];
    int inlen;

    int ready;
    int playing;
    int guesses_used;
    int finished;
    int won;
    int finish_time;
};

struct Player players[FD_SETSIZE];
fd_set master;
int fdmax;
int listener;
int client_count;
int round_running;
int round_start;
char wordle[WORD_LEN + 1];

void send_line(int fd, char* text) {
    char msg[300];
    strcpy(msg, text);
    strcat(msg, "\n");
    if(send(fd, msg, strlen(msg), 0) == -1) {
        perror("send error");
        }
}

void send_to_all_except(int fd, char* text) {
    int j;
    for (j = 0; j <= fdmax; j++) {
        if (FD_ISSET(j, &master)) {
            if (j != listener && j != fd && players[j].joined == 1) {
                send_line(j, text);
            }
          }
        }
}

int now_seconds() {
    return (int)time(NULL);
}

int get_line(struct Player *p, char *line){
    for(int k = 0; k < p->inlen; k ++) {
        if( p-> inbuf[k] == '\n') {
            for(int m = 0; m < k; m ++) {
                line[m] = p -> inbuf[m];
            }
            line[k] = '\0';
            if (k > 0 && line[k - 1] == '\r') {
                line[k - 1] = '\0';
            }
            for (int m = k + 1; m < p->inlen; m++) {
                p->inbuf[m - k - 1] = p->inbuf[m];
            }
            p->inlen = p->inlen - k - 1;
            return 1;
        }
    }
    return 0;
}

int split_line(char* line, char* cmd, char* arg) {
    int i = 0, c = 0, a = 0;
    while(line[i] == ' ') {
        i ++;
    }
    while(line[i] != ' ' && line[i] != '\0' && c < 30) {
        cmd[c] = line[i];
        i ++;
        c ++;
    }
    cmd[c] = '\0';
    while(line[i] == ' ') {
        i ++;
    }
    while(line[i] != ' ' && line[i] != '\0' && a < 60) {
        arg[a] = line[i];
        i ++;
        a ++;
    }
    arg[a] = '\0';
    if(c == 0)
        return 0;
    if(a == 0)
        return 1;
    return 2;
}

int valid_name(char* line) {
    int len = strlen(line);
    if(len == 0 || len > 20) {
        return 0;
    }
    int i = 0;
    while(i < len) {
        if(! ((line[i] >= 'a' && line[i] <= 'z') || (line[i] >= 'A' && line[i] <= 'Z') ||
              (line[i] >= '0' && line[i] <= '9') || line[i] == '_') ) {
            return 0;
        }
        i++;
    }
    return 1;
}

int name_taken(char* name) {
    for(int i = 0 ; i <= fdmax; i ++) {
        if(players[i].joined == 1 && strcmp(players[i].name, name) == 0) {
            return 1;
        }
    }
    return 0;
}

void make_uppercase(char* line){
    int i = 0;
    while(line[i] != '\0') {
        if(line[i] >= 'a' && line[i] <= 'z') {
            line[i] -= 32;
        }
        i ++;
    }
}

int count_ready_players() {
    int cnt = 0;
    for(int i = 0; i <= fdmax; i ++) {
        if(players[i].joined == 1 && players[i].ready == 1) {
            cnt ++;
        }
    }
    return cnt;
}

void start_round() {
    char msg[300];
    char names[300];
    int j;

    strcpy(wordle, pick_secret_word());
    round_running = 1;
    round_start = now_seconds();

    strcpy(names, "PLAYERS");
    for(j = 0; j <= fdmax; j++) {
        if(players[j].joined == 1 && players[j].ready == 1) {
            players[j].ready = 0;
            players[j].playing = 1;
            players[j].guesses_used = 0;
            players[j].won = 0;
            players[j].finished = 0;
            players[j].finish_time = 0;
            strcat(names, " ");
            strcat(names, players[j].name);
        }
        else {
            players[j].playing = 0;
        }
    }
    printf("new round: the wordle is %s\n", wordle);

    send_to_all_except(-1, names);
    sprintf(msg, "START %d %d", WORD_LEN, MAX_GUESSES);
    send_to_all_except(-1, msg);

    for(j = 0 ; j <= fdmax; j ++) {
        if(players[j].joined == 1 && players[j].playing == 0) {
            send_line(j, "WAIT");
        }
    }
}

int is_better(int a, int b) {
    if(players[a].won == 1 && players[b].won == 0) {
        return 1;
    }
    if(players[a].won == 0 && players[b].won == 1) {
        return 0;
    }
    if(players[a].won == 1 && players[b].won == 1) {
        if(players[a].guesses_used < players[b].guesses_used) {
            return 1;
        }
        if(players[a].guesses_used > players[b].guesses_used) {
            return 0;
        }
        if(players[a].finish_time < players[b].finish_time) {
            return 1;
        }
        return 0;
    }
    if(players[a].finish_time < players[b].finish_time) {
        return 1;
    }
    return 0;
}

void send_lobby(int fd) {
    char msg[300];
    int i;

    strcpy(msg, "LOBBY");
    for(i = 0; i <= fdmax; i ++) {
        if(players[i].joined == 1) {
            strcat(msg, " ");
            strcat(msg, players[i].name);
            if(players[i].ready == 1) {
                strcat(msg, "*");
            }
        }
    }
    if(fd == -1) {
        send_to_all_except(-1, msg);
    }
    else {
        send_line(fd, msg);
    }
}


void end_round() {
    int order[FD_SETSIZE];
    char msg[300];
    int n = 0;
    int i, j, aux, p;

    for(i = 0; i <= fdmax; i ++) {
        if(players[i].joined == 1 && players[i].playing == 1) {
            order[n] = i;
            n ++;
        }
    }

    for(i = 0; i < n - 1; i ++) {
        for(j = 0; j < n - 1 - i; j ++) {
            if(is_better(order[j + 1], order[j]) == 1) {
                aux = order[j];
                order[j] = order[j + 1];
                order[j + 1] = aux;
            }
        }
    }

    sprintf(msg, "END %s", wordle);
    send_to_all_except(-1, msg);

    for(i = 0; i < n; i ++) {
        p = order[i];
        if(players[p].won == 1) {
            sprintf(msg, "RANK %d %s %d %d", i + 1, players[p].name,
                    players[p].guesses_used, players[p].finish_time);
        }
        else {
            sprintf(msg, "RANK %d %s - -", i + 1, players[p].name);
        }
        send_to_all_except(-1, msg);
    }

    for(i = 0; i <= fdmax; i ++) {
        players[i].playing = 0;
        players[i].won = 0;
        players[i].finished = 0;
        players[i].ready = 0;
    }
    round_running = 0;
    send_lobby(-1);
    printf("round over, the wordle was %s \n", wordle);
}

void check_round_over() {
    int still_playing = 0;
    if(round_running == 0) {
        return ;
    }
    for(int i = 0; i <= fdmax; i ++) {
        if(players[i].joined == 1 && players[i].playing == 1 && players[i].finished == 0) {
            still_playing ++;
        }
    }
    if(still_playing == 0) {
        end_round();
    }
}

void remove_player(int fd) {
    char msg[300];
    if(players[fd].joined == 1) {
        sprintf(msg, "LEFT %s", players[fd].name);
        send_to_all_except(fd, msg);
    }
    printf("removing socket %d\n", fd);
    close(fd);
    FD_CLR(fd, &master);
    memset(&players[fd], 0, sizeof(struct Player));
    client_count --;
    check_round_over();
}

void handle_guess(int fd, char* arg, int count) {
    char msg[300];
    char guess[64];
    char pattern[WORD_LEN + 1];

    if(round_running == 0) {
        send_line(fd, "ERR no round is running");
        return;
    }
    if(players[fd].playing == 0) {
        send_line(fd, "ERR you are only watching this round");
        return;
    }
    if(players[fd].finished == 1) {
        send_line(fd, "ERR you already finished this round");
        return;
    }
    if(count < 2) {
        send_line(fd, "ERR you did not type a word");
        return;
    }

    strcpy(guess, arg);
    if(normalize_word(guess) == 0) {
        send_line(fd, "ERR the word must have 5 letters");
        return;
    }
    if(is_word_allowed(guess) == 0) {
        send_line(fd, "ERR that is not an english word");
        return;
    }

    build_pattern(wordle, guess, pattern);
    players[fd].guesses_used ++;

    sprintf(msg, "RESULT %s %d", pattern, players[fd].guesses_used);
    send_line(fd, msg);

    sprintf(msg, "PROGRESS %s %d %s", players[fd].name,
            players[fd].guesses_used, pattern);
    send_to_all_except(fd, msg);

    if(strcmp(guess, wordle) == 0) {
        players[fd].won = 1;
        players[fd].finished = 1;
        players[fd].finish_time = now_seconds() - round_start;
        sprintf(msg, "SOLVED %s %d %d", players[fd].name,
                players[fd].guesses_used, players[fd].finish_time);
        send_to_all_except(-1, msg);
    }
    else if(players[fd].guesses_used >= MAX_GUESSES) {
        players[fd].won = 0;
        players[fd].finished = 1;
        players[fd].finish_time = now_seconds() - round_start;
        sprintf(msg, "FAILED %s", players[fd].name);
        send_to_all_except(-1, msg);
    }

    check_round_over();
}

int handle_command(int fd, char* line) {
    char cmd[32];
    char arg[64];
    char msg[300];
    int count = split_line(line, cmd, arg);

    if(count == 0) {
        return 0;
    }
    make_uppercase(cmd);

    if(strcmp(cmd, "QUIT") == 0) {
        send_line(fd, "OK");
        return 1;
    }

    if(strcmp(cmd, "JOIN") == 0) {
        if(players[fd].joined == 1) {
            send_line(fd, "ERR you already joined");
        }
        else if(count < 2) {
            send_line(fd, "ERR you need to type a name");
        }
        else if(!valid_name(arg)) {
            send_line(fd, "ERR that name is not allowed");
        }
        else if(name_taken(arg)) {
            send_line(fd, "ERR that name is taken");
        }

        else {
            players[fd].joined = 1;
            strcpy(players[fd].name, arg);
            send_line(fd, "OK");

            strcpy(msg, "LOBBY");
            for(int i = 0; i <= fdmax; i ++) {
                if(players[i].joined == 1) {
                    strcat(msg, " ");
                    strcat(msg, players[i].name);
                    if(players[i].ready == 1) {
                        strcat(msg, "*");
                    }
                }
            }
            send_line(fd, msg);

            sprintf(msg, "JOINED %s", players[fd].name);
            send_to_all_except(fd, msg);

            printf("player %s joined on socket %d\n", arg, fd);
            if(round_running == 1) {
                send_line(fd, "WAIT");
            }
            }

        return 0;
    }

    if(players[fd].joined == 0) {
        send_line(fd, "ERR you have to join first");
        return 0; }



    if(strcmp(cmd, "READY") == 0) {
        if(round_running == 1) {
            send_line(fd, "ERR a round is already running");
        }
        else if(players[fd].ready == 1) {
            send_line(fd, "ERR you are already ready");
        }
        else if(count_ready_players() >= MAX_PLAYERS) {
            send_line(fd, "ERR the next round is already full");
        }
        else {
            players[fd].ready = 1;
            sprintf(msg, "READYSTATE %s", players[fd].name);
            send_to_all_except(-1, msg);
        }
        return 0;
    }

    if(strcmp(cmd, "BEGIN") == 0) {
        if(round_running == 1) {
            send_line(fd, "ERR a round is already running");
        }
        else if(players[fd].ready == 0) {
            send_line(fd, "ERR press ready first");
        }
        else if(count_ready_players() < MIN_PLAYERS) {
            send_line(fd, "ERR not enough players are ready");
            }
        else {
            sprintf(msg, "STARTING %s", players[fd].name);
            send_to_all_except(-1, msg);
            start_round();
         }

        return 0;
    }



    if(strcmp(cmd, "GUESS") == 0) {
        handle_guess(fd, arg, count);
        return 0;
    }

    send_line(fd, "ERR unknown command");
    return 0;
}


int main(int argc, char** argv) {
    fd_set read_fds;
    struct sockaddr_in myaddr;
    struct sockaddr_in remoteaddr;
    socklen_t addrlen;
    int newfd, nbytes, space, i;
    int yes = 1;
    int int_port;

    char line[INBUF_LEN];
    int n_answers, n_allowed;

    if(argc < 2) {
        printf("usage: %s <port>\n", argv[0]);
        exit(1);
    }
    int_port = atoi(argv[1]);

    n_answers = load_possible_words("valid-wordle-words.txt");
    if(n_answers <= 0) {
        printf("cannot load valid-wordle-words.txt\n");
        exit(1);
    }

    n_allowed = load_allowed_words("words-5letters");
    if(n_allowed <= 0) {
        printf("cannot load words-5letters\n");
        exit(1);
    }
    printf("loaded %d secret words and %d allowed words\n", n_answers, n_allowed);

    signal(SIGPIPE, SIG_IGN);

    FD_ZERO(&master);
    FD_ZERO(&read_fds);
    memset(players, 0, sizeof(players));

    listener = socket(AF_INET, SOCK_STREAM, 0);
    if(listener == -1) {
        perror("socket error");
        exit(1);
    }
    if(setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
        perror("setsockopt");
        exit(1);
    }

    memset(&myaddr, 0, sizeof(myaddr));
    myaddr.sin_family = AF_INET;
    myaddr.sin_addr.s_addr = INADDR_ANY;
    myaddr.sin_port = htons(int_port);

    if(bind(listener, (struct sockaddr *) &myaddr, sizeof(myaddr)) == -1) {
        perror("bind");
        exit(1);
    }

    if(listen(listener, 10) == -1) {
        perror("listen");
        exit(1);
    }

    FD_SET(listener, &master);
    fdmax = listener;
    printf("server listening on port %d\n", int_port);

    while(1) {
        read_fds = master;
        if(select(fdmax + 1, &read_fds, NULL, NULL, NULL) == -1) {
            perror("select error");
            exit(1);
        }

        for(i = 0; i <= fdmax; i ++) {
            if(FD_ISSET(i, &read_fds)) {

                if(i == listener) {
                    addrlen = sizeof(remoteaddr);
                    newfd = accept(listener, (struct sockaddr *) &remoteaddr, &addrlen);
                    if(newfd == -1) {
                        perror("accept error");
                    }
                    else if(newfd >= FD_SETSIZE) {
                        close(newfd);
                    }
                    else {
                        FD_SET(newfd, &master);
                        if(newfd > fdmax) {
                            fdmax = newfd;
                        }
                        memset(&players[newfd], 0, sizeof(struct Player));
                        players[newfd].connected = 1;
                        client_count ++;
                        printf("new connection from %s:%d on socket %d\n",
                               inet_ntoa(remoteaddr.sin_addr),
                               ntohs(remoteaddr.sin_port),
                               newfd);
                        send_line(newfd, "WELCOME");
                    }

                }
                else {
                    space = INBUF_LEN - players[i].inlen - 1;
                    if(space <= 0) {
                        send_line(i, "ERR line too long");
                        remove_player(i);
                        continue;
                    }

                    nbytes = recv(i, players[i].inbuf + players[i].inlen, space, 0);
                    if(nbytes <= 0) {
                        remove_player(i);
                    }
                    else {
                        players[i].inlen = players[i].inlen + nbytes;

                        while(get_line(&players[i], line)) {
                            if(handle_command(i, line) == 1) {
                                remove_player(i);
                                break;
                            }
                        }
                    }

                }
            }


        }
     }

    return 0;
}