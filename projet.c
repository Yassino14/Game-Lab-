/*
  GameLab - Projet C pour cours (version 3, mines+checkers indexés)
  Contenu : 4 mini-jeux textuels simples (Sudoku 4x4, Démineur, Morpion, Dames simplifiées)

  - Dames : plateau indexé 1..32 (conservé tel quel comme demandé).
  - Démineur : carte indexée 1..64 ; entrée possible "r c o/f" ou "idx o/f".
  - Quitter une partie : tape 'q'.
  - Historique des scores dans "scores.txt".
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>

#ifdef _WIN32
  #define CLEAR_COMMAND "cls"
#else
  #define CLEAR_COMMAND "clear"
#endif

#define SCOREFILE "scores.txt"

/* --- Couleurs ANSI (si le terminal les supporte) --- */
#define COL_RESET "\x1b[0m"
#define COL_RED   "\x1b[31m"
#define COL_GREEN "\x1b[32m"
#define COL_YELLOW "\x1b[33m"
#define COL_BLUE  "\x1b[34m"
#define COL_MAG   "\x1b[35m"
#define COL_CYAN  "\x1b[36m"

/* --- utilitaires --- */
void clear_screen(){ system(CLEAR_COMMAND); }

void wait_enter(){
    printf("\nAppuyez sur Entrée pour continuer...");
    while (getchar()!='\n');
}

// retourne le premier caractère non-espace en minuscule, ou '\0' si aucune
char first_char(const char *s){
    for(int i=0; s[i]; i++) if(!isspace((unsigned char)s[i])) return (char)tolower((unsigned char)s[i]);
    return '\0';
}

bool line_is_quit(const char *s){
    char c = first_char(s);
    return (c=='q');
}

char get_choice_char(){
    char buf[128];
    if(!fgets(buf, sizeof(buf), stdin)) return 'n';
    char c = first_char(buf);
    return c ? c : 'n';
}

void save_score(const char *player, const char *game, int score){
    FILE *f = fopen(SCOREFILE, "a");
    if(!f) return;
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    char timestr[64];
    strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", lt);
    fprintf(f, "%s | %s | %s | %d\n", timestr, player, game, score);
    fclose(f);
}

/* ----------------- Sudoku 4x4 : générateur + solveur ----------------- */

bool can_place(int grid[4][4], int r, int c, int val){
    for(int i=0;i<4;i++) if(grid[r][i]==val) return false;
    for(int i=0;i<4;i++) if(grid[i][c]==val) return false;
    int br = (r/2)*2, bc = (c/2)*2;
    for(int i=br;i<br+2;i++) for(int j=bc;j<bc+2;j++) if(grid[i][j]==val) return false;
    return true;
}

// remplit complètement la grille par backtracking (solution complète)
bool sudoku_fill(int grid[4][4], int pos){
    if(pos==16) return true;
    int r = pos/4, c = pos%4;
    if(grid[r][c]!=0) return sudoku_fill(grid, pos+1);
    int nums[4] = {1,2,3,4};
    // mélanger l'ordre pour avoir solutions aléatoires
    for(int i=3;i>0;i--){ int j = rand()%(i+1); int tmp=nums[i]; nums[i]=nums[j]; nums[j]=tmp; }
    for(int k=0;k<4;k++){
        int v = nums[k];
        if(can_place(grid,r,c,v)){
            grid[r][c]=v;
            if(sudoku_fill(grid,pos+1)) return true;
            grid[r][c]=0;
        }
    }
    return false;
}

// compte le nombre de solutions (jusqu'a limit) par backtracking
int sudoku_count_solutions(int grid[4][4], int limit){
    // trouver première case vide
    int r=-1,c=-1;
    for(int i=0;i<4;i++) for(int j=0;j<4;j++) if(grid[i][j]==0){ r=i; c=j; goto found; }
found:
    if(r==-1) return 1; // pas de vide: solution trouvée
    int count=0;
    for(int v=1; v<=4; v++){
        if(can_place(grid,r,c,v)){
            grid[r][c]=v;
            count += sudoku_count_solutions(grid, limit - count);
            grid[r][c]=0;
            if(count>=limit) return count;
        }
    }
    return count;
}

