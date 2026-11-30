/* Copyright 2022 Clickety Split Ltd.
 * Totem-practice keymap. See README.md.
 */

#pragma once

#define MASTER_LEFT

// rev1 sets DEBOUNCE 5. sym_defer_g waits this long for a stable matrix.
// First step in the 6–10 ms band for double strikes. The S/W chatter guard stays.
#undef DEBOUNCE
#define DEBOUNCE 8

// Combos are positional on the Colemak layer. Letter typography and
// editing combos are Colemak-DH only (combo_should_trigger). ? _ and
// the outer-pinky Caps Word pairs also work on QWERTY and Canary.
#define COMBO_ONLY_FROM_LAYER 0
// v18: letter combos use a 30 ms press window, need 150 ms without typing
// first, and must be held together 45 ms (COMBO_HOLD_TERM, see
// get_combo_must_hold): releasing the first key sooner is a roll and types
// the letters. Press order is free (COMBO_MUST_PRESS_IN_ORDER is not set).
#define COMBO_TERM 30
#define COMBO_TERM_PER_COMBO
#define COMBO_SHOULD_TRIGGER
#define COMBO_MUST_HOLD_PER_COMBO
#define COMBO_HOLD_TERM 45

#define ADAPTIVE_TERM 350
#define ONESHOT_TIMEOUT 1000

// Thumb layer-taps (TH_SPC, TH_DELR, TH_SENT, TH_ENT, TH_TAB, TH_SLGA) use QMK's
// tapping term. rev1 sets 100 ms, which turned a slightly slow Space tap into
// a Lower hold. The home-row mods use 280/320 ms in features/hold_tap.c.
#ifdef TOTEM_LAYOUT_CURRENT
#    undef TAPPING_TERM
#    define TAPPING_TERM 200
// The Nav home-row mod-taps (F5-F8 / Alt Shift Ctrl Cmd) turn into their
// mod as soon as another key goes down; see get_hold_on_other_key_press.
#    define HOLD_ON_OTHER_KEY_PRESS_PER_KEY
#endif

#define NO_ACTION_MACRO
#define NO_ACTION_FUNCTION

#ifndef NO_DEBUG
#    define NO_DEBUG
#endif
#if !defined(NO_PRINT) && !defined(CONSOLE_ENABLE)
#    define NO_PRINT
#endif

#define CAPS_WORD_IDLE_TIMEOUT 5000
// Same chord as the daily ariccb keymap. S+E remains as the Totem combo.
#define BOTH_SHIFTS_TURNS_ON_CAPS_WORD

// Kinetic mouse. v26.3: faster for big screens: cap 2400 px/s (was 1200),
// reached in about 0.7 s (MOVE_DELTA 20, was 16). The first 100 ms are
// almost unchanged (100 to about 180 px/s), so small moves keep their feel.
#define MK_KINETIC_SPEED
// Same kinetic curve in integer maths (quantum/mousekey.c), no soft-float.
#define MK_KINETIC_INTEGER
#define MOUSEKEY_INTERVAL 8
#define MOUSEKEY_DELAY 0
#define MOUSEKEY_MOVE_DELTA 20
#define MOUSEKEY_INITIAL_SPEED 100
#define MOUSEKEY_BASE_SPEED 2400
#define MOUSEKEY_DECELERATED_SPEED 400
#define MOUSEKEY_ACCELERATED_SPEED 3000
#define MOUSEKEY_WHEEL_INITIAL_MOVEMENTS 8
#define MOUSEKEY_WHEEL_BASE_MOVEMENTS 25
#define MOUSEKEY_WHEEL_ACCELERATED_MOVEMENTS 48
#define MOUSEKEY_WHEEL_DECELERATED_MOVEMENTS 8

#define ENCODER_RESOLUTIONS {2}

#ifdef OLED_NAVI
// HELL0 NAVI. Nicolas Druoton (druotoni), via the ariccb port.
#define WITH_GLITCH
#define WITH_BOOT
#define SPLIT_TRANSACTION_IDS_USER USER_SYNC_A
#undef OLED_FONT_H
#define OLED_FONT_H "navi/navi_font.c"
#undef OLED_FONT_END
#define OLED_FONT_END 125
#endif

#ifdef CONVERT_TO_KB2040
// Split-link recovery (split_recovery.c): either half reboots itself if a
// working link has been down for 3 s. Replaces QMK's split watchdog, which
// only covers the first seconds after power-on.
#define SPLIT_LINK_RECOVERY
#ifdef SPLIT_LINK_DEBUG
// Keep the master up after a drop so its typed status line still has the counters.
#define SPLIT_NO_MASTER_REBOOT
#endif
#ifdef SPLIT_LINK_DEBUG
// The KB2040's onboard NeoPixel shows link state (split_debug.c).
#undef RGB_DI_PIN
#define RGB_DI_PIN 17U // GP17 (converter pins are raw GPIO numbers)
#undef RGBLED_NUM
#define RGBLED_NUM 1
#endif
// Stock QMK one-wire PIO link (the listening half holds the line high at
// 2 mA, the sending half pulls it low), on PIO1. This is the exact setup the
// link diagnostic proved works one way, in both directions.
#define SERIAL_PIO_USE_PIO1
// Split link speed. 1 = 230400 (QMK default), 3 = 57600. Both halves must match.
#ifndef SELECT_SOFT_SERIAL_SPEED
#    define SELECT_SOFT_SERIAL_SPEED 1
#endif
// Turnaround guard (needs the patched serial_vendor.c): each send waits this
// many microseconds first, and each switch back to listening restarts the
// receiver with an empty FIFO, so turnaround noise can't pose as the reply.
#define SERIAL_PIO_TURNAROUND_GUARD_US 50
#endif

#ifndef CONVERT_TO_KB2040
// Pro Micro flash savings that do not change behaviour: seven layers fit in
// 8 bits, and nothing in this keymap reads the split sync timer (key events
// are timestamped on the master).
#define LAYER_STATE_8BIT
#define DISABLE_SYNC_TIMER
#endif

