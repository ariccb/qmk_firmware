#include "adaptive_keys.h"

#include <string.h>

static uint8_t  prior_saved_mods = 0;
static uint16_t prior_keycode    = KC_NO;
static uint16_t prior_prior_keycode = KC_NO;
static uint32_t prior_keydown    = 0;

/* Last four A–Z taps, for the guys + s/t → guess/guest fixup. */
static uint16_t letter_hist[4];
static uint8_t  letter_hist_n;
static uint32_t letter_hist_ts;

#define GUYS_FIXUP_TERM 600

static uint16_t basic_letter(uint16_t keycode) {
    uint16_t kc = keycode & 0xFF;
    if (kc >= KC_A && kc <= KC_Z) {
        return kc;
    }
    return KC_NO;
}

static uint16_t effective_tap(uint16_t keycode) {
    if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
        return keycode & 0xFF;
    }
    return keycode;
}

void adaptive_clear_letter_hist(void) {
    letter_hist_n = 0;
}

static void letter_hist_push(uint16_t keycode) {
    uint16_t kc = basic_letter(effective_tap(keycode));
    if (kc == KC_NO) {
        letter_hist_n = 0;
        return;
    }
    if (letter_hist_n < 4) {
        letter_hist[letter_hist_n++] = kc;
    } else {
        memmove(letter_hist, letter_hist + 1, 3 * sizeof(letter_hist[0]));
        letter_hist[3] = kc;
    }
    letter_hist_ts = timer_read32();
}

static bool guys_hist_ready(void) {
    return letter_hist_n == 4 && letter_hist[0] == KC_G && letter_hist[1] == KC_U &&
           letter_hist[2] == KC_Y && letter_hist[3] == KC_S &&
           timer_elapsed32(letter_hist_ts) < GUYS_FIXUP_TERM;
}

static void tap_fixup(const char *text) {
    for (int i = 0; i < 3; i++) {
        tap_code(KC_BSPC);
    }
    for (const char *p = text; *p; p++) {
        if (is_caps_word_on()) {
            add_weak_mods(MOD_BIT(KC_LSFT));
        }
        tap_code((uint8_t)(*p - 'a' + KC_A));
    }
}

