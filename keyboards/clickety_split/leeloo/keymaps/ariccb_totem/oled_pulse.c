// Compact OLED for the Pro Micro build (OLED=pulse).
//
// HELL0 NAVI needs about 43 KB of flash and the ATmega32u4 has 28 KB, and
// even QMK's OLED driver on its own does not fit next to this keymap. So this
// file talks to the SSD1306 directly over I2C with no frame buffer: every
// step writes only a small window, and everything is drawn with code (a
// 36-glyph font and two small sprites are the only bitmaps).
//
// The 128x32 panels sit upright on the Leeloo, so everything is drawn in
// portrait: 32 pixels wide, 128 tall, y = 0 at the top. Both ships fly up
// through a starfield that streams down past them, faster with typing speed;
// the streaks run the full height, behind the text too, with a dark outline
// round every letter so the words stay readable.
//   Left (USB) half: a flying saucer, then one word per line (5 characters
//     of 6 pixels fit across): base layout, held layer (inverted: LOWER,
//     NAV, RAISE, SYS), MAC/WIN, then CTL SFT ALT GUI CAPS (CMD and OPT on
//     Mac), inverted while on.
//   Right half: a rocket with a flickering exhaust pointing down, then WPM,
//     the number, and a bar that fills at 120 WPM.
//
// Words per minute are estimated on the left half, which sees every key on
// both halves, and reach the right half through QMK's split WPM sync.
// The work of one frame is split into small steps, one per housekeeping
// call, so no single call holds up the matrix scan for more than ~2 ms.
//
// The panel sleeps after 60 s without key activity on either half.

#include QMK_KEYBOARD_H
#include <string.h>
#include "features/hold_tap.h"
#include "features/os_mode.h"
#include "pulse_font.h"

// Which way is up, per half, in QMK's terms. 270 puts the top of the
// picture at the panel end where QMK's unrotated landscape text ends, away
// from the 0.91" module's pin header; on the Leeloo the header sits at the
// TRRS end, so the top is the USB end. HELL0 NAVI uses 270 too. 90 is the
// same turned 180 degrees. Both halves read upright at 270 on the board
// (90 on the right came out upside down). If a half comes out upside down,
// swap its value (or pass -DPULSE_ROTATION_LEFT=90 and so on).
#ifndef PULSE_ROTATION_LEFT
#    define PULSE_ROTATION_LEFT 270
#endif
#ifndef PULSE_ROTATION_RIGHT
#    define PULSE_ROTATION_RIGHT 270
#endif

#define OLED_ADDR (0x3C << 1)
#define OLED_SLEEP_MS 60000
#define FRAME_MS 50

static bool oled_ok;
static bool oled_lit;

#ifndef PULSE_SIM
// A few lines of bare TWI instead of QMK's i2c_master (about 250 bytes
// smaller). Every wait is bounded, so a missing or wedged panel costs one
// short stall and then the display code switches itself off.
static bool twi(uint8_t bits) {
    TWCR       = _BV(TWINT) | _BV(TWEN) | bits;
    uint16_t n = 0;
    while (!(TWCR & _BV(TWINT))) {
        if (!--n) return false;
    }
    return true;
}

static bool twi_byte(uint8_t b) {
    TWDR = b;
    return twi(0);
}

// One I2C write: ncmd command bytes (each behind a 0x80 control byte), then
// len data bytes read from data with the given stride (0 repeats one byte).
static void oled_xfer(const uint8_t *cmd, uint8_t ncmd, const uint8_t *data, uint8_t len, uint8_t stride) {
    if (!oled_ok) return;
    // 0x18: address sent and acknowledged.
    if (twi(_BV(TWSTA)) && twi_byte(OLED_ADDR) && (TWSR & 0xF8) == 0x18) {
        while (ncmd--) {
            twi_byte(0x80);
            twi_byte(*cmd++);
        }
        twi_byte(0x40);
        while (len--) {
            twi_byte(*data);
            data += stride;
        }
    } else {
        oled_ok = false;
    }
    TWCR      = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);
    uint8_t n = 0;
    while ((TWCR & _BV(TWSTO)) && --n) {
    }
}
#else
void oled_xfer(const uint8_t *cmd, uint8_t ncmd, const uint8_t *data, uint8_t len, uint8_t stride);
#endif

