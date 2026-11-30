# ariccb_totem

Firmware size (v18, Pro Micro): 28652 / 28672 bytes (20 free) with `OLED=pulse`, 25438 without OLED.

Totem layout on the Leeloo, so the Totem can be practiced before it arrives.
Source is `ariccb/zmk-config-totem` master (Colemak port and the Raise
mouse/media update). The original `ariccb` keymap is not used by this folder.

Blank cells are `KC_NO` on every layer. The 3x5 blocks sit on the inner
columns. The outer pinkies are the outer column of the home row, and since v14
the outer key of the bottom row below each one is a copy of it.
The three Totem thumbs are the three innermost thumb keys on each side.

```
Colemak (default). QWERTY and Canary keep the same thumbs and pinkies.
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    | Q  | W  | F  | P  | B  |                  | J  | L  | U  | Y  | ;  |    |
|    | A  | R  | S  | T  | G  |                  | M  | N  | E  | I  | O  |    |
|Esc | Z  | X  | C  | D  | V  | Num |    | Sym | K  | H  | ,  | .  | /  |Bspc|
|Sft |    |    |    |    |    | Spc |    | Ent |    |    |    |    |    |Hypr|
'------------------------------------------------'      '------------------------------------------------'
                    |    |    | Sft | Nav |    | Adj | Del |    |    |
                    |    |    |  *  | Tab |    |Bspc |     |    |    |
                    '---------------------'    '---------------------'
Hold: A=Nav, R=Alt, S=Shift, T=Ctrl, G=Cmd, M=Cmd, N=Ctrl, E=Shift, I=Alt.
Z=Hyper (Cmd+Ctrl+Alt+Shift), Q=Cmd+Ctrl+Alt, outer left pinky Esc=Shift.
O has no mod. * is a one-shot Shift.
```

```
Num (left inner thumb). Home row is transparent, so the mods still chord.
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    |WhUp| Mb2|MsUp| Mb1| Mb3|                  | 7  | 8  | 9  |  - |  / |    |
|    |    |    |    |    |    |                  | 4  | 5  | 6  |  * |  = |    |
|WhDn|MsLf|MsDn|MsRt|    |    |     |    | Ent | 1  | 2  | 3  | .  | 0  |  + |
'------------------------------------------------'      '------------------------------------------------'
                    |    |    |     |     |    |Bspc | Del |    |    |
                    '---------------------'    '---------------------'
```

```
Nav (left home pinky, or the middle left thumb).
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    | F1 | F2 | F3 | F4 | F5 |                  |Ctl+|Home| Up | End|Nav |    |
|    | F6 | F7 | F8 | F9 | F10|                  |C-STb|Lf| Dn | Rt |C-Tb|    |
|    | F11| F12| Z- | Z+ | Z0 | Spc |    | Ent |CtlTb|PgUp|Cur+|PgDn|Fwd |Cmd*|
'------------------------------------------------'      '------------------------------------------------'
                    |    |    |     |     |    |Bspc | Del |    |    |
                    '---------------------'    '---------------------'
Ctl+ is Ctrl+PgUp (Win+PgUp in Windows mode). Z-/Z+/Z0 follow Cmd/Ctrl.
Cmd* is a sticky Cmd, which becomes Ctrl in Windows mode.
```

```
Sym (right inner thumb).
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    | {  | }  | <  | >  | |  |                  |Vol+|Mute|Mic |Ply |Next|    |
|    | (  | )  | [  | ]  | \  |                  |    |    |    |    |    |    |
| =  | +  | -  | _  | *  | /  |     |    |     |Vol-|Wrd |Part|Line|Back|Fwd |
'------------------------------------------------'      '------------------------------------------------'
                    |    |    |     |     |    |Bspc | Del |    |    |
                    '---------------------'    '---------------------'
```

