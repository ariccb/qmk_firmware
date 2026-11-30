/* Totem layout on the Leeloo, for practice before the Totem arrives.
 *
 * The 38 Totem keys sit on the Lily58 matrix: 3x5 alphas on the inner
 * columns, outer pinkies on the home row's outer column, and the three
 * Totem thumbs on the three innermost thumb keys. Every other key is KC_NO.
 *
 * Combos are positional on Colemak (COMBO_ONLY_FROM_LAYER 0). Letter
 * typography and editing combos fire only on Colemak-DH (L_BASE).
 * Period+Backspace ?, comma+period _, and the outer-pinky Caps Word
 * pairs also work on QWERTY and Canary (same keys). Terminal combos
 * fire only on Lower. L+U+Y latches Nav on Colemak-DH only. The KB2040
 * and Pro Micro images share this layout (TOTEM_LAYOUT_CURRENT, rules.mk).
 */

#include QMK_KEYBOARD_H
#include "send_string.h"
#include "chatter_guard.h"

#include "features/adaptive_keys.h"
#include "features/hold_tap.h"
#include "features/os_mode.h"

#ifdef OLED_NAVI
#    include "navi/oled_navi.h"
#    include "navi/layer_frame.h"
// navi/layer_frame.c labels these COL QWE CAN LOW NAV RSE SYS.
_Static_assert(L_BASE == 0 && L_QWERTY == 1 && L_CANARY == 2 && L_LOWER == 3 && L_NAV == 4 && L_RAISE == 5 && L_SYS == 6, "navi layer map");
#endif

enum combo_events {
    CMB_QUES, // v21.1: first two (? and -), so the 150 ms rule skips them with one test
    CMB_DASH, // v21.2
    CMB_EXLM2, // v21.2: Y+; = !
    CMB_UNDO,
    CMB_GRV,   // v21.4: K+H = ` (base layers; was J+L, which stays Lower next terminal tab)
    CMB_MUTE,  // v21.4: M+N = Teams mic mute
    CMB_DICT,  // v21.4: D+V = dictation
    CMB_REDO,
    CMB_CUT,
    CMB_COPY,
    CMB_PASTE,
    CMB_CLIP,
    CMB_PASTETXT,
    CMB_SELALL,
    CMB_UNDS,
    CMB_BSPC,
    CMB_CAPS_PINKY,
    CMB_CAPS_PINKY2,
    CMB_EQL,
    CMB_AT,
    CMB_QUOTES,
    CMB_CAPS,
    CMB_NUM,
    CMB_ARROW,
    CMB_CONSOLE,
    CMB_TERM_OPEN,
    CMB_TERM_NEXT,
    CMB_TERM_PREV,
    COMBO_LENGTH
};

uint16_t COMBO_LEN = COMBO_LENGTH;

const uint16_t PROGMEM c_undo[]     = {KC_W, KC_F, COMBO_END};
const uint16_t PROGMEM c_redo[]     = {KC_F, KC_P, COMBO_END};
const uint16_t PROGMEM c_cut[]      = {TH_KC_ZHYP, KC_X, COMBO_END};
const uint16_t PROGMEM c_copy[]     = {KC_X, KC_C, COMBO_END};
const uint16_t PROGMEM c_paste[]    = {KC_C, KC_D, COMBO_END};
const uint16_t PROGMEM c_clip[]     = {KC_X, KC_D, COMBO_END};
const uint16_t PROGMEM c_ptxt[]     = {KC_X, KC_V, COMBO_END};
const uint16_t PROGMEM c_selall[]   = {TH_KC_ZHYP, KC_D, COMBO_END};
// v21: ' is back on the outer right pinky keys and Backspace under O. The
// . + ' (?) and U + ' combos name KC_QUOT, so they follow ' to the outer key.
const uint16_t PROGMEM c_ques[]     = {KC_DOT, KC_BSPC, COMBO_END};   // v26.4: . + Backspace (under O). Was the v25 right-inner-thumb hold-tap.
const uint16_t PROGMEM c_unds[]     = {KC_COMM, KC_DOT, COMBO_END};
const uint16_t PROGMEM c_exlm2[]    = {KC_Y, KC_SCLN, COMBO_END};     // v21.2: top-right ring+pinky
const uint16_t PROGMEM c_grv[]      = {KC_K, KC_H, COMBO_END};        // v21.4: K+H, base only (was J+L)
const uint16_t PROGMEM c_mute[]     = {TH_KC_RIN, TH_KC_RIDX, COMBO_END}; // v21.4: M+N
const uint16_t PROGMEM c_dict[]     = {KC_D, KC_V, COMBO_END};        // v21.4: D+V
const uint16_t PROGMEM c_dash[]     = {KC_U, KC_Y, COMBO_END};
const uint16_t PROGMEM c_bspc[]     = {TH_KC_RRING, KC_O, COMBO_END};   // I+O. v26.8: the same keys are Lower 6+- Backspace.
#ifdef TOTEM_LAYOUT_CURRENT
// v21: both right outer keys are plain KC_QUOT again (v17-v20: Backspace),
// so either one pairs with either Esc/Shift key (combos match keycodes on
// layer 0).
const uint16_t PROGMEM c_capsp[]    = {TH_KC_HESC, KC_QUOT, COMBO_END};  // outer pinkies (v21: ' again)
const uint16_t PROGMEM c_capsp2[]   = {TH_KC_HESC2, KC_QUOT, COMBO_END}; // v14 bottom-row copies
#else
const uint16_t PROGMEM c_capsp[]    = {TH_KC_HESC, TH_KC_HBSP, COMBO_END}; // outer pinkies
const uint16_t PROGMEM c_capsp2[]   = {TH_KC_HESC2, TH_KC_HBSP2, COMBO_END}; // v14 bottom-row copies
#endif
const uint16_t PROGMEM c_eql[]      = {TH_KC_RMID, TH_KC_RRING, COMBO_END};
const uint16_t PROGMEM c_at[]       = {TH_KC_LIDX, TH_KC_LIN, COMBO_END};
const uint16_t PROGMEM c_quotes[]   = {KC_H, KC_COMM, COMBO_END};
const uint16_t PROGMEM c_caps[]     = {TH_KC_LIDX, TH_KC_RIDX, COMBO_END};
const uint16_t PROGMEM c_num[]      = {KC_L, KC_U, KC_Y, COMBO_END};
const uint16_t PROGMEM c_arrow[]    = {TH_KC_PINKY, KC_DOT, COMBO_END};
const uint16_t PROGMEM c_console[]  = {KC_H, KC_DOT, COMBO_END};
const uint16_t PROGMEM c_term[]     = {KC_L, KC_U, COMBO_END};
const uint16_t PROGMEM c_termn[]    = {KC_J, KC_L, COMBO_END};
const uint16_t PROGMEM c_termp[]    = {KC_U, KC_QUOT, COMBO_END};

