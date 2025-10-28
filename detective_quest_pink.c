
/* detective_quest_pink.c
   Versão interativa com letras rosas (ANSI magenta) e salvar/carregar.
   Copie e cole ou compile localmente:
   gcc -std=c11 -Wall -Wextra -o detective_quest_pink detective_quest_pink.c
   ./detective_quest_pink
   Nota: o terminal precisa suportar ANSI colors para mostrar o rosa.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define HASH_TABLE_SIZE 101
#define MAX_PATH_LEN 256

/* ANSI color codes */
#define PINK "\x1b[95m"
#define RESET "\x1b[0m"

/* ----------------- util strdup ----------------- */
char *my_strdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *r = malloc(n);
    if (r) memcpy(r, s, n);
    return r;
}

/* ================= MAPA: Árvore binária com pistas por cômodo ================ */

typedef struct RoomClue {
    char *text;
    struct RoomClue *next;
} RoomClue;

typedef struct Room {
    char *name;
    struct Room *left, *right;
    RoomClue *room_clues; // pistas presentes no cômodo (a coletar)
} Room;

/* cria sala */
Room *room_create(const char *name) {
    Room *r = malloc(sizeof(Room));
    r->name = my_strdup(name ? name : "Unnamed");
    r->left = r->right = NULL;
    r->room_clues = NULL;
    return r;
}

/* insere por path (L/R). path="" cria raiz. retorna 1 se ok */
int room_insert_by_path(Room **root, const char *path, const char *name) {
    if (!root) return 0;
    if (!*root) {
        if (strlen(path) != 0) {
            // raiz inexistente e path não vazio -> falha
            return 0;
        }
        *root = room_create(name);
        return 1;
    }
    Room *cur = *root;
    for (int i = 0; path[i]; ++i) {
        char c = path[i];
        if (c == 'L' || c == 'l') {
            if (!cur->left) cur->left = room_create(NULL);
            cur = cur->left;
        } else if (c == 'R' || c == 'r') {
            if (!cur->right) cur->right = room_create(NULL);
            cur = cur->right;
        } else {
            return 0;
        }
    }
    free(cur->name);
    cur->name = my_strdup(name);
    return 1;
}

/* encontra sala por caminho ("" é raiz) */
Room *room_find_by_path(Room *root, const char *path) {
    if (!root) return NULL;
    Room *cur = root;
    for (int i = 0; path[i] && cur; ++i) {
        char c = path[i];
        if (c == 'L' || c == 'l') cur = cur->left;
        else if (c == 'R' || c == 'r') cur = cur->right;
        else return NULL;
    }
    return cur;
}

/* busca por nome (recursivo) */
Room *room_find_by_name(Room *root, const char *name) {
    if (!root || !name) return NULL;
    if (root->name && strcmp(root->name, name) == 0) return root;
    Room *l = room_find_by_name(root->left, name);
    if (l) return l;
    return room_find_by_name(root->right, name);
}

/* imprime mapa (pre-order) com indent */
void room_print(Room *r, int depth) {
    if (!r) return;
    for (int i = 0; i < depth; ++i) putchar(' ');
    printf("%s- %s%s\n", PINK, r->name ? r->name : "(null)", RESET);
    room_print(r->left, depth + 2);
    room_print(r->right, depth + 2);
}

/* adiciona pista ao cômodo (lista ligada) */
void room_add_clue(Room *r, const char *clue) {
    if (!r || !clue) return;
    RoomClue *n = malloc(sizeof(RoomClue));
    n->text = my_strdup(clue);
    n->next = r->room_clues;
    r->room_clues = n;
}

/* imprime pistas existentes no cômodo */
void room_print_clues(Room *r) {
    if (!r) { printf("%sSala inexistente.%s\n", PINK, RESET); return; }
    if (!r->room_clues) { printf("%sNenhuma pista encontrada no cômodo.%s\n", PINK, RESET); return; }
    RoomClue *c = r->room_clues;
    int i = 1;
    while (c) {
        printf("%s %d) %s%s\n", PINK, i++, c->text, RESET);
        c = c->next;
    }
}