// génère un puzzle : crée solution complète puis retire cases pour obtenir un puzzle avec une unique solution
void sudoku_generate_puzzle(int out[4][4]){
    int grid[4][4] = {0};
    // remplir d'abord la grille vide
    sudoku_fill(grid, 0);
    // copie solution (au besoin)
    int solution[4][4]; memcpy(solution, grid, sizeof(grid));
    // décider combien d'indices garder (clues). 4x4: entre 6 et 8 indices
    int clues = 6 + rand()%3; // 6..8
    // indices 0..15
    int order[16]; for(int i=0;i<16;i++) order[i]=i;
    // shuffle
    for(int i=15;i>0;i--){ int j=rand()%(i+1); int t=order[i]; order[i]=order[j]; order[j]=t; }
    // on va supprimer jusqu'à ce que le nombre de cases restantes == clues
    int filled = 16;
    for(int idx=0; idx<16 && filled>clues; idx++){
        int pos = order[idx];
        int r = pos/4, c = pos%4;
        int backup = grid[r][c];
        grid[r][c] = 0;
        // vérifier unicité : s'il n'y a qu'une solution, on garde la suppression
        int gridcopy[4][4]; memcpy(gridcopy, grid, sizeof(grid));
        int sols = sudoku_count_solutions(gridcopy, 2); // on cherche >1
        if(sols==1){ filled--; /* suppression acceptée */ }
        else { grid[r][c] = backup; /* restauration */ }
    }
    memcpy(out, grid, sizeof(grid));
}

// validation partielle (pas de répétition)
int sudoku_check_partial(int grid[4][4]){
    int i,j;
    for(i=0;i<4;i++){
        int seen[5] = {0};
        for(j=0;j<4;j++){
            int v = grid[i][j];
            if(v==0) continue;
            if(v<1 || v>4) return 0;
            if(seen[v]) return 0;
            seen[v]=1;
        }
    }
    for(j=0;j<4;j++){
        int seen[5] = {0};
        for(i=0;i<4;i++){
            int v = grid[i][j];
            if(v==0) continue;
            if(v<1 || v>4) return 0;
            if(seen[v]) return 0;
            seen[v]=1;
        }
    }
    for(int bi=0; bi<2; bi++){
        for(int bj=0; bj<2; bj++){
            int seen[5] = {0};
            for(i=bi*2;i<bi*2+2;i++){
                for(j=bj*2;j<bj*2+2;j++){
                    int v = grid[i][j];
                    if(v==0) continue;
                    if(v<1 || v>4) return 0;
                    if(seen[v]) return 0;
                    seen[v]=1;
                }
            }
        }
    }
    return 1;
}

int sudoku_is_full(int grid[4][4]){ for(int i=0;i<4;i++) for(int j=0;j<4;j++) if(grid[i][j]==0) return 0; return 1; }

