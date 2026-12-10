/* Copyright 2020 Josef Adamcik
 * Modification for VIA support and RGB underglow by Jens Bonk-Wiltfang
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdint.h>
#include QMK_KEYBOARD_H

enum custom_layers {
    _QWERTY,
    _COLEMAK,
    _COLEMAK_PLAIN,
    _LOWER,
    _RAISE,
    _ADJUST,
    _OPT,
    _SELECT,
};

enum rgb_control_setting {
    RGB_SETTING_HUE,
    RGB_SETTING_SAT,
    RGB_SETTING_VAL,
    RGB_SETTING_SPEED,
    RGB_SETTING_COUNT
};

static uint8_t rgb_control_setting = RGB_SETTING_HUE;

enum custom_keycodes {
    PLACEHOLDER = SAFE_RANGE,
    CYCLE,
    RGB_H,
    RGB_S,
    RGB_V,
    RGB_SP,
    RGB_CYC,
    RGB_VU,
    RGB_VD,
    OLED_CYC,
    LYR_LW,
    LYR_UP,
    LYR_LL,
    SEL_WPRV,
    SEL_WNXT,
    SEL_LPRV,
    SEL_LNXT,
    SEL_MWPRV,
    SEL_MWNXT,
    SEL_MLPRV,
    SEL_MLNXT,
    SEL_OSCYC,
    NAV_PPRV,
    NAV_PNXT,
    NAV_DOCS,
    NAV_DOCE,
    DEL_WPRV,
    DEL_LPRV,
    SEL_ENLFTU,
    SEL_ENLFTD,
    SEL_ENRGTU,
    SEL_ENRGTD,
    SEL_SLCYC,
    SEL_MDCYC,
    SEL_COPY,
    SEL_CUT,
    SEL_PASTE,
    SEL_UNDO,
    SEL_REDO
};

enum tap_dance_ids {
    TD_LCBR_LABK,
    TD_RCBR_RABK
};

// Single tap: { / }; double tap: < / >.
tap_dance_action_t tap_dance_actions[] = {
    [TD_LCBR_LABK] = ACTION_TAP_DANCE_DOUBLE(KC_LCBR, KC_LABK),
    [TD_RCBR_RABK] = ACTION_TAP_DANCE_DOUBLE(KC_RCBR, KC_RABK)
};

enum selection_os {
    SEL_OS_MAC,
    SEL_OS_PC
};

static uint8_t selection_os = SEL_OS_MAC;

enum selection_motion_mode {
    SEL_MODE_NAV,
    SEL_MODE_SELECT
};

enum selection_granularity {
    SEL_GRANULARITY_CHAR,
    SEL_GRANULARITY_WORD,
    SEL_GRANULARITY_LINE,
    SEL_GRANULARITY_COUNT
};

static uint8_t selection_motion_mode = SEL_MODE_NAV;
static uint8_t selection_granularity = SEL_GRANULARITY_CHAR;

// Base layer is the number of layers CYCLE selects from.
#define BASE_LAYERS 3

static void selection_process_encoder_keycode(uint16_t keycode);

#ifdef OLED_ENABLE
#    include "oled.c"
#endif
#include "encoder.c"

#ifdef OLED_ENABLE
#    include "transactions.h"

static bool             oled_sync_pending     = false;
static bool             oled_sync_initialized = false;
static oled_sync_data_t oled_last_sent_data;
static uint8_t luna_jump_id = 0;

// Track held physical matrix positions so overlapping presses on one half
// keep that paw down until the final key on that half is released.
static uint16_t bongocat_pressed_rows[MATRIX_ROWS];

static bool oled_sync_data_equal(const oled_sync_data_t *a, const oled_sync_data_t *b) {
    return a->lyric_index == b->lyric_index && a->hue == b->hue && a->sat == b->sat && a->val == b->val && a->speed == b->speed && a->setting == b->setting && a->graphic_index == b->graphic_index && a->bongo_left_down == b->bongo_left_down && a->bongo_right_down == b->bongo_right_down && a->selection_mode == b->selection_mode && a->selection_granularity == b->selection_granularity && a->wpm == b->wpm && a->shift_held == b->shift_held && a->ctrl_held == b->ctrl_held && a->jump_id == b->jump_id;
}

void keyboard_post_init_user(void) {
    transaction_register_rpc(USER_SYNC_LYRIC_INDEX, oled_sync_slave_handler);
    oled_sync_pending = true;
}

static bool bongocat_half_pressed(uint8_t first_row, uint8_t end_row) {
    for (uint8_t row = first_row; row < end_row; row++) {
        if (bongocat_pressed_rows[row] != 0) {
            return true;
        }
    }
    return false;
}

#    define BONGOCAT_IGNORE_LEFT_ROW 4
#    define BONGOCAT_IGNORE_LEFT_COL 3
#    define BONGOCAT_IGNORE_RIGHT_ROW 9
#    define BONGOCAT_IGNORE_RIGHT_COL 3

static bool bongocat_key_ignored(uint8_t row, uint8_t col) {
    return (row == BONGOCAT_IGNORE_LEFT_ROW && col == BONGOCAT_IGNORE_LEFT_COL) || (row == BONGOCAT_IGNORE_RIGHT_ROW && col == BONGOCAT_IGNORE_RIGHT_COL);
}

void housekeeping_task_user(void) {
    if (!is_keyboard_master()) {
        return;
    }

    oled_sync_data_t data = {
        .lyric_index   = lyric_get_index(),
        .hue           = 0,
        .sat           = 255,
        .val           = 255,
        .speed         = 128,
        .setting       = rgb_control_setting,
        .graphic_index = oled_graphic_get_index(),
        // Mirror physical halves to the cat's opposite-side paws.
        // Left keyboard (QWERT side) drives the cat's right paw.
        .bongo_left_down  = bongocat_half_pressed(MATRIX_ROWS_PER_HAND, MATRIX_ROWS),
        .bongo_right_down = bongocat_half_pressed(0, MATRIX_ROWS_PER_HAND),
        .selection_mode = selection_motion_mode,
        .selection_granularity = selection_granularity,
        .wpm = get_current_wpm(),
        .shift_held = (get_mods() & MOD_MASK_SHIFT) != 0,
        .ctrl_held = (get_mods() & MOD_MASK_CTRL) != 0,
        .jump_id = luna_jump_id,
    };

#    ifdef RGB_MATRIX_ENABLE
    data.hue   = rgb_matrix_get_hue();
    data.sat   = rgb_matrix_get_sat();
    data.val   = rgb_matrix_get_val();
    data.speed = rgb_matrix_get_speed();
#    endif

    if (!oled_sync_pending && oled_sync_initialized && oled_sync_data_equal(&data, &oled_last_sent_data)) {
        return;
    }

    if (transaction_rpc_send(USER_SYNC_LYRIC_INDEX, sizeof(data), &data)) {
        oled_last_sent_data   = data;
        oled_sync_initialized = true;
        oled_sync_pending     = false;
    }
}
#endif

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    // Turn off the first LED on the left half (Index 0)
    if (led_min <= 0 && led_max >= 0) {
        rgb_matrix_set_color(0, 0, 0, 0);
    }

    // Turn off the first LED on the right half (Replace 36 with your right-half starting index)
    if (led_min <= 36 && led_max >= 36) {
        rgb_matrix_set_color(36, 0, 0, 0);
    }

    return true;
}

// Left Hand Mod-Taps (GACS)
#define HM_A LSFT_T(KC_A)
#define HM_S LCTL_T(KC_S)
#define HM_D LALT_T(KC_D)
#define HM_F LGUI_T(KC_F)

// Right Hand Mod-Taps (GACS)
#define HM_J RGUI_T(KC_J)
#define HM_K RALT_T(KC_K)
#define HM_L RCTL_T(KC_L)
#define HM_SCLN RSFT_T(KC_SCLN)

// Raise Layer Mod-Taps (GACS)
#define HM_DEL LSFT_T(KC_DEL)
#define HM_END LCTL_T(KC_END)
#define HM_PGDN LALT_T(KC_PGDN)
#define HM_BTN1 LGUI_T(MS_BTN1)

// Colemak-DH Home Row Mods (GACS)
#define CM_A LSFT_T(KC_A)
#define CM_R LCTL_T(KC_R)
#define CM_S LALT_T(KC_S)
#define CM_T LGUI_T(KC_T)

#define CM_N RGUI_T(KC_N)
#define CM_E RALT_T(KC_E)
#define CM_I RCTL_T(KC_I)
#define CM_O RSFT_T(KC_O)

/* ==========================================================================
 * COMBOS
 * ========================================================================== */

