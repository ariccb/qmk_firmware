#include "hold_tap.h"
#include "adaptive_keys.h"
#include "chatter_guard.h"

#include <string.h>

// QMK 0.19 has no chordal hold or flow tap. This is the Totem timeless
// hold-tap: require-prior-idle, opposite-hand triggers, balanced decision
// on the other key's release, and hold-trigger-on-release so two mods on
// the same hand can both be held. a_nav (left pinky) decides on the other
// hand's press so a Nav arrow can repeat. The outer left pinky (Esc/Shift)
// holds on any other key's press; the ' key holds on time alone.

enum {
    PH_IDLE = 0,
    PH_PENDING,
    PH_HOLDING,
    PH_TAPPING,
    PH_GHOST
};

enum {
    F_POS = 1 << 0,
    F_REL = 1 << 1,
    F_PRESS = 1 << 2,
    F_LEFT = 1 << 3,
    /* v20: a prior-idle or quick-tap press still turns into the hold
     * after the term instead of a held letter the host repeats. Any
     * non-thumb press while it waits makes it a tap (rolls). */
    F_SOFT = 1 << 4
};
/* v21: A (Nav, id 0) makes no decision in its first NAV_LATE_MS except
 * its own release, so L tapped inside a slow A release is "al". After
 * that, an opposite-hand key down (or pressed then) gives Nav. */
#ifndef NAV_LATE_MS
#    define NAV_LATE_MS 200
#endif

/* 8-bit mod masks (as in a HID report) for cfg.mod. */
#define M_LCTL 0x01
#define M_LSFT 0x02
#define M_LALT 0x04
#define M_LGUI 0x08
#define M_RCTL 0x10
#define M_RSFT 0x20
#define M_RALT 0x40
#define M_RGUI 0x80

#define NO_LAYER 0xFF
#define QMAX 16

typedef struct {
    uint16_t term;
    uint8_t  prior;
    uint8_t  quick;
    uint8_t  tap;   /* basic keycode, or KC_NO for the layout's letter */
    uint8_t  flags;
    uint8_t  mod;   /* mods held (M_* mask, Mac order), or 0 */
    uint8_t  layer;
} th_cfg_t;

typedef struct {
    uint8_t  phase;
    bool     down;
    bool     was_tap;
    bool     lower; /* pressed on Lower: tap the symbol from lower_taps */
    bool     soft;  /* v20: F_SOFT key pressed inside prior-idle/quick */
    uint16_t t0;
    uint16_t tap_kc;
    uint8_t  hold_mods; /* mods registered by this hold, after the OS swap */
    keypos_t pos;
} th_state_t;

typedef struct {
    keypos_t pos;
    uint16_t keycode;
    uint16_t time;
    bool     pressed;
    bool     force_tap;
    tap_t    tap; /* QMK's tap decision for LT/MT keys, kept for the replay */
} qev_t;

typedef struct {
    uint8_t  row;
    uint8_t  col;
    uint16_t kc;
    bool     on;
} cache_t;