```
Adjust (middle right thumb).
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    |Rbt |    |    |    |    |                  |Col |Qwe |Can | () |Adj |    |
|    |Boot|    |    |    |    |                  |Num |Nav |Sym | `  |Slp |    |
|    |    |Bri+|Bri-|Rpt |Caps| Spc |    | Ent |Ins |Psc | => | [] |Caps|    |
'------------------------------------------------'      '------------------------------------------------'
                    |    |    |     | Tab |    |     | Del |    |    |
                    '---------------------'    '---------------------'
Col / Qwe / Can are saved in EEPROM. Shift changes () to <>, [] to {},
and => to the long arrow snippet.
```

```
System, while both inner thumbs are held.
.------------------------------------------------.      .------------------------------------------------.
|    |    |    |    |    |    |                  |    |    |    |    |    |    |
|    |Mac |Win |    |    |    |                  |    |Save|Find|    |    |    |
|    |Boot|Rbt |    |    |    |                  |    |    |    |    |Slp |    |
|    |    |    |    |    |    | Num |    | Sym |    |    |    |    |    |    |
'------------------------------------------------'      '------------------------------------------------'
Mac is CG_NORM. Win is CG_SWAP. A cleared EEPROM boots into Windows.
```

Encoders: left knob is volume (clockwise quieter, same direction as the
stock Leeloo), right knob is mouse-wheel scroll. Those HID usages are the
same on Mac and Windows.

QMK 0.19.2 has no chordal hold and no flow tap, so home-row mods are a
small engine in this folder:

- Prior-idle, opposite-hand triggers, and balanced hold-on-release match
  the Totem's timeless mods. Two mods on one hand can be held together.
- Left pinky turns Nav on when the other hand presses, so an arrow repeats.
  The Totem's balanced `a_nav` would wait for that key to be released; the
  keymap comment asks for the press.
- Quick-tap windows are the Totem's 175 / 200 / 120 ms.
- Combo keys are delayed by up to 30 ms (v18; 35 ms for the outer-pinky pair, 70 ms for L+U+Y) before the hold-tap timer starts. While you are typing (a key in the last 150 ms) letter combo keys are not delayed at all. On the
  Pro Micro, L+U+Y is Num Lock. On the KB2040 it latches Nav.
- Bluetooth select, clear, next, previous, and the USB/BLE output toggle
  are `KC_NO`.
- One-shot Shift clears when the next key is pressed. ZMK also has
  quick-release.
- `TG()` stays on until it is toggled again. There is no 120 s layer-lock
  timeout, and QMK layers are not refcounted, so releasing a layer-tap can
  also clear a toggle of that same layer.
- Colemak / QWERTY / Canary are saved across reboot. ZMK `&to` is not.
- Adaptive keys are the 2025-07-24 set (sv to sc, pf to pt, fw to fs, and
  the rest in `features/adaptive_keys.def`), 350 ms, suppressed by Ctrl,
  Alt, or Cmd. The QMK engine clears Shift while it substitutes; ZMK does
  not. Key repeat remembers the last unsubstituted basic key.
- Paste-without-formatting is Cmd/Ctrl+Shift+V only.
- Cmd-Tab follows the Ctrl/Cmd swap, so Windows mode sends Ctrl-Tab.
  Ctrl-Tab sends Win-Tab. There is no Alt-Tab app switcher.

## KB2040

The Pro Micro build above is unchanged. KB2040 controllers use a separate image. Put them in the Pro Micro sockets face-down, the same orientation as the Pro Micros.

```
qmk compile -kb clickety_split/leeloo -km ariccb_totem -e CONVERT_TO=kb2040
```

Flash `clickety_split_leeloo_rev1_ariccb_totem_kb2040.uf2` to both halves. One file covers both. USB makes that half the left (`MASTER_LEFT`); the other half is the right and uses the single TRRS data wire. Do not mix a Pro Micro half with a KB2040 half.

This image enables the 128x32 OLEDs with the HELL0 NAVI animation by Nicolas Druoton (druotoni), the same port as the daily `ariccb` KB2040 build. One UF2 covers both halves. The left half (USB, `MASTER_LEFT`) shows the scope: burst, WPM, and a three-letter layer name (`COL`, `QWE`, `CAN`, `LOW`, `NAV`, `RSE`, `SYS`). Colemak, QWERTY, and Canary close the frame. Lower, Nav, Raise, and System open it. The right half shows the ring for the last basic key. Each half draws its own screen, and the USB half sends the keycode across the TRRS link, so both halves need this UF2. On power-up each screen plays the boot sequence. After a few seconds idle the art glitches, then the panel turns off until the next key. Settings live in RP2040 flash instead of EEPROM and start empty, so a new controller boots in Windows mode. Mac and Windows are still the System-layer keys, and they persist across reboot.

The KB2040 image is not the diagram above. It follows current Totem: Lower, Raise, and System (on only while Lower and Raise are both held). Layer keys are momentary. The encoders are the key beside V and the outermost right thumb; those positions are blank. The key beside K types Enter on every layer. Bluetooth, the USB/BLE toggle, and the XIAO LED are not on this board.

### v18 changes

- Letter combos misfired on rolls (e then i often gave `=`). Every combo except the outer-pinky Caps Word pair and L+U+Y now has three checks:
  - 30 ms press window (was 50 ms; I+O was 35 ms).
  - 150 ms without typing first, the rule I+O already had. A Backspace still does not count as typing (v12), so I+O can be tapped again and again, and a combo right after Backspace still works.
  - Both keys must be held together for 45 ms (`COMBO_MUST_HOLD_PER_COMBO`, `COMBO_HOLD_TERM 45`). If either key is let go sooner it was a roll and the letters are typed. I+O is left out of this, so its Backspace starts at once.
- Press order is free (QMK's `COMBO_MUST_PRESS_IN_ORDER` is not set), so I+E works like E+I.
- The cost: a deliberate chord fires 45 ms after the second key goes down, and a very quick chord (both keys down under 45 ms) types the letters. The terminal combos on Lower (L+U, J+L, U+`'`) get the same rules, so fast 78 / *7 / 8/ number rolls no longer fire them.
- Flash: 28652 / 28672 bytes (20 free) with OLED. Nothing else was cut.
- ZMK (Totem): 30 ms and 150 ms prior idle on the same combos. ZMK has no must-hold option, so on the Totem a roll inside 30 ms after a 150 ms pause can still fire. Kanata is unchanged.

