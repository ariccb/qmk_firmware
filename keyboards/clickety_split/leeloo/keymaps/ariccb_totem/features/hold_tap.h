#pragma once

#include "quantum.h"

#ifdef TOTEM_LAYOUT_CURRENT
// Lower and Raise replace Num and Sym. Adjust is merged into System, which
// is the tri-layer above them. hold_tap.c still names the old layers; those
// thumb keycodes are not on the KB2040 matrix.
enum totem_layers {
    L_BASE = 0,
    L_QWERTY,
    L_CANARY,
    L_LOWER,
    L_NAV,
    L_RAISE,
    L_SYS
};
#    define L_NUM L_LOWER
#    define L_SYM L_RAISE
#    define L_ADJ L_SYS
#else
// Layer numbers shared with keymap.c. SYS sits above NUM and SYM so the
// tri-layer covers both while the inner thumbs are held.
enum totem_layers {
    L_BASE = 0,
    L_QWERTY,
    L_CANARY,
    L_NUM,
    L_NAV,
    L_SYM,
    L_ADJ,
    L_SYS
};
#endif

// Contiguous from TH_KC_PINKY. hold_tap.c maps keycode - TH_KC_PINKY to the id.
enum totem_keycodes {
    TH_KC_PINKY = SAFE_RANGE,
    TH_KC_LRING,
    TH_KC_LMID,
    TH_KC_LIDX,
    TH_KC_LIN,
    TH_KC_RIN,
    TH_KC_RIDX,
    TH_KC_RMID,
    TH_KC_RRING,
    TH_KC_HESC,
    TH_KC_HBSP,
    TH_KC_ZHYP, // Z, hold Hyper (base and QWERTY)
    TH_KC_QCMA, // Q, hold Cmd+Ctrl+Alt (base and QWERTY)
    TH_KC_HESC2, // v14: Esc/Shift copy on the left outer bottom-row key
    TH_KC_HBSP2, // v14: '/Backspace copy on the right outer bottom-row key
    TH_KC_TNAV,
    TH_KC_TNUM,
    TH_KC_TSYM,
    TH_KC_TADJ,
    OS_REDO,
    OS_CLIP,
    OS_FWD,
    OS_BACK,
    OS_FWDBR,
    OS_SAVE,
    OS_FIND,
    OS_ZOUT,
    OS_ZIN,
    OS_ZRST,
    OS_ADDCUR,
    OS_PGUP,
    OS_SELWORD,
    OS_SELLINE,
    OS_SELPART,
    CMD_TAB_K,
    CMD_STAB_K,
    CTRL_TAB_K,
    BRACE_K,
    BRACE2_K,
    ARROW_K,
    TO_BASE,
    TO_QWERTY,
    TO_CANARY,
    REPEAT_K,
    OS_TAB_PREV,
    OS_TAB_NEXT,
    OS_APPS,
    OS_SWITCH,
    OS_ENT,
    NEXT_SENTENCE,
    RAISE_LK, // v26.1: Raise lock (tap again to unlock)
    DRAG_LK   // v26.1: left mouse button stays down until tapped again
};

// The current layout has no thumb hold-taps here (QMK's LT/MT run them).
#ifdef TOTEM_LAYOUT_CURRENT
#    define TH_LAST TH_KC_HBSP2
#else
#    define TH_LAST TH_KC_TADJ
#endif
#define TH_COUNT (TH_LAST - TH_KC_PINKY + 1)

// Returns true when the event was consumed.
bool hold_tap_process(uint16_t keycode, keyrecord_t *record);
void hold_tap_task(void);
void hold_tap_note(uint16_t keycode);
/* v22: feed each pressed basic keycode; turns a lone " i" into " I" before Space or '. */
void auto_i_feed(uint16_t keycode);
void hold_tap_remember(uint16_t keycode);
void hold_tap_repeat(void);
// True if a typing key was pressed less than ms ago (combo prior-idle).
bool hold_tap_typed_within(uint16_t ms);