combo_t key_combos[] = {
    [CMB_UNDO]        = COMBO_ACTION(c_undo),
    [CMB_REDO]        = COMBO_ACTION(c_redo),
    [CMB_CUT]         = COMBO_ACTION(c_cut),
    [CMB_COPY]        = COMBO_ACTION(c_copy),
    [CMB_PASTE]       = COMBO_ACTION(c_paste),
    [CMB_CLIP]        = COMBO_ACTION(c_clip),
    [CMB_PASTETXT]    = COMBO_ACTION(c_ptxt),
    [CMB_SELALL]      = COMBO_ACTION(c_selall),
    [CMB_QUES]        = COMBO(c_ques, KC_QUES),
    [CMB_UNDS]        = COMBO(c_unds, KC_UNDS),
    [CMB_DASH]        = COMBO(c_dash, KC_MINS),
    [CMB_EXLM2]       = COMBO(c_exlm2, KC_EXLM),
    [CMB_GRV]         = COMBO(c_grv, KC_GRV),
    [CMB_MUTE]        = COMBO_ACTION(c_mute),
    [CMB_DICT]        = COMBO_ACTION(c_dict),
    [CMB_BSPC]        = COMBO(c_bspc, KC_BSPC),
    [CMB_CAPS_PINKY]  = COMBO(c_capsp, CW_TOGG),
    [CMB_CAPS_PINKY2] = COMBO(c_capsp2, CW_TOGG),
    [CMB_EQL]         = COMBO(c_eql, KC_EQL),
    [CMB_AT]          = COMBO(c_at, KC_AT),
    [CMB_QUOTES]      = COMBO_ACTION(c_quotes),
    [CMB_CAPS]        = COMBO(c_caps, CW_TOGG),
    [CMB_NUM]         = COMBO_ACTION(c_num),
    [CMB_ARROW]       = COMBO_ACTION(c_arrow),
    [CMB_CONSOLE]     = COMBO_ACTION(c_console),
    [CMB_TERM_OPEN]   = COMBO_ACTION(c_term),
    [CMB_TERM_NEXT]   = COMBO_ACTION(c_termn),
    [CMB_TERM_PREV]   = COMBO_ACTION(c_termp),
};

#define XXX KC_NO
#define ___ KC_TRNS