static const th_cfg_t cfg[TH_COUNT] = {
    /* pinky A/Nav: hold on the other hand's press */
    {280, 150, 175, KC_NO, F_POS | F_PRESS | F_LEFT | F_SOFT, 0, L_NAV},
    /* left Alt, Shift, Cmd (v19: Cmd on the index, Ctrl on the inner key;
     * Windows mode swaps them, so the index is Ctrl and the inner key Win) */
    {280, 150, 175, KC_NO, F_POS | F_REL | F_LEFT, M_LALT, NO_LAYER},
    {280, 150, 175, KC_NO, F_POS | F_REL | F_LEFT, M_LSFT, NO_LAYER},
    {280, 150, 175, KC_NO, F_POS | F_REL | F_LEFT, M_LGUI, NO_LAYER},
    /* left inner Ctrl, stricter */
    {320, 200, 200, KC_NO, F_POS | F_REL | F_LEFT, M_LCTL, NO_LAYER},
    /* right inner Ctrl, then Cmd, Shift, Alt */
    {320, 200, 200, KC_NO, F_POS | F_REL, M_RCTL, NO_LAYER},
    {280, 150, 175, KC_NO, F_POS | F_REL, M_RGUI, NO_LAYER},
    {280, 150, 175, KC_NO, F_POS | F_REL, M_RSFT, NO_LAYER},
    {280, 150, 175, KC_NO, F_POS | F_REL, M_RALT, NO_LAYER},
    /* outer left pinky: tap Esc, hold Shift. Any other key pressed while
     * it is down makes it Shift (also mid-word: no prior-idle), and held
     * alone for 200 ms it is Shift too, so Shift+click works. */
    {200, 0, 0, KC_ESC, F_PRESS | F_LEFT, M_LSFT, NO_LAYER},
    /* outer right pinky: tap ', hold Backspace. No prior-idle, so don't
     * still works mid-word. Its hold is decided by time alone (decide),
     * and repeats from BSPC_REP_START. */
    {200, 0, 0, KC_QUOT, 0, 0, NO_LAYER},
    /* Z hold Hyper, Q hold Cmd+Ctrl+Alt. Bottom/top-row pinky keys roll
     * more than the home row, so they use the stricter Cmd timing: 200 ms
     * prior-idle (a Z or Q typed within 200 ms of another letter is
     * always a letter), opposite-hand trigger released while held, or
     * held 320 ms. */
    {320, 200, 200, KC_Z, F_POS | F_REL | F_LEFT | F_SOFT, M_LCTL | M_LSFT | M_LALT | M_LGUI, NO_LAYER},
    {320, 200, 200, KC_Q, F_POS | F_REL | F_LEFT | F_SOFT, M_LCTL | M_LALT | M_LGUI, NO_LAYER},
    /* v14: copies of the outer pinkies on the bottom-row outer keys, where
     * the Totem's outer keys sit. Own ids, so each key has its own state. */
    {200, 0, 0, KC_ESC, F_PRESS | F_LEFT, M_LSFT, NO_LAYER},
    {200, 0, 0, KC_QUOT, 0, 0, NO_LAYER},
#ifndef TOTEM_LAYOUT_CURRENT
    /* thumbs: balanced, no prior-idle, no hand restriction */
    {200, 0, 120, KC_TAB, 0, 0, L_NAV},
    {200, 0, 120, KC_SPC, 0, 0, L_NUM},
    {200, 0, 120, KC_ENT, 0, 0, L_SYM},
    {200, 0, 120, KC_BSPC, 0, 0, L_ADJ},
#endif
};

/* Colemak, QWERTY, Canary tap letters for ids 0..8. Right pinky is plain. */
static const uint8_t letters[3][9] = {
    {KC_A, KC_R, KC_S, KC_T, KC_G, KC_M, KC_N, KC_E, KC_I},
    {KC_A, KC_S, KC_D, KC_F, KC_G, KC_H, KC_J, KC_K, KC_L},
    {KC_C, KC_R, KC_S, KC_T, KC_G, KC_M, KC_N, KC_E, KC_I},
};

#ifdef TOTEM_LAYOUT_CURRENT
/* Lower's home row, ids 1..8: [ ( ) ] & 4 5 6. Same mods as the letters.
 * v21: ids 11, 12 (Z, Q) are @ and !. */
static const uint16_t lower_taps[12] = {
    KC_LBRC, KC_LPRN, KC_RPRN, KC_RBRC, KC_AMPR, KC_4, KC_5, KC_6, 0, 0, KC_AT, KC_EXLM,
};
#endif

static th_state_t st[TH_COUNT];
static qev_t      queue[QMAX];
static uint8_t    qn;
static cache_t    sent[8];
static bool       pumping;
static bool       have_typing;
static uint16_t   last_typing;
static bool       last_bspc;   // last typing key was Backspace (v12)
static uint16_t   remembered;
static uint16_t   bspc_next; /* when the held ' key next repeats Backspace */

#define ID_HBSP (TH_KC_HBSP - TH_KC_PINKY)
/* The ' key that is repeating Backspace: the home-row one or its v14
 * bottom-row copy (the last one held). */
static uint8_t bspc_id = ID_HBSP;
/* Held ' key: one Backspace at the 200 ms hold, then a tap every
 * BSPC_REP_MS from BSPC_REP_START after the press (macOS fastest rate). */
#define BSPC_REP_START 750
#define BSPC_REP_MS 30