### v17 changes

- Base, QWERTY and Canary: the right outer pinky (home row) and its bottom-row copy are plain Backspace, with no hold, so the host repeats them at once. They were `'` on tap and Backspace on a 200 ms hold.
- The bottom-row key under O is plain `'` with no hold (Shift+tap is `"`). It was `/` with the Cmd+Alt hold (v15-v16).
- The right inner thumb is `/` again, tap `/` and hold Cmd+Alt (Ctrl+Alt in Windows mode), the v13-v14 thumb mod-tap (`TH_SLSH`, 200 ms tapping term, no hold-on-other-key). It was plain Backspace (v15-v16). A tapped `/` counts as typing for the home-row-mod and I+O pause checks. The `TH_KC_SLSH` hold-tap id is removed.
- Raise, Nav and System leave the right inner thumb transparent, so it is `/` with the Cmd+Alt hold there too. The System right outer keys fall through to Backspace.
- Combos keep their key positions: `.` + `'` is `?`, U + `'` (Lower) is next terminal, H + `,` is still `"`. Esc + Backspace (the outer pinkies, either row, 35 ms) toggles Caps Word. Because Backspace is now a combo key, its press waits up to 35 ms before it is sent, and a very fast Esc/Shift then Backspace inside 35 ms toggles Caps Word instead.
- Nav: the right outer keys stay Backspace. The key under O is explicit there (Next tab on the home row, Forward on the bottom row).
- ZMK (Totem) has the same changes. Kanata is unchanged.