static void oled_cmd1(uint8_t cmd) {
    oled_xfer(&cmd, 1, NULL, 0, 0);
}

// The panel runs in vertical addressing mode, and one panel column is one
// portrait row: the data fills pages p0..p1 (x = 8 * p0 up to 8 * p1 + 7,
// bit 0 leftmost) of row y0, then the same pages of the next row, up to y1.
static void oled_draw(uint8_t y0, uint8_t y1, uint8_t p0, uint8_t p1, const uint8_t *data, uint8_t len, uint8_t stride) {
    const uint8_t win[] = {0x21, y0, y1, 0x22, p0, p1};
    oled_xfer(win, sizeof(win), data, len, stride);
}

// ------------------------------------------------------------------- text

// Five 6-pixel cells per word, from x = 1, so three-letter words are padded
// to sit centred (CAPS sits 3 pixels left of centre). Layers in
// totem_layers order, then a blank word.
static const char words[] PROGMEM = "CMKDHQWRTYCANRYLOWER NAV RAISE SYS      "
                                    " CTL  SFT  ALT  GUI  WIN  MAC CAPS  WPM  OPT  CMD ";
#define W_BLANK 7
#define W_CTL 8
#define W_WIN 12
#define W_MAC 13
#define W_CAPS 14
#define W_WPM 15
#define W_OPT 16
#define GLYPH_0 26

// -------------------------------------------------------------------- WPM

// rules.mk sets WPM_ENABLE and SPLIT_WPM_ENABLE without building QMK's
// wpm.c: these four functions stand in for it, so the right half gets the
// value over QMK's own split WPM transaction. QMK calls update_wpm on every
// press and decay_wpm on every scan, on the left half only for the first.
static uint8_t wpm;

uint8_t get_current_wpm(void) {
    return wpm;
}

void set_current_wpm(uint8_t value) {
    wpm = value;
}

// Not used: hold_tap.c replays queued presses, which would count twice.
void update_wpm(uint16_t keycode) {
    (void)keycode;
}

// Every matrix change (press or release, either half) moves QMK's activity
// timestamp. Every 250 ms the changes since the last tick become a rate
// (changes / 2 = presses, x 240 per minute, / 5 per word = changes x 24),
// averaged over about 2 s.
void decay_wpm(void) {
    static uint32_t seen;
    static uint16_t tick;
    static uint8_t  changes;
    if (!is_keyboard_master()) return;

    uint32_t t = last_matrix_activity_time();
    if (t != seen) {
        seen = t;
        changes++;
    }
    if (timer_elapsed(tick) < 250) return;
    tick = timer_read();

    uint16_t rate = changes * 24;
    changes       = 0;
    if (rate > 255) rate = 255;
    wpm = (7 * wpm + rate) / 8;
}

// ------------------------------------------------------------------- scene

#define STARS 10

typedef struct {
    uint8_t x, y, speed, len; // y is the bottom (leading) end of the streak
} star_t;
static star_t  stars[STARS];
static uint8_t rng = 0x5A;
static uint8_t frame;

__attribute__((noinline)) static uint8_t rand8(void) {
    // 8-bit xorshift, period 255.
    rng ^= rng << 3;
    rng ^= rng >> 5;
    rng ^= rng << 1;
    return rng;
}

// The ship sits in a box in the middle two pages (x = 8..23) of the sky,
// redrawn whole every frame. Stars that cross the box are drawn into it.
#define BOX_X0 8
#define BOX_H 36
#define BOX_Y0(left) ((left) ? 14 : 26)
// Text from row 56 (left) or 101 (right) to the bottom; stars fall through
// all 128 rows.
#define TEXT_Y0(left) ((left) ? 56 : 101)

static uint8_t box_y0, text_y0;