enum combos {
    KL_BSPC,
    JK_ESC,

    DH_WORD_LEFT,
    DJ_WORD_DOWN,
    DK_WORD_UP,
    DL_WORD_RIGHT,

    FH_LINE_START,
    FJ_DOC_END,
    FK_DOC_START,
    FL_LINE_END,

    IO_ALT_BSPC,
    COMMA_DOT_GUI_BSPC,
    WE_TAB,
    AS_CTL_A,

    UI_SELECT_WORD_LEFT,
    M_COMMA_SELECT_WORD_RIGHT,
    // YU_SELECT_LINE_LEFT,
    // NM_SELECT_LINE_RIGHT,
};

// Combo names are retained from the original QWERTY layout.
// Their keycodes now follow the same physical positions on Colemak-DH.
const uint16_t PROGMEM kl_combo[] = {CM_E, CM_I, COMBO_END};
const uint16_t PROGMEM jk_combo[] = {CM_N, CM_E, COMBO_END};

const uint16_t PROGMEM dh_combo[] = {CM_S, KC_M, COMBO_END};
const uint16_t PROGMEM dj_combo[] = {CM_S, CM_N, COMBO_END};
const uint16_t PROGMEM dk_combo[] = {CM_S, CM_E, COMBO_END};
const uint16_t PROGMEM dl_combo[] = {CM_S, CM_I, COMBO_END};