### v16 changes

- System: Boot (`QK_BOOT`) moved from the home-row outer left key down to the outer bottom-row left key (the Totem's outer key, the v14 copy spot). The home-row outer left key is now blank (`KC_NO`) on System, not fall-through, so Esc/Shift cannot fire there and Boot stays on one key. The right side has no Boot or similar key: both right outer keys still fall through to `'`/Backspace.
- Layout PDF/PNG: the home-row outer keys are hidden on every layer so the diagram matches the Totem. The firmware keeps them, and they still copy the bottom-row outer keys (except Boot, which is bottom-row only). A footer note says so.
- ZMK and Kanata are unchanged in v16 (the Totem has only the one outer key, and its Boot was already there).

### v15 changes

- Base, QWERTY and Canary: the right inner thumb is plain Backspace (no hold, so the host repeats it at once). `/` moved back under O with the Cmd+Alt hold (Ctrl+Alt in Windows mode). It is a hold-tap id (`TH_KC_SLSH`) with the Z/Q timing, because it is a bottom-row pinky key: typed within 200 ms of another key it is always `/`, otherwise it holds when a left-hand key or any thumb is pressed and released while it is down, or after 320 ms alone. Shift+tap is still `?`. The `.` + `/` (`?`) and U + `/` combos keep their positions.
- Nav: the right outer pinky (the `'` key) and its bottom-row copy are Backspace (both were blank). The right thumbs fall through to base (Backspace, Space/Lower, Delete/Raise). They were Enter, Backspace and period, so Nav loses its thumb Enter (the Leeloo's inner Enter key beside K still works) and its period.
- System: Sleep moved to Z (it was on O, and Z was blank). O is blank now.
- Raise leaves the right inner thumb transparent, so it is Backspace there too now (it was `/` with the Cmd+Alt hold).
- ZMK (Totem) has the same changes. Kanata: the MacBook's `[` and `]` keys are Backspace and the Navigation `'` key is Backspace.
- I+O Backspace works on every layer (it was base layouts only). The combo still matches the physical keys, waits 35 ms and needs a 150 ms pause in typing. On other layers the keys under I and O wait those 35 ms too, then act as normal. Lower: a fast `6` + `+` together after a pause gives Backspace.
- Home-row mods + thumbs: every thumb now counts as the other hand for the mods (both hands, all layers), so hold Alt and tap Enter is Alt+Enter, Cmd+Backspace works, and so on. Before v15 a left mod pressed with a left thumb (or a right mod with a right thumb) inside the tapping term was always a tap, e.g. r then Enter. The thumb must still be released while the mod is held, so a letter rolled into Space stays a letter. A/Nav is not changed.
- Fix: a key pressed while Nav was ending (A released, the press still queued) could become a letter hold-tap but its release was sent to the Nav key, so the letter stuck down. The release now follows the key the press became.

### v14 changes

- The outer bottom-row keys (under the outer pinkies) now copy the outer home-row keys, because on the Leeloo that spot matches where the Totem's outer keys are. Before v14 both were blank (`KC_NO`) on every built layer, so nothing was replaced.
  - Base, QWERTY and Canary: left taps Esc and holds Shift, right taps `'` and holds Backspace (repeats from 0.75 s). They are new hold-tap ids (`TH_KC_HESC2`, `TH_KC_HBSP2`) with the same settings as the home-row keys, so each key has its own state.
  - Lower: `|` on the left and `-` on the right.
  - Nav: left falls through to Esc/Shift, as on the home row. Right stays blank.
  - Raise: right is Forward (as on the home row). Left stays blank.
  - System: right falls through to `'`/Backspace. Left stays blank on purpose: Boot is not copied, so it stays on one key and is harder to hit by mistake. (v16: Boot moved to this bottom-row key, and the home-row key above is blank.)