#ifdef TOTEM_LAYOUT_CURRENT
// Momentary thumbs. Release returns to the base layer. Tapping term is 200 ms
// (TAPPING_TERM in config.h; every tap key in this layout is a thumb).
// Space is the right middle thumb. The left inner thumb (v21.2, was middle) taps one-shot Shift.
// KC_F24 is only the layer-tap slot; the tap handler sets the one-shot Shift.
#    define TH_ENT MT(MOD_LGUI, KC_ENT)              // Enter, hold Cmd
// v22: taps swapped, holds kept. Outer: one-shot Shift, hold Alt (KC_F24
// is only the mod-tap slot; the tap handler sets the one-shot Shift).
// Inner: Tab, hold Lower.
// v24: back to the v21 taps. Outer: Tab, hold Alt. Inner: one-shot
// Shift, hold Lower (KC_F24 is only the layer-tap slot; the handler sets
// the one-shot Shift).
#    define TH_TAB MT(MOD_LALT, KC_SLSH)             // v26.8: / tap, Alt hold stays (outer; was Tab)
#    define TH_SENT LT(L_LOWER, KC_F24)              // one-shot Shift, hold Lower (inner)
// v17: / is back on the right inner thumb (hold Cmd+Alt, Shift+tap gives ?),
// and the key under O is plain Backspace again (repeats at once).
#    define TH_BSPR LT(L_RAISE, KC_TAB)              // v26.8: Tab tap, Raise hold stays (right inner; was /)
#    define TH_SPC LT(L_LOWER, KC_SPC)               // Space, hold Lower
#    define TH_DLGA MT(MOD_LGUI | MOD_LALT, KC_DEL)  // v25: Delete, hold Cmd+Alt (right outer)
// Nav home row, as on the ariccb Adjust layer: tap F5-F8, hold Alt, Shift,
// Cmd, Ctrl (v19; same order as the base home-row mods, and swapped the same way
// on Windows). They decide hold as soon as another key goes down
// (get_hold_on_other_key_press), so Shift+Alt+arrow needs no wait.
#    define NV_ALT MT(MOD_LALT, KC_F5)
#    define NV_SFT MT(MOD_LSFT, KC_F6)
#    define NV_CTL MT(MOD_LGUI, KC_F7) // v19: Cmd on the index, as on base
#    define NV_GUI MT(MOD_LCTL, KC_F8) // v19: Ctrl on the inner key
#endif

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
#ifdef TOTEM_LAYOUT_CURRENT
    /* Totem master (Colemak port + Raise: mouse/media). Keys the Totem
     * does not have stay KC_NO: the encoder beside V, the outer right
     * thumb, and the outer columns. The key beside K stays Enter.
     * Thumbs, left to right: Tab/Alt, Enter/Cmd, one-shot Shift/Lower
     * (v21.2 order; v13-v21.1 was Enter, Shift/Lower, Tab), / with hold Cmd+Alt (v17, back from v13-v14), Space/Lower,
     * Delete/Raise. v21: both outer right keys are plain ' again and the
     * key under O is plain Backspace (repeats at once), as before v17. */
    [L_BASE] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, TH_KC_QCMA, KC_W, KC_F, KC_P, KC_B, KC_J, KC_L, KC_U, KC_Y, KC_SCLN, XXX,
        TH_KC_HESC, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_O, KC_QUOT,
        TH_KC_HESC2, TH_KC_ZHYP, KC_X, KC_C, KC_D, KC_V, XXX, KC_ENT, KC_K, KC_H, KC_COMM, KC_DOT, KC_BSPC, KC_QUOT,
        XXX, TH_TAB, TH_ENT, TH_SENT, TH_BSPR, TH_SPC, TH_DLGA, XXX),

    [L_QWERTY] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, TH_KC_QCMA, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, XXX,
        TH_KC_HESC, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_SCLN, KC_QUOT,
        TH_KC_HESC2, TH_KC_ZHYP, KC_X, KC_C, KC_V, KC_B, XXX, KC_ENT, KC_N, KC_M, KC_COMM, KC_DOT, KC_BSPC, KC_QUOT,
        XXX, TH_TAB, TH_ENT, TH_SENT, TH_BSPR, TH_SPC, TH_DLGA, XXX),

    [L_CANARY] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_Q, KC_L, KC_Y, KC_P, KC_B, KC_Z, KC_F, KC_O, KC_U, KC_SCLN, XXX,
        TH_KC_HESC, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_A, KC_QUOT,
        TH_KC_HESC2, KC_W, KC_J, KC_V, KC_D, KC_K, XXX, KC_ENT, KC_X, KC_H, KC_COMM, KC_DOT, KC_BSPC, KC_QUOT,
        XXX, TH_TAB, TH_ENT, TH_SENT, TH_BSPR, TH_SPC, TH_DLGA, XXX),

    /* Left symbols keep Totem's inner-column order. Right hand is
     * *789: / &456+- / 0123/. The far-left key is |. The home row has
     * the base home-row mods (hold_tap.c, same keycodes and timing):
     * [ Alt, ( Shift, ) Cmd, ] Ctrl / & Ctrl, 4 Cmd, 5 Shift, 6 Alt.
     * Thumbs: tilde, backslash (under base Enter), Space (under the
     * left Lower thumb; works when Lower is held on the right Space
     * thumb), grave, 0, period. v21.2: \ and Space swapped places when
     * Lower moved to the inner left thumb. Hold ( and tap the \ thumb for |: on Lower the left
     * thumbs count as the other hand for the home-row mods. Shift-Tab
     * is on Raise. The far-right thumb is period here, so for System
     * hold Raise first, then the left inner thumb (v21.2). */
    [L_LOWER] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_EXLM, KC_LABK, KC_RABK, KC_EQL, KC_CIRC, KC_ASTR, KC_7, KC_8, KC_9, KC_COLN, XXX,
        KC_TILD, KC_HASH, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_MINS, KC_PLUS,
        KC_TILD, KC_AT, KC_DLR, KC_LCBR, KC_RCBR, KC_PERC, XXX, KC_ENT, KC_0, KC_1, KC_2, KC_3, KC_SLSH, KC_PLUS, // v26.8: far-left ~ (both outer keys); under O is /
        XXX, KC_SLSH, KC_PIPE, KC_BSLS, KC_GRV, KC_0, KC_DOT, XXX), // v26.8: left outer / (was ~); right inner ` (was /)

    /* F9-F12 on the inner top columns. Left home row taps F5-F8 and
     * holds Alt, Shift, Cmd, Ctrl (v19), so mods stack with the arrows.
     * F1-F4 sit on X-V, so Z is blank. Prev/next tab are raw Ctrl+Tab
     * on either OS. L+U+Y latches this layer. v15: the outer right key (under
     * ' and its bottom-row copy) is Backspace, and the right thumbs fall
     * through to base (v17: / with hold Cmd+Alt, Space/Lower, Delete/Raise). */
    [L_NAV] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, XXX, KC_F9, KC_F10, KC_F11, KC_F12, OS_BACK, KC_HOME, KC_UP, KC_END, OS_FWD, XXX,
        ___, ___, NV_ALT, NV_SFT, NV_CTL, NV_GUI, OS_TAB_PREV, KC_LEFT, KC_DOWN, KC_RGHT, OS_TAB_NEXT, XXX,
        ___, XXX, KC_F1, KC_F2, KC_F3, KC_F4, XXX, KC_ENT, A(S(KC_DOWN)), KC_PGUP, G(A(KC_DOWN)), KC_PGDN, KC_BSPC, XXX,
        XXX, OS_APPS, ___, OS_SWITCH, ___, ___, ___, XXX), // v22: desktops, Enter (falls through), app switcher

    /* Raise. Left hand is the mouse: pointer as an inverted T on F (up),
     * R S T (left, down, right), wheel up on G and down on V, clicks on
     * W (right), P (left), B (middle). Q, Z, X, C and the outer pinky
     * are unused. Y is transparent. J/L/U are volume. Right home row is
     * mic mute, previous, play, next, then back (O) and forward (the
     * outer key) side by side. v21.2: far-left thumb is Shift-Tab (under
     * Tab), middle is Cmd+Enter / Ctrl+Enter (under Enter), inner is
     * left click on tap and Lower on hold (v26.3), so Raise then Lower
     * still gives System. The right inner thumb falls
     * through to base (/ with hold Cmd+Alt, v17; Backspace in v15-v16). */
    [L_RAISE] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, XXX, KC_BTN2, KC_MS_U, KC_BTN1, KC_BTN3, OS_BACK, KC_VOLD, KC_MUTE, KC_VOLU, OS_FWDBR, XXX,
        XXX, DRAG_LK, KC_MS_L, KC_MS_D, KC_MS_R, KC_WH_U, C(A(G(KC_M))), OS_SELLINE, OS_SELWORD, A(C(S(KC_RGHT))), XXX, RAISE_LK,
        XXX, XXX, XXX, XXX, ___, KC_WH_D, XXX, KC_ENT, XXX, KC_MPRV, KC_MPLY, KC_MNXT, KC_BSPC, RAISE_LK,
        XXX, S(KC_TAB), OS_ENT, LT(L_LOWER, KC_BTN1), ___, KC_SPC, KC_DEL, XXX), // v26.3: inner left thumb taps left click, holds Lower

    /* Mac on Q, Windows on A, Sleep on Z (v15, was on O). v16: bootloader
     * moved down to the outer bottom-row key on the left (the Totem's outer
     * key). The home-row outer key above it is blank here, so Boot has one
     * spot and nothing falls through to Esc/Shift on this layer.
     * Bluetooth, output toggle, and the autocorrect key are absent. */
    [L_SYS] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, CG_NORM, XXX, XXX, XXX, XXX, TO_BASE, TO_QWERTY, TO_CANARY, XXX, XXX, XXX,
        XXX, CG_SWAP, XXX, XXX, XXX, XXX, OS_SAVE, OS_FIND, XXX, XXX, XXX, ___,
        KC_SLEP, XXX, XXX, XXX, XXX, XXX, XXX, KC_ENT, XXX, XXX, XXX, XXX, XXX, ___,
        XXX, QK_BOOT, QK_RBT, ___, ___, XXX, XXX, XXX), // v26.1: Sleep outer, Boot/Reboot on left outer/middle thumbs