static bool is_th(uint16_t keycode) {
    return keycode >= TH_KC_PINKY && keycode <= TH_LAST;
}

static uint8_t th_id(uint16_t keycode) {
    return keycode - TH_KC_PINKY;
}

static bool same_pos(keypos_t a, keypos_t b) {
    return a.row == b.row && a.col == b.col;
}

static bool is_typing_kc(uint16_t keycode) {
    return keycode >= KC_A && keycode <= KC_EXSEL;
}

static uint16_t tap_keycode(uint8_t id) {
#ifdef TOTEM_LAYOUT_CURRENT
    /* v21: Z and Q (ids 11, 12) are hold-taps on Lower too: tap @ and !,
     * hold Hyper and Cmd+Ctrl+Alt. */
    if (st[id].lower && lower_taps[id - 1]) {
        return lower_taps[id - 1];
    }
#endif
    if (cfg[id].tap) {
        return cfg[id].tap;
    }
    uint8_t layer = get_highest_layer(default_layer_state);
    if (layer > L_CANARY) {
        layer = L_BASE;
    }
    return letters[layer][id];
}

/* Opposite hand, including that hand's thumbs (rows 0-4 left, 5-9 right). */
static bool is_trigger(uint8_t id, keypos_t pos) {
    if (!(cfg[id].flags & F_POS)) {
        return true;
    }
    /* v15: every thumb (matrix rows 4 and 9) counts for the mods, on both
     * hands, so hold Alt and tap the Enter thumb is Alt+Enter. These keys
     * still need the thumb released while they are held (F_REL), so a
     * rolled letter + Space stays a letter. A (Nav) is left out: it holds
     * on a press, and a + Tab/Enter rolls would turn it into Nav. Before
     * v15 only the Lower layer had this, for the left thumbs. */
    if ((cfg[id].flags & F_REL) && (pos.row == 4 || pos.row == 9)) {
        return true;
    }
    /* v22: the left thumbs are Nav triggers for A too. Before, a left
     * thumb (the apps switcher) counted as a same-hand key and made A a
     * tap at NAV_LATE_MS: "a", then the thumb's base key (Tab). A still
     * decides nothing in its first NAV_LATE_MS, so a quick a + thumb roll
     * stays "a". */
    if (!id && pos.row == 4) {
        return true;
    }
    bool key_left  = cfg[id].flags & F_LEFT;
    bool other_left = pos.row < 5;
    return key_left != other_left;
}

static void cache_set(keypos_t pos, uint16_t keycode) {
    for (uint8_t i = 0; i < 8; i++) {
        if (sent[i].on && sent[i].row == pos.row && sent[i].col == pos.col) {
            sent[i].kc = keycode;
            return;
        }
    }
    for (uint8_t i = 0; i < 8; i++) {
        if (!sent[i].on) {
            sent[i].on  = true;
            sent[i].row = pos.row;
            sent[i].col = pos.col;
            sent[i].kc  = keycode;
            return;
        }
    }
    /* v21: no fallback when all 8 are in use (8 keys held at once); the
     * release then goes through as the keycode QMK cached. */
}

static uint16_t cache_take(keypos_t pos) {
    for (uint8_t i = 0; i < 8; i++) {
        if (sent[i].on && sent[i].row == pos.row && sent[i].col == pos.col) {
            sent[i].on = false;
            return sent[i].kc;
        }
    }
    return KC_NO;
}

static int find_release(uint8_t id) {
    for (uint8_t i = 0; i < qn; i++) {
        if (!queue[i].pressed && same_pos(queue[i].pos, st[id].pos)) {
            return i;
        }
    }
    return -1;
}

static void q_remove(uint8_t index) {
    if (index >= qn) {
        return;
    }
    memmove(&queue[index], &queue[index + 1], (qn - index - 1) * sizeof(qev_t));
    qn--;
}

static bool any_pending(void) {
    for (uint8_t id = 0; id < TH_COUNT; id++) {
        if (st[id].phase == PH_PENDING) {
            return true;
        }
    }
    return false;
}

void hold_tap_note(uint16_t keycode) {
    if (is_typing_kc(keycode)) {
        last_typing = timer_read();
        have_typing = true;
        last_bspc   = keycode == KC_BSPC;
    }
}