- Both new keys together toggle Caps Word (35 ms), like the two home-row outer pinkies.
- When two held keys share a mod (the two Esc/Shift keys), releasing one keeps the mod on while the other is still held. The Backspace repeat follows whichever `'` key was held last, and any other key press stops it. The 100 ms all-keys-up safety net covers the new ids.
- ZMK and Kanata are unchanged in v14.

### v13 changes

- The base key under O (bottom row, outer column, where `/` was) is plain Backspace with no hold, so the host repeats it when held. Same key in QWERTY and Canary.
- `/` moved to the base right inner thumb (Backspace in v12). Tap is `/`, Shift+tap is `?` (one-shot Shift or the left S/Shift hold), and holding it 200 ms is Cmd+Alt (Ctrl+Alt in Windows mode, through the usual Cmd/Ctrl swap). It uses the same timing as the other thumb mod-taps: a 200 ms tapping term and no hold-on-other-key, so a / rolled into the next letter stays a tap. A tapped / counts as typing for the home-row-mod and I+O pause checks, as the old `/` key did.
- The Tab thumb now holds plain Alt (was Cmd+Alt). Alt is not swapped in Windows mode.
- The `.` + `/` (`?`) and U + `/` (next terminal, on Lower) combos keep their key positions, so they now use the Backspace key under O.
- The E then `/` adaptive key (E/ to E,) is removed: with `/` on the thumb it would turn a typed e/ (home/, use/) into e,.
- Raise leaves the right inner thumb transparent, so on Raise it is now `/` with the Cmd+Alt hold (it was Backspace in v12). Raise's middle thumb is still Backspace. Lower keeps grave there, Nav keeps Enter. The key under O is explicit on Lower (`/`), Nav (Forward), Raise and System (blank), so none of them change.

### v12 changes

- Base right inner thumb (the key right of the Tab thumb, where grave was) is Backspace: a plain key, so the host repeats it when held. Raise leaves that thumb transparent, so it is Backspace there too (it was grave).
- Lower swaps grave and tilde: grave is the right inner thumb (was `~`), and `~` is the outer left thumb (was grave).
- I+O Backspace combo: repeated taps work. The combo only fires 150 ms after the last typed key, and in v11 the combo's own Backspace counted as a typed key, so a second I+O within 150 ms was blocked and typed "io". Now a Backspace (from the combo, the thumb, or the pinky hold) does not start that 150 ms wait. After any letter it still applies, so "ion", "action" and "radio" stay letters.
- Everything from v11 is kept, including the stuck-mod safety net.

### v11 changes

- Left outer pinky: tap Esc, hold Shift (was Hyper). The Shift comes on as soon as another key is pressed while it is down (no prior-idle, so it also works mid-word), or after 200 ms alone (Shift+click). A quick Esc tap still sends Esc. Rolling Esc into a letter faster than you release Esc gives the Shifted letter.
- Z: tap z, hold Hyper (Cmd+Ctrl+Alt+Shift). Q: tap q, hold Cmd+Ctrl+Alt. Both use the strict Cmd timing: no hold if another letter was typed in the last 200 ms, the hold needs a right-hand key pressed and released while Z/Q is down, or Z/Q held 320 ms. Rolls stay letters: zx and zd are same-hand, and a fast qu stays qu because U is released after Q. Colemak and QWERTY only. Canary keeps plain letters there. The Z+X cut, Z+D select-all and Q+. combos still work.
- Windows mode: the Ctrl/Cmd swap is applied to the hold-tap mods too (Hyper and Cmd+Ctrl+Alt contain both, so they are unchanged).
- Stuck-mod fix and safety net. The stuck Alt (and the stuck arrow from v9) came from a key pressed while A (Nav) was still undecided: R was replayed as the Nav Alt, but its release came back as the base R hold-tap, which was idle, so Left Alt was never released. v10 fixed that path. v11 also takes the cached keycode before the hold-tap check on queued releases (v10 could leave a stale cache entry that would later swallow a home-row release), and 100 ms after every key is up it clears any leftover hold, layer and mod. One-shot Shift, Caps Word and the L+U+Y Nav latch are kept.
- Caps Word: both outer pinkies together (35 ms) still toggle it. Holding the Esc/Shift pinky with E/Shift also turns it on (both Shifts).
- Flash: unused keycode handlers (old zoom, redo, clipboard, add-cursor, Cmd-Tab and bracket macros that are on no current layer) are compiled out. No current key lost.

