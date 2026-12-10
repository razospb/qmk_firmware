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

// Sentences are explicitly stored in flash to avoid consuming the ATmega32U4 SRAM.
#define LYRIC_COUNT 39
#define LYRIC_COLS 21
#define LYRIC_ROWS 4

// Bongo Cat frame bitmaps are kept in a separate header.
#include "bongocat_frames.h"
#include "luna_frames.h"

// Small split-RPC payload shared by the master and slave OLEDs.
typedef struct {
    uint8_t lyric_index;
    uint8_t hue;
    uint8_t sat;
    uint8_t val;
    uint8_t speed;
    uint8_t setting;
    uint8_t graphic_index;
    uint8_t bongo_left_down;
    uint8_t bongo_right_down;
    uint8_t selection_mode;
    uint8_t selection_granularity;
    uint8_t wpm;
    uint8_t shift_held;
    uint8_t ctrl_held;
    uint8_t jump_id;
} oled_sync_data_t;

// The slave OLED renders these values. The master sends updates only when
// the lyric index or one of the RGB Matrix values changes.
static oled_sync_data_t oled_slave_data = {
    .lyric_index           = 0,
    .hue                   = 0,
    .sat                   = 255,
    .val                   = 255,
    .speed                 = 128,
    .setting               = RGB_SETTING_HUE,
    .graphic_index         = 0,
    .bongo_left_down       = 0,
    .bongo_right_down      = 0,
    .selection_mode        = 0,
    .selection_granularity = 0,
    .wpm                   = 0,
    .shift_held            = 0,
    .ctrl_held             = 0,
    .jump_id               = 0,
};

// Max = "Small steps carry us! Through quiet nights toward brighter days one word at a time!!"
#define LYRIC(n, sentence) static const char lyric_##n[] PROGMEM = sentence
LYRIC(0, "Oh, kalami, oh, kalami when you're talking to me.");
LYRIC(1, "Oh, ba't nakakabaliw 'tong pag-ibig? Baby, no more games.");
LYRIC(2, "Your love is sugar sweet like honey, honey dripping for me.");
LYRIC(3, "'Wag magpaligoy-ligoy, if you know what I mean.");
LYRIC(4, "Gosh, you're making me blush. 'Di yata kakayanin.");
LYRIC(5, "Step back, step back I don't like you like that.");
LYRIC(6, "Araw-gabi naaalala, sana. You could be my first love.");
LYRIC(7, "I should try something healthy but it never tastes as good.");
LYRIC(8, "Hindi magpapadala. Anumang bulong sa akin ng takot.");
LYRIC(9, "Ikaw at ikaw lang ang dahilan. Paulit-ulit babalikan.");
LYRIC(10, "Talk whatever you want. But it ain't cute being so hateful.");
LYRIC(11, "Gusto kita makita, mayakap, malambing.");
LYRIC(12, "You might be slick, but you ain't slicker than me.");
LYRIC(13, "Let me give you some advice: If you like me blink twice.");
LYRIC(14, "Zero pressure, zero diamonds.");
LYRIC(15, "Tell me all your secrets, promise I will keep 'em.");
LYRIC(16, "C-H-E-R-R-Y. Good ingredients are hard to find.");
LYRIC(17, "Tick-tock, the clock is talking. Don't think too much.");
LYRIC(18, "Dahan-dahan lang, buhay ay 'di karera.");
LYRIC(19, "May pag-asa nga ba, na ang puso ko'y mapagbigyan?");
LYRIC(20, "Bawat araw, mas sumasaya magmula nang nakita ka.");
LYRIC(21, "Nakakapagod nang mag-cha-cha, cha-cha kasama ka.");
LYRIC(22, "'Wag kang susuko, 'wag magpatalo, ano mang pagsubok ng mundo.");
LYRIC(23, "Gumagaan ang aking pakiramdam basta diyan ka lang.");
LYRIC(24, "Oh, ikaw pala ang araw sa likod ng ulap.");
LYRIC(25, "Maaga pa'ng hatinggabi. Naglalaho ang dilim sa iyong ngiti.");
LYRIC(26, "'Pag ikaw ay nand'yan, para bang ang lahat ay gumagaan.");
LYRIC(27, "No matter if you're down, get up, 'cause it's alright.");
LYRIC(28, "You and I, be stuck together. Babangon kahit matumba.");
LYRIC(29, "Kung ano man ang sabihin nila, 'wag mag-alala, 'di madadala.");
LYRIC(30, "Through the dark nights, the highlights, you're my lifeline.");
LYRIC(31, "Paulit-ulit. Iibig, aasa, at uuwing sawi.");
LYRIC(32, "We were born to live, born to make mistakes.");
LYRIC(33, "Be you 'cause there ain't none better.");
LYRIC(34, "You'll get along with a little prayer and a song.");
LYRIC(35, "Pero kahit mahirap, gagawin ang kailangan.");
LYRIC(36, "Isagad mo ang pangarap, hindi 'yan limitado.");
LYRIC(37, "Matagal kong inasam-asam, puso ko ngayo'y ipaparamdam.");
LYRIC(38, "Our hearts are the compass to keep us on track.");
// LYRIC(39, "For now, this small moment is enough.");

// Append additional lyrics when needed.
static const char *const lyric_sentences[LYRIC_COUNT] PROGMEM = {
    lyric_0, lyric_1, lyric_2, lyric_3, lyric_4, lyric_5, lyric_6, lyric_7, lyric_8, lyric_9, lyric_10,
    lyric_11, lyric_12, lyric_13, lyric_14, lyric_15, lyric_16, lyric_17, lyric_18, lyric_19, lyric_20,
    lyric_21, lyric_22, lyric_23, lyric_24, lyric_25, lyric_26, lyric_27, lyric_28, lyric_29, lyric_30,
    lyric_31, lyric_32, lyric_33, lyric_34, lyric_35, lyric_36, lyric_37, lyric_38,
};

/*
 * Right OLED graphics registry.
 * Index 0 is reserved for lyrics. Add bitmap arrays below, then add one
 * entry per bitmap to oled_graphics. Each bitmap must contain 512 bytes.
 */