int play_sudoku(const char *player){
    int score = 0;
    char buf[128];
    char again='n';
    do {
        int grid[4][4];
        sudoku_generate_puzzle(grid);
        while(1){
            clear_screen();
            printf(COL_CYAN "=== Sudoku 4x4 - Joueur : %s ===" COL_RESET "\n", player);
            printf("Format: ligne(1-4) colonne(1-4) valeur(1-4). Tapez 'q' pour quitter la partie.\n\n");
            for(int r=0;r<4;r++){
                for(int c=0;c<4;c++){
                    if(grid[r][c]!=0) printf("  %d  ", grid[r][c]); else printf("  .  ");
                    if(c%2==1 && c!=3) printf("|");
                }
                printf("\n");
                if(r%2==1 && r!=3) printf("-----------------------------\n");
            }
            if(sudoku_is_full(grid) && sudoku_check_partial(grid)){
                printf("\nBravo ! Grille complète et valide.\n");
                score = 100; save_score(player, "Sudoku", score); printf("Score obtenu : %d\n", score); wait_enter(); break;
            }
            printf("\nEntrez (ex: 2 4 1) ou 'q' : ");
            if(!fgets(buf, sizeof(buf), stdin)) break;
            if(line_is_quit(buf)){ score = 0; break; }
            int r,c,v;
            if(sscanf(buf, "%d %d %d", &r,&c,&v) != 3){ printf("Entrée invalide.\n"); wait_enter(); continue; }
            if(r<1||r>4||c<1||c>4||v<0||v>4){ printf("Entrée invalide.\n"); wait_enter(); continue; }
            // si case n'est pas 0 et l'utilisateur veut la changer -> il doit mettre 0 pour effacer
            if(grid[r-1][c-1]!=0 && v!=0){ printf("Case non modifiable (donnée initiale). Pour effacer mettez 0.\n"); wait_enter(); continue; }
            int backup = grid[r-1][c-1];
            grid[r-1][c-1] = v;
            if(!sudoku_check_partial(grid)){
                printf("Mauvaise insertion : répétition détectée.\n");
                grid[r-1][c-1]=backup; wait_enter(); continue;
            }
        }
        printf("Voulez-vous rejouer au Sudoku ? (o/n) ");
        again = get_choice_char();
    } while(again=='o');
    return score;
}

/* ----------------- Demineur (indexé) ----------------- */
#define MSIZE 8
#define MMINES 10

static int m_idx_to_r[65];
static int m_idx_to_c[65];
static int m_rc_to_idx[MSIZE][MSIZE];

void build_mine_index_maps(){
    int idx=1;
    for(int i=0;i<MSIZE;i++) for(int j=0;j<MSIZE;j++) m_rc_to_idx[i][j]=0;
    for(int r=0;r<MSIZE;r++){
        for(int c=0;c<MSIZE;c++){
            m_rc_to_idx[r][c]=idx;
            m_idx_to_r[idx]=r;
            m_idx_to_c[idx]=c;
            idx++;
        }
    }
}

void ms_init(int mines[MSIZE][MSIZE], int disp[MSIZE][MSIZE]){
    build_mine_index_maps();
    for(int i=0;i<MSIZE;i++) for(int j=0;j<MSIZE;j++){ mines[i][j]=0; disp[i][j]=0; }
    int placed=0;
    while(placed<MMINES){ int r=rand()%MSIZE, c=rand()%MSIZE; if(mines[r][c]==0){ mines[r][c]=1; placed++; } }
}

int ms_adjacent_mines(int mines[MSIZE][MSIZE], int r, int c){ int cnt=0; for(int dr=-1;dr<=1;dr++) for(int dc=-1;dc<=1;dc++){ if(dr==0 && dc==0) continue; int nr=r+dr, nc=c+dc; if(nr>=0 && nr<MSIZE && nc>=0 && nc<MSIZE && mines[nr][nc]) cnt++; } return cnt; }

void ms_reveal(int mines[MSIZE][MSIZE], int disp[MSIZE][MSIZE], int r, int c){ if(r<0||r>=MSIZE||c<0||c>=MSIZE) return; if(disp[r][c]!=0) return; int adj = ms_adjacent_mines(mines,r,c); disp[r][c]=adj+1; if(adj==0) for(int dr=-1;dr<=1;dr++) for(int dc=-1;dc<=1;dc++) if(!(dr==0&&dc==0)) ms_reveal(mines,disp,r+dr,c+dc); }