bool process_adaptive_key(uint16_t keycode, const keyrecord_t *record) {
    bool return_state = true;

    /* v26.7: adaptive substitutions are Colemak-DH only. QWERTY and
     * Canary must type their letters plain, including while a
     * momentary layer is held. L_BASE is layer 0. */
    if (get_highest_layer(default_layer_state) != 0 || get_highest_layer(layer_state) != 0) {
        return true;
    }

    if (record->event.pressed) {
        uint8_t saved_mods = get_mods();
        if (saved_mods & MOD_MASK_CAG) {
            // Ctrl, Alt, or GUI suppress a substitution and do not replace the prior key.
            if (basic_letter(effective_tap(keycode)) == KC_NO) {
                adaptive_clear_letter_hist();
            }
            return true;
        }
        uint16_t letter = basic_letter(effective_tap(keycode));
        /* After "guys", an immediate S or T becomes guess / guest. A space,
         * punctuation, or other non-letter (including a still-unresolved
         * Space layer-tap) must already have cleared the history so
         * "guys that" / "guys said" stay unchanged. */
        if (guys_hist_ready() && (letter == KC_S || letter == KC_T)) {
            tap_fixup(letter == KC_S ? "uess" : "uest");
            letter_hist_n = 0;
            prior_prior_keycode = KC_NO;
            prior_keycode = KC_NO;
            prior_keydown = timer_read32();
            return false;
        }
        if ((timer_elapsed32(prior_keydown) < ADAPTIVE_TERM)) {
            return_state   = true;
            keycode        = keycode & 0xFF;
            uint16_t first = KC_NO;
            uint16_t second = KC_NO;
            switch (prior_keycode) {
                case KC_NO:
                    switch (keycode) {
#define AK_BOTH_START(key, def_key)      \
    default:                             \
        return_state = true;            \
        if (is_caps_word_on()) {         \
            add_weak_mods(MOD_BIT(KC_LSFT)); \
            tap_code(first);             \
        } else {                         \
            tap_code(first);             \
        }                                \
        }                                \
        break;                           \
    case key:                            \
        first        = def_key;          \
        return_state = false;            \
        switch (keycode) {
#define AK_SND_ONLY_START(key) AK_BOTH_START(key, KC_NO)

#define R_BTH(second_key, replaced_key_1, replaced_key_2) \
    case second_key:                                      \
        first  = replaced_key_1;                          \
        second = replaced_key_2;                          \
        break;

#define R_FST(second_key, replaced_key) R_BTH(second_key, replaced_key, keycode)

#define R_SND(second_key, replaced_key) \
    case second_key:                    \
        second = replaced_key;          \
        break;

#include "adaptive_keys.def"
                        default:
                            return_state = true;
                            if (is_caps_word_on()) {
                                add_weak_mods(MOD_BIT(KC_LSFT));
                                tap_code(first);
                            } else {
                                tap_code(first);
                            }
                    }
            }
            /* v26.5: U+Y stays Y when the letter before U was B or G. */
            if (!return_state && prior_keycode == KC_U && (keycode & 0xFF) == KC_Y &&
                (prior_prior_keycode == KC_B || prior_prior_keycode == KC_G)) {
                return_state = true;
                second = KC_NO;
            }
            if (return_state) {
                set_mods(saved_mods);
            } else {
                if (is_caps_word_on()) {
                    add_weak_mods(MOD_BIT(KC_LSFT));
                    tap_code(first);
                    add_weak_mods(MOD_BIT(KC_LSFT));
                    tap_code(second);
                } else {
                    set_mods(prior_saved_mods);
                    tap_code(first);
                    clear_mods();
                    tap_code(second);
                }
            }
        }
        switch (keycode) {
#undef AK_BOTH_START
#undef AK_SND_ONLY_START
#undef R_BTH
#undef R_FST
#undef R_SND
#define AK_BOTH_START(key, ...) \
    case key:                   \
        return_state = false;   \
        break;
#define AK_SND_ONLY_START(...)
#define R_BTH(...)
#define R_FST(...)
#define R_SND(...)
#include "adaptive_keys.def"
        }
        prior_saved_mods = saved_mods;
        {
            uint16_t prev_letter = basic_letter(effective_tap(prior_keycode));
            uint16_t this_letter = basic_letter(effective_tap(keycode));
            if (prev_letter == KC_NO) {
                prior_prior_keycode = KC_NO;
            } else {
                prior_prior_keycode = prev_letter;
            }
            if (this_letter == KC_NO && effective_tap(keycode) != KC_NO) {
                /* Space or punctuation: the next letter is not "after B/G". */
                prior_prior_keycode = KC_NO;
            }
        }
        prior_keycode = keycode; // stripped of mods when inside the window; the pressed key, not the replacement
        prior_keydown = timer_read32();
        letter_hist_push(keycode);
    }
    return return_state;
}

void adaptive_matrix_scan(void) {
    if (get_highest_layer(default_layer_state) != 0 || get_highest_layer(layer_state) != 0) {
        return;
    }
    if (timer_elapsed32(prior_keydown) >= ADAPTIVE_TERM) {
        switch (prior_keycode) {
#undef AK_BOTH_START
#define AK_BOTH_START(key, default_key) \
    case key:                           \
        if (is_caps_word_on()) {        \
            add_weak_mods(MOD_BIT(KC_LSFT)); \
            tap_code(default_key);      \
        } else {                        \
            tap_code(default_key);      \
        }                               \
        break;
#include "adaptive_keys.def"
        }
        prior_keydown = timer_read32();
        prior_keycode = KC_NO;
    }
}

#undef AK_BOTH_START
#undef AK_SND_ONLY_START
#undef R_BTH
#undef R_FST
#undef R_SND