#else
    [L_BASE] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, TH_KC_QCMA, KC_W, KC_F, KC_P, KC_B, KC_J, KC_L, KC_U, KC_Y, KC_SCLN, XXX,
        XXX, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_O, XXX,
        TH_KC_HESC, KC_Z, KC_X, KC_C, KC_D, KC_V, TH_KC_TNUM, TH_KC_TSYM, KC_K, KC_H, KC_COMM, KC_DOT, KC_SLSH, TH_KC_HBSP,
        XXX, XXX, OSM(MOD_LSFT), TH_KC_TNAV, TH_KC_TADJ, KC_DEL, XXX, XXX),

    [L_QWERTY] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, TH_KC_QCMA, KC_W, KC_E, KC_R, KC_T, KC_Y, KC_U, KC_I, KC_O, KC_P, XXX,
        XXX, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_SCLN, XXX,
        TH_KC_HESC, KC_Z, KC_X, KC_C, KC_V, KC_B, TH_KC_TNUM, TH_KC_TSYM, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, TH_KC_HBSP,
        XXX, XXX, OSM(MOD_LSFT), TH_KC_TNAV, TH_KC_TADJ, KC_DEL, XXX, XXX),

    [L_CANARY] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_Q, KC_L, KC_Y, KC_P, KC_B, KC_Z, KC_F, KC_O, KC_U, KC_SCLN, XXX,
        XXX, TH_KC_PINKY, TH_KC_LRING, TH_KC_LMID, TH_KC_LIDX, TH_KC_LIN, TH_KC_RIN, TH_KC_RIDX, TH_KC_RMID, TH_KC_RRING, KC_A, XXX,
        TH_KC_HESC, KC_W, KC_J, KC_V, KC_D, KC_K, TH_KC_TNUM, TH_KC_TSYM, KC_X, KC_H, KC_COMM, KC_DOT, KC_SLSH, TH_KC_HBSP,
        XXX, XXX, OSM(MOD_LSFT), TH_KC_TNAV, TH_KC_TADJ, KC_DEL, XXX, XXX),

    [L_NUM] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_WH_U, KC_BTN2, KC_MS_U, KC_BTN1, KC_BTN3, KC_7, KC_8, KC_9, KC_PMNS, KC_PSLS, XXX,
        XXX, ___, ___, ___, ___, ___, KC_4, KC_5, KC_6, KC_ASTR, KC_EQL, XXX,
        KC_WH_D, KC_MS_L, KC_MS_D, KC_MS_R, ___, ___, ___, KC_ENT, KC_1, KC_2, KC_3, KC_DOT, KC_0, KC_PPLS,
        XXX, XXX, ___, ___, KC_BSPC, KC_DEL, XXX, XXX),

    [L_NAV] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_F1, KC_F2, KC_F3, KC_F4, KC_F5, OS_PGUP, KC_HOME, KC_UP, KC_END, TG(L_NAV), XXX,
        XXX, KC_F6, KC_F7, KC_F8, KC_F9, KC_F10, CMD_STAB_K, KC_LEFT, KC_DOWN, KC_RGHT, CMD_TAB_K, XXX,
        ___, KC_F11, KC_F12, OS_ZOUT, OS_ZIN, OS_ZRST, KC_SPC, KC_ENT, CTRL_TAB_K, KC_PGUP, OS_ADDCUR, KC_PGDN, OS_FWD, OSM(MOD_LGUI),
        XXX, XXX, ___, ___, KC_BSPC, KC_DEL, XXX, XXX),

    [L_SYM] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, KC_LCBR, KC_RCBR, KC_LABK, KC_RABK, KC_PIPE, KC_VOLU, KC_MUTE, C(A(G(KC_M))), KC_MPLY, KC_MNXT, XXX,
        XXX, KC_LPRN, KC_RPRN, KC_LBRC, KC_RBRC, KC_BSLS, ___, ___, ___, ___, ___, XXX,
        KC_EQL, KC_PLUS, KC_MINS, KC_UNDS, KC_ASTR, KC_SLSH, ___, ___, KC_VOLD, LALT(LSFT(KC_RGHT)), OS_SELPART, OS_SELLINE, OS_BACK, OS_FWDBR,
        XXX, XXX, ___, ___, KC_BSPC, KC_DEL, XXX, XXX),

    [L_ADJ] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, QK_RBT, XXX, XXX, XXX, XXX, TO_BASE, TO_QWERTY, TO_CANARY, BRACE_K, TG(L_ADJ), XXX,
        XXX, QK_BOOT, XXX, XXX, XXX, XXX, TG(L_NUM), TG(L_NAV), TG(L_SYM), KC_GRV, KC_SLEP, XXX,
        ___, XXX, KC_BRIU, KC_BRID, REPEAT_K, KC_CAPS, KC_SPC, KC_ENT, KC_INS, KC_PSCR, ARROW_K, BRACE2_K, CW_TOGG, ___,
        XXX, XXX, ___, KC_TAB, ___, KC_DEL, XXX, XXX),

    [L_SYS] = LAYOUT(
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, CG_NORM, CG_SWAP, XXX, XXX, XXX, XXX, OS_SAVE, OS_FIND, XXX, XXX, XXX,
        XXX, QK_BOOT, QK_RBT, XXX, XXX, XXX, XXX, XXX, XXX, XXX, KC_SLEP, XXX,
        XXX, XXX, XXX, XXX, XXX, XXX, ___, ___, XXX, XXX, XXX, XXX, XXX, XXX,
        XXX, XXX, XXX, XXX, XXX, XXX, XXX, XXX),