/* remove uma pista da sala por texto (retorna 1 se removida) */
int room_remove_clue(Room *r, const char *clue) {
    if (!r || !clue) return 0;
    RoomClue *cur = r->room_clues, *prev = NULL;
    while (cur) {
        if (strcmp(cur->text, clue) == 0) {
            if (prev) prev->next = cur->next;
            else r->room_clues = cur->next;
            free(cur->text);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

/* libera sala (recursivo) */
void room_free(Room *r) {
    if (!r) return;
    room_free(r->left);
    room_free(r->right);
    RoomClue *c = r->room_clues;
    while (c) {
        RoomClue *n = c->next;
        free(c->text);
        free(c);
        c = n;
    }
    free(r->name);
    free(r);
}

/* ================= BST de pistas ================= */

typedef struct ClueNode {
    char *clue;
    struct ClueNode *left, *right;
} ClueNode;

int str_case_cmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

ClueNode *clue_create(const char *c) {
    ClueNode *n = malloc(sizeof(ClueNode));
    n->clue = my_strdup(c);
    n->left = n->right = NULL;
    return n;
}

ClueNode *clue_insert(ClueNode *root, const char *c) {
    if (!root) return clue_create(c);
    int cmp = str_case_cmp(c, root->clue);
    if (cmp < 0) root->left = clue_insert(root->left, c);
    else if (cmp > 0) root->right = clue_insert(root->right, c);
    // se igual, ignora (sem duplicatas)
    return root;
}

ClueNode *clue_search(ClueNode *root, const char *c) {
    if (!root) return NULL;
    int cmp = str_case_cmp(c, root->clue);
    if (cmp == 0) return root;
    else if (cmp < 0) return clue_search(root->left, c);
    else return clue_search(root->right, c);
}

ClueNode *clue_min(ClueNode *r) {
    while (r && r->left) r = r->left;
    return r;
}

ClueNode *clue_remove(ClueNode *root, const char *c) {
    if (!root) return NULL;
    int cmp = str_case_cmp(c, root->clue);
    if (cmp < 0) root->left = clue_remove(root->left, c);
    else if (cmp > 0) root->right = clue_remove(root->right, c);
    else {
        if (!root->left) {
            ClueNode *r = root->right;
            free(root->clue);
            free(root);
            return r;
        } else if (!root->right) {
            ClueNode *l = root->left;
            free(root->clue);
            free(root);
            return l;
        } else {
            ClueNode *m = clue_min(root->right);
            free(root->clue);
            root->clue = my_strdup(m->clue);
            root->right = clue_remove(root->right, m->clue);
        }
    }
    return root;
}

void clue_inorder(ClueNode *r) {
    if (!r) return;
    clue_inorder(r->left);
    printf("%s - %s%s\n", PINK, r->clue, RESET);
    clue_inorder(r->right);
}

void clue_free(ClueNode *r) {
    if (!r) return;
    clue_free(r->left);
    clue_free(r->right);
    free(r->clue);
    free(r);
}

/* ================= HASH (pista -> suspeito) ================= */

typedef struct HashEntry {
    char *clue;
    char *suspect;
    struct HashEntry *next;
} HashEntry;

typedef struct HashTable {
    HashEntry *buckets[HASH_TABLE_SIZE];
} HashTable;

unsigned long djb2(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

HashTable *hash_create(void) {
    HashTable *h = malloc(sizeof(HashTable));
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) h->buckets[i] = NULL;
    return h;
}

void hash_put(HashTable *h, const char *clue, const char *suspect) {
    if (!h || !clue) return;
    unsigned long hv = djb2(clue) % HASH_TABLE_SIZE;
    HashEntry *cur = h->buckets[hv];
    while (cur) {
        if (strcmp(cur->clue, clue) == 0) {
            free(cur->suspect);
            cur->suspect = my_strdup(suspect);
            return;
        }
        cur = cur->next;
    }
    HashEntry *e = malloc(sizeof(HashEntry));
    e->clue = my_strdup(clue);
    e->suspect = my_strdup(suspect ? suspect : "Desconhecido");
    e->next = h->buckets[hv];
    h->buckets[hv] = e;
}

char *hash_get(HashTable *h, const char *clue) {
    if (!h || !clue) return NULL;
    unsigned long hv = djb2(clue) % HASH_TABLE_SIZE;
    HashEntry *cur = h->buckets[hv];
    while (cur) {
        if (strcmp(cur->clue, clue) == 0) return cur->suspect;
        cur = cur->next;
    }
    return NULL;
}

void hash_remove(HashTable *h, const char *clue) {
    if (!h || !clue) return;
    unsigned long hv = djb2(clue) % HASH_TABLE_SIZE;
    HashEntry *cur = h->buckets[hv], *prev = NULL;
    while (cur) {
        if (strcmp(cur->clue, clue) == 0) {
            if (prev) prev->next = cur->next;
            else h->buckets[hv] = cur->next;
            free(cur->clue);
            free(cur->suspect);
            free(cur);
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void hash_print_all(HashTable *h) {
    printf("%sAssociações pista -> suspeito:%s\n", PINK, RESET);
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) {
        HashEntry *c = h->buckets[i];
        while (c) {
            printf("%s * \"%s\" => %s%s\n", PINK, c->clue, c->suspect, RESET);
            c = c->next;
        }
    }
}

void hash_free(HashTable *h) {
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) {
        HashEntry *c = h->buckets[i];
        while (c) {
            HashEntry *n = c->next;
            free(c->clue);
            free(c->suspect);
            free(c);
            c = n;
        }
    }
    free(h);
}

/* ================= salvar / carregar ================= */

void save_game(Room *map, ClueNode *collected, HashTable *h, const char *player_path) {
    FILE *f = fopen("save.txt", "w");
    if (!f) { printf("%sErro ao abrir save.txt para escrita.%s\n", PINK, RESET); return; }

    fprintf(f, "[MAP]\n");
    void rec_map(Room *r, char *path) {
        if (!r) return;
        fprintf(f, "%s;%s\n", path, r->name ? r->name : "Unnamed");
        char lp[MAX_PATH_LEN], rp[MAX_PATH_LEN];
        snprintf(lp, sizeof(lp), "%sL", path);
        snprintf(rp, sizeof(rp), "%sR", path);
        rec_map(r->left, lp);
        rec_map(r->right, rp);
    }
    char rootpath[2] = "";
    rec_map(map, rootpath);

    fprintf(f, "[ROOMCLUES]\n");
    void rec_roomclues(Room *r, char *path) {
        if (!r) return;
        RoomClue *c = r->room_clues;
        while (c) {
            fprintf(f, "%s;%s\n", path, c->text);
            c = c->next;
        }
        char lp[MAX_PATH_LEN], rp[MAX_PATH_LEN];
        snprintf(lp, sizeof(lp), "%sL", path);
        snprintf(rp, sizeof(rp), "%sR", path);
        rec_roomclues(r->left, lp);
        rec_roomclues(r->right, rp);
    }
    rec_roomclues(map, rootpath);

    fprintf(f, "[COLLECTED]\n");
    void rec_collected(ClueNode *n) {
        if (!n) return;
        rec_collected(n->left);
        fprintf(f, "%s\n", n->clue);
        rec_collected(n->right);
    }
    rec_collected(collected);

    fprintf(f, "[HASH]\n");
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) {
        HashEntry *c = h->buckets[i];
        while (c) {
            fprintf(f, "%s;%s\n", c->clue, c->suspect);
            c = c->next;
        }
    }

    fprintf(f, "[PLAYER]\n");
    fprintf(f, "%s\n", player_path ? player_path : "");

    fclose(f);
    printf("%sJogo salvo em 'save.txt'.%s\n", PINK, RESET);
}

void load_game(Room **map, ClueNode **collected, HashTable **h, char *player_path_out) {
    FILE *f = fopen("save.txt", "r");
    if (!f) { printf("%sNenhum save encontrado (save.txt).%s\n", PINK, RESET); return; }

    room_free(*map); *map = NULL;
    clue_free(*collected); *collected = NULL;
    hash_free(*h); *h = hash_create();
    player_path_out[0] = '\0';

    char line[512];
    char section[64] = "";

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        if (line[0] == '[') {
            sscanf(line, "[%63[^]]", section);
            continue;
        }
        if (strcmp(section, "MAP") == 0) {
            char path[MAX_PATH_LEN], name[256];
            if (sscanf(line, "%255[^;];%255[^\n]", path, name) == 2) {
                room_insert_by_path(map, path, name);
            }
        } else if (strcmp(section, "ROOMCLUES") == 0) {
            char path[MAX_PATH_LEN], clue[256];
            if (sscanf(line, "%255[^;];%255[^\n]", path, clue) == 2) {
                Room *r = room_find_by_path(*map, path);
                if (r) room_add_clue(r, clue);
            }
        } else if (strcmp(section, "COLLECTED") == 0) {
            if (strlen(line) > 0) *collected = clue_insert(*collected, line);
        } else if (strcmp(section, "HASH") == 0) {
            char clue[256], suspect[256];
            if (sscanf(line, "%255[^;];%255[^\n]", clue, suspect) == 2) {
                hash_put(*h, clue, suspect);
            }
        } else if (strcmp(section, "PLAYER") == 0) {
            strncpy(player_path_out, line, MAX_PATH_LEN-1);
            player_path_out[MAX_PATH_LEN-1] = '\0';
        }
    }

    fclose(f);
    printf("%sSave carregado.%s\n", PINK, RESET);
}

/* =================== exploração: jogador e comandos =================== */

void print_player_location(Room *map, const char *path) {
    printf("%sLocal atual (caminho \"%s\"): %s", PINK, path[0] ? path : "(raiz)", RESET);
    Room *r = room_find_by_path(map, path);
    if (r) printf("%s%s%s\n", PINK, r->name, RESET);
    else printf("%s(nenhuma sala)%s\n", PINK, RESET);
}

/* =================== interface/menu =================== */

void show_main_menu() {
    printf("\n%s=== Detective Quest (Interativo) ===%s\n", PINK, RESET);
    printf("%s1  - Mostrar mapa%s\n", PINK, RESET);
    printf("%s2  - Inserir cômodo (por caminho)%s\n", PINK, RESET);
    printf("%s3  - Adicionar pista a um cômodo (sem coletar)%s\n", PINK, RESET);
    printf("%s4  - Modo exploração (mover, procurar, coletar)%s\n", PINK, RESET);
    printf("%s5  - Mostrar pistas coletadas (BST)%s\n", PINK, RESET);
    printf("%s6  - Associar pista -> suspeito (hash)%s\n", PINK, RESET);
    printf("%s7  - Mostrar todas associações%s\n", PINK, RESET);
    printf("%s8  - Buscar suspeito por pista%s\n", PINK, RESET);
    printf("%s9  - Salvar jogo%s\n", PINK, RESET);
    printf("%s10 - Carregar jogo%s\n", PINK, RESET);
    printf("%s0  - Sair%s\n", PINK, RESET);
    printf("%s> %s", PINK, RESET);
}

/* Leitura segura de linha */
void read_line(char *buf, int n) {
    if (!fgets(buf, n, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = 0;
}

/* Gera mapa de demonstração inicial (se desejar) */
void demo_setup(Room **map, ClueNode **collected, HashTable *h) {
    room_insert_by_path(map, "", "Entrada");
    room_insert_by_path(map, "L", "Sala de Estar");
    room_insert_by_path(map, "R", "Biblioteca");
    room_insert_by_path(map, "LL", "Cozinha");
    room_insert_by_path(map, "LR", "Jardim");
    room_insert_by_path(map, "RL", "Sala de Música");
    room_insert_by_path(map, "RR", "Escritório");

    Room *r;
    r = room_find_by_path(*map, "R"); if (r) room_add_clue(r, "Castiçal quebrado");
    r = room_find_by_path(*map, "LL"); if (r) room_add_clue(r, "Pegada de lama");
    r = room_find_by_path(*map, "RL"); if (r) room_add_clue(r, "Fio de tecido");

    *collected = clue_insert(*collected, "Bilhete rasgado"); // exemplo já coletado
    hash_put(h, "Castiçal quebrado", "Sr. Mostarda");
    hash_put(h, "Pegada de lama", "Sra. Rosa");
    hash_put(h, "Bilhete rasgado", "Prof. Verde");
}

/* Menu de exploração (modo jogo) */
void exploration_mode(Room *map, ClueNode **collected, HashTable *h, char *player_path) {
    int running = 1;
    char cmdbuf[128];

    printf("%s\nEntrando no modo exploração. Comandos:%s\n", PINK, RESET);
    printf("%s  L -> ir para esquerda | R -> ir para direita | U -> subir (voltar) | S -> procurar/coletar | M -> mostrar mapa local | Q -> sair modo exploração%s\n", PINK, RESET);

    while (running) {
        print_player_location(map, player_path);
        printf("%sComando (L/R/U/S/M/Q): %s", PINK, RESET);
        read_line(cmdbuf, sizeof(cmdbuf));
        if (strlen(cmdbuf) == 0) continue;
        char c = toupper((unsigned char)cmdbuf[0]);
        if (c == 'L' || c == 'R') {
            size_t len = strlen(player_path);
            if (len + 1 < MAX_PATH_LEN) {
                player_path[len] = (c == 'L') ? 'L' : 'R';
                player_path[len+1] = '\0';
                Room *r = room_find_by_path(map, player_path);
                if (!r) {
                    room_insert_by_path(&map, player_path, "Unnamed");
                    printf("%sVocê chegou a um corredor vazio (criado 'Unnamed'). Use Inserir cômodo no menu para nomear.%s\n", PINK, RESET);
                } else {
                    printf("%sVocê foi para: %s%s\n", PINK, r->name, RESET);
                }
            } else {
                printf("%sNão pode ir mais fundo (limite de caminho).%s\n", PINK, RESET);
            }
        } else if (c == 'U') {
            size_t len = strlen(player_path);
            if (len == 0) {
                printf("%sVocê já está na raiz, não pode subir.%s\n", PINK, RESET);
            } else {
                player_path[len-1] = '\0';
            }
        } else if (c == 'S') {
            Room *r = room_find_by_path(map, player_path);
            if (!r) { printf("%sSala inexistente.%s\n", PINK, RESET); continue; }
            printf("%sProcurando em %s...%s\n", PINK, r->name, RESET);
            if (!r->room_clues) {
                printf("%sNenhuma pista encontrada aqui.%s\n", PINK, RESET);
            } else {
                RoomClue *rc = r->room_clues;
                int n = 0;
                while (rc) { ++n; rc = rc->next; }
                printf("%sForam encontradas %d pista(s):%s\n", PINK, n, RESET);
                room_print_clues(r);
                printf("%sDeseja coletar alguma? (digite texto exatamente ou deixe vazio para não coletar):%s\n> ", PINK, RESET);
                char choice[256];
                read_line(choice, sizeof(choice));
                if (strlen(choice) == 0) { printf("%sNada coletado.%s\n", PINK, RESET); }
                else {
                    rc = r->room_clues;
                    int found = 0;
                    while (rc) {
                        if (strcmp(rc->text, choice) == 0) { found = 1; break; }
                        rc = rc->next;
                    }
                    if (!found) {
                        printf("%sEssa pista não existe no cômodo.%s\n", PINK, RESET);
                    } else {
                        *collected = clue_insert(*collected, choice);
                        room_remove_clue(r, choice);
                        printf("%sPista '%s' coletada!%s\n", PINK, choice, RESET);
                        printf("%sDeseja associar um suspeito agora? (S/N):%s ", PINK, RESET);
                        char yn[8];
                        read_line(yn, sizeof(yn));
                        if (toupper((unsigned char)yn[0]) == 'S') {
                            printf("%sNome do suspeito: %s", PINK, RESET);
                            char su[256]; read_line(su, sizeof(su));
                            hash_put(h, choice, su);
                            printf("%sAssociação salva.%s\n", PINK, RESET);
                        }
                    }
                }
            }
        } else if (c == 'M') {
            printf("%sMapa (pre-order):%s\n", PINK, RESET);
            room_print(map, 0);
        } else if (c == 'Q') {
            running = 0;
            printf("%sSaindo do modo exploração.%s\n", PINK, RESET);
        } else {
            printf("%sComando inválido.%s\n", PINK, RESET);
        }
    }
}

/* =================== main =================== */

int main(void) {
    /* Ativa cor rosa/magenta no terminal (tudo que seguir ficará rosa) */
    printf(PINK);

    Room *map = NULL;
    ClueNode *collected = NULL;
    HashTable *h = hash_create();
    char player_path[MAX_PATH_LEN] = ""; // posição atual do jogador ("" = raiz)

    demo_setup(&map, &collected, h);

    int opt = -1;
    char buf[256], buf2[256], path[256];

    while (1) {
        show_main_menu();
        if (scanf("%d", &opt) != 1) {
            int ch;
            while ((ch = getchar()) != EOF && ch != '\n') {}
            printf("%sEntrada inválida.%s\n", PINK, RESET);
            continue;
        }
        int ch = getchar(); (void)ch;

        switch (opt) {
            case 1:
                if (!map) printf("%sMapa vazio.%s\n", PINK, RESET);
                else { printf("%sMapa (pre-order):%s\n", PINK, RESET); room_print(map, 0); }
                break;
            case 2:
                printf("%sCaminho (use L/R; deixe vazio para raiz): %s", PINK, RESET);
                read_line(path, sizeof(path));
                printf("%sNome do cômodo: %s", PINK, RESET);
                read_line(buf, sizeof(buf));
                if (room_insert_by_path(&map, path, buf)) printf("%sSala inserida/atualizada.%s\n", PINK, RESET);
                else printf("%sErro ao inserir (verifique se a raiz existe quando usando caminhos não vazios).%s\n", PINK, RESET);
                break;
            case 3:
                printf("%sCaminho do cômodo para adicionar pista (L/R, vazio para raiz): %s", PINK, RESET);
                read_line(path, sizeof(path));
                {
                    Room *r = room_find_by_path(map, path);
                    if (!r) { printf("%sSala não encontrada (crie-a primeiro).%s\n", PINK, RESET); break; }
                    printf("%sTexto da pista a adicionar no cômodo (ex: 'Pegada de lama'): %s", PINK, RESET);
                    read_line(buf, sizeof(buf));
                    room_add_clue(r, buf);
                    printf("%sPista adicionada ao cômodo (não coletada automaticamente).%s\n", PINK, RESET);
                }
                break;
            case 4:
                exploration_mode(map, &collected, h, player_path);
                break;
            case 5:
                printf("%sPistas coletadas (ordenadas):%s\n", PINK, RESET);
                if (!collected) printf("%sNenhuma pista coletada.%s\n", PINK, RESET);
                else clue_inorder(collected);
                break;
            case 6:
                printf("%sPista (texto exato): %s", PINK, RESET);
                read_line(buf, sizeof(buf));
                printf("%sSuspeito: %s", PINK, RESET);
                read_line(buf2, sizeof(buf2));
                hash_put(h, buf, buf2);
                printf("%sAssociação salva.%s\n", PINK, RESET);
                break;
            case 7:
                hash_print_all(h);
                break;
            case 8:
                printf("%sPista: %s", PINK, RESET);
                read_line(buf, sizeof(buf));
                {
                    char *s = hash_get(h, buf);
                    if (s) printf("%sSuspeito: %s%s\n", PINK, s, RESET);
                    else printf("%sSem associação para essa pista.%s\n", PINK, RESET);
                }
                break;
            case 9:
                save_game(map, collected, h, player_path);
                break;
            case 10:
                load_game(&map, &collected, &h, player_path);
                break;
            case 0:
                printf("%sSaindo. Limpando memória...%s\n", PINK, RESET);
                room_free(map);
                clue_free(collected);
                hash_free(h);
                /* resetar a cor antes de sair */
                printf(RESET);
                return 0;
            default:
                printf("%sOpção inválida.%s\n", PINK, RESET);
        }
    }

    return 0;
}