// affichage indexé : montre numéro d'index sur les cases non découvertes
void ms_print_indexed(int mines[MSIZE][MSIZE], int disp[MSIZE][MSIZE]){
    clear_screen();
    printf(COL_YELLOW "=== Demineur (indexé) ===" COL_RESET "\n\n");
    // en-tête colonnes
    printf("      ");
    for(int c=0;c<MSIZE;c++) printf(" %2d  ", c+1);
    printf("\n");
    printf("    +"); for(int c=0;c<MSIZE;c++) printf("-----"); printf("+\n");
    for(int r=0;r<MSIZE;r++){
        printf(" %2d ", r+1);
        printf(" |");
        for(int c=0;c<MSIZE;c++){
            int idx = m_rc_to_idx[r][c];
            if(disp[r][c]==0){
                // non découvert -> montrer index
                printf(" %2d |", idx);
            } else if(disp[r][c]==-1){
                printf("  F  |");
            } else if(disp[r][c]==-9){
                printf(COL_RED "  *  " COL_RESET "|");
            } else {
                int val = disp[r][c]-1;
                if(val==0) printf("  .  |");
                else printf("  %d  |", val);
            }
        }
        printf("\n");
        printf("    +"); for(int c=0;c<MSIZE;c++) printf("-----"); printf("+\n");
    }
    printf("\nNote: pour jouer, utilisez 'r c o' ou 'r c f' (ex: 3 4 o) OU 'idx o/f' (ex: 12 o). Tapez 'q' pour quitter.\n\n");
}

int play_minesweeper(const char *player){
    int score = 0; char buf[128]; char again='n';
    do{
        int mines[MSIZE][MSIZE], disp[MSIZE][MSIZE]; ms_init(mines, disp);
        int revealed=0; bool game_over=false;
        while(1){
            ms_print_indexed(mines, disp);
            if(game_over){ printf("\nFin de partie. Tapez 'q' pour retourner au menu.\n"); if(!fgets(buf,sizeof(buf),stdin)) break; if(line_is_quit(buf)) break; else continue; }
            printf("\nVotre coup (ex: 3 4 o OR 12 o) ou 'q': ");
            if(!fgets(buf,sizeof(buf),stdin)) break;
            if(line_is_quit(buf)){ score=0; break; }
            // on tente d'abord r c action
            int r,c;
            char action;
            int parsed = sscanf(buf, "%d %d %c", &r, &c, &action);
            if(parsed==3){
                r--; c--;
            } else {
                // essayer index action
                int idx;
                if(sscanf(buf, "%d %c", &idx, &action)==2){
                    if(idx<1 || idx>MSIZE*MSIZE){ printf("Index hors plage.\n"); wait_enter(); continue; }
                    r = m_idx_to_r[idx];
                    c = m_idx_to_c[idx];
                } else {
                    printf("Entrée invalide.\n"); wait_enter(); continue;
                }
            }
            if(r<0||r>=MSIZE||c<0||c>=MSIZE){ printf("Coordonnées hors plage.\n"); wait_enter(); continue; }
            if(action=='o'){
                if(mines[r][c]){
                    for(int i=0;i<MSIZE;i++) for(int j=0;j<MSIZE;j++) if(mines[i][j]) disp[i][j]=-9;
                    ms_print_indexed(mines, disp);
                    printf(COL_RED "\nBOOM ! Vous avez touché une mine." COL_RESET "\n");
                    game_over=true; save_score(player, "Minesweeper", revealed*10); printf("Score obtenu : %d\n", revealed*10); wait_enter(); continue;
                } else {
                    ms_reveal(mines, disp, r, c);
                    revealed=0; for(int i=0;i<MSIZE;i++) for(int j=0;j<MSIZE;j++) if(disp[i][j]>0) revealed++;
                    if(revealed == MSIZE*MSIZE - MMINES){
                        ms_print_indexed(mines, disp);
                        printf(COL_GREEN "\nBravo ! Vous avez dégagé le terrain." COL_RESET "\n");
                        score = revealed*10; save_score(player, "Minesweeper", score); printf("Score obtenu : %d\n", score); wait_enter(); break;
                    }
                }
            } else if(action=='f'){
                if(disp[r][c]==-1) disp[r][c]=0; else if(disp[r][c]==0) disp[r][c]=-1;
            } else {
                printf("Action inconnue (utilisez 'o' ou 'f').\n"); wait_enter(); continue;
            }
        }
        printf("Voulez-vous rejouer au Demineur ? (o/n) "); again = get_choice_char();
    } while(again=='o');
    return score;
}

