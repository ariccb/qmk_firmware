#pragma once

#include "quantum.h"

bool process_adaptive_key(uint16_t keycode, const keyrecord_t *record);
void adaptive_matrix_scan(void);
/* Clear the guys+s/t letter history (space, punctuation, non-letter hold-taps). */
void adaptive_clear_letter_hist(void);