// Paste signature[512] and karera[512] bitmap arrays here.
// E-signature Graphic
static const uint8_t PROGMEM signature[512] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xE0, 0x20, 0x10, 0x18, 0x08, 0x08, 0x08, 0x08, 0x08, 0x18, 0x10, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x60, 0x20, 0x30, 0x10, 0x38, 0xC8, 0x08, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x08, 0x08, 0x08, 0x08, 0x18, 0x10, 0xE0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xC0, 0x60, 0xE0, 0x30, 0x10, 0x10, 0x18, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0xF8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x60, 0x80, 0x00, 0x00, 0x80, 0x40, 0x20, 0x10, 0x8C, 0x86, 0x81, 0x00, 0x00, 0x80, 0x80, 0x82, 0x01, 0x01, 0x00, 0x80, 0x00, 0x80, 0x80, 0x00, 0x3F, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x40, 0x60, 0x20, 0x90, 0x8C, 0xC7, 0xE0, 0x78, 0x4C, 0x40, 0x20, 0x20, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x40, 0x20, 0x20, 0x10, 0xC8, 0x6C, 0x06, 0x81, 0xE0, 0x80, 0x80, 0xC0, 0x40, 0x20, 0x30, 0x10, 0x88, 0xF8, 0xB0, 0x80, 0x80, 0xC0, 0x60, 0x30, 0x10, 0x18, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xC0, 0x40, 0x40, 0x20, 0x18, 0x08, 0x84, 0x64, 0x33, 0x13, 0x0A, 0x06, 0x04, 0x08, 0x1F, 0x67, 0xC6, 0x01, 0x01, 0x03, 0x02, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x18, 0x08, 0xFF, 0x04, 0x04, 0x02, 0x19, 0x19, 0x11, 0x18, 0x08, 0x08, 0x08, 0x0C, 0x84, 0x86, 0x81, 0x47, 0x46, 0x46, 0x25, 0x16, 0x12, 0x09, 0x09, 0xFF, 0x04, 0x02, 0x02, 0x01, 0x01, 0x03, 0x02, 0x06, 0x04, 0x08, 0x08, 0x11, 0x11, 0x21, 0x21, 0x40, 0x40, 0x80, 0x00, 0x00, 0x00, 0x00, 0xF1, 0x99, 0x8C, 0xC6, 0x63, 0x19, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x18, 0x10, 0x10, 0x10, 0x10, 0x08, 0x08, 0x0C, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x03, 0x06, 0x04, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// Buhay ay Di Karera Graphic
static const uint8_t PROGMEM karera[512] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xC0, 0xE0, 0xF0, 0xE0, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFC, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0xFC, 0xCC, 0x84, 0xC4, 0xC4, 0xF8, 0x38, 0x00, 0x00, 0x20, 0xE0, 0x00, 0x00, 0x20, 0xE0, 0x00, 0x00, 0x04, 0xFC, 0x40, 0x20, 0x20, 0xE0, 0x80, 0x00, 0x00, 0xC0, 0x20, 0x20, 0xE0, 0x80, 0x00, 0x20, 0xE0, 0xE0, 0x00, 0x00, 0xA0, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x20, 0x20, 0xE0, 0x80, 0x00, 0x20, 0x60, 0xE0, 0x00, 0x00, 0x80, 0xE0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0xC0, 0xC0, 0xC0, 0xF0, 0xF8, 0x38, 0x1C, 0x1C, 0x1C, 0x38, 0xF8, 0xF0, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                            0x00, 0x00, 0x00, 0x00, 0x20, 0xE0, 0xF0, 0xF0, 0xF8, 0xF8, 0xF8, 0xF8, 0x78, 0x7F, 0x7F, 0x1F, 0x0F, 0x3F, 0x7F, 0x7F, 0x70, 0xF0, 0xF8, 0xF8, 0xFC, 0xFC, 0xF8, 0xF8, 0x78, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x1F, 0x18, 0x10, 0x10, 0x10, 0x1F, 0x0F, 0x00, 0x00, 0x00, 0x1F, 0x18, 0x10, 0x08, 0x1F, 0x18, 0x00, 0x10, 0x1F, 0x10, 0x00, 0x10, 0x1F, 0x1F, 0x00, 0x0C, 0x1E, 0x13, 0x11, 0x0F, 0x1F, 0x10, 0x80, 0x80, 0x83, 0x7E, 0x0C, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x1E, 0x13, 0x11, 0x0F, 0x1F, 0x10, 0x80, 0x80, 0x83, 0x6F, 0x7C, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x1C, 0x7F, 0xFF, 0xE3, 0xC1, 0xC1, 0xC1, 0xE7, 0xFF, 0x7F, 0x1C, 0x1C, 0x1C, 0x0E, 0x0F, 0x07, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0xE3, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xF0, 0x78, 0x78, 0xF8, 0xF0, 0xFF, 0xFF, 0xFF, 0xFB, 0xE3, 0x83, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0xFC, 0xFC, 0x20, 0x20, 0xE0, 0xC0, 0x00, 0x00, 0x44, 0xE4, 0x00, 0x00, 0x60, 0xE0, 0x40, 0x20, 0x60, 0xE0, 0x00, 0x00, 0x80, 0xC0, 0x20, 0x20, 0x64, 0xFC, 0x00, 0x00, 0x00, 0xE4, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0xFC, 0xFC, 0x80, 0x40, 0x60, 0x20, 0x00, 0x00, 0xC0, 0x20, 0x20, 0xE0, 0xC0, 0x00, 0x00, 0xE0, 0xE0, 0x20, 0x60, 0x00, 0xC0, 0x20, 0x20, 0xE0, 0xC0, 0x80, 0x00, 0x40, 0xE0, 0x41, 0x61, 0x61, 0x00, 0xC0, 0x20, 0x20, 0xE0, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x03, 0x03, 0x03, 0x03, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x03, 0x07, 0x07, 0x07, 0x07, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x1F, 0x1F, 0x00, 0x00, 0x1F, 0x1F, 0x10, 0x00, 0x18, 0x1F, 0x10, 0x00, 0x10, 0x1F, 0x10, 0x00, 0x10, 0x1F, 0x10, 0x00, 0x0F, 0x1E, 0x10, 0x10, 0x10, 0x1F, 0x18, 0x00, 0x10, 0x1F, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x1F, 0x1F, 0x03, 0x0E, 0x1C, 0x10, 0x10, 0x00, 0x1E, 0x12, 0x11, 0x09, 0x1F, 0x10, 0x10, 0x1F, 0x1F, 0x10, 0x00, 0x00, 0x0F, 0x19, 0x11, 0x11, 0x18, 0x04, 0x00, 0x10, 0x1F, 0x10, 0x00, 0x00, 0x0C, 0x1E, 0x13, 0x11, 0x0F, 0x1F, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/* 32 * 14 os logos */
static const char PROGMEM windows_logo[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xbc, 0xbc, 0xbe, 0xbe, 0x00, 0xbe, 0xbe, 0xbf, 0xbf, 0xbf, 0xbf, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x07, 0x0f, 0x0f, 0x00, 0x0f, 0x0f, 0x1f, 0x1f, 0x1f, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static const char PROGMEM mac_logo[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0xf0, 0xf8, 0xf8, 0xf8, 0xf0, 0xf6, 0xfb, 0xfb, 0x38, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x07, 0x0f, 0x1f, 0x1f, 0x0f, 0x0f, 0x1f, 0x1f, 0x0f, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

typedef struct {
    const uint8_t *bitmap;
} oled_graphic_t;

#define OLED_GRAPHIC_BONGOCAT 3
#define OLED_GRAPHIC_LUNA     4

// The OLED framebuffer is 128x32: four pages, 128 bytes per page.
// Each paw occupies one 64x32 half (8 bytes per page).
#define BONGOCAT_PAGE_COUNT 4
#define BONGOCAT_PAGE_BYTES 128
#define BONGOCAT_HALF_BYTES 64

static uint8_t bongocat_framebuffer[512];
static uint8_t bongocat_display_buffer[512];
static bool    bongocat_framebuffer_initialized = false;
static bool    bongocat_last_left_down          = false;
static bool    bongocat_last_right_down         = false;
static bool    bongocat_frame_dirty             = true;
static uint8_t bongocat_last_wpm                = 0xFF;

// Shift the 128px bitmap left by 32px, reserving the rightmost 32px
// for the WPM readout. The cat remains visible; the table is cropped.
#define BONGOCAT_SHIFT_PIXELS 16
#define BONGOCAT_WPM_COLUMN   17

static void bongocat_copy_half(const uint8_t *frame, bool right_half) {
    const uint8_t half_offset = right_half ? BONGOCAT_HALF_BYTES : 0;

    for (uint8_t page = 0; page < BONGOCAT_PAGE_COUNT; page++) {
        const uint16_t offset = (uint16_t)page * BONGOCAT_PAGE_BYTES + half_offset;
        for (uint8_t i = 0; i < BONGOCAT_HALF_BYTES; i++) {
            bongocat_framebuffer[offset + i] = pgm_read_byte(&frame[offset + i]);
        }
    }
}

static void render_bongocat_narrow(void) {
    if (!bongocat_framebuffer_initialized) {
        // Start from the all-paws-up frame whenever this screen is entered.
        for (uint16_t i = 0; i < sizeof(bongocat_framebuffer); i++) {
            bongocat_framebuffer[i] = pgm_read_byte(&bongocat_paws_up[i]);
        }
        bongocat_last_left_down          = false;
        bongocat_last_right_down         = false;
        bongocat_framebuffer_initialized = true;
        bongocat_frame_dirty             = true;
    }

    if ((bool)oled_slave_data.bongo_left_down != bongocat_last_left_down) {
        bongocat_copy_half(oled_slave_data.bongo_left_down ? bongocat_paws_down : bongocat_paws_up, false);
        bongocat_last_left_down = oled_slave_data.bongo_left_down;
        bongocat_frame_dirty    = true;
    }

    if ((bool)oled_slave_data.bongo_right_down != bongocat_last_right_down) {
        bongocat_copy_half(oled_slave_data.bongo_right_down ? bongocat_paws_down : bongocat_paws_up, true);
        bongocat_last_right_down = oled_slave_data.bongo_right_down;
        bongocat_frame_dirty     = true;
    }

    const uint8_t wpm = oled_slave_data.wpm;
    const bool wpm_changed = wpm != bongocat_last_wpm;
    const bool frame_changed = bongocat_frame_dirty;

    // Rebuild and transfer the bitmap only when a paw actually changes.
    // WPM updates affect text alone, so they do not need a 512-byte redraw.
    if (bongocat_frame_dirty) {
        for (uint8_t page = 0; page < BONGOCAT_PAGE_COUNT; page++) {
            const uint16_t page_offset = (uint16_t)page * BONGOCAT_PAGE_BYTES;

            for (uint8_t x = 0; x < BONGOCAT_PAGE_BYTES - BONGOCAT_SHIFT_PIXELS; x++) {
                bongocat_display_buffer[page_offset + x] =
                    bongocat_framebuffer[page_offset + x + BONGOCAT_SHIFT_PIXELS];
            }

            for (uint8_t x = BONGOCAT_PAGE_BYTES - BONGOCAT_SHIFT_PIXELS; x < BONGOCAT_PAGE_BYTES; x++) {
                bongocat_display_buffer[page_offset + x] = 0;
            }
        }

        oled_clear();
        oled_set_cursor(0, 0);
        oled_write_raw((const char *)bongocat_display_buffer, sizeof(bongocat_display_buffer));

        // The right-side 32px column is 5 OLED text cells wide.
        // Center the static label alongside the changing WPM value.
        oled_set_cursor(BONGOCAT_WPM_COLUMN, 1);
        oled_write("wpm", false);
        bongocat_frame_dirty = false;
    }

    if (frame_changed || wpm_changed || bongocat_last_wpm == 0xFF) {
        char wpm_text[4] = {
            (char)('0' + (wpm / 100)),
            (char)('0' + ((wpm / 10) % 10)),
            (char)('0' + (wpm % 10)),
            '\0',
        };
        oled_set_cursor(BONGOCAT_WPM_COLUMN, 2);
        oled_write(wpm_text, false);
        bongocat_last_wpm = wpm;
    }
}

// Luna uses the portrait 32x128 canvas, with WPM at the top.
#define LUNA_ANIM_FRAME_DURATION 200
#define LUNA_JUMP_DURATION       300
#define LUNA_JUMP_REDRAW         16
#define LUNA_JUMP_HEIGHT         22

typedef enum {
    LUNA_STATE_BARK,
    LUNA_STATE_SNEAK,
    LUNA_STATE_SIT,
    LUNA_STATE_WALK,
    LUNA_STATE_RUN,
} luna_state_t;

static uint32_t luna_anim_timer = 0;
static uint32_t luna_jump_timer = 0;
static uint32_t luna_jump_redraw_timer = 0;
static uint8_t  luna_current_frame = 0;
static uint8_t  luna_last_wpm = 0xFF;
static uint8_t  luna_last_jump_id = 0;
static luna_state_t luna_last_state = LUNA_STATE_SIT;
static bool luna_initialized = false;
static bool luna_jump_active = false;
static const uint8_t *luna_last_frame = NULL;
static uint8_t luna_last_y_offset = 104;

static void luna_draw_bitmap(const uint8_t *frame, uint8_t y_offset, bool pixel_on) {
    // Luna is drawn in the 32x128 logical canvas used by OLED_ROTATION_270.
    // Each frame is 32px wide, stored as three 8px-high pages.
    // The same routine draws and erases a sprite, avoiding a full-screen clear.
    for (uint8_t page = 0; page < 3; page++) {
        for (uint8_t x = 0; x < 32; x++) {
            const uint8_t column = pgm_read_byte(&frame[page * 32 + x]);
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (column & (1U << bit)) {
                    oled_write_pixel(x, y_offset + page * 8 + bit, pixel_on);
                }
            }
        }
    }
}

static void render_luna_narrow(void) {
    const uint8_t wpm = oled_slave_data.wpm;
    luna_state_t state;

    if (oled_slave_data.shift_held) {
        state = LUNA_STATE_BARK;
    } else if (oled_slave_data.ctrl_held) {
        state = LUNA_STATE_SNEAK;
    } else if (wpm <= 10) {
        state = LUNA_STATE_SIT;
    } else if (wpm <= 40) {
        state = LUNA_STATE_WALK;
    } else {
        state = LUNA_STATE_RUN;
    }

    // A new jump ID starts a timed animation; holding Space cannot extend it.
    bool jump_started = false;
    if (oled_slave_data.jump_id != luna_last_jump_id) {
        luna_last_jump_id = oled_slave_data.jump_id;
        if (state == LUNA_STATE_WALK || state == LUNA_STATE_RUN) {
            luna_jump_active = true;
            jump_started = true;
            luna_jump_timer = timer_read32();
            luna_jump_redraw_timer = luna_jump_timer;
        }
    }

    const uint32_t jump_elapsed = timer_elapsed32(luna_jump_timer);
    const bool jump_finished = luna_jump_active && jump_elapsed >= LUNA_JUMP_DURATION;
    if (jump_finished) {
        luna_jump_active = false;
    }

    const bool first_render = !luna_initialized;
    const bool state_changed = first_render || state != luna_last_state;
    const bool frame_due = timer_elapsed32(luna_anim_timer) >= LUNA_ANIM_FRAME_DURATION;
    const bool wpm_changed = wpm != luna_last_wpm;
    const bool jump_frame_due = luna_jump_active && timer_elapsed32(luna_jump_redraw_timer) >= LUNA_JUMP_REDRAW;

    if (!state_changed && !frame_due && !wpm_changed && !jump_frame_due &&
        !jump_started && !jump_finished) {
        return;
    }

    if (state_changed) {
        luna_current_frame = 0;
        luna_anim_timer = timer_read32();
        // Do not carry a jump into an ineligible animation state.
        if (state == LUNA_STATE_SIT || state == LUNA_STATE_BARK || state == LUNA_STATE_SNEAK) {
            luna_jump_active = false;
        }
    } else if (frame_due) {
        luna_current_frame ^= 1;
        luna_anim_timer = timer_read32();
    }

    if (jump_frame_due || !luna_jump_active) {
        luna_jump_redraw_timer = timer_read32();
    }

    // Calculate a simple parabolic arc: fast takeoff, brief apex, then landing.
    uint8_t jump_height = 0;
    if (luna_jump_active) {
        const uint32_t t = timer_elapsed32(luna_jump_timer);
        const uint32_t d = LUNA_JUMP_DURATION;
        jump_height = (uint8_t)((4UL * LUNA_JUMP_HEIGHT * t * (d - t)) / (d * d));
    }
    const uint8_t y_offset = 104 - jump_height;

    const uint8_t *frame;
    switch (state) {
        case LUNA_STATE_BARK:
            frame = luna_bark[luna_current_frame];
            break;
        case LUNA_STATE_SNEAK:
            frame = luna_sneak[luna_current_frame];
            break;
        case LUNA_STATE_SIT:
            frame = luna_sit[luna_current_frame];
            break;
        case LUNA_STATE_WALK:
            frame = luna_walk[luna_current_frame];
            break;
        case LUNA_STATE_RUN:
        default:
            frame = luna_run[luna_current_frame];
            break;
    }

    // Clear the display only when entering Luna's screen. On animation updates,
    // erase the previous sprite in place and draw the new one over it.
    if (first_render) {
        oled_clear();
    } else if (luna_last_frame != NULL) {
        luna_draw_bitmap(luna_last_frame, luna_last_y_offset, false);
    }

    // WPM occupies a fixed area above Luna, so refresh it only when it changes.
    if (first_render || wpm_changed) {
        char wpm_text[4] = {
            (char)('0' + (wpm / 100)),
            (char)('0' + ((wpm / 10) % 10)),
            (char)('0' + (wpm % 10)),
            '\0',
        };
        oled_set_cursor(1, 0);
        oled_write("wpm", false);
        oled_set_cursor(1, 1);
        oled_write(wpm_text, false);
    }

    luna_draw_bitmap(frame, y_offset, true);
    luna_last_frame = frame;
    luna_last_y_offset = y_offset;
    luna_last_state = state;
    luna_last_wpm = wpm;
    luna_initialized = true;

    if (luna_jump_active) {
        luna_jump_redraw_timer = timer_read32();
    }
}

static const oled_graphic_t oled_graphics[] PROGMEM = {
    {signature},
    {karera},
    {bongocat_paws_up},
    {0}, // Luna is animated and rendered separately.
};

#define OLED_GRAPHIC_COUNT (1 + (sizeof(oled_graphics) / sizeof(oled_graphics[0])))

static uint8_t oled_graphic_index = 0;

void oled_graphic_advance(void) {
    oled_graphic_index = (oled_graphic_index + 1) % OLED_GRAPHIC_COUNT;
}

uint8_t oled_graphic_get_index(void) {
    return oled_graphic_index;
}

static void oled_graphic_set_index(uint8_t index) {
    if (index < OLED_GRAPHIC_COUNT && index != oled_graphic_index) {
        oled_graphic_index = index;
        if (index == OLED_GRAPHIC_BONGOCAT) {
            bongocat_framebuffer_initialized = false;
            bongocat_frame_dirty             = true;
        } else if (index == OLED_GRAPHIC_LUNA) {
            luna_initialized = false;
            luna_anim_timer = timer_read32();
        }
    }
}

static void print_graphic_narrow(void) {
    // The graphics registry starts at index 1; index 0 is lyrics.
    if (oled_slave_data.graphic_index == OLED_GRAPHIC_BONGOCAT) {
        render_bongocat_narrow();
        return;
    }
    if (oled_slave_data.graphic_index == OLED_GRAPHIC_LUNA) {
        render_luna_narrow();
        return;
    }

    uint8_t        slot   = oled_slave_data.graphic_index - 1;
    const uint8_t *bitmap = (const uint8_t *)pgm_read_ptr(&oled_graphics[slot]);
    oled_clear();
    oled_write_raw_P((const char *)bitmap, 512);
}

static uint8_t lyric_index = 0;

void lyric_advance(void) {
    lyric_index = (lyric_index + 1) % LYRIC_COUNT;
}

void lyric_set_index(uint8_t index) {
    if (index < LYRIC_COUNT) {
        lyric_index = index;
    }
}

uint8_t lyric_get_index(void) {
    return lyric_index;
}

// Called on the slave half when the master sends lyric and RGB Matrix state.
void oled_sync_slave_handler(uint8_t in_buflen, const void *in_data, uint8_t out_buflen, void *out_data) {
    (void)out_buflen;
    (void)out_data;

    if (in_buflen == sizeof(oled_sync_data_t)) {
        const oled_sync_data_t *data = (const oled_sync_data_t *)in_data;
        oled_slave_data              = *data;
        lyric_set_index(data->lyric_index);
        oled_graphic_set_index(data->graphic_index);
    }
}

static void print_lyric_narrow(void) {
    const char *text = (const char *)pgm_read_ptr(&lyric_sentences[lyric_index]);
    oled_clear();

    for (uint8_t row = 0; row < LYRIC_ROWS; row++) {
        char    line[LYRIC_COLS + 1];
        uint8_t len        = 0;
        uint8_t last_space = 0xFF;
        bool    finished   = false;

        while (len < LYRIC_COLS) {
            char c = (char)pgm_read_byte(text++);
            if (c == '\0') {
                finished = true;
                break;
            }
            if (c == '\n') {
                break;
            }
            line[len] = c;
            if (c == ' ') {
                last_space = len;
            }
            len++;
        }

        if (!finished && len == LYRIC_COLS && last_space != 0xFF) {
            // Rewind to just after the last space so the next row starts at a word.
            text -= (len - last_space);
            len = last_space;
        }
        line[len] = '\0';
        oled_set_cursor(0, row);
        oled_write(line, false);

        if (finished) {
            break;
        }
        while (pgm_read_byte(text) == ' ') {
            text++;
        }
    }
}

/* 5 x 8 lightning bolt */
// static void render_lightning(void) {
//     static const uint8_t bolt[8] = {
//         0b00110, 0b00100, 0b01100, 0b11111, 0b00110, 0b00100, 0b01000, 0b00000,
//     };
//
//     for (uint8_t y = 0; y < 8; y++) {
//         for (uint8_t x = 0; x < 5; x++) {
//             if (bolt[y] & (1U << (4 - x))) {
//                 oled_write_pixel(27 + x, y, true);
//             }
//         }
//     }
// }

// char wpm[16];

// Function to draw pixels when keys are pressed. Call this in oled_task_user

#define MATRIX_DISPLAY_X 8
#define MATRIX_DISPLAY_Y 110

static void print_matrix(void) {
    // Cache each row so unchanged key pixels are not rewritten on every OLED task.
    static uint16_t previous_rows[MATRIX_ROWS];
    static bool matrix_display_initialized = false;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        const uint16_t current_row = matrix_get_row(row);
        const uint16_t changed_bits = matrix_display_initialized
            ? (current_row ^ previous_rows[row])
            : ((1U << MATRIX_COLS) - 1U);

        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            if (changed_bits & (1U << col)) {
                const bool pressed = (current_row & (1U << col)) != 0;
                if (row >= 5) {
                    oled_write_pixel(MATRIX_DISPLAY_X - col + 14, MATRIX_DISPLAY_Y + row - 3, pressed);
                } else {
                    oled_write_pixel(MATRIX_DISPLAY_X + col + 2, MATRIX_DISPLAY_Y + row + 2, pressed);
                }
            }
        }

        previous_rows[row] = current_row;
    }

    // The border never changes; draw it once after the first matrix render.
    if (!matrix_display_initialized) {
        for (uint8_t x = 0; x < 18; x++) {
            oled_write_pixel(MATRIX_DISPLAY_X + x, MATRIX_DISPLAY_Y - 2, true);
            oled_write_pixel(MATRIX_DISPLAY_X + x, MATRIX_DISPLAY_Y + 9, true);
        }
        for (uint8_t y = 0; y < 9; y++) {
            oled_write_pixel(MATRIX_DISPLAY_X - 1, MATRIX_DISPLAY_Y + y - 1, true);
            oled_write_pixel(MATRIX_DISPLAY_X + 18, MATRIX_DISPLAY_Y + y - 1, true);
        }
        matrix_display_initialized = true;
    }
}

