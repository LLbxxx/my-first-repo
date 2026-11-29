/*
 * 错误迷宫 —— C 语言终端版
 * 编译: gcc -std=c99 -O2 -fexec-charset=UTF-8 error_maze.c -o error_maze
 *       (Windows MinGW 生成 error_maze.exe)
 * 运行后按 WASD / 方向键移动小人，按命令编辑地块。
 *
 * 操作一览（行列号均从 1 开始，用单个数字输入）：
 *   W/A/S/D 或 ↑←↓→   移动
 *   R + 行 + 列        顺时针旋转该地块 90°
 *   F + 行 + 列        左右翻转该地块
 *   X + 行1 + 列1 + 行2 + 列2   交换两块地
 *   H 提示   P 重玩   , / . 切换已解锁关卡   Q 退出
 *
 * 藏星地块转到正确角度后会自动收集彩蛋。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#define BIT_N 1
#define BIT_E 2
#define BIT_S 4
#define BIT_W 8
#define MAXN 5
#define MAXL 5

#define T_NORMAL 0
#define T_START  1
#define T_EXIT   2
#define T_ICE    3
#define T_SPRING 4

typedef struct { int r, c, type, lr, lc; } Spec;
typedef struct {
    const char *name, *tag, *tip;
    int n;
    int masks[MAXN][MAXN];
    int rot[MAXN][MAXN];
    Spec specs[8];
    int nspec;
    int sw[4][4];   /* r1 c1 r2 c2 */
    int nsw;
    int er, ec, erot;
} Level;

typedef struct {
    int m, rot, flipped, type, lr, lc, fixed, egg;
} Tile;

typedef struct { int unlocked, eggs[MAXL]; } Save;

/* ---------------- 关卡数据（与网页版一致） ---------------- */
static const Level LEVELS[MAXL] = {
{
 "初来乍到","学会旋转","先把中间那块十字路口转回正确角度。星星藏在正中央地块的一角。",3,
 {{5,6,8,0,0},{6,9,3,0,0},{1,10,0,0,0},{0,0,0,0,0},{0,0,0,0,0}},
 {{1,1,0,0,0},{3,2,1,0,0},{0,2,0,0,0},{0,0,0,0,0},{0,0,0,0,0}},
 {{2,0,T_START,-1,-1},{0,2,T_EXIT,-1,-1}},2,
 {{0,0,0,0}},0, 1,1,0
},
{
 "错位的路","学会交换","有一块关键地块被放错了位置：把两块地交换一下。",4,
 {{5,10,3,4,0},{0,3,6,9,0},{0,6,9,5,0},{2,9,0,0,0},{0,0,0,0,0}},
 {{2,1,3,0,0},{0,2,1,3,0},{0,3,2,1,0},{0,1,0,0,0},{0,0,0,0,0}},
 {{3,0,T_START,-1,-1},{0,3,T_EXIT,-1,-1}},2,
 {{2,2,1,1}},1, 2,2,0
},
{
 "溜冰场","冰块滑行","踩上蓝色冰块会沿原方向一直滑，直到碰到普通地块。",4,
 {{0,3,6,8,0},{0,10,5,0,0},{6,10,9,0,0},{1,0,0,0,0},{0,0,0,0,0}},
 {{0,1,2,0,0},{0,1,3,0,0},{3,2,1,0,0},{0,0,0,0,0},{0,0,0,0,0}},
 {{3,0,T_START,-1,-1},{0,3,T_EXIT,-1,-1},{2,1,T_ICE,-1,-1},{1,1,T_ICE,-1,-1}},4,
 {{0,0,0,0}},0, 2,2,0
},
{
 "弹簧陷阱","弹簧传送","两个弹簧是一对传送门：踩上去会被弹到另一端。",5,
 {{0,0,0,0,0},{0,3,12,0,3},{0,5,5,0,0},{4,0,3,12,0},{1,0,0,3,8}},
 {{0,2,1,0,0},{0,3,1,0,2},{0,2,3,0,0},{2,0,3,1,0},{0,0,0,2,0}},
 {{4,4,T_START,-1,-1},{4,0,T_EXIT,-1,-1},{1,1,T_SPRING,3,0},{3,0,T_SPRING,1,1},{2,3,T_ICE,-1,-1}},5,
 {{0,0,0,0}},0, 2,2,0
},
{
 "错误终局","综合考验","滑行、传送、交换全都有。先确定弹簧落点，再倒推每一块的角度。",5,
 {{0,0,0,0,0},{0,3,12,0,0},{0,0,3,12,0},{4,0,0,5,0},{1,0,0,3,8}},
 {{0,1,2,0,0},{0,1,3,0,0},{0,0,2,1,0},{3,0,0,2,0},{0,0,0,1,0}},
 {{4,4,T_START,-1,-1},{4,0,T_EXIT,-1,-1},{1,1,T_SPRING,3,0},{3,0,T_SPRING,1,1},{3,3,T_ICE,-1,-1},{0,2,T_ICE,-1,-1}},6,
 {{2,2,1,2}},1, 2,2,0
}
};

