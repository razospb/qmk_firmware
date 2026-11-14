/* Copyright 2020 Josef Adamcik
 * Modification for VIA support and RGB underglow by Jens Bonk-Wiltfang
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

// #define EE_HANDS
#define MASTER_LEFT

// allow to each split have states
#define SPLIT_OLED_ENABLE
// #define SPLIT_WPM_ENABLE
#define SPLIT_ST7565_ENABLE
#define SPLIT_TRANSPORT_MIRROR
// Sync the right-OLED sentence index from master to slave.
#define SPLIT_TRANSACTION_IDS_USER USER_SYNC_LYRIC_INDEX
#define RGBLIGHT_SPLIT
// #undef RGBLED_SPLIT
// #define RGBLED_SPLIT {37, 37}
#define SPLIT_LED_STATE_ENABLE
#define SPLIT_LAYER_STATE_ENABLE
#define SPLIT_MODS_ENABLE

#define DYNAMIC_KEYMAP_LAYER_COUNT 9

// Mouse settings
#define MK_KINETIC_SPEED

#define MOUSEKEY_DELAY 5
#define MOUSEKEY_INTERVAL 8
#define MOUSEKEY_MOVE_DELTA 75

#define MOUSEKEY_INITIAL_SPEED 200
#define MOUSEKEY_BASE_SPEED 5500
#define MOUSEKEY_DECELERATED_SPEED 400
#define MOUSEKEY_ACCELERATED_SPEED 4500

// Caps Word Settings
#define BOTH_SHIFTS_TURNS_ON_CAPS_WORD

// Double-tap reset boot-loader entry
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET              // Activates the double-tap behavior
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 200U // Timeout window in ms in which the double tap can occur.

/* ==========================================================================
 * HOME ROW MODS & TAP-HOLD CONFIGURATION
 *
 * Applies primarily to Mod-Tap (MT) and Layer-Tap (LT) keys.
 * Some options also affect other dual-role keys.
 *
 * BASELINE:
 *   Intermediate typing: TAPPING_TERM 200, PERMISSIVE_HOLD,
 *                        QUICK_TAP_TERM 150
 *
 *   Aggressive typing:   Try TAPPING_TERM 175, then evaluate
 *                        CHORDAL_HOLD and/or FLOW_TAP_TERM.
 *
 * Change one setting at a time, then compile, flash, and test.
 * ========================================================================== */

/* --------------------------------------------------------------------------
 * 1. TAP-HOLD TIMING
 * -------------------------------------------------------------------------- */

// Maximum time, in milliseconds, for distinguishing tap from hold.
// Lower = faster hold decisions; higher = easier to register taps.
#define TAPPING_TERM 175

// Time window, in milliseconds, for repeated taps of dual-role keys.
// Affects Mod-Tap repeat behavior and TT layer-tap toggles.
// Must not exceed TAPPING_TERM for the intended effect.
#define QUICK_TAP_TERM 150

// Optional: Customize TAPPING_TERM for individual keys.
// Requires get_tapping_term() in keymap.c.
// #define TAPPING_TERM_PER_KEY

// Optional: Customize QUICK_TAP_TERM for individual keys.
// Requires get_quick_tap_term() in keymap.c.
// #define QUICK_TAP_TERM_PER_KEY

/* --------------------------------------------------------------------------
 * 2. TAP-HOLD DECISION BEHAVIOR
 * -------------------------------------------------------------------------- */

// Recognize a hold when another key is tapped and released before
// the dual-role key is released.
// Recommended starting point for Home Row Mods.
#define PERMISSIVE_HOLD

// Optional: Recognize a hold as soon as another key is pressed.
// More aggressive than PERMISSIVE_HOLD; can cause accidental modifiers.
// Do not enable by default if rolling-key false positives are a problem.
// #define HOLD_ON_OTHER_KEY_PRESS

// Optional: Restrict hold-on-other-key-press behavior to selected keys.
// Requires get_hold_on_other_key_press() in keymap.c.
// #define HOLD_ON_OTHER_KEY_PRESS_PER_KEY

// Optional: Restrict permissive-hold behavior to selected keys.
// Requires get_permissive_hold() in keymap.c.
// #define PERMISSIVE_HOLD_PER_KEY

/* --------------------------------------------------------------------------
 * 3. HOME ROW MOD SAFETY
 * -------------------------------------------------------------------------- */

// Optional: Opposite-hand rule for tap-hold combinations.
// Same-hand combinations favor taps; opposite-hand combinations can
// still trigger holds according to the selected hold decision mode.
//
// Check that your QMK version supports this option and that your keymap
// correctly identifies the hands for your Sofle layout.
// #define CHORDAL_HOLD

// Optional: Favor taps when a tap-hold key follows a key press quickly.
// Useful for reducing accidental Home Row Mods during fast typing.
// Start around 150 ms if supported by your QMK version.
#define FLOW_TAP_TERM 120

/* --------------------------------------------------------------------------
 * 4. TAP-HOLD RELEASE BEHAVIOR
 * -------------------------------------------------------------------------- */

// Optional: Send the tap key when a dual-role key is released without
// an intervening key press, even if it was held beyond TAPPING_TERM.
// Can be undesirable for Home Row Mods: a deliberate modifier hold
// released on its own may produce the letter instead.
// #define RETRO_TAPPING

// Optional: Enable per-key Retro Tapping decisions.
// Requires get_retro_tapping() in keymap.c.
// #define RETRO_TAPPING_PER_KEY

/* --------------------------------------------------------------------------
 * 5. ADVANCED / OPTIONAL
 * -------------------------------------------------------------------------- */