const uint16_t PROGMEM fh_combo[] = {CM_T, KC_M, COMBO_END};
const uint16_t PROGMEM fj_combo[] = {CM_T, CM_N, COMBO_END};
const uint16_t PROGMEM fk_combo[] = {CM_T, CM_E, COMBO_END};
const uint16_t PROGMEM fl_combo[] = {CM_T, CM_I, COMBO_END};

const uint16_t PROGMEM io_combo[]        = {KC_U, KC_Y, COMBO_END};
const uint16_t PROGMEM comma_dot_combo[] = {KC_COMM, KC_DOT, COMBO_END};
const uint16_t PROGMEM we_combo[]        = {KC_W, KC_F, COMBO_END};
const uint16_t PROGMEM as_combo[]        = {CM_A, CM_R, COMBO_END};

const uint16_t PROGMEM ui_combo[]      = {KC_L, KC_U, COMBO_END};
const uint16_t PROGMEM m_comma_combo[] = {KC_H, KC_COMM, COMBO_END};
// const uint16_t PROGMEM yu_combo[]      = {KC_J, KC_L, COMBO_END};
// const uint16_t PROGMEM nm_combo[]      = {KC_K, KC_H, COMBO_END};

combo_t key_combos[] = {
    [KL_BSPC] = COMBO(kl_combo, KC_BSPC),
    [JK_ESC]  = COMBO(jk_combo, KC_ESC),

    [DH_WORD_LEFT]  = COMBO(dh_combo, SEL_MWPRV),
    [DJ_WORD_DOWN]  = COMBO(dj_combo, NAV_PNXT),
    [DK_WORD_UP]    = COMBO(dk_combo, NAV_PPRV),
    [DL_WORD_RIGHT] = COMBO(dl_combo, SEL_MWNXT),

    [FH_LINE_START] = COMBO(fh_combo, SEL_MLPRV),
    [FJ_DOC_END]    = COMBO(fj_combo, NAV_DOCE),
    [FK_DOC_START]  = COMBO(fk_combo, NAV_DOCS),
    [FL_LINE_END]   = COMBO(fl_combo, SEL_MLNXT),

    [IO_ALT_BSPC]        = COMBO(io_combo, DEL_WPRV),
    [COMMA_DOT_GUI_BSPC] = COMBO(comma_dot_combo, DEL_LPRV),
    [WE_TAB]             = COMBO(we_combo, KC_TAB),
    [AS_CTL_A]           = COMBO(as_combo, LCTL(KC_A)),

    [UI_SELECT_WORD_LEFT]       = COMBO(ui_combo, SEL_WPRV),
    [M_COMMA_SELECT_WORD_RIGHT] = COMBO(m_comma_combo, SEL_WNXT),
    // [YU_SELECT_LINE_LEFT]       = COMBO(yu_combo, SEL_LPRV),
    // [NM_SELECT_LINE_RIGHT]      = COMBO(nm_combo, SEL_LNXT),
};

// Ignore custom keycodes for the repeat key feature
bool remember_last_key_user(uint16_t keycode, keyrecord_t *record, uint8_t *remembered_mods) {
    switch (keycode) {
        case LYR_LW:
        case LYR_UP:
        case LYR_LL:
            return false;
    }

    return true; // Other keys can be repeated.
}

// Define alternate keycodes for QMK's Alternate Repeat Key.
uint16_t get_alt_repeat_key_keycode_user(uint16_t keycode, uint8_t mods) {
    switch (keycode) {
        case SEL_WPRV:  return SEL_WNXT;
        case SEL_WNXT:  return SEL_WPRV;

        case SEL_LPRV:  return SEL_LNXT;
        case SEL_LNXT:  return SEL_LPRV;

        case SEL_MWPRV: return SEL_MWNXT;
        case SEL_MWNXT: return SEL_MWPRV;

        case SEL_MLPRV: return SEL_MLNXT;
        case SEL_MLNXT: return SEL_MLPRV;

        case NAV_PPRV:  return NAV_PNXT;
        case NAV_PNXT:  return NAV_PPRV;

        case NAV_DOCS:  return NAV_DOCE;
        case NAV_DOCE:  return NAV_DOCS;

        case DEL_WPRV:  return DEL_LPRV;
        case DEL_LPRV:  return DEL_WPRV;
    }

    return KC_TRNS;
}

// Extra keys are added for rotary encoder support in VIA
#define LAYOUT_via( \
    LA1, LA2, LA3, LA4, LA5, LA6,           RA6, RA5, RA4, RA3, RA2, RA1, \
    LB1, LB2, LB3, LB4, LB5, LB6, LB7, RB7, RB6, RB5, RB4, RB3, RB2, RB1, \
    LC1, LC2, LC3, LC4, LC5, LC6, LE1, RE6, RC6, RC5, RC4, RC3, RC2, RC1, \
    LD1, LD2, LD3, LD4, LD5, LD6, LD7, RD7, RD6, RD5, RD4, RD3, RD2, RD1, \
              LE2, LE3, LE4, LE5, LE6, RE5, RE4, RE3, RE2, RE1 \
    ) \
    { \
        { LA1, LA2, LA3, LA4, LA5, LA6, KC_NO }, \
        { LB1, LB2, LB3, LB4, LB5, LB6, LB7   }, \
        { LC1, LC2, LC3, LC4, LC5, LC6, KC_NO }, \
        { LD1, LD2, LD3, LD4, LD5, LD6, LD7   }, \
        { LE2, LE3, LE4, LE5, LE6, LE1, KC_NO }, \
        { RA1, RA2, RA3, RA4, RA5, RA6, KC_NO }, \
        { RB1, RB2, RB3, RB4, RB5, RB6, RB7   }, \
        { RC1, RC2, RC3, RC4, RC5, RC6, KC_NO }, \
        { RD1, RD2, RD3, RD4, RD5, RD6, RD7   }, \
        { RE1, RE2, RE3, RE4, RE5, RE6, KC_NO }  \
    }