static Tile tiles[MAXN][MAXN];
static Save saveGame;
static int levelIdx = 0, n = 3, pr = 0, pc = 0;
static int moves = 0, won = 0;
static time_t startTime;
static char messageText[160] = "";

/* ---------------- 工具函数 ---------------- */
static int rotMask(int m, int r) {
    int out = 0, d;
    for (d = 0; d < 4; d++) {
        if (m & (1 << d)) out |= 1 << ((d + r) % 4);
    }
    return out;
}
static int flipMask(int m) {
    int out = m & (BIT_N | BIT_S);
    if (m & BIT_E) out |= BIT_W;
    if (m & BIT_W) out |= BIT_E;
    return out;
}
static int effective(const Tile *t) {
    return rotMask(t->flipped ? flipMask(t->m) : t->m, t->rot);
}
static void say(const char *s) { strncpy(messageText, s, sizeof(messageText) - 1); messageText[sizeof(messageText)-1] = '\0'; }

static void loadSave(void) {
    FILE *f = fopen("error_maze_save.txt", "r");
    int i;
    saveGame.unlocked = 0;
    for (i = 0; i < MAXL; i++) saveGame.eggs[i] = 0;
    if (!f) return;
    if (fscanf(f, "%d", &saveGame.unlocked) != 1) saveGame.unlocked = 0;
    for (i = 0; i < MAXL; i++) {
        int v = 0;
        if (fscanf(f, "%d", &v) != 1) v = 0;
        saveGame.eggs[i] = v;
    }
    fclose(f);
}
static void storeSave(void) {
    FILE *f = fopen("error_maze_save.txt", "w");
    int i;
    if (!f) return;
    fprintf(f, "%d\n", saveGame.unlocked);
    for (i = 0; i < MAXL; i++) fprintf(f, "%d\n", saveGame.eggs[i]);
    fclose(f);
}