#ifdef RGB_MATRIX_ENABLE
#    include "rgb_matrix.h"
#    ifdef COMMUNITY_MODULE_PALETTEFX_ENABLE
#        include "palettefx.h"
#    endif

#endif

#ifdef RGB_MATRIX_ENABLE

static const char *get_rgb_matrix_effect_name(void) {
    if (!rgb_matrix_is_enabled()) {
        return "off       ";
    }

    switch (rgb_matrix_get_mode()) {
        case RGB_MATRIX_SOLID_COLOR:
            return "solid     ";

#    ifdef ENABLE_RGB_MATRIX_ALPHAS_MODS
        case RGB_MATRIX_ALPHAS_MODS:
            return "alpha     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_GRADIENT_UP_DOWN
        case RGB_MATRIX_GRADIENT_UP_DOWN:
            return "grdt updwn";
#    endif
#    ifdef ENABLE_RGB_MATRIX_GRADIENT_LEFT_RIGHT
        case RGB_MATRIX_GRADIENT_LEFT_RIGHT:
            return "grdt lftrg";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BREATHING
        case RGB_MATRIX_BREATHING:
            return "brthg     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_SAT
        case RGB_MATRIX_BAND_SAT:
            return "band satur";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_VAL
        case RGB_MATRIX_BAND_VAL:
            return "band value";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_PINWHEEL_SAT
        case RGB_MATRIX_BAND_PINWHEEL_SAT:
            return "pnwh satur";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_PINWHEEL_VAL
        case RGB_MATRIX_BAND_PINWHEEL_VAL:
            return "pnwh value";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_SPIRAL_SAT
        case RGB_MATRIX_BAND_SPIRAL_SAT:
            return "sprl satur";
#    endif
#    ifdef ENABLE_RGB_MATRIX_BAND_SPIRAL_VAL
        case RGB_MATRIX_BAND_SPIRAL_VAL:
            return "sprl value";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_ALL
        case RGB_MATRIX_CYCLE_ALL:
            return "cycl all  ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_LEFT_RIGHT
        case RGB_MATRIX_CYCLE_LEFT_RIGHT:
            return "cycl lftrg";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_UP_DOWN
        case RGB_MATRIX_CYCLE_UP_DOWN:
            return "cycl updwn";
#    endif
#    ifdef ENABLE_RGB_MATRIX_RAINBOW_MOVING_CHEVRON
        case RGB_MATRIX_RAINBOW_MOVING_CHEVRON:
            return "chvrn     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_OUT_IN
        case RGB_MATRIX_CYCLE_OUT_IN:
            return "cycl outin";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_OUT_IN_DUAL
        case RGB_MATRIX_CYCLE_OUT_IN_DUAL:
            return "cycl oi-du";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_PINWHEEL
        case RGB_MATRIX_CYCLE_PINWHEEL:
            return "cycl pnwhl";
#    endif
#    ifdef ENABLE_RGB_MATRIX_CYCLE_SPIRAL
        case RGB_MATRIX_CYCLE_SPIRAL:
            return "cycl spirl";
#    endif
#    ifdef ENABLE_RGB_MATRIX_DUAL_BEACON
        case RGB_MATRIX_DUAL_BEACON:
            return "beac dual";
#    endif
#    ifdef ENABLE_RGB_MATRIX_RAINBOW_BEACON
        case RGB_MATRIX_RAINBOW_BEACON:
            return "rnbw beacn";
#    endif
#    ifdef ENABLE_RGB_MATRIX_RAINBOW_PINWHEELS
        case RGB_MATRIX_RAINBOW_PINWHEELS:
            return "rnbw pnwhl";
#    endif
#    ifdef ENABLE_RGB_MATRIX_FLOWER_BLOOMING
        case RGB_MATRIX_FLOWER_BLOOMING:
            return "flwr bloom";
#    endif
#    ifdef ENABLE_RGB_MATRIX_RAINDROPS
        case RGB_MATRIX_RAINDROPS:
            return "rndrp     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_JELLYBEAN_RAINDROPS
        case RGB_MATRIX_JELLYBEAN_RAINDROPS:
            return "jelly     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_HUE_BREATHING
        case RGB_MATRIX_HUE_BREATHING:
            return "hue  brthg";
#    endif
#    ifdef ENABLE_RGB_MATRIX_HUE_PENDULUM
        case RGB_MATRIX_HUE_PENDULUM:
            return "hue  pndlm";
#    endif
#    ifdef ENABLE_RGB_MATRIX_HUE_WAVE
        case RGB_MATRIX_HUE_WAVE:
            return "hue  waves";
#    endif
#    ifdef ENABLE_RGB_MATRIX_PIXEL_FRACTAL
        case RGB_MATRIX_PIXEL_FRACTAL:
            return "pixl frctl";
#    endif
#    ifdef ENABLE_RGB_MATRIX_PIXEL_FLOW
        case RGB_MATRIX_PIXEL_FLOW:
            return "pixl flow ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_PIXEL_RAIN
        case RGB_MATRIX_PIXEL_RAIN:
            return "pixl rain ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_TYPING_HEATMAP
        case RGB_MATRIX_TYPING_HEATMAP:
            return "heatm     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_DIGITAL_RAIN
        case RGB_MATRIX_DIGITAL_RAIN:
            return "digi rain ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_SIMPLE
        case RGB_MATRIX_SOLID_REACTIVE_SIMPLE:
            return "reax simpl";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE
        case RGB_MATRIX_SOLID_REACTIVE:
            return "reax solid";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_WIDE
        case RGB_MATRIX_SOLID_REACTIVE_WIDE:
            return "reax wide ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTIWIDE
        case RGB_MATRIX_SOLID_REACTIVE_MULTIWIDE:
            return "reax mwide";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_CROSS
        case RGB_MATRIX_SOLID_REACTIVE_CROSS:
            return "reax crss ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTICROSS
        case RGB_MATRIX_SOLID_REACTIVE_MULTICROSS:
            return "reax mcrss ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_NEXUS
        case RGB_MATRIX_SOLID_REACTIVE_NEXUS:
            return "reax nexs ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS
        case RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS:
            return "reax mnexs";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SPLASH
        case RGB_MATRIX_SPLASH:
            return "splsh     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_MULTISPLASH
        case RGB_MATRIX_MULTISPLASH:
            return "msplh     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_SPLASH
        case RGB_MATRIX_SOLID_SPLASH:
            return "sold splsh";
#    endif
#    ifdef ENABLE_RGB_MATRIX_SOLID_MULTISPLASH
        case RGB_MATRIX_SOLID_MULTISPLASH:
            return "sold msplh";
#    endif
#    ifdef ENABLE_RGB_MATRIX_STARLIGHT
        case RGB_MATRIX_STARLIGHT:
            return "slght     ";
#    endif
#    ifdef ENABLE_RGB_MATRIX_STARLIGHT_SMOOTH
        case RGB_MATRIX_STARLIGHT_SMOOTH:
            return "slghtsmoot";
#    endif
#    ifdef ENABLE_RGB_MATRIX_STARLIGHT_DUAL_HUE
        case RGB_MATRIX_STARLIGHT_DUAL_HUE:
            return "slghtd-hue";
#    endif
#    ifdef ENABLE_RGB_MATRIX_STARLIGHT_DUAL_SAT
        case RGB_MATRIX_STARLIGHT_DUAL_SAT:
            return "slghtd-sat";
#    endif
#    ifdef ENABLE_RGB_MATRIX_RIVERFLOW
        case RGB_MATRIX_RIVERFLOW:
            return "river     ";
#    endif

#    ifdef COMMUNITY_MODULE_PALETTEFX_ENABLE
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_GRADIENT:
            return "pfx  grdnt";
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_FLOW:
            return "pfx  flow ";
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_RIPPLE:
            return "pfx  rpple";
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_SPARKLE:
            return "pfx  sprkl";
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_VORTEX:
            return "pfx  vortx";
        case RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_REACTIVE:
            return "pfx  react";
#    endif

        default:
            return "unkwn";
    }
}