/* ----------------- Morpion (Tic-Tac-Toe) ----------------- */
void t3_print(char b[3][3]){
    printf("\n    1   2   3\n");
    for(int i=0;i<3;i++){
        printf("%d  ", i+1);
        for(int j=0;j<3;j++){
            printf(" %c ", b[i][j]);
            if(j<2) printf("|");
        }
        printf("\n");
        if(i<2) printf("   ---+---+---\n");
    }
}
char t3_winner(char b[3][3]){
    for(int i=0;i<3;i++){ if(b[i][0]!=' ' && b[i][0]==b[i][1] && b[i][1]==b[i][2]) return b[i][0]; if(b[0][i]!=' ' && b[0][i]==b[1][i] && b[1][i]==b[2][i]) return b[0][i]; }
    if(b[0][0]!=' ' && b[0][0]==b[1][1] && b[1][1]==b[2][2]) return b[0][0];
    if(b[0][2]!=' ' && b[0][2]==b[1][1] && b[1][1]==b[2][0]) return b[0][2];
    return 0;
}
int play_tictactoe(const char *player){
    int score=0; char buf[128]; char again='n';
    do{
        char b[3][3]; for(int i=0;i<3;i++) for(int j=0;j<3;j++) b[i][j]=' ';
        char cur='X'; int moves=0;
        while(1){
            clear_screen(); printf(COL_MAG "=== Morpion (Tic-Tac-Toe) - Joueur: %s ===" COL_RESET "\n", player);
            printf("Deux joueurs locaux: X et O. Entrez ligne colonne (ex: 1 3). Tapez 'q' pour quitter.\n");
            t3_print(b);
            printf("Joueur %c, votre coup: ", cur);
            if(!fgets(buf, sizeof(buf), stdin)) break;
            if(line_is_quit(buf)){ score=0; break; }
            int r,c; if(sscanf(buf, "%d %d", &r,&c)!=2){ printf("Entrée invalide.\n"); wait_enter(); continue; }
            if(r<1||r>3||c<1||c>3){ printf("Coordonnees hors plage.\n"); wait_enter(); continue; }
            if(b[r-1][c-1] != ' '){ printf("Case deja occupee.\n"); wait_enter(); continue; }
            b[r-1][c-1]=cur; moves++;
            char win = t3_winner(b);
            if(win){ clear_screen(); t3_print(b); printf(COL_GREEN "Le joueur %c gagne !\n" COL_RESET, win); score=100; save_score(player, "TicTacToe", score); printf("Score obtenu : %d\n", score); wait_enter(); break; }
            if(moves==9){ clear_screen(); t3_print(b); printf(COL_YELLOW "Match nul !\n" COL_RESET); score=50; save_score(player, "TicTacToe", score); printf("Score obtenu : %d\n", score); wait_enter(); break; }
            cur = (cur=='X') ? 'O' : 'X';
        }
        printf("Voulez-vous rejouer au Morpion ? (o/n) "); again = get_choice_char();
    } while(again=='o');
    return score;
}

/* ----------------- Dames simplifiées (plateau indexé) ----------------- */
#define DM_N 8
static int idx_to_r[33];
static int idx_to_c[33];
static int rc_to_idx[DM_N][DM_N];

void build_index_maps(){
    int idx=1;
    for(int i=0;i<DM_N;i++) for(int j=0;j<DM_N;j++) rc_to_idx[i][j]=0;
    for(int r=0;r<DM_N;r++){
        for(int c=0;c<DM_N;c++){
            if((r+c)%2==1){
                rc_to_idx[r][c]=idx;
                idx_to_r[idx]=r;
                idx_to_c[idx]=c;
                idx++;
            }
        }
    }
}