// Default keymap. This can be changed in Via. Use oled.c to change beavior that Via cannot change.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    /*
     * QWERTY
     * ,-----------------------------------------.                    ,-----------------------------------------.
     * | ESC  |   1  |   2  |   3  |   4  |   5  |-------.  E  ,-------|   6  |   7  |   8  |   9  |   0  | Bspc |
     * |------+------+------+------+------+------| Next  |< N >| MsWUp |------+------+------+------+------+------|
     * | Tab  |   Q  |   W  |   E  |   R  |   T  |-------.  C  ,-------|   Y  |   U  |   I  |   O  |   P  |  \   |
     * |------+------+------+------+------+------| Pause |< O >| Mute  |------+------+------+------+------+------|
     * | CAPS |   A  |   S  |   D  |   F  |   G  |-------.  D  ,-------|   H  |   J  |   K  |   L  |   ;  |  '   |
     * |------+------+------+------+------+------| Prev  |< E >| MsWDn |------+------+------+------+------+------|
     * |LShft |   Z  |   X  |   C  |   V  |   B  |-------|  R  |-------|   N  |   M  |   ,  |   .  |   /  |RShft |
     * `-----------------------------------------/       /      \      \-----------------------------------------'
     *            | LCtl | LAlt |LGui  |LOWER | /Space  /        \Enter \  |RAISE |RGui  | RAlt | RCtl |
     *            |      |      |      |      |/       /          \      \ |      |      |      |      |
     *            `-----------------------------------'            '------''---------------------------'
     */

    [_QWERTY] = LAYOUT_via(
        KC_ESC  , KC_1  , KC_2  , KC_3  , KC_4  , KC_5  ,                       KC_6  , KC_7   , KC_8   , KC_9   , KC_0, KC_BSPC,
        KC_TAB  , KC_Q  , KC_W  , KC_E  , KC_R  , KC_T  , KC_MNXT,     MS_WHLU, KC_Y  , KC_U   , KC_I   , KC_O   , KC_P, KC_BSLS,
        KC_CAPS , HM_A  , HM_S  , HM_D  , HM_F  , KC_G  , KC_MPLY,     KC_MUTE, KC_H  , HM_J   , HM_K   , HM_L   , HM_SCLN, KC_QUOT,
        KC_LGUI , KC_Z  , KC_X  , KC_C  , KC_V  , KC_B  , KC_MPRV,     MS_WHLD, KC_N  , KC_M   , KC_COMM, KC_DOT , KC_SLSH, KC_RGUI,
                       KC_LCTL, KC_LALT, OS_LSFT, LYR_LW, KC_SPC ,     KC_ENT , LYR_UP, OS_RSFT, KC_RALT, KC_RCTL
    ),

    /* LOWER
     * ,-----------------------------------------.                    ,-----------------------------------------.
     * |  F1  |  F2  |  F3  |  F4  |  F5  |  F6  |-------.  E  ,-------|  F7  |  F8  |  F9  | F10  | F11  | F12  |
     * |------+------+------+------+------+------|       |< N >| MsWRg |------+------+------+------+------+------|
     * | Tab  |   !  |   @  |   #  |   $  |   (  |-------.  C  ,-------|   )  |   7  |   8  |   9  |   0  |   _  |
     * |------+------+------+------+------+------|       |< O >|       |------+------+------+------+------+------|
     * | CAPS |   %  |   ^  |   &  |   *  |   {  |-------.  D  ,-------|   }  |   4  |   5  |   6  |   :  |   "  |
     * |------+------+------+------+------+------|       |< E >| MsWLe |------+------+------+------+------+------|
     * | LCtrl|   =  |   -  |   +  |   ~  |   [  |-------|  R  |-------|   ]  |   1  |   2  |   3  |   `  | RCtrl|
     * `-----------------------------------------/       /      \      \-----------------------------------------'
     *            |      |      |      |      | /       /        \      \  |      |      |      |      |
     *            |      |      |      |      |/       /          \      \ |      |      |      |      |
     *            `-----------------------------------'            '------''---------------------------'
     */
    [_LOWER] = LAYOUT_via(
        KC_F1   , KC_F2  , KC_F3  , KC_F4  , KC_F5  , KC_F6  ,                     KC_F7  , KC_F8  , KC_F9  , KC_F10 , KC_F11 , KC_F12,
        KC_ESC  , KC_EXLM, KC_AT  , KC_HASH, KC_DLR , KC_PERC,          KC_VOLU,   MS_WHLL, KC_CIRC, KC_AMPR, KC_ASTR, KC_MINS, KC_PLUS, KC_UNDS,
        KC_BSPC , KC_1   , KC_2   , KC_3   , KC_4   , KC_5   ,          KC_MUTE,   MS_BTN3, KC_6   , KC_7   , KC_8   , KC_9   , KC_0   , KC_DQT,
        C(KC_A) , KC_TILD, KC_EQL , KC_LPRN, KC_LBRC, TD(TD_LCBR_LABK), KC_VOLD,   MS_WHLR, TD(TD_RCBR_RABK), KC_RBRC, KC_RPRN, KC_DOT , KC_GRV , KC_COLON,
                            LYR_LL, _______, KC_LABK, _______, _______,   _______, _______, KC_RABK, _______, _______
    ),

    /* RAISE
     * ,-----------------------------------------.                    ,-----------------------------------------.
     * |      |      |      |      |      |      |-------.  E  ,-------|      |      |      |      |      |
     * |------+------+------+------+------+------|       |< N >|       |------+------+------+------+------+------|
     * |      | Ins  | Home | PgUp |      |      |-------.  C  ,-------|      |      |      |      |      |      |
     * |------+------+------+------+------+------|       |< O >|       |------+------+------+------+------+------|
     * |      | Del  | End  | PgDn |LClick|RClick |-------.  D  ,-------|  H   |  J   |  K   |  L   | Bspc |      |
     * |------+------+------+------+------+------|       |< E >|       |------+------+------+------+------+------|
     * |      | Undo |  Cut | Copy | Paste|      |-------|  R  |-------| M←   | M↓   | M↑   | M→   | Del  |      |
     * `-----------------------------------------/       /      \      \-----------------------------------------'
     *            |      |      |      |      | /       /        \      \  |      |      |      |      |
     *            |      |      |      |      |/       /          \      \ |      |      |      |      |
     *            `-----------------------------------'            '------''---------------------------'
     */
    [_RAISE] = LAYOUT_via(
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX  , XXXXXXX,                      XXXXXXX, MS_BTN1, MS_BTN2, MS_BTN4, MS_BTN5  , XXXXXXX,
        SEL_LPRV, KC_INS , KC_HOME, KC_PGUP, LSG(KC_Z), XXXXXXX, QK_REP ,    _______, MS_LEFT, MS_DOWN, MS_UP  , MS_RGHT, KC_DEL   , KC_TAB,
        SEL_LNXT, HM_DEL , HM_END , HM_PGDN, HM_BTN1  , MS_BTN2, CM_TOGG,    _______, KC_LEFT, KC_DOWN, KC_UP  , KC_RGHT, KC_BSPC  , KC_ESC,
        _______, SEL_UNDO, SEL_CUT, SEL_COPY, SEL_PASTE, SEL_REDO, QK_AREP,    _______, MS_WHLR, MS_WHLU, MS_WHLD, MS_WHLL, A(KC_BSPC), G(KC_BSPC),
                            _______, _______, _______, _______, _______,    _______, _______, _______, _______, LYR_LL
    ),

    /* ADJUST
     * ,----------------------------------------.                      ,-----------------------------------------.
     * |Cycle |      |      |      |      |      |-------.  E  ,-------|       |      |      |      |      |CG_TOGG
     * |------+------+------+------+------+------|       |< N >|       |------+------+------+------+------+------|
     * |      |      |      |      |      |      |-------.  C  ,-------|      |      |      |      |      |      |
     * |------+------+------+------+------+------|       |< O >|       |------+------+------+------+------+------|
     * |      |      |      |      |      |      |-------.  D  ,-------|      | VOLDO| MUTE | VOLUP|      |      |
     * |------+------+------+------+------+------|       |< E >|       |------+------+------+------+------+------|
     * |      |      |      |      |      |      |-------|  R  |-------|      | PREV | PLAY | NEXT |      |      |
     * `-----------------------------------------/      /       \      \-----------------------------------------'
     *            |      |      |      |      | /       /        \      \  |      |      |      |      |
     *            |      |      |      |      |/       /          \      \ |      |      |      |      |
     *            `-----------------------------------'            '------''---------------------------'
     */
    [_ADJUST] = LAYOUT_via(
        CYCLE    , DM_REC1, DM_REC2, DM_PLY1, DM_PLY2, DM_RSTP,                      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, TO(_OPT),
        OLED_CYC , XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, TO(_SELECT),
        SEL_OSCYC, XXXXXXX, XXXXXXX, XXXXXXX, MS_BTN1, MS_BTN2, XXXXXXX,    XXXXXXX, MS_LEFT, MS_DOWN, MS_UP  , MS_RGHT, KC_DEL , TG(_COLEMAK_PLAIN),
        XXXXXXX  , XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,    XXXXXXX, XXXXXXX, QK_AREP, QK_REP , XXXXXXX, XXXXXXX, XXXXXXX,
                             LYR_LL, _______, _______, _______, _______,    _______, _______, _______, _______, _______
    ),

    /* OPT: RGB Matrix controls
     * RGB_H / RGB_S / RGB_V / RGB_SP select the parameter.
     * RGB_VU / RGB_VD adjust the selected parameter.
     * RGB_CYC cycles Hue -> Saturation -> Value -> Speed.
     */
    [_OPT] = LAYOUT_via(
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                    RGB_H, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, RM_NEXT,  RGB_VU , RGB_S, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, RM_TOGG,  RGB_CYC, RGB_V, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, RM_PREV,  RGB_VD , RGB_SP, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                          XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,  TO(_QWERTY), XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX
    ),

    [_COLEMAK] = LAYOUT_via(
        KC_ESC , KC_1  , KC_2  , KC_3  , KC_4  , KC_5,                     KC_6  , KC_7  , KC_8   , KC_9  , KC_0   , KC_BSPC,
        KC_TAB , KC_Q  , KC_W  , KC_F  , KC_P  , KC_B, KC_MNXT,   MS_WHLU, KC_J  , KC_L  , KC_U   , KC_Y  , KC_SCLN, KC_BSLS,
        KC_CAPS, CM_A  , CM_R  , CM_S  , CM_T  , KC_G, KC_MPLY,   KC_MUTE, KC_M  , CM_N  , CM_E   , CM_I  , CM_O   , KC_QUOT,
        KC_LGUI, KC_Z  , KC_X  , KC_C  , KC_D  , KC_V, KC_MPRV,   MS_WHLD, KC_K  , KC_H  , KC_COMM, KC_DOT, KC_SLSH, KC_RGUI,
                    KC_LCTL, KC_LALT, OS_LSFT, _______, KC_SPC,   KC_ENT, _______, OS_RSFT, KC_RALT, KC_RCTL
    ),

    /* SELECT: encoder-driven navigation and selection */
    [_SELECT] = LAYOUT_via(
        XXXXXXX  , XXXXXXX, XXXXXXX, XXXXXXX , XXXXXXX, XXXXXXX,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        XXXXXXX  , XXXXXXX, XXXXXXX, XXXXXXX , XXXXXXX, XXXXXXX, XXXXXXX,   XXXXXXX  , XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        SEL_OSCYC, XXXXXXX, XXXXXXX, XXXXXXX , MS_BTN1, MS_BTN2, SEL_SLCYC, SEL_MDCYC, MS_LEFT, MS_DOWN, MS_UP  , MS_RGHT, XXXXXXX, XXXXXXX,
        XXXXXXX  , XXXXXXX, SEL_CUT, SEL_COPY, XXXXXXX, XXXXXXX, XXXXXXX,   XXXXXXX  , XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                          XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,   TO(_QWERTY), XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX
    ),

    /* Plain Colemak-DH: identical to _COLEMAK, with ordinary keycodes. */
    [_COLEMAK_PLAIN] = LAYOUT_via(
        KC_ESC , KC_1  , KC_2  , KC_3  , KC_4  , KC_5,                     KC_6  , KC_7  , KC_8   , KC_9  , KC_0   , KC_BSPC,
        KC_TAB , KC_Q  , KC_W  , KC_F  , KC_P  , KC_B, KC_MNXT,   MS_WHLU, KC_J  , KC_L  , KC_U   , KC_Y  , KC_SCLN, KC_BSLS,
        KC_CAPS, KC_A  , KC_R  , KC_S  , KC_T  , KC_G, KC_MPLY,   KC_MUTE, KC_M  , KC_N  , KC_E   , KC_I  , KC_O   , KC_QUOT,
        KC_LGUI, KC_Z  , KC_X  , KC_C  , KC_D  , KC_V, KC_MPRV,   MS_WHLD, KC_K  , KC_H  , KC_COMM, KC_DOT, KC_SLSH, KC_RGUI,
                    KC_LCTL, KC_LALT, OS_LSFT, _______, KC_SPC,   KC_ENT, _______, OS_RSFT, KC_RALT, KC_RCTL
    ),
};