// #ifdef COMMUNITY_MODULE_PALETTEFX_ENABLE
// static const char *get_palettefx_palette_name(void) {
//     // PaletteFx uses RGB Matrix hue as a palette selector.
//     uint8_t palette = (rgb_matrix_get_hue() / RGB_MATRIX_HUE_STEP) %
//                       palettefx_num_palettes();
//
//     switch (palette) {
//         case PALETTEFX_AFTERBURN:  return "aftrb";
//         case PALETTEFX_AMBER:      return "amber";
//         case PALETTEFX_BADWOLF:    return "badwf";
//         case PALETTEFX_CARNIVAL:   return "carnv";
//         case PALETTEFX_CLASSIC:    return "class";
//         case PALETTEFX_DRACULA:    return "drac";
//         case PALETTEFX_GROOVY:     return "groov";
//         case PALETTEFX_NOTPINK:    return "notpn";
//         case PALETTEFX_PHOSPHOR:   return "phos";
//         case PALETTEFX_POLARIZED:  return "polar";
//         case PALETTEFX_ROSEGOLD:   return "rosgd";
//         case PALETTEFX_SPORT:     return "sport";
//         case PALETTEFX_SYNTHWAVE:  return "synth";
//         case PALETTEFX_THERMAL:    return "therm";
//         case PALETTEFX_VIRIDIS:    return "virid";
//         case PALETTEFX_WATERMELON: return "wtrml";
//         default:                  return "unkwn";
//     }
// }
// #endif

