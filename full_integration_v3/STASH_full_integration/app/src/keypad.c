#define _POSIX_C_SOURCE 200809L
#include "keypad.h"
#include "extras.h"
#include "hal/lcd.h"
#include <gpiod.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define ROWS 4
#define COLS 4
#define MAX_DIGITS 3

typedef struct {
    struct gpiod_chip *chip;
    struct gpiod_line_request *request;
    unsigned int offset;
} GpioLine;

// Keypad layout and GPIO configuration.
// Each row and column is assigned to a specific GPIO chip and line offset.
static const char keys[ROWS][COLS] = {
    {'1','2','3','A'}, {'4','5','6','B'},
    {'7','8','9','C'}, {'*','0','#','D'}
};
static const char *row_chips[ROWS] = {
    "/dev/gpiochip1", "/dev/gpiochip2", "/dev/gpiochip0", "/dev/gpiochip0"
};
static const unsigned int row_offsets[ROWS] = {38, 0, 7, 10}; // Row 2 uses named GPIO12
static const char *col_chips[COLS] = {
    "/dev/gpiochip2", "/dev/gpiochip2", "/dev/gpiochip2", "/dev/gpiochip1"
};
static const unsigned int col_offsets[COLS] = {15, 17, 7, 36};
static GpioLine rows[ROWS], cols[COLS];

// Pauses execution for the specified number of milliseconds.
static void delay_ms(long ms)
{
    struct timespec t = {ms / 1000, (ms % 1000) * 1000000L};
    nanosleep(&t, NULL);
}

// Releases GPIO line requests and closes the associated GPIO chip.
static void cleanup_line(GpioLine *line)
{
    if (line->request) gpiod_line_request_release(line->request);
    if (line->chip) gpiod_chip_close(line->chip);
    line->request = NULL;
    line->chip = NULL;
}

// Initializes an individual GPIO line as either an input or output.
// Input lines use pull-up bias, while output lines are initialized HIGH.
static int init_line(GpioLine *line, const char *path, unsigned int offset, bool output)
{
    line->offset = offset;
    line->chip = gpiod_chip_open(path);
    if (!line->chip) goto error;
    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config *config = gpiod_line_config_new();
    struct gpiod_request_config *req = gpiod_request_config_new();
    if (!settings || !config || !req) goto release;
    int rc = gpiod_line_settings_set_direction(settings,
        output ? GPIOD_LINE_DIRECTION_OUTPUT : GPIOD_LINE_DIRECTION_INPUT);
    if (rc == 0 && output)
        rc = gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_ACTIVE);
    if (rc == 0 && !output)
        rc = gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
    if (rc == 0) rc = gpiod_line_config_add_line_settings(config, &offset, 1, settings);
    if (rc == 0) {
        gpiod_request_config_set_consumer(req, "stash-keypad");
        line->request = gpiod_chip_request_lines(line->chip, req, config);
    }
release:
    if (settings) gpiod_line_settings_free(settings);
    if (config) gpiod_line_config_free(config);
    if (req) gpiod_request_config_free(req);
    if (line->request) return 0;
error:
    perror("Keypad GPIO init");
    cleanup_line(line);
    return -1;
}

/* GPIO12 was freed by removing the second buzzer. Resolve its actual chip/offset. */
// Searches available GPIO chips for a line using its GPIO name.
// Used to locate GPIO12 dynamically instead of relying on a fixed chip offset.
static int init_named_row(GpioLine *line, const char *gpio_name)
{
    for (int i = 0; i < 10; ++i) {
        char chip_path[32];
        snprintf(chip_path, sizeof(chip_path), "/dev/gpiochip%d", i);
        struct gpiod_chip *chip = gpiod_chip_open(chip_path);
        if (!chip) continue;
        int offset = gpiod_chip_get_line_offset_from_name(chip, gpio_name);
        gpiod_chip_close(chip);
        if (offset < 0) continue;
        if (init_line(line, chip_path, (unsigned int)offset, true) == 0) {
            printf("Keypad row 2: %s -> %s offset %d\n", gpio_name, chip_path, offset);
            return 0;
        }
        return -1;
    }
    fprintf(stderr, "Keypad: %s not found\n", gpio_name);
    return -1;
}

