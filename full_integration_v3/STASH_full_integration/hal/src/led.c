/* LED GPIO output for libgpiod 2.x (shared library libgpiod.so.3). */
#include "led.h"

#include <gpiod.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LED_COUNT 3
#define MAX_CHIPS 10

static struct gpiod_line_request *requests[LED_COUNT];
static unsigned int offsets[LED_COUNT];
static bool values[LED_COUNT];

// GPIO pins for the LED wiring
// NOTE: On the hardware LED yellow had to be removed because GPIO7 was not a compatible
// GPIO for LED output, however the code for yellow was kept, such that LED yellow represented the PAUSE state
static const char *const fixed_gpio_names[LED_COUNT] = {
    [LED_RED] = "GPIO14",
    [LED_YELLOW] = "GPIO7",
    [LED_GREEN] = "GPIO25"
};

// Requesting the GPIO line as output, to change the LED based on the user input 
static struct gpiod_line_request *request_output(struct gpiod_chip *chip,
                                               unsigned int offset)
{
    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    struct gpiod_line_config *config = gpiod_line_config_new();
    struct gpiod_request_config *request_config = gpiod_request_config_new();
    struct gpiod_line_request *request = NULL;

    if (settings && config && request_config) {
        gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
        gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE);
        gpiod_request_config_set_consumer(request_config, "stash-led-feedback");
        if (gpiod_line_config_add_line_settings(config, &offset, 1, settings) == 0)
            request = gpiod_chip_request_lines(chip, request_config, config);
    }

    if (request_config) gpiod_request_config_free(request_config);
    if (config) gpiod_line_config_free(config);
    if (settings) gpiod_line_settings_free(settings);
    return request;
}

// searches chip0 through chip9 for the GPIO line that the LED's use 
static int open_named_output(LedColor color, const char *line_name)
{
    char chip_path[40];
    for (int i = 0; i < MAX_CHIPS; ++i) {
        snprintf(chip_path, sizeof(chip_path), "/dev/gpiochip%d", i);
        struct gpiod_chip *chip = gpiod_chip_open(chip_path);
        if (!chip) continue;

        int offset = gpiod_chip_get_line_offset_from_name(chip, line_name);
        if (offset >= 0) {
            struct gpiod_line_request *req = request_output(chip, (unsigned int)offset);
            gpiod_chip_close(chip);
            if (!req) {
                fprintf(stderr, "LED: cannot request %s (busy or permission denied)\n", line_name);
                return -1;
            }
            requests[color] = req;
            offsets[color] = (unsigned int)offset;
            printf("LED: %s -> %s offset %d\n", line_name, chip_path, offset);
            return 0;
        }
        gpiod_chip_close(chip);
    }
    fprintf(stderr, "LED: GPIO line %s not found\n", line_name);
    return -1;
}

// Closing the GPIO output lines and turns off both LEDs
void Led_cleanup(void)
{
    for (int i = 0; i < LED_COUNT; ++i) {
        if (requests[i]) {
            gpiod_line_request_set_value(requests[i], offsets[i], GPIOD_LINE_VALUE_INACTIVE);
            gpiod_line_request_release(requests[i]);
            requests[i] = NULL;
        }
        values[i] = false;
    }
}

void Led_init(void)
{
    Led_cleanup();
    for (int i = 0; i < LED_COUNT; ++i) {
        if (open_named_output((LedColor)i, fixed_gpio_names[i]) != 0) {
            // Bug check: one unavaible GPIO won't affect the other LEDs 
            continue;
        }
        Led_setState((LedColor)i, false);
    }
}

// If the LED colour exists, sends it to the GPIO output 
// Only updates if GPIO line request goes through, then LED activates on hardware
void Led_setState(LedColor color, bool on)
{
    if (color < LED_RED || color > LED_GREEN || !requests[color]) return;
    if (gpiod_line_request_set_value(requests[color], offsets[color],
            on ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE) != 0) {
        perror("LED: set value");
        return;
    }
    values[color] = on;
}

// Stores the previous state of both LED's in RAM(for efficiency) 
bool Led_getState(LedColor color)
{
    if (color < LED_RED || color > LED_GREEN) return false;
    return values[color];
}
