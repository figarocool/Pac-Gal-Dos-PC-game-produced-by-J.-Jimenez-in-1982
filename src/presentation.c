#include "presentation.h"
#include <string.h>
#include <stdio.h>
#include "build.h"
#include "i18n.h"

void screen_text(Game *g, int row, int col, const char *s, int attr) {
    for (; *s && col < SCREEN_COLS; col++, s++) {
        g->ch[row][col] = (unsigned char)*s;
        g->attr[row][col] = (unsigned char)attr;
    }
}

void screen_blank(Game *g) {
    memset(g, 0, sizeof *g);
    memset(g->ch, MAZE_SPACE, MAZE_ROWS * SCREEN_COLS);
    memset(g->attr, COLOR_NORMAL, sizeof g->attr);
}

static void centered(Game *g, int row, const char *s, int attr) {
    screen_text(g, row, (SCREEN_COLS - (int)strlen(s)) / 2, s, attr);
}

void screen_speed(Game *g, const char *speed) {
    screen_blank(g);
    centered(g, 8, "P A C - G A L", COLOR_BRIGHT);
    char line[64];
    snprintf(line, sizeof line, i18n_text(I18N_SPEED_LABEL), speed);
    centered(g, 11, line, COLOR_BRIGHT);
#if defined(VITA) || defined(PSP)
    centered(g, 14, i18n_text(I18N_MENU_HELP_VITA), COLOR_NORMAL);
    centered(g, 18, i18n_text(I18N_SPEED_HELP_VITA), COLOR_NORMAL);
    centered(g, 20, i18n_text(I18N_SCREEN_HELP_VITA), COLOR_NORMAL);
#else
    centered(g, 14, i18n_text(I18N_SPEED_START), COLOR_NORMAL);
#endif
    centered(g, 16, i18n_text(I18N_SPEED_HINT), COLOR_NORMAL);
}

void screen_mode(Game *g, int selected) {
    screen_blank(g);
    centered(g, 6, "P A C - G A L", COLOR_BRIGHT);
    centered(g, 9, i18n_text(I18N_MODE_HEADING), COLOR_NORMAL);
    char normal[32], remix[32];
    snprintf(normal, sizeof normal, "%s %s", selected == 0 ? ">" : " ", i18n_text(I18N_NORMAL));
    snprintf(remix, sizeof remix, "%s %s", selected == 1 ? ">" : " ", i18n_text(I18N_REMIX));
    centered(g, 12, normal, selected == 0 ? COLOR_BRIGHT : COLOR_NORMAL);
    centered(g, 14, remix, selected == 1 ? COLOR_BRIGHT : COLOR_NORMAL);
    centered(g, 17, i18n_text(I18N_NORMAL_DESC), COLOR_NORMAL);
    centered(g, 19, i18n_text(I18N_REMIX_DESC), COLOR_NORMAL);
#if defined(VITA) || defined(PSP)
    centered(g, 22, i18n_text(I18N_MENU_HELP_VITA), COLOR_NORMAL);
#else
    centered(g, 22, i18n_text(I18N_MENU_HELP_PC), COLOR_NORMAL);
#endif
}

void screen_intro_frame(Game *g, unsigned frame) {
    unsigned stage = frame / 60, pos = frame % 60;
    if (!stage) {
        int col = 59 - (int)pos;
        screen_text(g, 13, col, "\2 ", COLOR_NORMAL);
    } else {
        screen_text(g, 13, (int)pos, " \3   \4\5\6       \2", COLOR_NORMAL);
    }
}

unsigned screen_build_count(void) {
    return maze_construct(NULL, 0, 0, SCREEN_ROWS);
}

void screen_build_to(Game *g, unsigned *drawn, unsigned target) {
    unsigned count = screen_build_count();
    if (target > count) {
        target = count;
    }
    if (target <= *drawn) {
        return;
    }
    maze_construct(g, *drawn, target, SCREEN_ROWS);
    *drawn = target;
}

unsigned screen_build_remix_count(void) {
    return (unsigned)(MAZE_ROWS * SCREEN_COLS);
}

void screen_build_remix_to(Game *g, const Game *source, unsigned *drawn, unsigned target) {
    unsigned count = screen_build_remix_count();
    if (target > count) {
        target = count;
    }
    while (*drawn < target) {
        unsigned i = (*drawn)++, r = i / SCREEN_COLS, c = i % SCREEN_COLS;
        g->ch[r][c] = source->ch[r][c];
        g->attr[r][c] = source->attr[r][c];
    }
}