#ifdef _WIN32
static int readKey(void) {
    int c = _getch();
    if (c == 0 || c == 224) {
        int c2 = _getch();
        switch (c2) {
            case 72: return 'w';
            case 80: return 's';
            case 75: return 'a';
            case 77: return 'd';
            default: return 0;
        }
    }
    return c;
}
#else
static int readKey(void) {
    struct termios oldt, newt;
    int c;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    newt.c_cc[VMIN] = 1;
    newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    c = getchar();
    if (c == 27) {
        int c2 = getchar();
        if (c2 == '[') {
            int c3 = getchar();
            if (c3 == 'A') c = 'w';
            else if (c3 == 'B') c = 's';
            else if (c3 == 'C') c = 'd';
            else if (c3 == 'D') c = 'a';
            else c = 0;
        } else c = 0;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return c;
}
#endif

static void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* ---------------- 游戏逻辑 ---------------- */
static void initLevel(int idx) {
    const Level *L;
    int r, c, i;
    levelIdx = idx;
    L = &LEVELS[levelIdx];
    n = L->n;
    for (r = 0; r < n; r++) for (c = 0; c < n; c++) {
        tiles[r][c].m = L->masks[r][c];
        tiles[r][c].rot = 0;
        tiles[r][c].flipped = 0;
        tiles[r][c].type = T_NORMAL;
        tiles[r][c].lr = tiles[r][c].lc = -1;
        tiles[r][c].fixed = 0;
        tiles[r][c].egg = 0;
    }
    for (i = 0; i < L->nspec; i++) {
        const Spec *s = &L->specs[i];
        Tile *t = &tiles[s->r][s->c];
        t->type = s->type;
        t->lr = s->lr; t->lc = s->lc;
        if (s->type == T_START || s->type == T_EXIT) t->fixed = 1;
        if (s->type == T_START) { pr = s->r; pc = s->c; }
    }
    tiles[L->er][L->ec].egg = 1;
    for (r = 0; r < n; r++) for (c = 0; c < n; c++) {
        if (!tiles[r][c].fixed) tiles[r][c].rot = L->rot[r][c] % 4;
    }
    for (i = 0; i < L->nsw; i++) {
        Tile tmp;
        int r1 = L->sw[i][0], c1 = L->sw[i][1];
        int r2 = L->sw[i][2], c2 = L->sw[i][3];
        if (tiles[r1][c1].fixed || tiles[r2][c2].fixed) continue;
        tmp = tiles[r1][c1];
        tiles[r1][c1] = tiles[r2][c2];
        tiles[r2][c2] = tmp;
    }
    moves = 0;
    won = 0;
    startTime = time(NULL);
    say("方向键 / WASD 移动，R 旋转，F 翻转，X 交换，H 提示");
}

static int canMove(int r, int c, int d) {
    int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int nr = r + dy[d], nc = c + dx[d];
    const Tile *t = &tiles[r][c], *nt;
    if (!(effective(t) & (1 << d))) return 0;
    if (nr < 0 || nc < 0 || nr >= n || nc >= n) return 0;
    nt = &tiles[nr][nc];
    return nt->m != 0 && (effective(nt) & (1 << ((d + 2) % 4))) != 0;
}

static void checkEggAt(int r, int c) {
    const Level *L = &LEVELS[levelIdx];
    const Tile *t = &tiles[r][c];
    if (!t->egg || saveGame.eggs[levelIdx]) return;
    if (t->rot == L->erot && !t->flipped) {
        saveGame.eggs[levelIdx] = 1;
        storeSave();
        say("★ 发现隐藏彩蛋！");
    }
}

static void attemptMove(int d) {
    int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int guard = 0;
    if (won || !canMove(pr, pc, d)) {
        say("这个方向走不通 —— 先把道路拼对");
        return;
    }
    moves++;
    while (guard++ < 40) {
        int nr = pr + dy[d], nc = pc + dx[d];
        Tile *t;
        pr = nr; pc = nc;
        t = &tiles[pr][pc];
        if (t->type == T_ICE && canMove(pr, pc, d)) continue;  /* 冰块一路滑行 */
        if (t->type == T_SPRING && t->lr >= 0) {               /* 弹簧传送 */
            pr = t->lr; pc = t->lc;
            say("🌀 弹簧把你弹到了另一端！");
        } else {
            say("继续前进");
        }
        break;
    }
    if (tiles[pr][pc].type == T_EXIT) won = 1;
}

static int readCoord(int which) {
    int k = readKey();
    (void)which;
    if (k < '1' || k > '9') return -1;
    return k - '1';
}

static void rotateTile(void) {
    int r = readCoord(1), c = readCoord(2), v;
    if (r < 0 || r >= n || c < 0 || c >= n) { say("坐标无效"); return; }
    if (tiles[r][c].fixed) { say("起点和终点是固定的"); return; }
    tiles[r][c].rot = (tiles[r][c].rot + 1) % 4;
    v = tiles[r][c].rot;
    (void)v;
    say("已旋转该地块");
    checkEggAt(r, c);
}
static void flipTile(void) {
    int r = readCoord(1), c = readCoord(2);
    if (r < 0 || r >= n || c < 0 || c >= n) { say("坐标无效"); return; }
    if (tiles[r][c].fixed) { say("起点和终点不能翻转"); return; }
    tiles[r][c].flipped = !tiles[r][c].flipped;
    say("已左右翻转该地块");
    checkEggAt(r, c);
}
static void swapTiles(void) {
    int r1 = readCoord(1), c1 = readCoord(2);
    int r2 = readCoord(3), c2 = readCoord(4);
    Tile tmp;
    if (r1 < 0 || r1 >= n || c1 < 0 || c1 >= n || r2 < 0 || r2 >= n || c2 < 0 || c2 >= n) {
        say("坐标无效"); return;
    }
    if (tiles[r1][c1].fixed || tiles[r2][c2].fixed) { say("起终点不能交换"); return; }
    if (tiles[r1][c1].m == 0 && tiles[r2][c2].m == 0) { say("两块空地交换没有意义"); return; }
    tmp = tiles[r1][c1];
    tiles[r1][c1] = tiles[r2][c2];
    tiles[r2][c2] = tmp;
    say("两块地已交换");
    checkEggAt(r1, c1);
    checkEggAt(r2, c2);
}
static void hint(void) {
    int r, c, eggsCount = 0;
    for (r = 0; r < n; r++) for (c = 0; c < n; c++) {
        Tile *t = &tiles[r][c];
        if (t->egg && saveGame.eggs[levelIdx]) eggsCount = 1;
        if (!t->fixed && t->m != 0 && (t->rot != 0 || t->flipped)) {
            char buf[96];
            sprintf(buf, "第 %d 行 %d 列的地块还没摆正", r + 1, c + 1);
            say(buf);
            return;
        }
    }
    (void)eggsCount;
    say("角度看起来都对了，试试交换位置");
}

/* ---------------- 绘制 ---------------- */
static void draw(void) {
    const Level *L = &LEVELS[levelIdx];
    int r, c, sub, i, eggCount = 0;
    long elapsed = (long)(time(NULL) - startTime);
    clearScreen();
    for (i = 0; i < MAXL; i++) if (saveGame.eggs[i]) eggCount++;

    printf("========== 错误迷宫 (C 版) ==========\n");
    printf("第 %d 关 · %s  [%s]    步数 %d    用时 %02ld:%02ld    彩蛋 %d/5\n",
           levelIdx + 1, L->name, L->tag, moves, elapsed / 60, elapsed % 60, eggCount);
    printf("%s\n\n", L->tip);

    for (r = 0; r < n; r++) {
        for (sub = 0; sub < 3; sub++) {
            for (c = 0; c < n; c++) {
                const Tile *t = &tiles[r][c];
                char cell[3][3] = {{' ',' ',' '},{' ',' ',' '},{' ',' ',' '}};
                int m = effective(t);
                if (m & BIT_N) cell[0][1] = '|';
                if (m & BIT_S) cell[2][1] = '|';
                if (m & BIT_W) cell[1][0] = '-';
                if (m & BIT_E) cell[1][2] = '-';
                if (m) cell[1][1] = '+';
                if (t->type == T_START) cell[1][1] = 'S';
                else if (t->type == T_EXIT) cell[1][1] = 'E';
                else if (t->type == T_ICE) cell[1][1] = '*';
                else if (t->type == T_SPRING) cell[1][1] = '@';
                if (t->egg && !saveGame.eggs[levelIdx] && t->rot == L->erot && !t->flipped)
                    cell[1][1] = '$';
                if (pr == r && pc == c) cell[1][1] = 'O';
                printf("%c%c%c ", cell[sub][0], cell[sub][1], cell[sub][2]);
            }
            printf("\n");
        }
        printf("\n");
    }

    printf("图例: O=你  S=起点  E=终点  *=冰块(滑行)  @=弹簧(传送)  $=彩蛋(转对角度自动收集)\n");
    printf("操作: WASD/方向键 移动 | R+行+列 旋转 | F+行+列 翻转 | X+行1列1行2列2 交换\n");
    printf("      H 提示 | P 重玩 | ,/. 切换已解锁关卡 | Q 退出   （行列号从 1 开始）\n");
    printf("> %s\n", messageText);
    if (won) printf("\n>>> 迷宫拼通了！按任意键继续 <<<\n");
}

/* ---------------- 主程序 ---------------- */
int main(void) {
    int k, eggCount;
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    loadSave();
    initLevel(0);

    for (;;) {
        draw();
        k = readKey();

        if (won) {
            int next = levelIdx + 1;
            if (next > saveGame.unlocked) {
                saveGame.unlocked = next < MAXL ? next : MAXL - 1;
            }
            storeSave();
            if (levelIdx + 1 < MAXL) initLevel(levelIdx + 1);
            else {
                clearScreen();
                printf("🏆 全部五关通关！你修正了所有错误迷宫。\n按 Q 退出游戏。\n");
                k = readKey();
                if (k == 'q' || k == 'Q') break;
                initLevel(MAXL - 1);
            }
            continue;
        }

        switch (k) {
            case 'w': case 'W': attemptMove(0); break;
            case 'd': case 'D': attemptMove(1); break;
            case 's': case 'S': attemptMove(2); break;
            case 'a': case 'A': attemptMove(3); break;
            case 'r': case 'R': rotateTile(); break;
            case 'f': case 'F': flipTile(); break;
            case 'x': case 'X': swapTiles(); break;
            case 'h': case 'H': hint(); break;
            case 'p': case 'P': initLevel(levelIdx); break;
            case ',': if (levelIdx > 0) initLevel(levelIdx - 1); else say("已经是第一关"); break;
            case '.':
                if (levelIdx + 1 <= saveGame.unlocked && levelIdx + 1 < MAXL) initLevel(levelIdx + 1);
                else say("下一关还没有解锁");
                break;
            case 'q': case 'Q':
                eggCount = 0;
                for (k = 0; k < MAXL; k++) if (saveGame.eggs[k]) eggCount++;
                clearScreen();
                printf("已保存进度：解锁到第 %d 关，彩蛋 %d/5。再见！\n", saveGame.unlocked + 1, eggCount);
                return 0;
            default: break;
        }
    }
    return 0;
}