int dm_init(char b[DM_N][DM_N]){
    build_index_maps();
    for(int i=0;i<DM_N;i++) for(int j=0;j<DM_N;j++){
        if((i+j)%2==1 && i<3) b[i][j] = 'o';
        else if((i+j)%2==1 && i>4) b[i][j] = 'x';
        else b[i][j] = '.';
    }
    return 0;
}

// affichage agrandi : chaque case sombre montre son index (1..32) et la pièce éventuelle
void dm_print_indexed(char b[DM_N][DM_N]){
    clear_screen();
    printf(COL_BLUE "=== Plateau de Dames (indexé) ===" COL_RESET "\n\n");
    // entête colonnes (indices de colonnes)
    printf("      ");
    for(int c=0;c<DM_N;c++) printf("  %d   ", c+1);
    printf("\n");
    printf("    +"); for(int c=0;c<DM_N;c++) printf("------"); printf("+\n");
    for(int r=0;r<DM_N;r++){
        printf(" %2d ", r+1); // numéro de ligne
        printf(" |");
        for(int c=0;c<DM_N;c++){
            if((r+c)%2==0){ // case claire
                printf("      |");
            } else {
                int idx = rc_to_idx[r][c];
                char piece = b[r][c];
                if(piece=='.') printf(" %2d   |", idx);
                else printf(" %2d%c  |", idx, piece); // exemple "12x"
            }
        }
        printf("\n");
        printf("    +"); for(int c=0;c<DM_N;c++) printf("------"); printf("+\n");
    }
    printf("\nNote: pour jouer, entrez soit 'src_l src_c dst_l dst_c' ou 'src_idx dst_idx' (ex: 12 21). Tapez 'q' pour quitter.\n\n");
}

int play_checkers(const char *player){
    int score=0; char buf[256]; char again='n';
    do{
        char b[DM_N][DM_N]; dm_init(b);
        int moves=0;
        while(1){
            dm_print_indexed(b);
            if(!fgets(buf,sizeof(buf),stdin)) break;
            if(line_is_quit(buf)){ score=0; break; }
            // essai: 4 entiers (src_l src_c dst_l dst_c)
            int sl,sc,dl,dc;
            int parsed = sscanf(buf, "%d %d %d %d", &sl,&sc,&dl,&dc);
            if(parsed==4){ sl--; sc--; dl--; dc--; }
            else {
                // essai indices : src_idx dst_idx
                int si, di;
                if(sscanf(buf, "%d %d", &si, &di)==2){
                    if(si<1||si>32||di<1||di>32){ printf("Index hors plage (1..32).\n"); wait_enter(); continue; }
                    sl = idx_to_r[si]; sc = idx_to_c[si]; dl = idx_to_r[di]; dc = idx_to_c[di];
                }
                else { printf("Entrée invalide.\n"); wait_enter(); continue; }
            }
            if(sl<0||sl>=DM_N||sc<0||sc>=DM_N||dl<0||dl>=DM_N||dc<0||dc>=DM_N){ printf("Coordonnees hors plage.\n"); wait_enter(); continue; }
            char p = b[sl][sc];
            if(p!='x' && p!='o'){ printf("Pas de piece a la source.\n"); wait_enter(); continue; }
            if(b[dl][dc] != '.'){ printf("Case destination non libre.\n"); wait_enter(); continue; }
            int dir = (p=='x') ? -1 : 1;
            if(dl == sl + dir && (dc == sc+1 || dc == sc-1)){
                b[dl][dc]=p; b[sl][sc]='.'; moves++;
            }
            else if(dl == sl + 2*dir && (dc == sc+2 || dc == sc-2)){
                int midr=(sl+dl)/2, midc=(sc+dc)/2;
                if(b[midr][midc]=='.' || b[midr][midc]==p){ printf("Pas de piece adverse a capturer.\n"); wait_enter(); continue; }
                b[dl][dc]=p; b[sl][sc]='.'; b[midr][midc]='.'; moves++;
            }
            else { printf("Coup invalide selon regles simplifiees.\n"); wait_enter(); continue; }
            int cx=0, co=0; for(int i=0;i<DM_N;i++) for(int j=0;j<DM_N;j++){ if(b[i][j]=='x') cx++; if(b[i][j]=='o') co++; }
            if(cx==0 || co==0){ dm_print_indexed(b); printf("Fin de la partie. Pieces restantes x:%d o:%d\n", cx, co); score = (p=='x')?100:50; save_score(player,"Checkers",score); printf("Score obtenu : %d\n", score); wait_enter(); break; }
        }
        printf("Voulez-vous rejouer aux Dames ? (o/n) "); again = get_choice_char();
    } while(again=='o');
    return score;
}