void hold_tap_remember(uint16_t keycode) {
    if (is_typing_kc(keycode)) {
        remembered = keycode;
    }
}

void hold_tap_repeat(void) {
    if (remembered) {
        tap_code16(remembered);
    }
}

// Home-row letters are emitted here, not as KC_* in process_record_user.
// Plain keys (W on every alpha layout) are checked there instead.
// Adaptive rules that replace some other letter with one S or W do not
// come through here as that key.
/*
 * v22 auto-capital I. After a word boundary (Space, Enter, Tab, power-on),
 * a lone unshifted i followed by Space or an unshifted ' is replaced:
 * Backspace, Shift+I, then the Space or ' goes out. " i " -> " I ",
 * " i'm " -> " I'm " (also I'll, I've, I'd). Any other key, Backspace,
 * a non-Shift mod, a combo, a hold, or a non-base layer resets it.
 */
enum { AI_IDLE, AI_BOUNDARY, AI_LONE_I };
static uint8_t ai_state = AI_BOUNDARY;

void auto_i_feed(uint16_t kc) {
    uint8_t m = get_mods() | get_weak_mods() | get_oneshot_mods();
    bool shifted = m & MOD_MASK_SHIFT;
    if ((m & ~MOD_MASK_SHIFT) || get_highest_layer(layer_state) > L_CANARY) {
        ai_state = AI_IDLE;
        return;
    }
    if (ai_state == AI_LONE_I && (kc == KC_SPC || (kc == KC_QUOT && !shifted))) {
        tap_code(KC_BSPC);
        tap_code16(S(KC_I));
    }
    if (kc == KC_SPC || kc == KC_ENT || kc == KC_TAB) {
        ai_state = AI_BOUNDARY;
    } else {
        ai_state = (kc == KC_I && ai_state == AI_BOUNDARY && !shifted) ? AI_LONE_I : AI_IDLE;
    }
}

static void emit_tap(uint8_t id) {
    uint16_t kc = tap_keycode(id);
    if (chatter_should_drop(kc, timer_read())) {
        st[id].phase = st[id].down ? PH_GHOST : PH_IDLE;
        return;
    }
    st[id].was_tap = true;
    st[id].tap_kc  = kc;

    keyrecord_t rec = {0};
    rec.event.pressed = true;
    rec.event.key     = st[id].pos;
    rec.event.time    = timer_read() | 1;
    rec.keycode       = kc;

    process_caps_word(kc, &rec);
    auto_i_feed(kc);
    if (!process_adaptive_key(kc, &rec)) {
        clear_weak_mods();
        hold_tap_note(kc);
        st[id].phase = st[id].down ? PH_GHOST : PH_IDLE;
        return;
    }

    if (st[id].down) {
        register_code16(kc);
        st[id].phase = PH_TAPPING;
    } else {
        tap_code16(kc);
        clear_weak_mods();
        st[id].phase = PH_IDLE;
    }
    hold_tap_note(kc);
    hold_tap_remember(kc);
}

/* Windows mode swaps Cmd and Ctrl, as keycode_config does for keycodes. */
static uint8_t os_mods(uint8_t m) {
    if (keymap_config.swap_lctl_lgui) {
        m = (m & ~(M_LCTL | M_LGUI)) | ((m & M_LCTL) << 3) | ((m >> 3) & M_LCTL);
    }
    if (keymap_config.swap_rctl_rgui) {
        m = (m & ~(M_RCTL | M_RGUI)) | ((m & M_RCTL) << 3) | ((m >> 3) & M_RCTL);
    }
    return m;
}

static void apply_hold(uint8_t id) {
    st[id].phase     = PH_HOLDING;
    st[id].was_tap   = false;
    st[id].hold_mods = 0;
    if (cfg[id].layer != NO_LAYER) {
        layer_on(cfg[id].layer);
    } else if (!cfg[id].mod) {
        /* Right outer pinky: Backspace now, repeats in hold_tap_task. */
        tap_code(KC_BSPC);
        bspc_id   = id;
        bspc_next = st[id].t0 + BSPC_REP_START;
    } else {
        st[id].hold_mods = os_mods(cfg[id].mod);
        register_mods(st[id].hold_mods);
    }
}