#endif
};

#ifndef TOTEM_LAYOUT_CURRENT
static uint8_t tab_mod;
#endif
static uint8_t switch_mod;
// v22.1: Nav forced on by the held app switcher (A let go first).
static bool switch_nav;

_Static_assert(TO_QWERTY == TO_BASE + 1 && TO_CANARY == TO_BASE + 2 && L_QWERTY == L_BASE + 1 && L_CANARY == L_BASE + 2, "TO_* order");

static void os_tap(uint16_t mac, uint16_t win) {
    tap_code16(is_mac() ? mac : win);
}

static void tap_mod(uint16_t mod, uint16_t key) {
    uint16_t swapped = keycode_config(mod);
    register_code(swapped);
    tap_code(key);
    unregister_code(swapped);
}

static void tap_mod_shift(uint16_t mod, uint16_t key) {
    uint16_t swapped = keycode_config(mod);
    register_code(swapped);
    register_code(KC_LSFT);
    tap_code(key);
    unregister_code(KC_LSFT);
    unregister_code(swapped);
}

#ifndef TOTEM_LAYOUT_CURRENT
static void tab_hold(uint16_t mod, bool shift) {
    tab_mod = keycode_config(mod);
    register_code(tab_mod);
    if (shift) {
        tap_code16(S(KC_TAB));
    } else {
        tap_code(KC_TAB);
    }
}

static void tab_drop(void) {
    if (tab_mod) {
        unregister_code(tab_mod);
        tab_mod = 0;
    }
}

#endif

/* Drop shift while a brace or snippet is typed, then put held Shift back.
 * A one-shot shift is consumed. */
static uint8_t saved_mods, saved_weak, saved_osm;

static void shift_off(void) {
    saved_mods = get_mods();
    saved_weak = get_weak_mods();
    saved_osm  = get_oneshot_mods();
    if (saved_mods & MOD_MASK_SHIFT) {
        unregister_mods(MOD_MASK_SHIFT);
    }
    del_weak_mods(MOD_MASK_SHIFT);
    del_oneshot_mods(MOD_MASK_SHIFT);
    send_keyboard_report();
}

static void shift_back(void) {
    set_mods(saved_mods);
    set_weak_mods(saved_weak);
    if (saved_osm & ~MOD_MASK_SHIFT) {
        set_oneshot_mods(saved_osm & ~MOD_MASK_SHIFT);
    }
    send_keyboard_report();
}

static void type_seq(const char *text, uint8_t lefts, uint8_t rights, bool home, bool select_left) {
    shift_off();
    send_string_P(text);
    if (home) {
        tap_code(KC_HOME);
    }
    for (uint8_t i = 0; i < rights; i++) {
        tap_code(KC_RGHT);
    }
    for (uint8_t i = 0; i < lefts; i++) {
        tap_code(KC_LEFT);
    }
    if (select_left) {
        tap_code16(A(S(KC_LEFT)));
    }
    shift_back();
}

