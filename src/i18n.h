#ifndef PACGAL_I18N_H
#define PACGAL_I18N_H

typedef enum {
    I18N_DOTS,
    I18N_VICTORY,
    I18N_REPLAY_PC,
    I18N_REPLAY_VITA,
    I18N_MODE_HEADING,
    I18N_NORMAL,
    I18N_REMIX,
    I18N_NORMAL_DESC,
    I18N_REMIX_DESC,
    I18N_MENU_HELP_PC,
    I18N_MENU_HELP_VITA,
    I18N_PAUSE_PC,
    I18N_PAUSE_VITA,
    I18N_EXIT_PC,
    I18N_EXIT_VITA,
    I18N_WINDOW_TITLE,
    I18N_GOODBYE,
    I18N_SPEED_LABEL,
    I18N_SPEED_START,
    I18N_SPEED_HINT,
    I18N_SPEED_HELP_PC,
    I18N_SPEED_HELP_VITA,
    I18N_SCREEN_HELP_VITA,
    I18N_REMIX_CREDIT,
    I18N_LEVEL_FMT,
    I18N_COUNT
} I18nKey;

void i18n_init(void);
void i18n_set_language(const char *language);
const char *i18n_text(I18nKey key);
char i18n_yes_key(void);

#endif