// Initializes all keypad row and column GPIO lines.
// Rows are configured as outputs and columns as inputs.
int keypad_init(void)
{
    for (int i = 0; i < ROWS; ++i)
        if ((i == 1 ? init_named_row(&rows[i], "GPIO12") :
             init_line(&rows[i], row_chips[i], row_offsets[i], true)) != 0) goto error;
    for (int i = 0; i < COLS; ++i)
        if (init_line(&cols[i], col_chips[i], col_offsets[i], false) != 0) goto error;
    return 0;
error:
    keypad_cleanup();
    return -1;
}

// Resets keypad row outputs and releases all GPIO resources.
void keypad_cleanup(void)
{
    for (int i = 0; i < ROWS; ++i) {
        if (rows[i].request)
            gpiod_line_request_set_value(rows[i].request, rows[i].offset,
                                        GPIOD_LINE_VALUE_ACTIVE);
        cleanup_line(&rows[i]);
    }
    for (int i = 0; i < COLS; ++i) cleanup_line(&cols[i]);
}


// Scans the 4x4 keypad by activating each row individually
// and checking the column inputs for a pressed key.
// Returns the corresponding character or '\0' if no key is pressed.
char keypad_scan(void)
{
    for (int r = 0; r < ROWS; ++r)
        if (gpiod_line_request_set_value(rows[r].request, rows[r].offset,
                                         GPIOD_LINE_VALUE_ACTIVE) < 0) return '\0';
    for (int r = 0; r < ROWS; ++r) {
        if (gpiod_line_request_set_value(rows[r].request, rows[r].offset,
                                         GPIOD_LINE_VALUE_INACTIVE) < 0) return '\0';
        delay_ms(1);
        for (int c = 0; c < COLS; ++c) {
            int val = gpiod_line_request_get_value(cols[c].request, cols[c].offset);
            if (val == GPIOD_LINE_VALUE_INACTIVE) {
                gpiod_line_request_set_value(rows[r].request, rows[r].offset,
                                             GPIOD_LINE_VALUE_ACTIVE);
                return keys[r][c];
            }
        }
        gpiod_line_request_set_value(rows[r].request, rows[r].offset,
                                     GPIOD_LINE_VALUE_ACTIVE);
    }
    return '\0';
}

// Continuously scans the keypad until a valid key press is detected.
// Includes debouncing and waits for the key to be released before returning.
char keypad_get_key(void)
{
    while (1) {
        Extras_update();
        char key = keypad_scan();
        if (key) {
            delay_ms(25);
            if (keypad_scan() == key) {
                while (keypad_scan()) { Extras_update(); delay_ms(10); }
                return key;
            }
        }
        delay_ms(10);
    }
}

// Updates the LCD to display the input prompt and currently entered digits.
static void entry_screen(const char *prompt, const char *digits)
{
    LCD_clear();
    LCD_setCursor(0, 0);
    LCD_printString(prompt);
    LCD_setCursor(1, 0);
    LCD_printString(digits[0] ? digits : "_");
}

// Handles numeric minute entry through the keypad.
// Supports up to three digits, '*' to cancel or clear,
// and '#' to confirm the entered value.
int keypad_enter_minutes(const char *prompt)
{
    char digits[MAX_DIGITS + 1] = "";
    int length = 0;
    entry_screen(prompt, digits);
    while (1) {
        char key = keypad_get_key();
        if (key >= '0' && key <= '9' && length < MAX_DIGITS) {
            digits[length++] = key;
            digits[length] = '\0';
            entry_screen(prompt, digits);
        } else if (key == '*') {
            if (length == 0) return -1;
            length = 0;
            digits[0] = '\0';
            entry_screen(prompt, digits);
        } else if (key == '#') {
            int value = atoi(digits);
            if (length > 0 && value >= 1 && value <= 999) return value;
            LCD_clear();
            LCD_setCursor(0, 0);
            LCD_printString("Range: 1-999");
            delay_ms(800);
            entry_screen(prompt, digits);
        }
    }
}