void process_combo_event(uint16_t combo_index, bool pressed) {
    if (!pressed) {
        return;
    }
    auto_i_feed(KC_NO); // v22: a combo ends a lone i
    switch (combo_index) {
        case CMB_UNDO:
            tap_mod(KC_LGUI, KC_Z);
            break;
        case CMB_REDO:
            os_tap(S(G(KC_Z)), C(KC_Y));
            break;
        case CMB_CUT:
            tap_mod(KC_LGUI, KC_X);
            break;
        case CMB_COPY:
            tap_mod(KC_LGUI, KC_C);
            break;
        case CMB_PASTE:
            tap_mod(KC_LGUI, KC_V);
            break;
        case CMB_CLIP:
            os_tap(A(S(G(KC_SPC))), G(KC_V));
            break;
        case CMB_PASTETXT:
            tap_mod_shift(KC_LGUI, KC_V);
            break;
        case CMB_SELALL:
            tap_mod(KC_LGUI, KC_A);
            break;
        case CMB_MUTE: // Teams mic: Cmd+Shift+M on Mac, Win+Alt+K on Windows (raw, no swap)
            os_tap(G(S(KC_M)), G(A(KC_K)));
            break;
        case CMB_DICT: // Mac: Ctrl+Option+F18, set as the Dictation shortcut. Windows: Win+H.
            os_tap(C(A(KC_F18)), G(KC_H));
            break;
        case CMB_QUOTES:
            if ((get_mods() | get_oneshot_mods() | get_weak_mods()) & MOD_MASK_SHIFT) {
                type_seq(PSTR("'"), 0, 0, false, false);
            } else {
                type_seq(PSTR("\""), 0, 0, false, false);
            }
            break;
        case CMB_ARROW:
            type_seq(PSTR("() => {}"), 8, 0, false, false);
            break;
        case CMB_CONSOLE:
            type_seq(PSTR("console.log('')"), 8, 0, false, false);
            break;
        case CMB_TERM_OPEN:
            tap_mod(KC_LCTL, KC_GRV);
            break;
        case CMB_TERM_NEXT:
            tap_mod_shift(KC_LGUI, KC_LBRC);
            break;
        case CMB_TERM_PREV:
            tap_mod_shift(KC_LGUI, KC_RBRC);
            break;
        case CMB_NUM:
#ifdef TOTEM_LAYOUT_CURRENT
            // L+U+Y latches Nav. A layer-tap release of Nav can clear it,
            // because QMK layers are not refcounted.
            layer_invert(L_NAV);
#else
            tap_code(KC_NUM);
#endif
            break;
    }
}

// SIM-BEGIN combo gate (copied into the combo sim)
// v18: the outer-pinky Caps Word pair (Esc + Backspace) and L+U+Y keep
// their own rules. Every other combo is a letter (or Lower digit) chord.
static bool is_letter_combo(uint16_t combo_index) {
    return (uint8_t)(combo_index - CMB_CAPS_PINKY) >= 2 && combo_index != CMB_NUM;
}

bool combo_should_trigger(uint16_t combo_index, combo_t *combo, uint16_t keycode, keyrecord_t *record) {
    (void)combo;
    (void)keycode;
    (void)record;
    // I+O is a roll in action, radio, ion: only after 150 ms without typing.
    // A Backspace (this combo included) does not count as typing, so I+O
    // can be tapped again and again to delete (v12).
    // v26.7: I+O Backspace is Colemak-DH only (on QWERTY those keys are L+;).
    // v18: every letter combo (e+i rolls fired =) needs the same 150 ms.
    // v21.1/v21.2: ? (. + Backspace) and - (U+Y), ! (Q+W, Y+;) skip (v21.4: ` moved to K+H and follows the 150 ms rule like M+N and D+V) the 150 ms rule so
    // they fire mid-typing; both keys must still be down together 45 ms, so
    // rolls (buy, guy, a quick . then Backspace) type normally.
    if (is_letter_combo(combo_index) && (uint8_t)combo_index > CMB_EXLM2 && hold_tap_typed_within(150)) {
        return false;
    }
    if (combo_index >= CMB_TERM_OPEN) {
#ifdef TOTEM_LAYOUT_CURRENT
        return get_highest_layer(layer_state) == L_LOWER;
#else
        return get_highest_layer(layer_state) == L_NUM;
#endif
    }
    // Current alpha layer, including when it is the default layer.
    uint8_t lay = get_highest_layer(layer_state | default_layer_state);
#ifdef TOTEM_LAYOUT_CURRENT
    if (combo_index == CMB_NUM) {
        // L+U+Y sticky Nav: Colemak-DH only (on QWERTY those keys are U+I+O).
        return lay == L_BASE;
    }
#endif
    // Punctuation and pinky Caps Word use the same keys on every alpha layout.
    if (combo_index == CMB_QUES || combo_index == CMB_UNDS || combo_index == CMB_CAPS_PINKY ||
        combo_index == CMB_CAPS_PINKY2) {
        return lay <= L_CANARY;
    }
    // Letter typography and editing, including E+I = and I+O Backspace.
#ifdef TOTEM_LAYOUT_CURRENT
    // v26.8: Lower 6 + - are the I and O positions. Same chord is Backspace
    // there, so a digit typo can be deleted without letting go of Lower.
    // The 150 ms pause above still applies. Base, Raise, and Nav keep
    // Backspace on the key under O; ? stays period + that key.
    if (combo_index == CMB_BSPC && lay == L_LOWER) {
        return true;
    }
#endif
    return lay == L_BASE;
}

#ifdef TOTEM_LAYOUT_CURRENT
// Only the Nav home-row mods (mod-taps on F5-F8). The thumb mod-taps keep
// the plain tapping term so a fast Enter or Tab roll stays a tap.
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    (void)record;
    return (uint8_t)(keycode - KC_F5) < 4 && keycode >= QK_MOD_TAP && keycode <= QK_MOD_TAP_MAX;
}
#endif

// v18: letter combos 30 ms (were 50, I+O 35). Caps pinkies 35, L+U+Y 70.
uint16_t get_combo_term(uint16_t index, combo_t *combo) {
    (void)combo;
    if (index == CMB_NUM) {
        return 70;
    }
    if (!is_letter_combo(index)) {
        return 35;
    }
    return COMBO_TERM;
}

// v18: a letter combo fires only once both keys have been down together
// for COMBO_HOLD_TERM (45 ms). Let go of either key sooner and it was a
// roll: the letters are typed. I+O is left out, so its Backspace starts
// at once and fast repeated I+O taps keep deleting.
bool get_combo_must_hold(uint16_t index, combo_t *combo) {
    (void)combo;
    return is_letter_combo(index) && index != CMB_BSPC;
}
// SIM-END

