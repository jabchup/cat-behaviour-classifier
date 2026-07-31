#ifndef CONFIG_H
#define CONFIG_H

/* Constant defines -------------------------------------------------------- */
#define CONVERT_G_TO_MS2     9.80665f
#define MAX_ACCEPTED_RANGE   15.0f        // starting 03/2022, models are generated setting range to +-2, but this example use Arudino library which set range to +-4g. If you are using an older model, ignore this value and use 4.0f instead
#define CONFIDENCE_THRESHOLD 0.6f

#define LEDR 23
#define LEDG 18
#define LED 12

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET -1

#endif