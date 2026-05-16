#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXS 20
#define MAXCOLS 32

typedef enum { GET_NS, GET_NI, GET_TABLE, SHOW_RESULTS } Stage;

typedef struct {
    char name;
    int nx[MAXCOLS];
    int out;
} State;

typedef struct {
    State s[MAXS];
    int ns;
    int ni;
    int cols;
} Table;

int pow2(int n) {
    int r = 1;
    for (int i = 0; i < n; i++) r *= 2;
    return r;
}

void fill_imp(Table *t, int imp[MAXS][MAXS]) {
    for (int i = 0; i < t->ns; i++)
        for (int j = 0; j < t->ns; j++) imp[i][j] = 0;

    for (int i = 1; i < t->ns; i++)
        for (int j = 0; j < i; j++)
            if (t->s[i].out != t->s[j].out)
                imp[i][j] = 1;

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int i = 1; i < t->ns; i++) {
            for (int j = 0; j < i; j++) {
                if (imp[i][j]) continue;
                for (int c = 0; c < t->cols; c++) {
                    int a = t->s[i].nx[c];
                    int b = t->s[j].nx[c];
                    if (a == b) continue;
                    if (a < b) { int tmp = a; a = b; b = tmp; }
                    if (imp[a][b]) {
                        imp[i][j] = 1;
                        changed = 1;
                        break;
                    }
                }
            }
        }
    }
}

int root(int p[], int x) {
    while (p[x] != x) x = p[x];
    return x;
}

void merge(int p[], int a, int b) {
    a = root(p, a);
    b = root(p, b);
    if (a != b) p[a] = b;
}

int main() {
    InitWindow(900, 650, "State Minimization Tool - Belal Khaled");
    SetTargetFPS(60);

    Table t = {0};
    Stage stage = GET_NS;
    char buffer[16] = {0};
    int letterCount = 0;
    int curS = 0, curC = 0;
    bool gettingOut = false;

    int imp[MAXS][MAXS] = {0};
    int p[MAXS], rep[MAXS], nid[MAXS], cnt = 0;

    while (!WindowShouldClose()) {
        if (stage != SHOW_RESULTS) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= '0') && (key <= '9') && (letterCount < 15)) {
                    buffer[letterCount] = (char)key;
                    letterCount++;
                    buffer[letterCount] = '\0';
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && letterCount > 0) {
                letterCount--;
                buffer[letterCount] = '\0';
            }

            if (IsKeyPressed(KEY_ENTER) && letterCount > 0) {
                int val = atoi(buffer);
                if (stage == GET_NS) {
                    t.ns = val;
                    stage = GET_NI;
                } else if (stage == GET_NI) {
                    t.ni = val;
                    t.cols = pow2(t.ni);
                    for (int i = 0; i < t.ns; i++) t.s[i].name = 'A' + i;
                    stage = GET_TABLE;
                } else if (stage == GET_TABLE) {
                    if (!gettingOut) {
                        t.s[curS].nx[curC] = val;
                        curC++;
                        if (curC >= t.cols) {
                            curC = 0;
                            gettingOut = true;
                        }
                    } else {
                        t.s[curS].out = val;
                        gettingOut = false;
                        curS++;
                        if (curS >= t.ns) {
                            fill_imp(&t, imp);
                            for (int i = 0; i < t.ns; i++) p[i] = i;
                            for (int i = 1; i < t.ns; i++)
                                for (int j = 0; j < i; j++)
                                    if (!imp[i][j]) merge(p, i, j);
                            
                            int seen[MAXS] = {0};
                            cnt = 0;
                            for (int i = 0; i < t.ns; i++) {
                                int r = root(p, i);
                                if (!seen[r]) {
                                    seen[r] = 1;
                                    rep[cnt] = r;
                                    nid[r] = cnt;
                                    cnt++;
                                }
                            }
                            stage = SHOW_RESULTS;
                        }
                    }
                }
                buffer[0] = '\0';
                letterCount = 0;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        if (stage == GET_NS) {
            DrawText("Step 1: Enter Number of States", 50, 50, 25, DARKGRAY);
            DrawRectangleLines(50, 100, 200, 40, BLACK);
            DrawText(buffer, 60, 110, 20, MAROON);
        } else if (stage == GET_NI) {
            DrawText("Step 2: Enter Number of Inputs", 50, 50, 25, DARKGRAY);
            DrawRectangleLines(50, 100, 200, 40, BLACK);
            DrawText(buffer, 60, 110, 20, MAROON);
        } else if (stage == GET_TABLE) {
            DrawText(TextFormat("Step 3: State %c Data", 'A' + curS), 50, 50, 25, DARKGRAY);
            if (!gettingOut) DrawText(TextFormat("Enter Next State for input x=%d (0-%d):", curC, t.ns-1), 50, 100, 20, BLACK);
            else DrawText("Enter Output (0 or 1):", 50, 100, 20, BLACK);
            DrawRectangleLines(50, 140, 200, 40, BLACK);
            DrawText(buffer, 60, 150, 20, MAROON);
        } else if (stage == SHOW_RESULTS) {
            DrawText("REDUCED STATE TABLE", 30, 30, 25, DARKBLUE);
            int startY = 80, rowH = 40, colW = 100;
            DrawRectangle(30, startY, 840, rowH, LIGHTGRAY);
            DrawText("State", 40, startY + 10, 20, BLACK);
            for (int j = 0; j < t.cols; j++) DrawText(TextFormat("x=%d", j), 150 + (j * colW), startY + 10, 20, BLACK);
            DrawText("Out", 150 + (t.cols * colW), startY + 10, 20, BLACK);

            for (int k = 0; k < cnt; k++) {
                int s = rep[k], yPos = startY + (k + 1) * rowH;
                DrawRectangleLines(30, yPos, 840, rowH, GRAY);
                DrawText(TextFormat("%c", 'A' + k), 60, yPos + 10, 20, DARKBLUE);
                for (int j = 0; j < t.cols; j++) 
                    DrawText(TextFormat("%c", 'A' + nid[root(p, t.s[s].nx[j])]), 160 + (j * colW), yPos + 10, 20, BLACK);
                DrawText(TextFormat("%d", t.s[s].out), 160 + (t.cols * colW), yPos + 10, 20, RED);
            }
            DrawText(TextFormat("Reduction: %d states -> %d states", t.ns, cnt), 30, 580, 20, DARKGREEN);
        }
        EndDrawing();
    }
    CloseWindow();
    return 0;
}