void eeconfig_init_user(void) {
    // v21.2: no eeconfig_update_user(0) (flash). Nothing reads the user word.
    keymap_config.raw            = eeconfig_read_keymap();
    keymap_config.swap_lctl_lgui = true;
    keymap_config.swap_rctl_rgui = true;
    eeconfig_update_keymap(keymap_config.raw);
}

#ifdef TOTEM_LAYOUT_CURRENT
static bool raise_locked = false; // v26.1
static bool drag_down    = false; // v26.1
#endif
layer_state_t layer_state_set_user(layer_state_t state) {
#ifdef TOTEM_LAYOUT_CURRENT
    // v22.1: while the app switcher is held, Nav stays on even if A is
    // let go, so the right-hand arrows move in the Cmd+Tab / Alt+Tab
    // switcher instead of typing letters (Cmd+N, Cmd+E...) that close it.
    if (switch_mod && !(state & ((layer_state_t)1 << L_NAV))) {
        state |= (layer_state_t)1 << L_NAV;
        switch_nav = true;
    }
    // v26.1: Raise lock keeps Raise on after the Raise thumb is let go.
    if (raise_locked) {
        state |= (layer_state_t)1 << L_RAISE;
    }
    state = update_tri_layer_state(state, L_LOWER, L_RAISE, L_SYS);
#    ifdef OLED_NAVI
    update_layer_frame(state, default_layer_state);
#    endif
    return state;
#else
    return update_tri_layer_state(state, L_NUM, L_SYM, L_SYS);
#endif
}

bool caps_word_press_user(uint16_t keycode) {
    switch (keycode) {
        case KC_A ... KC_Z:
        case KC_MINS:
            add_weak_mods(MOD_BIT(KC_LSFT));
            return true;
        case KC_UNDS:
        case KC_QUOT:
        case KC_BSPC:
        case KC_DEL:
            return true;
        default:
            return false;
    }
}

void matrix_scan_user(void) {
    hold_tap_task();
    adaptive_matrix_scan();
}