// A star is a vertical streak in one column. Two stars in the same byte can
// blank each other for a frame, which reads as twinkling. One that touches
// the ship box is left to draw_ship, and the part in the text lines to them.
static void streak(const star_t *s, uint8_t bit) {
    // move_star keeps y inside the panel.
    uint8_t y1 = s->y, y0 = y1 >= s->len ? y1 - s->len + 1 : 0;
    if (y1 >= text_y0) y1 = text_y0 - 1;
    if (y0 > y1) return;
    if ((uint8_t)(s->x - BOX_X0) < 16) {
        if (y1 >= box_y0 && y0 < box_y0 + BOX_H) return;
    }
    uint8_t page = s->x >> 3;
    oled_draw(y0, y1, page, page, &bit, y1 - y0 + 1, 0);
}

__attribute__((noinline)) static void move_star(star_t *s) {
    if (s->len) streak(s, 0);
    // Depth 1-3, up to five times faster at 128 WPM: warp streaks.
    uint16_t step = s->speed + (s->speed * wpm >> 5);
    if (step > 15) step = 15;
    s->y += step;
    if (s->y >= 128 || !s->speed) {
        // Respawn at the top in a random column and depth.
        uint8_t r = rand8();
        s->x      = rand8() & 31;
        s->y      = r & 7;
        s->speed  = 1 + (r >> 7) + ((r >> 6) & 1);
    }
    s->len = step;
    streak(s, 1 << (s->x & 7));
}

// Row masks across the 16-pixel box, bit 0 leftmost, top row first.
// Pointing up. Rocket, 12 x 18 in box columns 2-13: pointed nose,
// porthole, swept fins.
static const uint16_t rocket[] PROGMEM = {0x0100, 0x0180, 0x0180, 0x03C0, 0x03C0, 0x0420, 0x0420, 0x05A0, 0x05A0, 0x0660, 0x07E0, 0x07E0, 0x07E0, 0x0FF0, 0x0C30, 0x1FF8, 0x3BDC, 0x2184};
// Saucer, 16 x 8: glass dome, wide disc (row 5 carries the running lights), legs.
static const uint16_t saucer[] PROGMEM = {0x03C0, 0x05A0, 0x0810, 0x3FFC, 0x7FFE, 0xFFFF, 0x7FFE, 0x0C18};

// Exhaust drawn downwards from row y, centred on box columns 7 and 8. Each
// row is an outer outline of half-width h (columns 8 - h and 7 + h); where
// h is 2 or more a hot core fills columns 7 and 8, with a dark band between
// where h is 3. h tapers towards the tip and flickers at random every
// frame. (The sparks below it were cut in v8 for flash.)
static const uint16_t flame_edge[] PROGMEM = {0x0180, 0x0240, 0x0420};

static void exhaust(uint16_t *row, uint8_t y, uint8_t len, uint8_t hmax) {
    len += rand8() & 1;
    uint8_t core = len - len / 3; // the core runs the first two thirds
    for (uint8_t d = 0; d < len && y + d < BOX_H; d++) {
        uint8_t r = rand8();
        uint8_t h = hmax - (uint8_t)(d * hmax) / (uint8_t)(len + 1);
        // Narrow at the nozzle, and a random flicker.
        if (h > 1 && (!d || !(r & 3))) h--;
        // One row in four loses its outline.
        uint16_t m = r & 0x30 ? pgm_read_word(&flame_edge[h - 1]) : 0;
        if (h > 1 && d < core) m |= 0x0180;
        row[y + d] |= m;
    }
}

static void draw_ship(bool left) {
    uint16_t row[BOX_H];
    memset(row, 0, sizeof(row));
    // Stars passing behind the ship (y wraps past 0 to out of range).
    for (const star_t *s = stars; s < stars + STARS; s++) {
        uint8_t x = s->x - BOX_X0, y = s->y - box_y0;
        if (x >= 16) continue;
        for (uint8_t k = s->len; k; k--, y--) {
            if (y < BOX_H) row[y] |= 1u << x;
        }
    }
    const uint16_t *sprite = left ? saucer : rocket;
    uint8_t         h = left ? sizeof(saucer) / 2 : sizeof(rocket) / 2;
    uint8_t         top, len;
    if (left) {
        // Bobs one pixel; faster while typing.
        top = 3 + ((frame >> (wpm > 20 ? 2 : 3)) & 1);
        len = wpm ? 2 + wpm / 12 : 0;
    } else {
        // The rocket's shake at speed was cut in v10 for flash.
        top = 2;
        len = 3 + wpm / 8;
    }
    if (len > 14) len = 14;
    for (uint8_t r = 0; r < h; r++) {
        // The saucer's chasing lights were cut in v8 for flash.
        row[top + r] |= pgm_read_word(&sprite[r]);
    }
    if (len) exhaust(row, top + h, len, left ? 2 : 3);
    oled_draw(box_y0, box_y0 + BOX_H - 1, 1, 2, (const uint8_t *)row, sizeof(row), 1);
}

