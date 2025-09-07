#ifndef VGA_HEADER
#define VGA_HEADER

#include <stdint.h>
// Color definitions
enum vga_colors
{
    VGA_BLACK = 0,
    VGA_BLUE = 1,
    VGA_GREEN = 2,
    VGA_CYAN = 3,
    VGA_RED = 4,
    VGA_MAGENTA = 5,
    VGA_BROWN = 6,
    VGA_LIGHT_GREY = 7,
    VGA_DARK_GREY = 8,
    VGA_LIGHT_BLUE = 9,
    VGA_LIGHT_GREEN = 10,
    VGA_LIGHT_CYAN = 11,
    VGA_LIGHT_RED = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_YELLOW = 14,
    VGA_WHITE = 15
};

// Global variables - these will work with proper GOT setup
extern volatile uint8_t *vga_buffer;
extern int cursor_x;
extern int cursor_y;
extern uint8_t current_color;

// Global constants
extern const int VGA_WIDTH;
extern const int VGA_HEIGHT;

void clear_screen(void);

void scroll_screen(void);

void draw_vga_test_pattern();

void putchar(char c);

void print(const char *str);

void print_hex(uint32_t value);

void set_color(enum vga_colors fg, enum vga_colors bg);

uint8_t make_color(enum vga_colors fg, enum vga_colors bg);
#endif