/* ----------------- Menu principal (agrandi et clair) ----------------- */
int main(){
    srand((unsigned int)time(NULL));
    char player[64];
    clear_screen();
    printf(COL_GREEN "============================================" COL_RESET "\n");
    printf(COL_GREEN "   GameLab - mini-jeux en C (version 3)      " COL_RESET "\n");
    printf(COL_GREEN "============================================\n\n" COL_RESET);
    printf("Entrez votre nom (utilisé pour l'historique des scores) : ");
    if(!fgets(player, sizeof(player), stdin)) strcpy(player, "Anon");
    player[strcspn(player, "\n")] = '\0';
    if(strlen(player)==0) strcpy(player, "Anon");

    char buf[64];
    while(1){
        clear_screen();
        printf(COL_CYAN "============================================" COL_RESET "\n");
        printf(COL_CYAN "  Bienvenue %s ! Choisissez un jeu :" COL_RESET "\n", player);
        printf(COL_CYAN "============================================\n\n" COL_RESET);
        printf("  1) Sudoku (4x4)\n\n");
        printf("  2) Demineur (8x8) - cartes indexées (1..64)\n\n");
        printf("  3) Morpion (Tic-Tac-Toe)\n\n");
        printf("  4) Dames simplifiees (plateau indexe 1..32)\n\n");
        printf("  5) Voir historique des scores\n\n");
        printf("  q) Quitter\n\n");
        printf("Votre choix : ");
        if(!fgets(buf,sizeof(buf),stdin)) break;
        if(line_is_quit(buf)) break;
        int choice;
        if(sscanf(buf, "%d", &choice)!=1) { continue; }
        int score=0;
        if(choice==1) score = play_sudoku(player);
        else if(choice==2) score = play_minesweeper(player);
        else if(choice==3) score = play_tictactoe(player);
        else if(choice==4) score = play_checkers(player);
        else if(choice==5){
            clear_screen();
            printf("Historique des scores (fichier: %s)\n\n", SCOREFILE);
            FILE *f = fopen(SCOREFILE,"r");
            if(!f) printf("Aucun historique trouve.\n");
            else {
                char line[256];
                while(fgets(line,sizeof(line),f)) printf("%s", line);
                fclose(f);
            }
            wait_enter();
        } else {
            printf("Choix invalide.\n"); wait_enter();
        }
    }

    clear_screen();
    printf(COL_GREEN "Merci d'avoir joue !\n" COL_RESET);
    printf("\nNote sur les images dans le terminal :\n");
    printf("  - ASCII art : méthode la plus portable (affiche du texte/ASCII). Je peux ajouter un\n");
    printf("    écran d'accueil en ASCII très simplement.\n");
    printf("  - Images réelles : possible via iTerm2 inline images ou Sixel (libsixel) mais dépend\n");
    printf("    du terminal. Si tu veux, je peux t'ajouter un exemple ASCII ou t'indiquer comment\n");
    printf("    utiliser libsixel ou iTerm2.\n");

    return 0;
}

/* FIN DU FICHIER */