#endif

#ifdef RGB_MATRIX_ENABLE
// QMK currently exposes OLED rotation through oled_init_user() only.
// The driver keeps these two state variables globally; updating them on
// the slave switches its software rendering map between 180 and 270 degrees.
extern oled_rotation_t oled_rotation;
extern uint8_t         oled_rotation_width;

static void set_slave_oled_rotation(oled_rotation_t rotation) {
    if (is_keyboard_master() || oled_rotation == rotation) {
        return;
    }

    oled_rotation       = rotation;
    oled_rotation_width = (rotation & OLED_ROTATION_90) ? OLED_DISPLAY_HEIGHT : OLED_DISPLAY_WIDTH;

    // Rebuild the complete buffer using the new coordinate system.
    oled_clear();
}

static void print_meta_value_narrow(const char *label, uint8_t value) {
    char value_text[4] = {(char)('0' + (value / 100)), (char)('0' + ((value / 10) % 10)), (char)('0' + (value % 10)), '\0'};

    oled_clear();

    // Header and three-digit value, centered on the 21-column display.
    oled_set_cursor(1, 0);
    oled_write(label, false);

    oled_set_cursor(1, 1);
    oled_write(value_text, false);

    // Portrait bar for a 128x32 OLED rendered at 270 degrees:
    // logical canvas is 32px wide by 128px tall.
    // A value of 0 is empty; 255 fills the complete bar.
    const uint8_t bar_x       = 8;
    const uint8_t bar_width   = 16;
    const uint8_t bar_top     = 32;
    const uint8_t bar_bottom  = 127;
    const uint8_t bar_height  = bar_bottom - bar_top + 1;
    uint8_t       fill_height = ((uint16_t)value * bar_height + 254) / 255;
    uint8_t       fill_top    = bar_bottom + 1 - fill_height;

    for (uint8_t x = bar_x; x < bar_x + bar_width; x++) {
        for (uint8_t y = fill_top; y <= bar_bottom && fill_height > 0; y++) {
            oled_write_pixel(x, y, true);
        }
    }
}

