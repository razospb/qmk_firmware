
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

// Setting up what encoder rotation does. If your encoder can be pressed as a button, that function can be set in Via.

#ifdef ENCODER_ENABLE
// Use these keymap positions to specify the encoder functions on rotate.
static keypos_t encoder_ccw[2] = {{6, 3}, {6, 8}};
static keypos_t encoder_cw[2]  = {{6, 1}, {6, 6}};

void encoder_action_tap(uint8_t index, bool clockwise) {
    keyevent_t encoder_event = {
        .key     = clockwise ? encoder_cw[index] : encoder_ccw[index],
        .pressed = true,
        .time    = (timer_read() | 1),
        .type    = KEY_EVENT
    };

    action_exec(encoder_event);

    encoder_event.pressed = false;
    encoder_event.time    = (timer_read() | 1);

    action_exec(encoder_event);
}

bool encoder_update_user(uint8_t index, bool clockwise) {
    // In SELECT mode, emit the dedicated custom keycodes. In every other
    // layer, preserve the existing synthetic matrix-key behavior.
    if (get_highest_layer(layer_state) == _SELECT) {
        if (index == 0) {
            selection_process_encoder_keycode(clockwise ? SEL_ENLFTU : SEL_ENLFTD);
        } else {
            selection_process_encoder_keycode(clockwise ? SEL_ENRGTU : SEL_ENRGTD);
        }
        return false;
    }

    encoder_action_tap(index, clockwise);
    return false;
};
#endif