static void release_th(uint8_t id) {
    st[id].down = false;
    switch (st[id].phase) {
        case PH_PENDING:
            emit_tap(id);
            break;
        case PH_TAPPING:
            unregister_code16(st[id].tap_kc);
            clear_weak_mods();
            st[id].phase = PH_IDLE;
            break;
        case PH_GHOST:
            st[id].phase = PH_IDLE;
            break;
        case PH_HOLDING:
            if (cfg[id].layer != NO_LAYER) {
                layer_off(cfg[id].layer);
            } else if (st[id].hold_mods) {
                /* v14: Esc/Shift has two keys. Keep a mod another held key
                 * still owns, so releasing one Shift leaves the other on. */
                uint8_t keep = 0;
                for (uint8_t i = 0; i < TH_COUNT; i++) {
                    if (i != id && st[i].phase == PH_HOLDING) {
                        keep |= st[i].hold_mods;
                    }
                }
                unregister_mods(st[id].hold_mods & ~keep);
            }
            st[id].phase = PH_IDLE;
            break;
        default:
            break;
    }
}

/* 1 hold, -1 tap, 0 still waiting. Own release wins, then the tapping term. */
static int decide(uint8_t id) {
    if (find_release(id) >= 0) {
        st[id].down = false;
        return -1;
    }
    /* The term also runs out with nothing else pressed, so a held mod or
     * Nav shows up (OLED, mouse clicks) without a second key. */
    uint16_t held = timer_elapsed(st[id].t0);
    if (st[id].down && held >= cfg[id].term) {
        return 1;
    }
    /* The ' key waits for its own release or the term, so a rolled 's
     * stays an apostrophe (its release comes first). */
    if (cfg[id].tap == KC_QUOT) {
        return 0;
    }

    bool saw_trig = false;
    bool trig_open = false;
    bool non_press = false;
    bool non_released_before_trig = false;
    bool thumb = false;

    for (uint8_t i = 0; i < qn; i++) {
        if (!queue[i].pressed || same_pos(queue[i].pos, st[id].pos)) {
            continue;
        }
        /* v20: a soft press (inside prior-idle) is a tap on a non-thumb
         * press, unless a thumb went down first (Z, Lower, then 2). Else it
         * waits for the term or its own release. */
        if (queue[i].pos.row == 4 || queue[i].pos.row == 9) {
            thumb = true;
        } else if (st[id].soft && !thumb) {
            return -1;
        }
        bool released = false;
        for (uint8_t j = i + 1; j < qn; j++) {
            if (!queue[j].pressed && same_pos(queue[j].pos, queue[i].pos)) {
                released = true;
                break;
            }
        }
        if (is_trigger(id, queue[i].pos)) {
            saw_trig = true;
            if (!released) {
                trig_open = true;
            }
        } else {
            /* A same-hand home-row mod that is still held does not end a
             * pending Nav: hold A, then Shift and Alt, then an arrow works
             * in either order. Any other same-hand key still makes A a tap
             * at once. */
            if (released || (uint8_t)(queue[i].keycode - TH_KC_LRING) > TH_KC_LIN - TH_KC_LRING) {
                non_press = true;
            }
            if (released && !saw_trig) {
                non_released_before_trig = true;
            }
        }
    }

    if (st[id].soft) {
        return 0;
    }
    if (!id && held < NAV_LATE_MS) {
        return 0;
    }
    uint8_t flags = cfg[id].flags;
    /* A (Nav) and the outer left pinky (Shift) hold on a trigger's press. */
    if ((flags & F_PRESS) && saw_trig) {
        return 1;
    }
    if (flags & F_POS) {
        if (!(flags & F_REL)) {
            if (non_press) {
                return -1;
            }
            if (saw_trig && !trig_open) {
                return 1;
            }
            return 0;
        }
        if (non_released_before_trig && !saw_trig) {
            return -1;
        }
        if (saw_trig && !trig_open) {
            return 1;
        }
        return 0;
    }
    if (saw_trig && !trig_open) {
        return 1;
    }
    return 0;
}

/* Captured at the press, so a queued key keeps the prior-idle / quick-tap
 * decision even if it is dispatched after the window has elapsed. */
