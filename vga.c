#include "vga.h"
#include <stdint.h>
// Global variables - these will work with proper GOT setup
volatile uint8_t *vga_buffer = (volatile uint8_t *)0xB8000;
int cursor_x = 0;
int cursor_y = 0;
uint8_t current_color = 0x07; // White on black

// Global constants
const int VGA_WIDTH = 80;
const int VGA_HEIGHT = 25;

void clear_screen(void)
{
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i += 2)
    {
        vga_buffer[i] = ' ';
        vga_buffer[i + 1] = current_color;
    }
    cursor_x = 0;
    cursor_y = 0;
}

void scroll_screen(void)
{
    // Move all lines up
    for (int i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH * 2; i++)
    {
        vga_buffer[i] = vga_buffer[i + VGA_WIDTH * 2];
    }
    // Clear last line
    for (int i = (VGA_HEIGHT - 1) * VGA_WIDTH * 2; i < VGA_HEIGHT * VGA_WIDTH * 2; i += 2)
    {
        vga_buffer[i] = ' ';
        vga_buffer[i + 1] = current_color;
    }
}

void draw_vga_test_pattern()
{
    uint16_t *vga = (uint16_t *)0xB8000;
    int colors[] = {
        VGA_BLACK, VGA_BLUE, VGA_GREEN, VGA_CYAN,
        VGA_RED, VGA_MAGENTA, VGA_BROWN, VGA_LIGHT_GREY,
        VGA_DARK_GREY, VGA_LIGHT_BLUE, VGA_LIGHT_GREEN, VGA_LIGHT_CYAN,
        VGA_LIGHT_RED, VGA_LIGHT_MAGENTA, VGA_YELLOW, VGA_WHITE};

    for (int y = 0; y < 25; y++)
    { // VGA text mode is 80x25
        for (int x = 0; x < 80; x++)
        {
            uint8_t fg = colors[(x + y) % 16];
            uint8_t bg = colors[(y) % 16];
            vga[y * 80 + x] = (bg << 4) | fg | (' ' << 8); // Character = space
        }
    }
}

void putchar(char c)
{
    if (c == '\n')
    {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT)
        {
            cursor_y = VGA_HEIGHT - 1;
            scroll_screen();
        }
        return;
    }

    int index = (cursor_y * VGA_WIDTH + cursor_x) * 2;
    vga_buffer[index] = c;
    vga_buffer[index + 1] = current_color;

    cursor_x++;
    if (cursor_x >= VGA_WIDTH)
    {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT)
        {
            cursor_y = VGA_HEIGHT - 1;
            scroll_screen();
        }
    }
}

void print(const char *str)
{
    while (*str)
    {
        putchar(*str);
        str++;
    }
}

void print_hex(uint32_t value)
{
    const char *hex_chars = "0123456789ABCDEF";
    print("0x");
    for (int i = 7; i >= 0; i--)
    {
        putchar(hex_chars[(value >> (i * 4)) & 0xF]);
    }
}

uint8_t make_color(enum vga_colors fg, enum vga_colors bg) {
    return fg | (bg << 4);
}


void set_color(enum vga_colors fg, enum vga_colors bg) {
    current_color = make_color(fg, bg);
}