// Initialize Colemak-DH as the default when EEPROM is initialized/reset.
// Existing EEPROM settings are preserved until the EEPROM is cleared.
void eeconfig_init_user(void) {
    set_single_persistent_default_layer(_COLEMAK);
}

// Handler for layer locking using QMK's tri-mode enable
static void update_adjust_layer(void) {
    if (layer_state_is(_LOWER) && layer_state_is(_RAISE)) {
        layer_on(_ADJUST);
    } else if (!is_layer_locked(_ADJUST)) {
        layer_off(_ADJUST);
    }
}

// Custom keycode handling.
// Observe the physical key event before QMK resolves mod-tap tap/hold behavior.
bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef OLED_ENABLE
    if (is_keyboard_master()) {
        const uint8_t row = record->event.key.row;
        const uint8_t col = record->event.key.col;

        if (row < MATRIX_ROWS && col < MATRIX_COLS && !bongocat_key_ignored(row, col)) {
            const uint16_t mask = (uint16_t)1U << col;

            if (record->event.pressed) {
                bongocat_pressed_rows[row] |= mask;
            } else {
                bongocat_pressed_rows[row] &= (uint16_t)~mask;
            }

            oled_sync_pending = true;
        }
    }
#endif
    return true;
}


// Translate encoder movement into an OS-aware navigation or selection shortcut.
static void selection_send_arrow(uint16_t direction, bool selecting) {
    const bool vertical = (direction == KC_UP || direction == KC_DOWN);
    uint16_t keycode = direction;

    if (selection_granularity == SEL_GRANULARITY_WORD && !vertical) {
        if (selection_os == SEL_OS_MAC) {
            keycode = selecting ? LALT(LSFT(direction)) : LALT(direction);
        } else {
            keycode = selecting ? LCTL(LSFT(direction)) : LCTL(direction);
        }
    } else if (selection_granularity == SEL_GRANULARITY_LINE) {
        if (!vertical) {
            if (selection_os == SEL_OS_MAC) {
                keycode = selecting ? LGUI(LSFT(direction)) : LGUI(direction);
            } else {
                uint16_t boundary = (direction == KC_LEFT) ? KC_HOME : KC_END;
                keycode = selecting ? LSFT(boundary) : boundary;
            }
        } else if (selection_os == SEL_OS_MAC) {
            keycode = selecting ? LGUI(LSFT(direction)) : LGUI(direction);
        } else {
            uint16_t boundary = (direction == KC_UP) ? KC_HOME : KC_END;
            keycode = selecting ? LCTL(LSFT(boundary)) : LCTL(boundary);
        }
    } else if (selecting) {
        keycode = LSFT(direction);
    }

    tap_code16(keycode);
}