static bool should_force(uint8_t id) {
    bool quick = st[id].was_tap && cfg[id].quick && timer_elapsed(st[id].t0) < cfg[id].quick;
    bool idle  = cfg[id].prior && have_typing && timer_elapsed(last_typing) < cfg[id].prior;
    return quick || idle;
}

static void begin_th(uint8_t id, keypos_t pos, uint16_t time, bool force) {
    th_state_t *s = &st[id];
    if (!force) {
        force = should_force(id);
    }
    s->t0   = time ? time : (timer_read() | 1);
    s->pos  = pos;
    s->down = true;
#ifdef TOTEM_LAYOUT_CURRENT
    s->lower = layer_switch_get_layer(pos) == L_LOWER;
#endif
    /* v20: Z, Q and A wait for the term instead of a held letter. */
    s->soft  = force && (cfg[id].flags & F_SOFT);
    s->phase = PH_PENDING;
    {
        uint16_t tap = tap_keycode(id);
        /* Space/Lower and other non-letter hold-taps must end the guys+s/t
         * history on press. Otherwise T of "that" is processed while Space
         * is still pending and "guys that" becomes "gues that". */
        if (tap < KC_A || tap > KC_Z) {
            adaptive_clear_letter_hist();
        }
    }
    if (force && !s->soft) {
        emit_tap(id);
    }
}

static bool release_queued(keypos_t pos) {
    for (uint8_t i = 0; i < qn; i++) {
        if (!queue[i].pressed && same_pos(queue[i].pos, pos)) {
            return true;
        }
    }
    return false;
}

static void replay_record(qev_t *ev, uint16_t keycode, bool oneshot_tap) {
    keyrecord_t rec = {0};
    rec.event.pressed = ev->pressed;
    rec.event.key     = ev->pos;
    rec.event.time    = ev->time;
    rec.keycode       = keycode;
    /* Layer-tap and mod-tap thumbs reach the queue after QMK's tapping
     * engine has already decided tap or hold, so replay that decision.
     * Without it a queued Space only toggled Lower and never typed. */
    if (keycode == ev->keycode) {
        rec.tap = ev->tap;
    }
    /* A finished tap of OSM should stick. A key that is still held is a
     * real modifier until its later release. */
    if (oneshot_tap) {
        rec.tap.count = 1;
    }
    process_record(&rec);
}

static void dispatch(qev_t ev) {
    /* Queued presses were not decided yet, so they see the layer a hold
     * just turned on. A hold-tap that is already pending keeps the id it
     * had when it was pressed. */
    if (ev.pressed) {
        uint16_t now = keymap_key_to_keycode(layer_switch_get_layer(ev.pos), ev.pos);
        if (is_th(now)) {
            /* v15: the layer changed while this press was queued (Nav off,
             * so Nav Alt became hold-tap R). QMK will still send the
             * release as the old keycode, so cache the new one or the R
             * it types stays down. */
            if (now != ev.keycode) {
                cache_set(ev.pos, now);
            }
            bool force = is_th(ev.keycode) && now == ev.keycode && ev.force_tap;
            begin_th(th_id(now), ev.pos, ev.time, force);
            return;
        }
        cache_set(ev.pos, now);
        bool sticky = now >= QK_ONE_SHOT_MOD && now <= QK_ONE_SHOT_MOD_MAX && release_queued(ev.pos);
        replay_record(&ev, now, sticky);
        return;
    }

    /* Same rule as a live release: what the press was sent as wins. Taken
     * first, so a cached entry can't outlive its key and later capture a
     * home-row mod's release (a stuck mod). */
    uint16_t keycode = cache_take(ev.pos);
    if (!keycode) {
        keycode = ev.keycode;
    }
    if (is_th(keycode)) {
        uint8_t id = th_id(keycode);
        if (st[id].phase != PH_IDLE && same_pos(st[id].pos, ev.pos)) {
            release_th(id);
            return;
        }
    }
    bool sticky = keycode >= QK_ONE_SHOT_MOD && keycode <= QK_ONE_SHOT_MOD_MAX;
    replay_record(&ev, keycode, sticky);
}