// Optional: Number of taps needed to toggle a TT() layer key.
// QMK's default is generally 5 unless configured otherwise.
// QUICK_TAP_TERM also affects tapping-toggle behavior.
// Uncomment only if you want to explicitly set the toggle count.
// #define TAPPING_TOGGLE 2
#define SPECULATIVE_HOLD

/* The way how "handedness" is decided (which half is which),
see https://docs.qmk.fm/#/feature_split_keyboard?id=setting-handedness
for more options.
*/

#ifdef RGB_MATRIX_ENABLE
#    define RGB_MATRIX_DEFAULT_MODE RGB_MATRIX_SOLID_COLOR
#    define RGB_MATRIX_MAXIMUM_BRIGHTNESS 159
#    define RGB_MATRIX_DEFAULT_VAL RGB_MATRIX_MAXIMUM_BRIGHTNESS

#    define ENABLE_RGB_MATRIX_ALPHAS_MODS
#    define ENABLE_RGB_MATRIX_GRADIENT_UP_DOWN
#    define ENABLE_RGB_MATRIX_GRADIENT_LEFT_RIGHT
#    define ENABLE_RGB_MATRIX_BREATHING
#    define ENABLE_RGB_MATRIX_BAND_SAT
#    define ENABLE_RGB_MATRIX_BAND_VAL
#    define ENABLE_RGB_MATRIX_BAND_PINWHEEL_SAT
#    define ENABLE_RGB_MATRIX_BAND_PINWHEEL_VAL
#    define ENABLE_RGB_MATRIX_BAND_SPIRAL_SAT
#    define ENABLE_RGB_MATRIX_BAND_SPIRAL_VAL
#    define ENABLE_RGB_MATRIX_CYCLE_ALL
#    define ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT
#    define ENABLE_RGB_MATRIX_CYCLE_UP_DOWN
#    define ENABLE_RGB_MATRIX_RAINBOW_MOVING_CHEVRON
#    define ENABLE_RGB_MATRIX_CYCLE_OUT_IN
#    define ENABLE_RGB_MATRIX_CYCLE_OUT_IN_DUAL
#    define ENABLE_RGB_MATRIX_CYCLE_PINWHEEL
#    define ENABLE_RGB_MATRIX_CYCLE_SPIRAL
#    define ENABLE_RGB_MATRIX_DUAL_BEACON
#    define ENABLE_RGB_MATRIX_RAINBOW_BEACON
#    define ENABLE_RGB_MATRIX_RAINBOW_PINWHEELS
#    define ENABLE_RGB_MATRIX_FLOWER_BLOOMING
#    define ENABLE_RGB_MATRIX_RAINDROPS
#    define ENABLE_RGB_MATRIX_JELLYBEAN_RAINDROPS
#    define ENABLE_RGB_MATRIX_HUE_BREATHING
#    define ENABLE_RGB_MATRIX_HUE_PENDULUM
#    define ENABLE_RGB_MATRIX_HUE_WAVE
#    define ENABLE_RGB_MATRIX_PIXEL_FRACTAL
#    define ENABLE_RGB_MATRIX_PIXEL_FLOW
#    define ENABLE_RGB_MATRIX_PIXEL_RAIN
#    define ENABLE_RGB_MATRIX_STARLIGHT
#    define ENABLE_RGB_MATRIX_STARLIGHT_SMOOTH
#    define ENABLE_RGB_MATRIX_STARLIGHT_DUAL_HUE
#    define ENABLE_RGB_MATRIX_STARLIGHT_DUAL_SAT
#    define ENABLE_RGB_MATRIX_RIVERFLOW
// Framebuffer Defines
#    define ENABLE_RGB_MATRIX_TYPING_HEATMAP
#    define ENABLE_RGB_MATRIX_DIGITAL_RAIN
// Reactive Defines
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_SIMPLE
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_WIDE
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTIWIDE
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_CROSS
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTICROSS
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_NEXUS
#    define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS
#    define ENABLE_RGB_MATRIX_SPLASH
#    define ENABLE_RGB_MATRIX_MULTISPLASH
#    define ENABLE_RGB_MATRIX_SOLID_SPLASH
#    define ENABLE_RGB_MATRIX_MULTISPLASH
#endif

// More lighting options in quantum/rgblight/rgblight.h
#ifdef RGBLIGHT_ENABLE
// #    define RGBLIGHT_DEFAULT_MODE RGBLIGHT_MODE_RAINBOW_SWIRL + 2
#    define RGBLIGHT_DEFAULT_MODE RGBLIGHT_MODE_STATIC_LIGHT
#    define RGBLIGHT_DEFAULT_HUE 10
#    define RGBLIGHT_DEFAULT_SAT 255
#    define RGBLIGHT_DEFAULT_VAL 255

// Disabling some of these is a good way to save flash space.
// #    define RGBLIGHT_EFFECT_ALTERNATING     // 108
// #    define RGBLIGHT_EFFECT_RGB_TEST        // 158
// #    define RGBLIGHT_EFFECT_RAINBOW_MOOD    // 160
// #    define RGBLIGHT_EFFECT_STATIC_GRADIENT // 168
// #    define RGBLIGHT_EFFECT_RAINBOW_SWIRL // 192
// #    define RGBLIGHT_EFFECT_BREATHING       // 348
// #    define RGBLIGHT_EFFECT_KNIGHT // 336
// #    define RGBLIGHT_EFFECT_SNAKE           // 406
// #    define RGBLIGHT_EFFECT_CHRISTMAS // 508
// #    define RGBLIGHT_EFFECT_TWINKLE // 1156
#endif

// Disabled to save space
// #define LAYER_STATE_8BIT
// #define NO_ACTION_ONESHOT  // 332
#define NO_ACTION_MACRO    // 0
#define NO_ACTION_FUNCTION // 0
#define DISABLE_LEADER     // 0