static void selection_encoder_action(uint8_t index, bool clockwise) {
    // Left encoder: clockwise = down, counterclockwise = up.
    // Right encoder: clockwise = right, counterclockwise = left.
    const uint16_t direction = (index == 0)
        ? (clockwise ? KC_DOWN : KC_UP)
        : (clockwise ? KC_RGHT : KC_LEFT);

    selection_send_arrow(direction, selection_motion_mode == SEL_MODE_SELECT);
}

static void selection_process_encoder_keycode(uint16_t keycode) {
    const uint8_t index = (keycode == SEL_ENLFTU || keycode == SEL_ENLFTD) ? 0 : 1;
    const bool clockwise = (keycode == SEL_ENLFTU || keycode == SEL_ENRGTU);
    selection_encoder_action(index, clockwise);
}

// Custom keycode handling.
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef OLED_ENABLE
    if (is_keyboard_master()) {
        // Space triggers one complete jump only while Luna is walking/running.
        // Sitting (low WPM), barking (Shift), and sneaking (Ctrl) disable jumps.
        if (keycode == KC_SPC && record->event.pressed) {
            const bool barking = (get_mods() & MOD_MASK_SHIFT) != 0;
            const bool sneaking = (get_mods() & MOD_MASK_CTRL) != 0;
            const bool sitting = get_current_wpm() <= 10;

            if (!barking && !sneaking && !sitting) {
                luna_jump_id++;
                oled_sync_pending = true;
            }
        }

        // Advance the right-OLED sentence on key-down while preserving normal key output.
        if (record->event.pressed && (keycode == QK_GESC || keycode == KC_SPC || keycode == KC_ENT)) {
            lyric_advance();
            oled_sync_pending = true;
        }
    }
