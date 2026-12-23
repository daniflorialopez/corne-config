# The features of the keymap's own rules.mk that take part in deciding what a
# key press means. RGB, mouse keys and swap-hands are left out: they need a
# real keyboard behind them and none of them is in the decision path.
COMBO_ENABLE = yes
CAPS_WORD_ENABLE = yes
REPEAT_KEY_ENABLE = yes
EXTRAKEY_ENABLE = yes

# tests/qmk/run.sh builds this twice: as flashed, and with the Flow Tap
# experiment that config.h leaves commented out.
ifeq ($(strip $(HD_VARIANT)),flow_tap)
    OPT_DEFS += -DHD_FLOW_TAP_AFTER_ADAPTIVE
endif