bool encoder_update_user(uint8_t index, bool clockwise) {
    if (index == 0) {
        tap_code(clockwise ? KC_VOLD : KC_VOLU);
    } else {
        tap_code(clockwise ? KC_WH_D : KC_WH_U);
    }
    return false;
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // W is a plain key. S is a hold-tap and is checked in emit_tap.
    if (record->event.pressed && chatter_should_drop(keycode, record->event.time)) {
        return false;
    }
#ifdef OLED_NAVI
    navi_process_record(keycode, record);
#endif
    if (hold_tap_process(keycode, record)) {
        return false;
    }
#ifdef TOTEM_LAYOUT_CURRENT
    // v26.1: Raise lock and drag lock, both tap-on / tap-off.
    if (keycode == RAISE_LK || keycode == DRAG_LK) {
        if (record->event.pressed) {
            if (keycode == RAISE_LK) {
                raise_locked = !raise_locked;
                if (raise_locked) layer_on(L_RAISE); else layer_off(L_RAISE);
            } else {
                drag_down = !drag_down;
                if (drag_down) register_code(KC_BTN1); else unregister_code(KC_BTN1);
            }
        }
        return false;
    }
    // v24 inner left thumb: hold Lower, tap one-shot Shift. LT can't tap a
    // one-shot mod, so its tap slot is KC_F24 and this handler replaces it.
    if (keycode == TH_SENT) {
        if (record->tap.count) {
            if (record->event.pressed) {
                add_oneshot_mods(MOD_LSFT);
            }
            return false;
        }
        return true;
    }
#endif
    if (record->event.pressed) {
        uint16_t typed = keycode;
#ifdef TOTEM_LAYOUT_CURRENT
        // v25: a tapped Delete thumb counts as its basic keycode.
        if (keycode == TH_DLGA && record->tap.count) {
            typed = KC_DEL;
        }
#endif
        hold_tap_note(typed);
        // v22 auto-capital I: the tap of a layer/mod-tap thumb is its basic
        // keycode; a resolved hold (tap.count 0) resets the tracking.
        if (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) {
            typed = record->tap.count ? (keycode & 0xFF) : KC_NO;
        }
        auto_i_feed(typed);
    }
    if (!process_adaptive_key(keycode, record)) {
        return false;
    }

    switch (keycode) {
#ifndef MAGIC_KEYCODE_ENABLE
        // Pro Micro builds drop process_magic.c for flash; same effect.
        case CG_NORM:
        case CG_SWAP:
            if (record->event.pressed) {
                keymap_config.raw            = eeconfig_read_keymap();
                keymap_config.swap_lctl_lgui = keymap_config.swap_rctl_rgui = (keycode == CG_SWAP);
                eeconfig_update_keymap(keymap_config.raw);
                clear_keyboard();
            }
            return false;
#endif
        case KC_LEFT:
        case KC_RGHT:
            // v21, Windows only: Alt (home-row or Tab thumb) + Nav Left/Right
            // is Ctrl+Left/Right, a word jump (Alt+arrows moves windows
            // there). Shift stays, so Shift+Alt selects by word. A tap per
            // press; holding the arrow does not repeat the jump.
            {
                uint8_t m = get_mods();
                if (keymap_config.swap_lctl_lgui && (m & MOD_MASK_ALT) && !switch_mod) { // v22.1: plain arrows in Alt+Tab
                    if (record->event.pressed) {
                        del_mods(MOD_MASK_ALT);
                        tap_code16(C(keycode));
                        set_mods(m);
                    }
                    return false;
                }
            }
            break;
        case OS_FWD:
        case OS_BACK:
        case OS_FWDBR:
            // v21.2: one case (flash). Mac Cmd+Right / Cmd+[ / Cmd+],
            // Windows Alt+Right / Alt+Left / Alt+Right.
            if (record->event.pressed) {
                os_tap(keycode == OS_FWD ? G(KC_RGHT) : keycode == OS_BACK ? G(KC_LBRC) : G(KC_RBRC),
                       A(keycode == OS_BACK ? KC_LEFT : KC_RGHT));
            }
            return false;
        case OS_SAVE:
        case OS_FIND:
        case OS_ENT:
            // Cmd (Ctrl on Windows) + S, F, Enter. v21: one case (flash).
            if (record->event.pressed) {
                tap_mod(KC_LGUI, keycode == OS_SAVE ? KC_S : keycode == OS_FIND ? KC_F : KC_ENT);
            }
            return false;
        case OS_SELWORD:
            if (record->event.pressed) {
                os_tap(A(S(KC_RGHT)), C(S(KC_RGHT)));
            }
            return false;
        case OS_SELLINE:
            if (record->event.pressed) {
                uint16_t mod = keycode_config(KC_LGUI);
                register_code(mod);
                tap_code(KC_LEFT);
                register_code(KC_LSFT);
                tap_code(KC_RGHT);
                unregister_code(KC_LSFT);
                unregister_code(mod);
            }
            return false;
        case OS_TAB_NEXT:
        case OS_TAB_PREV:
            // Raw Ctrl. keycode_config would turn this into Win+Tab.
            if (record->event.pressed) {
                tap_code16(keycode == OS_TAB_NEXT ? C(KC_TAB) : C(S(KC_TAB)));
            }
            return false;
        case OS_APPS:
            if (record->event.pressed) {
                os_tap(C(KC_UP), G(KC_TAB));   // v22: show all desktops: Mac Mission Control, Windows Task View
            }
            return false;
        case OS_SWITCH:
            if (record->event.pressed) {
                switch_mod = is_mac() ? KC_LGUI : KC_LALT;
                register_code(switch_mod);
                tap_code(KC_TAB);
            } else if (switch_mod) {
                unregister_code(switch_mod);
                switch_mod = 0;
                if (switch_nav) { // v22.1: drop the Nav the switcher kept on
                    switch_nav = false;
                    layer_off(L_NAV);
                }
            }
            return false;
        case TO_BASE:
        case TO_QWERTY:
        case TO_CANARY:
            // Same order as L_BASE, L_QWERTY, L_CANARY.
            if (record->event.pressed) {
                set_single_persistent_default_layer(keycode - TO_BASE + L_BASE);
            }
            return false;
#ifndef TOTEM_LAYOUT_CURRENT
        // Not on the current layout's layers (v11 flash trim).
        case OS_REDO:
            if (record->event.pressed) {
                os_tap(S(G(KC_Z)), C(KC_Y));
            }
            return false;
        case OS_CLIP:
            if (record->event.pressed) {
                os_tap(A(S(G(KC_SPC))), G(KC_V));
            }
            return false;
        case OS_ZOUT:
            if (record->event.pressed) {
                tap_mod(KC_LGUI, KC_MINS);
            }
            return false;
        case OS_ZIN:
            if (record->event.pressed) {
                tap_mod(KC_LGUI, KC_EQL);
            }
            return false;
        case OS_ZRST:
            if (record->event.pressed) {
                tap_mod(KC_LGUI, KC_0);
            }
            return false;
        case OS_ADDCUR:
            if (record->event.pressed) {
                uint16_t mod = keycode_config(KC_LGUI);
                register_code(mod);
                register_code(KC_LALT);
                tap_code(KC_DOWN);
                unregister_code(KC_LALT);
                unregister_code(mod);
            }
            return false;
        case OS_PGUP:
            if (record->event.pressed) {
                tap_mod(KC_LCTL, KC_PGUP);
            }
            return false;
        case OS_SELPART:
            if (record->event.pressed) {
                os_tap(A(C(S(KC_RGHT))), A(G(S(KC_RGHT))));
            }
            return false;
        case CMD_TAB_K:
            if (record->event.pressed) {
                tab_hold(KC_LGUI, false);
            } else {
                tab_drop();
            }
            return false;
        case CMD_STAB_K:
            if (record->event.pressed) {
                tab_hold(KC_LGUI, true);
            } else {
                tab_drop();
            }
            return false;
        case CTRL_TAB_K:
            if (record->event.pressed) {
                tab_hold(KC_LCTL, false);
            } else {
                tab_drop();
            }
            return false;
        case BRACE_K:
            if (record->event.pressed) {
                if ((get_mods() | get_oneshot_mods() | get_weak_mods()) & MOD_MASK_SHIFT) {
                    type_seq(PSTR("<>"), 1, 0, false, false);
                } else {
                    type_seq(PSTR("()"), 1, 0, false, false);
                }
            }
            return false;
        case BRACE2_K:
            if (record->event.pressed) {
                if ((get_mods() | get_oneshot_mods() | get_weak_mods()) & MOD_MASK_SHIFT) {
                    type_seq(PSTR("{}"), 1, 0, false, false);
                } else {
                    type_seq(PSTR("[]"), 1, 0, false, false);
                }
            }
            return false;
        case ARROW_K:
            if (record->event.pressed) {
                if ((get_mods() | get_oneshot_mods() | get_weak_mods()) & MOD_MASK_SHIFT) {
                    type_seq(PSTR("const yourFuncVariable = (x,y) => x + y.method;"), 25, 0, false, true);
                } else {
                    type_seq(PSTR("() => "), 5, 0, false, false);
                }
            }
            return false;
        case REPEAT_K:
            if (record->event.pressed) {
                hold_tap_repeat();
            }
            return false;
#endif
    }

    if (record->event.pressed) {
        hold_tap_remember(keycode);
    }
    return true;
}
