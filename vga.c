#include "vga.h"
#include "io.h"

static uint16_t* const VGA_BUFFER = (uint16_t*)0xB8000;
static uint8_t current_color = 0x0F; // default: white on black
static uint16_t cursor_position = 0;

/* Internal helper: move hardware cursor */
static void move_cursor() {
    outb(0x3D4, 0x0F);
    outb(0x3D5, cursor_position & 0xFF);
    outb(0x3D4, 0x0E);
    outb(0x3D5, (cursor_position >> 8) & 0xFF);
}

/* Scroll screen up by one line */
static void scroll() {
    if (cursor_position < VGA_WIDTH * VGA_HEIGHT) return;

    // Move each line up
    for (uint16_t y = 1; y < VGA_HEIGHT; y++) {
        for (uint16_t x = 0; x < VGA_WIDTH; x++) {
            VGA_BUFFER[(y - 1) * VGA_WIDTH + x] = VGA_BUFFER[y * VGA_WIDTH + x];
        }
    }

    // Clear last line
    uint16_t blank = ' ' | (current_color << 8);
    for (uint16_t x = 0; x < VGA_WIDTH; x++) {
        VGA_BUFFER[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = blank;
    }

    cursor_position -= VGA_WIDTH;
}

/* Set text color */
void set_color(uint8_t foreground, uint8_t background) {
    current_color = (background << 4) | (foreground & 0x0F);
}

/* Clear screen */
void clear_screen(void) {
    uint16_t blank = ' ' | (current_color << 8);
    for (uint16_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_BUFFER[i] = blank;
    }
    cursor_position = 0;
    move_cursor();
}

/* Print null-terminated string with \n support */
void print(const char* str) {
    while (*str) {
        char c = *str++;
        if (c == '\n') {
            cursor_position += VGA_WIDTH - (cursor_position % VGA_WIDTH);
        } else {
            VGA_BUFFER[cursor_position++] = c | (current_color << 8);
        }
        scroll();
    }
    move_cursor();
}

/* Fill screen with a test pattern */
void draw_vga_test_pattern(void) {
    const char pattern_chars[] = {'@', '#', '$', '%', '&', '*', '+', '=', '-', '~'};
    uint8_t num_chars = sizeof(pattern_chars) / sizeof(pattern_chars[0]);

    for (uint16_t y = 0; y < VGA_HEIGHT; y++) {
        for (uint16_t x = 0; x < VGA_WIDTH; x++) {
            // Generate color gradient: foreground varies along X, background along Y
            uint8_t fg = (x + y) % 16;
            uint8_t bg = (x * y) % 16;

            // Choose ASCII character from pattern_chars cyclically
            char c = pattern_chars[(x + y) % num_chars];

            VGA_BUFFER[y * VGA_WIDTH + x] = (bg << 12) | (fg << 8) | c;
        }
    }
    cursor_position = 0; // reset cursor after drawing
    move_cursor();
}
