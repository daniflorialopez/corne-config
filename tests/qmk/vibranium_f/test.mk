# The features of the keymap's own rules.mk that take part in deciding what a
# key press means or in what reaches the host. Mouse keys and swap-hands are
# here for the Sys and Mouse layers (test_sys.cpp). RGB is left out: it needs
# a real keyboard behind it, so the lights are not tested here.
COMBO_ENABLE = yes
CAPS_WORD_ENABLE = yes
REPEAT_KEY_ENABLE = yes
EXTRAKEY_ENABLE = yes
MOUSEKEY_ENABLE = yes
SWAP_HANDS_ENABLE = yes

# tests/qmk/run.sh builds this twice: as flashed, and for comparison without
# the HD_FLOW_TAP_AFTER_ADAPTIVE that config.h switches on. The test config.h
# does the taking away.
ifeq ($(strip $(HD_VARIANT)),no_flow_tap_after_adaptive)
    OPT_DEFS += -DHD_TEST_WITHOUT_FLOW_TAP_AFTER_ADAPTIVE
endif