static void print_rgb_control_screen(void) {
    switch (oled_slave_data.setting) {
        case RGB_SETTING_HUE:
            print_meta_value_narrow("Hue", oled_slave_data.hue);
            break;
        case RGB_SETTING_SAT:
            print_meta_value_narrow("Sat", oled_slave_data.sat);
            break;
        case RGB_SETTING_VAL:
            print_meta_value_narrow("Val", oled_slave_data.val);
            break;
        case RGB_SETTING_SPEED:
            print_meta_value_narrow("Spd", oled_slave_data.speed);
            break;
        default:
            print_meta_value_narrow("Hue", oled_slave_data.hue);
            break;
    }
}

#endif

// Center the labels on the 32px-wide portrait display and extend active
// highlights across the entire width. Each glyph is 6px wide (5 columns).
static void print_selection_screen(void) {
    static const char *const labels[] = {" Nav ", " Sel ", " Chr ", " Wrd ", " Lne "};
    static const uint8_t rows[] = {1, 3, 8, 10, 12};

    oled_clear();
    for (uint8_t i = 0; i < 5; i++) {
        const bool active = (i == oled_slave_data.selection_mode) ||
                            (i >= 2 && (i - 2) == oled_slave_data.selection_granularity);
        oled_set_cursor(0, rows[i]);
        oled_write(labels[i], active); // 5 characters = 30 of 32 pixels

        // Fill the remaining two pixels at the right edge of an active row.
        if (active) {
            for (uint8_t y = rows[i] * 8; y < rows[i] * 8 + 8; y++) {
                oled_write_pixel(30, y, true);
                oled_write_pixel(31, y, true);
            }
        }
    }
}