#endif

    // Ordinary keycodes need no custom dispatch. Keep this path short because
    // it runs for every physical key event.
    if (keycode < SAFE_RANGE) {
        return true;
    }

    switch (keycode) {
        case LYR_LW:
            if (record->event.pressed) {
                layer_on(_LOWER);
            } else if (!is_layer_locked(_LOWER)) {
                layer_off(_LOWER);
            }

            update_adjust_layer();
            return false;

        case LYR_UP:
            if (record->event.pressed) {
                layer_on(_RAISE);
            } else if (!is_layer_locked(_RAISE)) {
                layer_off(_RAISE);
            }

            update_adjust_layer();
            return false;

        case LYR_LL:
            if (record->event.pressed) {
                uint8_t active_layer = get_highest_layer(layer_state);

                if (active_layer == _ADJUST || active_layer == _RAISE || active_layer == _LOWER) {
                    layer_lock_invert(active_layer);
                }
            }
            return false;

        case SEL_WPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(LSFT(KC_LEFT)) : LCTL(LSFT(KC_LEFT)));
            }
            return false;

        case SEL_WNXT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(LSFT(KC_RGHT)) : LCTL(LSFT(KC_RGHT)));
            }
            return false;

        case SEL_LPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(LSFT(KC_LEFT)) : LSFT(KC_HOME));
            }
            return false;

        case SEL_LNXT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(LSFT(KC_RGHT)) : LSFT(KC_END));
            }
            return false;

        case SEL_MWPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(KC_LEFT) : LCTL(KC_LEFT));
            }
            return false;

        case SEL_MWNXT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(KC_RGHT) : LCTL(KC_RGHT));
            }
            return false;

        case SEL_MLPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_LEFT) : KC_HOME);
            }
            return false;

        case SEL_MLNXT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_RGHT) : KC_END);
            }
            return false;

        case SEL_OSCYC:
            if (record->event.pressed) {
                selection_os = (selection_os == SEL_OS_MAC) ? SEL_OS_PC : SEL_OS_MAC;
            }
            return false;

        // Paragraph navigation: Option+Up/Down on macOS, Ctrl+Up/Down on PC.
        case NAV_PPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(KC_UP) : LCTL(KC_UP));
            }
            return false;

        case NAV_PNXT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(KC_DOWN) : LCTL(KC_DOWN));
            }
            return false;

        // Document navigation: Cmd+Up/Down on macOS, Ctrl+Home/End on PC.
        case NAV_DOCS:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_UP) : LCTL(KC_HOME));
            }
            return false;

        case NAV_DOCE:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_DOWN) : LCTL(KC_END));
            }
            return false;

        case SEL_ENLFTU:
        case SEL_ENLFTD:
        case SEL_ENRGTU:
        case SEL_ENRGTD:
            if (record->event.pressed) {
                selection_process_encoder_keycode(keycode);
            }
            return false;

        case SEL_SLCYC:
            if (record->event.pressed) {
                selection_motion_mode = (selection_motion_mode == SEL_MODE_NAV)
                    ? SEL_MODE_SELECT : SEL_MODE_NAV;
#ifdef OLED_ENABLE
                oled_sync_pending = true;
#endif
            }
            return false;

        case SEL_MDCYC:
            if (record->event.pressed) {
                selection_granularity = (selection_granularity + 1) % SEL_GRANULARITY_COUNT;
#ifdef OLED_ENABLE
                oled_sync_pending = true;
#endif
            }
            return false;

        case SEL_COPY:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_C) : LCTL(KC_C));
            }
            return false;

        case SEL_CUT:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_X) : LCTL(KC_X));
            }
            return false;

        case SEL_PASTE:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_V) : LCTL(KC_V));
            }
            return false;

        case SEL_UNDO:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(KC_Z) : LCTL(KC_Z));
            }
            return false;

        case SEL_REDO:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LGUI(LSFT(KC_Z)) : LCTL(KC_Y));
            }
            return false;

        // Delete previous word.
        case DEL_WPRV:
            if (record->event.pressed) {
                tap_code16(selection_os == SEL_OS_MAC ? LALT(KC_BSPC) : LCTL(KC_BSPC));
            }
            return false;

        // Delete from cursor to line start.
        case DEL_LPRV:
            if (record->event.pressed) {
                if (selection_os == SEL_OS_MAC) {
                    tap_code16(LGUI(KC_BSPC));
                } else {
                    tap_code16(LSFT(KC_HOME));
                    tap_code(KC_BSPC);
                }
            }
            return false;

        case RGB_H:
            if (record->event.pressed) rgb_control_setting = RGB_SETTING_HUE;
            return false;

        case RGB_S:
            if (record->event.pressed) rgb_control_setting = RGB_SETTING_SAT;
            return false;

        case RGB_V:
            if (record->event.pressed) rgb_control_setting = RGB_SETTING_VAL;
            return false;

        case RGB_SP:
            if (record->event.pressed) rgb_control_setting = RGB_SETTING_SPEED;
            return false;

        case RGB_CYC:
            if (record->event.pressed) {
                rgb_control_setting = (rgb_control_setting + 1) % RGB_SETTING_COUNT;
            }
            return false;

        case RGB_VU:
            if (record->event.pressed) {
#ifdef RGB_MATRIX_ENABLE
                switch (rgb_control_setting) {
                    case RGB_SETTING_HUE:
                        rgb_matrix_increase_hue();
                        break;
                    case RGB_SETTING_SAT:
                        rgb_matrix_increase_sat();
                        break;
                    case RGB_SETTING_VAL:
                        rgb_matrix_increase_val();
                        break;
                    case RGB_SETTING_SPEED:
                        rgb_matrix_increase_speed();
                        break;
                }
#endif
            }
            return false;

        case RGB_VD:
            if (record->event.pressed) {
#ifdef RGB_MATRIX_ENABLE
                switch (rgb_control_setting) {
                    case RGB_SETTING_HUE:
                        rgb_matrix_decrease_hue();
                        break;
                    case RGB_SETTING_SAT:
                        rgb_matrix_decrease_sat();
                        break;
                    case RGB_SETTING_VAL:
                        rgb_matrix_decrease_val();
                        break;
                    case RGB_SETTING_SPEED:
                        rgb_matrix_decrease_speed();
                        break;
                }
#endif
            }
            return false;

#ifdef OLED_ENABLE
        case OLED_CYC:
            if (record->event.pressed && is_keyboard_master()) {
                oled_graphic_advance();
                oled_sync_pending = true;
            }
            return false;
#endif

        case CYCLE:
            if (record->event.pressed) {
                if (get_highest_layer(default_layer_state) == _QWERTY) {
                    set_single_persistent_default_layer(_COLEMAK);
                } else {
                    set_single_persistent_default_layer(_QWERTY);
                }
            }
            return false;

        default:
            return false;
    }
}