// ------------------------------------------------------------------- text

// Text sits in lines of 9 rows across the full width, 9 rows apart from
// text_y0 down to the bottom; a row is 32 bits, bit x is pixel x. Every
// line is redrawn each frame with the stars that cross it, so the streaks
// carry on behind the words: a star pixel is dropped within one pixel of a
// letter, which leaves a dark outline round every letter. Row 0 is the gap
// between lines; on an inverted line rows 1-8 are the bar and the stars
// show dark on it. t[-1] and t[9] must be readable and zero.
__attribute__((noinline)) static void send_line(uint8_t y, const uint32_t *t, bool inv) {
    uint32_t out[9];
    memset(out, 0, sizeof(out));
    for (const star_t *s = stars; s < stars + STARS; s++) {
        uint8_t r = s->y - y, bit = 1 << (s->x & 7);
        for (uint8_t k = s->len; k; k--, r--) {
            if (r < 9) ((uint8_t *)out)[4 * r + (s->x >> 3)] |= bit;
        }
    }
    for (uint8_t r = 0; r < 9; r++) {
        uint32_t u = t[r - 1] | t[r] | t[r + 1];
        u |= u << 1 | u >> 1;
        uint32_t v = t[r] | (out[r] & ~u);
        if (inv && r) v = ~v;
        out[r] = v;
    }
    oled_draw(y, y + 8, 0, 3, (const uint8_t *)out, sizeof(out), 1);
}

// Five glyph cells of 6 pixels from x = 1 (0-25 are A-Z, 26-35 are 0-9,
// anything else is blank), glyph rows in line rows 1-7.
__attribute__((noinline)) static void text_line(uint8_t y, const uint8_t *chars, bool inv) {
    uint32_t t[11];
    memset(t, 0, sizeof(t));
    for (uint8_t i = 0, x = 1; i < 5; i++, x += 6) {
        uint8_t c = chars[i];
        if (c >= 36) continue;
        uint8_t *p = (uint8_t *)&t[2] + (x >> 3);
        for (uint8_t r = 0; r < 7; r++, p += 4) {
            uint16_t w = pgm_read_byte(&pulse_font[c * 7 + r]) << (x & 7);
            p[0] |= w;
            p[1] |= w >> 8;
        }
    }
    send_line(y, t + 1, inv);
}

// A word from the table above.
static void word_line(uint8_t y, uint8_t w, bool inv) {
    uint8_t chars[5];
    for (uint8_t i = 0; i < 5; i++) {
        chars[i] = pgm_read_byte(&words[5 * w + i]) - 'A';
    }
    text_line(y, chars, inv);
}

// Left half, one line per call: base layout, held layer, OS, then Ctrl,
// Shift, Alt, GUI, Caps.
__attribute__((noinline)) static void render_text(uint8_t line) {
    uint8_t mods = get_mods() | get_oneshot_mods();
    mods         = (mods | mods >> 4) & 0x0F; // left and right mods together
    bool    mac  = is_mac();
    uint8_t w;
    bool    inv = false;
    if (line == 0) {
        w = get_highest_layer(default_layer_state);
    } else if (line == 1) {
        w = get_highest_layer(layer_state);
        if (w <= L_CANARY) w = W_BLANK;
        inv = w != W_BLANK;
    } else if (line == 2) {
        w = mac ? W_MAC : W_WIN;
    } else if (line < 7) {
        uint8_t i = line - 3;
        w         = W_CTL + i;
        // Alt and GUI read OPT and CMD on a Mac.
        if (mac && i >= 2) w = W_OPT + i - 2;
        inv = mods >> i & 1;
    } else {
        w   = W_CAPS;
        inv = is_caps_word_on();
    }
    word_line(text_y0 + 9 * line, w, inv);
}