// Slave OLED screen selection and rendering are kept separate so new
// screens can be added without changing the existing screen implementations.
typedef enum {
    OLED_SCREEN_LYRICS,
    OLED_SCREEN_GRAPHIC,
    OLED_SCREEN_RGB_CONTROL,
    OLED_SCREEN_SELECT,
} oled_screen_t;

static oled_screen_t oled_select_slave_screen(void) {
    if (get_highest_layer(layer_state) == _SELECT) {
        return OLED_SCREEN_SELECT;
    }
#ifdef RGB_MATRIX_ENABLE
    if (get_highest_layer(layer_state) == _OPT) {
        return OLED_SCREEN_RGB_CONTROL;
    }
#endif
    return oled_slave_data.graphic_index == 0 ? OLED_SCREEN_LYRICS : OLED_SCREEN_GRAPHIC;
}

static void oled_render_slave_screen(oled_screen_t screen) {
    static bool          previous_screen_valid = false;
    static oled_screen_t previous_screen;

    if (!previous_screen_valid || screen != previous_screen) {
        if (screen == OLED_SCREEN_GRAPHIC && oled_slave_data.graphic_index == OLED_GRAPHIC_BONGOCAT) {
            bongocat_framebuffer_initialized = false;
            bongocat_frame_dirty             = true;
        } else if (screen == OLED_SCREEN_GRAPHIC && oled_slave_data.graphic_index == OLED_GRAPHIC_LUNA) {
            luna_initialized = false;
            luna_anim_timer = timer_read32();
        }
        previous_screen       = screen;
        previous_screen_valid = true;
    }

    switch (screen) {
        case OLED_SCREEN_RGB_CONTROL:
#ifdef RGB_MATRIX_ENABLE
            set_slave_oled_rotation(OLED_ROTATION_270);
            print_rgb_control_screen();
#else
            set_slave_oled_rotation(OLED_ROTATION_180);
            print_lyric_narrow();
#endif
            break;

        case OLED_SCREEN_SELECT:
            set_slave_oled_rotation(OLED_ROTATION_270);
            print_selection_screen();
            break;

        case OLED_SCREEN_GRAPHIC:
            // Luna uses the same portrait orientation as the RGB controls.
            // Other bitmap graphics retain the normal landscape orientation.
            set_slave_oled_rotation(
                oled_slave_data.graphic_index == OLED_GRAPHIC_LUNA
                    ? OLED_ROTATION_270
                    : OLED_ROTATION_180
            );
            print_graphic_narrow();
            break;

        case OLED_SCREEN_LYRICS:
        default:
            set_slave_oled_rotation(OLED_ROTATION_180);
            print_lyric_narrow();
            break;
    }
}

