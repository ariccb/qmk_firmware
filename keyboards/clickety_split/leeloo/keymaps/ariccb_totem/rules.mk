MOUSEKEY_ENABLE = yes
EXTRAKEY_ENABLE = yes
COMBO_ENABLE = yes
CAPS_WORD_ENABLE = yes
TAP_DANCE_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no
MAGIC_ENABLE = yes
NKRO_ENABLE = no
CONSOLE_ENABLE = no
COMMAND_ENABLE = no
BOOTMAGIC_ENABLE = no
RGBLIGHT_ENABLE = no
BACKLIGHT_ENABLE = no
OLED_ENABLE = no
ENCODER_ENABLE = yes
BOOTLOADER = caterina
LTO_ENABLE = yes

SRC += features/adaptive_keys.c
SRC += features/hold_tap.c
SRC += chatter_guard.c

# The current Totem layout (Lower/Raise/System thumbs, next sentence, Space on
# the right thumb). This used to be KB2040-only; the Pro Micro builds it too now.
# TOTEM_LEGACY=yes on the command line builds the old Num/Sym/Adj Pro Micro port.
ifneq ($(strip $(TOTEM_LEGACY)), yes)
    OPT_DEFS += -DTOTEM_LAYOUT_CURRENT
endif

NAVI_SRC = navi/boot.c navi/burst.c navi/draw_helper.c navi/fast_random.c \
           navi/gui_state.c navi/layer_frame.c navi/navi_logo.c navi/ring.c \
           navi/oled_navi.c

# Adafruit KB2040 in the Pro Micro sockets. Omit CONVERT_TO for the Pro Micro.
# qmk compile -kb clickety_split/leeloo -km ariccb_totem -e CONVERT_TO=kb2040
ifeq ($(strip $(CONVERT_TO)), kb2040)
    SERIAL_DRIVER = vendor
    # Hold the outer-column alpha keys on one half for 1 s: that half enters its bootloader.
    SRC += boot_hold.c
    # Split-link recovery (see split_recovery.c).
    SRC += split_recovery.c
    # SPLIT_ROLE=left / SPLIT_ROLE=right: hard-wired role per half instead of
    # QMK's USB detection (see split_role.c). Flash the left image to the USB
    # half and the right image to the other half.
    ifeq ($(strip $(SPLIT_ROLE)), left)
        OPT_DEFS += -DSPLIT_ROLE_LEFT
        SRC += split_role.c
    else ifeq ($(strip $(SPLIT_ROLE)), right)
        OPT_DEFS += -DSPLIT_ROLE_RIGHT
        SRC += split_role.c
    endif
    # SPLIT_LINK_DEBUG=yes on the command line: NeoPixel split-link debug build
    # (split_debug.c), split watchdog off. See split_debug.c for the colours.
    ifeq ($(strip $(SPLIT_LINK_DEBUG)), yes)
        OPT_DEFS += -DSPLIT_LINK_DEBUG
        WS2812_DRIVER_REQUIRED = yes
        WS2812_DRIVER = vendor
        SRC += split_debug.c
    endif
    OLED_ENABLE = yes
    OLED_DRIVER = SSD1306
    # HELL0 NAVI (druotoni). navi_font.c is pulled in by OLED_FONT_H.
    # OLED_ENABLE=no on the command line builds the no-OLED split diagnostic.
    ifeq ($(strip $(OLED_ENABLE)), yes)
        OPT_DEFS += -DOLED_NAVI
        SRC += $(NAVI_SRC)
    endif
else
    # Pro Micro (ATmega32u4). Same layout as the KB2040 image, with no split
    # debug or recovery code. One hex for both halves; USB goes on the left.
    #   qmk compile -kb clickety_split/leeloo/rev1 -km ariccb_totem                  (no OLED)
    #   qmk compile -kb clickety_split/leeloo/rev1 -km ariccb_totem -e OLED=navi     (HELL0 NAVI)
    #   qmk compile -kb clickety_split/leeloo/rev1 -km ariccb_totem -e OLED=pulse    (compact OLED)
    SRC += boot_hold.c
    # Flash is tight on the 32u4. CG_NORM / CG_SWAP (System layer) are handled
    # in keymap.c instead, the same way process_magic.c does it (~470 bytes).
    MAGIC_ENABLE = no
    # avr-gcc code-size flags: about 160 bytes smaller, same behaviour.
    EXTRAFLAGS += -mstrict-X -fno-move-loop-invariants -fno-tree-scev-cprop
    ifeq ($(strip $(OLED)), navi)
        OLED_ENABLE = yes
        OLED_DRIVER = SSD1306
        OPT_DEFS += -DOLED_NAVI
        SRC += $(NAVI_SRC)
    else ifeq ($(strip $(OLED)), pulse)
        # Talks to the SSD1306 directly over I2C, without QMK's OLED driver
        # or its 512-byte frame buffer: the driver alone does not fit.
        # WPM through QMK's split WPM sync, with oled_pulse.c's estimator
        # standing in for wpm.c (which is not built).
        OPT_DEFS += -DOLED_PULSE -DWPM_ENABLE -DSPLIT_WPM_ENABLE
        SRC += oled_pulse.c
    endif
endif