// Right half, one line per call: "WPM", the number, and a bar that fills
// at 120 WPM over a dotted track.
static void render_wpm(uint8_t line) {
    uint8_t y = text_y0 + 9 * line;
    if (line == 0) {
        word_line(y, W_WPM, false);
    } else if (line == 1) {
        uint8_t chars[5] = {0xFF, GLYPH_0 + wpm / 100, GLYPH_0 + wpm / 10 % 10, GLYPH_0 + wpm % 10, 0xFF};
        text_line(y, chars, false);
    } else {
        // Rows 2-4, x = 1..30 filled up to bar, dots every third pixel past it.
        uint8_t  bar = wpm > 120 ? 30 : wpm / 4;
        uint32_t m   = ((1UL << bar) - 1) << 1;
        uint32_t t[11] = {0, 0, 0, m, m | 0x12492492UL, m};
        send_line(y, t + 1, false);
    }
}

// ------------------------------------------------------------------- setup

void keyboard_post_init_user(void) {
#ifndef PULSE_SIM
    TWSR = 0;
    TWBR = ((F_CPU / 400000UL) - 16) / 2; // 400 kHz
#endif
    oled_ok  = true;
    oled_lit = true;
    bool left = is_keyboard_master();
    box_y0    = BOX_Y0(left);
    text_y0   = TEXT_Y0(left);
    // QMK's SSD1306 128x32 setup, display on, but with vertical addressing
    // (0x20 0x01). The panel columns become portrait rows, a transpose; one
    // flip of segment remap (0xA0/0xA1) or COM scan (0xC0/0xC8) makes that
    // a quarter turn, and flipping both turns it 180 degrees.
    static const uint8_t setup[] PROGMEM = {0xAE, 0xD5, 0x80, 0xA8, 0x1F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x01, 0xDA, 0x02, 0x81, 0xFF, 0xD9, 0xF1, 0xDB, 0x20, 0xA4, 0xA6, 0x2E, 0xA0, 0xC8, 0xAF};
    uint8_t              buf[sizeof(setup)];
    memcpy_P(buf, setup, sizeof(setup));
    if ((left ? PULSE_ROTATION_LEFT : PULSE_ROTATION_RIGHT) == 90) {
        buf[sizeof(setup) - 3] = 0xA1;
        buf[sizeof(setup) - 2] = 0xC0;
    }
    oled_xfer(buf, sizeof(setup), NULL, 0, 0);
    // Clear the panel's RAM, which powers up with noise.
    const uint8_t zero = 0;
    for (uint8_t page = 0; page < 4; page++) {
        oled_draw(0, 127, page, page, &zero, 128, 0);
    }
}

// One step per call: each star, then the ship, then the text lines.
void housekeeping_task_user(void) {
    static uint16_t last;
    static uint32_t typed;
    static uint8_t  step;
    if (!oled_ok) return;
    bool left = is_keyboard_master();

    if (!step) {
        if (timer_elapsed(last) < FRAME_MS) return;
        last = timer_read();
        frame++;
        // The right half sees only its own keys, so the synced WPM keeps
        // it awake while the left half is typing.
        if (wpm) typed = timer_read32();
        bool awake = last_input_activity_elapsed() < OLED_SLEEP_MS || timer_elapsed32(typed) < OLED_SLEEP_MS;
        if (awake != oled_lit) {
            oled_lit = awake;
            oled_cmd1(awake ? 0xAF : 0xAE);
        }
        if (!awake) return;
    }

    uint8_t nstars = left ? 6 : STARS;
    if (step < nstars) {
        move_star(&stars[step]);
    } else if (step == nstars) {
        draw_ship(left);
    } else if (left) {
        render_text(step - nstars - 1);
        if (step == nstars + 8) step = 0xFF;
    } else {
        render_wpm(step - nstars - 1);
        if (step == nstars + 3) step = 0xFF;
    }
    step++;
}