static void print_logo_narrow(void) {
    oled_render_slave_screen(oled_select_slave_screen());
}

static void print_status_narrow(void) {
    // The master OLED is rotated 270 degrees, giving it a 32px-wide
    // logical canvas. Each 32-byte block is one 8px-high bitmap page.
    // Write each page separately so the lower half starts on the next row.
    const char *logo = (selection_os == SEL_OS_MAC) ? mac_logo : windows_logo;

    oled_set_cursor(0, 0);
    oled_write_raw_P(logo, 32);

    oled_set_cursor(0, 1);
    oled_write_raw_P(logo + 32, 32);

    oled_set_cursor(0, 3);
    oled_write("KY:  ", false);

    oled_set_cursor(0, 4);

    switch (get_highest_layer(default_layer_state)) {
        case _QWERTY:
            oled_write("qwrty", false);
            break;
        case _COLEMAK:
            oled_write("clmak", false);
            break;
        default:
            oled_write("symbl", false);
    }

    oled_set_cursor(0, 6);

    /* Print current layer */
    oled_write("LY:  ", false);

    oled_set_cursor(0, 7);

    switch (get_highest_layer(layer_state)) {
        case _QWERTY:
            oled_write("prime", false);
            break;
        case _RAISE:
            oled_write("navig", false);
            break;
        case _LOWER:
            oled_write("numer", false);
            break;
        case _ADJUST:
            oled_write("auxly", false);
            break;
        case _OPT:
            oled_write("rgbct", false);
            break;
        case _COLEMAK:
            oled_write("clmak", false);
            break;
        case _COLEMAK_PLAIN:
            oled_write("cmpln", false);
            break;
        case _SELECT:
            oled_write("selct", false);
            break;
        default:
            oled_write("undef", false);
    }

#ifdef RGB_MATRIX_ENABLE
    oled_set_cursor(0, 9);
    oled_write("LT:  ", false);

    oled_set_cursor(0, 10);
    oled_write(get_rgb_matrix_effect_name(), false);

// #ifdef COMMUNITY_MODULE_PALETTEFX_ENABLE
//     uint8_t mode = rgb_matrix_get_mode();
//     if (mode >= RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_GRADIENT &&
//         mode <= RGB_MATRIX_COMMUNITY_MODULE_PALETTEFX_REACTIVE) {
//         oled_set_cursor(0, 11);
//         oled_write("PL:  ", false);
//         oled_write(get_palettefx_palette_name(), false);
//     }
// #endif
#endif

    print_matrix();
}

oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    return is_keyboard_left() ? OLED_ROTATION_270 : OLED_ROTATION_180;
}

bool oled_task_user(void) {
    if (is_keyboard_master()) {
        print_status_narrow();
    } else {
        print_logo_narrow();
    }
    return false;
}