### v10 changes

- Raise: the second next-track (on `;`) is gone; next stays on I. Back moved up from the key under `/` to O, beside Forward on the outer home key.
- Lower: the left inner thumb is `\` (was Shift-Tab), and the key under `/` is `/` (was `\`). Hold `(` and tap the `\` thumb for `|`: on Lower the left thumbs count as the other hand for the left home-row mods.
- Raise left inner thumb is Shift-Tab.
- Backspace combo moved from Y+; to I+O, 35 ms, and only after 150 ms without typing, so fast "io" (action, radio) stays letters.
- Right outer pinky: tap `'` (Shift+tap `"`, Caps Word stays on), hold 200 ms for Backspace. It deletes once at the hold and repeats every 30 ms from 0.75 s after the press; another key stops it. The apostrophe-prefix hold is gone. A rolled `'s` stays `'s`: only time decides the hold.
- Both outer pinkies together (Esc and `'`/Backspace, 35 ms) toggle Caps Word. Both Shifts still work.
- Fix: on Nav, a quick A then arrow (Down on E, also Left on N, Right on I) could leave the arrow held, so the host kept repeating it. A key pressed while the Nav hold was still undecided is replayed later with its Nav keycode and cached; its release came back from QMK as the base hold-tap (E/Shift), which was idle, so it was dropped and the arrow was never released. The release now uses the cached keycode.
- Cut for flash: the rocket's shake at speed in `oled_pulse.c`.

### v9 changes

- Lower thumbs: Shift-Tab moved from the left middle thumb to the left inner thumb (under base Tab / Cmd+Alt; before it fell through to that key). The left middle thumb is Space on Lower, so with Lower held on the right Space thumb it types Space. Flash size unchanged.

### v8 changes

- Left middle thumb taps one-shot Shift (was next sentence: period, space, one-shot Shift). Hold is still Lower.
- Backspace repeat on the right outer pinky starts after 1.5 s (was 2 s).
- Lower: `:` replaces `+` (top right), `+` replaces `-` (under O), `-` replaces `|` (outer right pinky), `\` replaces `/` (under /), `|` replaces Shift (outer left pinky). Home-row mods added on `[ ( ) ] & 4 5 6`.
- Nav Apps key on Windows is Win+Tab (Task View), was Alt+`.
- Cut for flash (Pro Micro, 28,672 bytes): the J+L+U Ctrl+Shift+` new-terminal combo, and two OLED flourishes in `oled_pulse.c` (the rocket's exhaust sparks and the saucer's chasing lights).

Thumbs, left to right, tap / hold:

- Enter / Cmd
- one-shot Shift / Lower (the Shift lasts for the next key, or 1 s)
- Tab / Alt (v13, was Cmd+Alt)
- `/` / Cmd+Alt (v13-v14, v17; it was plain Backspace in v15-v16)
- Space / Lower
- Delete / Raise

The bottom-row key under O is plain `'` (v17, no hold; Shift+tap is `"`). It was `/` with hold Cmd+Alt in v15-v16 and plain Backspace in v13-v14.

The right outer pinky (home row) is plain Backspace (v17), repeated by the host when held. The left outer pinky is Esc / Shift (v11). Both outer pinkies together toggle Caps Word. Since v14 the outer key on the bottom row under each outer pinky is a copy (Esc / Shift on the left, Backspace on the right), and those two together also toggle Caps Word.

Colemak I and O, pressed together (30 ms, v18) after a 150 ms pause in typing, send Backspace on any layer (v15) and keep deleting until either key is released. A Backspace does not count as typing (v12), so I+O can be tapped again and again. U+Y is still dash.

Lower's right hand is `*789:`, `&456+` with `-` on the outer pinky, and `0123/`. The left home row is `|` (outer pinky), `#`, `[ ( ) ]`. Since v14, `|` and `-` are also on the outer bottom-row keys. Lower has home-row mods with the base order and timing: `[` Alt, `(` Shift, `)` Ctrl, `]` Cmd, `&` Cmd, `4` Ctrl, `5` Shift, `6` Alt. Hold `(` and tap the `\` thumb for `|`. Lower's left thumbs are tilde (outer, v12), Space (middle), and `\` (inner, under base Tab). The key under O stays `/` on Lower. With Lower held on the left middle thumb, the right thumbs are grave (inner, v12), 0 (middle) and period (outer). Because the outer right thumb is period on Lower, System (Lower + Raise) needs Raise held first, then the left middle thumb. The left hand is Totem's symbol block, not the old mouse block.

Raise's left hand is the mouse: the pointer is an inverted T on F (up) and R, S, T (left, down, right), the wheel is up on G and down on V, and the clicks stay on the top row (W right, P left, B middle). Q, Z, X, C and the outer pinky are unused. The right hand is volume on J and L, speaker mute on U, and Y falls through to y. The home row is mic mute, previous track, play/pause, next track (I), Back (O), and Forward (outer). `;` is blank. The far-left thumb is Cmd+Enter on Mac and Ctrl+Enter on Windows, and the left inner thumb is Shift-Tab.

Nav shifts F1–F4 one key right (Z is empty, X–V are F1–F4, F5–F8 and F9–F12 fill the rows above). Previous and next tab sit beside the arrows and send Ctrl+Shift+Tab and Ctrl+Tab on both Mac and Windows, so Windows mode does not turn them into Win+Tab. Back and Forward are under those tab keys. The left thumbs are window overview (Control+Down / App Exposé on Mac, Win+Tab / Task View on Windows), Space, and the app switcher (Cmd+Tab held on Mac, Alt+Tab held on Windows). The right outer pinky and its bottom-row copy are Backspace (v15). The right thumbs fall through to base (v15; they were Enter, Backspace and period; v17: `/` with Cmd+Alt, Space/Lower, Delete/Raise). L+U+Y latches Nav. Releasing the pinky's Nav hold can also clear that latch, because QMK layers are not refcounted.

Caps Word is both Shift keys held together, same as the daily keymap, or both outer pinkies together (home row or bottom row). S+E still toggles it, which is the Totem combo. Double-tap Shift does not.

System: Mac is Q, Windows is A, Sleep is Z (v15, was O), and the bootloader is the outer bottom-row left key (v16, under the Esc pinky, where the Totem's outer key is; the home-row key above it is blank). It only resets the half that has the USB cable. Colemak, QWERTY, and Canary on the right top row still change the saved base layout. Screenshot and find are Cmd+S / Cmd+F, which follow the Ctrl/Cmd swap.

### First flash

1. Hold the KB2040 **BOOT** button.
2. Plug in USB while holding BOOT, then release BOOT.
3. Copy the UF2 onto the `RPI-RP2` drive.

### Bootloader once it is socketed face-down

The BOOT button faces the PCB. Plug USB into the half you want to flash and double-tap that half's Leeloo reset button within half a second. That reset is the RP2040 RUN pin, and a double tap opens the UF2 bootloader.

`QK_BOOT` is the outer bottom-row left key (v16, below the Esc pinky) while Lower and Raise are both held, and it only resets the half that has the USB cable. Move the cable to flash the other half. Flash both halves: the OLEDs on each half show the layer name.