static void enqueue(uint16_t keycode, keyrecord_t *record) {
    if (qn >= QMAX) {
        bool was = pumping;
        pumping  = true;
        for (uint8_t id = 0; id < TH_COUNT; id++) {
            if (st[id].phase == PH_PENDING) {
                apply_hold(id);
            }
        }
        while (qn) {
            qev_t ev = queue[0];
            q_remove(0);
            dispatch(ev);
        }
        pumping = was;
    }
    if (qn >= QMAX) {
        return;
    }
    queue[qn].pos       = record->event.key;
    queue[qn].keycode   = keycode;
    queue[qn].time      = record->event.time ? record->event.time : 1;
    queue[qn].pressed   = record->event.pressed;
    queue[qn].tap       = record->tap;
    queue[qn].force_tap = record->event.pressed && is_th(keycode) && should_force(th_id(keycode));
    qn++;
}

static void pump(void) {
    if (pumping) {
        return;
    }
    pumping = true;
    /* Decide first even with an empty queue, so the term can expire. */
    for (;;) {
        for (uint8_t id = 0; id < TH_COUNT; id++) {
            if (st[id].phase != PH_PENDING) {
                continue;
            }
            int decision = decide(id);
            if (!decision) {
                continue;
            }
            int rel = find_release(id);
            if (rel >= 0) {
                st[id].down = false;
                q_remove(rel);
            }
            if (decision < 0) {
                emit_tap(id);
            } else {
                apply_hold(id);
            }
        }
        if (any_pending() || !qn) {
            break;
        }
        qev_t ev = queue[0];
        q_remove(0);
        dispatch(ev);
    }
    pumping = false;
}

/* Safety net: 100 ms after every key is up, clear what is still held:
 * mods, keys, mouse buttons, held hold-taps and the release cache. One-shot
 * mods (one-shot Shift) and the latched Nav layer are kept. */
static uint16_t all_up_t;
static bool     cleaned;

static void all_up_check(void) {
    bool up = !any_pending() && !qn;
    for (uint8_t r = 0; up && r < MATRIX_ROWS; r++) {
        if (matrix_get_row(r)) {
            up = false;
        }
    }
    if (!up) {
        all_up_t = timer_read();
        cleaned  = false;
        return;
    }
    if (cleaned || timer_elapsed(all_up_t) < 100) {
        return;
    }
    cleaned = true;
    for (uint8_t id = 0; id < TH_COUNT; id++) {
        if (st[id].phase == PH_HOLDING && cfg[id].layer != NO_LAYER) {
            layer_off(cfg[id].layer);
        }
        st[id].phase = PH_IDLE;
    }
    memset(sent, 0, sizeof(sent));
    clear_keyboard();
}

void hold_tap_task(void) {
    if (any_pending() || qn) {
        pump();
    }
    all_up_check();
    if (st[bspc_id].phase == PH_HOLDING && (int16_t)(timer_read() - bspc_next) >= 0) {
        tap_code(KC_BSPC);
        bspc_next += BSPC_REP_MS;
    }
}

/* For the I+O Backspace combo. A Backspace does not count, so repeated
 * I+O taps keep deleting. */
bool hold_tap_typed_within(uint16_t ms) {
    return !last_bspc && timer_elapsed(last_typing) < ms;
}

bool hold_tap_process(uint16_t keycode, keyrecord_t *record) {
    /* Another key stops the Backspace repeat, as the host's repeat would. */
    if (st[bspc_id].phase == PH_HOLDING && record->event.pressed) {
        st[bspc_id].phase = PH_GHOST;
    }
    if (pumping) {
        return false;
    }

    /* A press replayed from the queue is cached with the keycode of the
     * layer it was dispatched on (Nav Down on the E key). QMK's own layer
     * cache still says hold-tap E for the release, so take the cached
     * keycode for the checks below too. Before v10 only record->keycode
     * was changed: the release went to the idle E hold-tap and was
     * dropped, Down stayed registered and the host kept repeating it. */
    if (!record->event.pressed) {
        uint16_t cached = cache_take(record->event.key);
        if (cached) {
            record->keycode = cached;
            keycode         = cached;
        }
    }

    if (any_pending() || qn) {
        enqueue(keycode, record);
        pump();
        return true;
    }

    if (is_th(keycode)) {
        uint8_t id = th_id(keycode);
        if (record->event.pressed) {
            begin_th(id, record->event.key, record->event.time, false);
        } else {
            release_th(id);
        }
        return true;
    }
    return false;
}
