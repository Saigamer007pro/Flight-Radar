// Pins and settings you may want to change.
#pragma once

// Round screen (GC9A01). All on one side of the ESP32 board.
#define PIN_TFT_DC   16
#define PIN_TFT_RST  17
#define PIN_TFT_CS   5
#define PIN_TFT_SCLK 18
#define PIN_TFT_MOSI 23
#define TFT_ROTATION 2      // 0 to 3. It's 2 because the pins point up inside the engine

// Knob (KY-040), five pins next to each other. The knob needs under 2 mA, so
// two ordinary pins can be its + and GND. That way nothing has to be soldered.
#define PIN_KNOB_CLK 32
#define PIN_KNOB_DT  33
#define PIN_KNOB_SW  25
#define PIN_KNOB_VCC 26
#define PIN_KNOB_GND 27

// Light inside the plane (KY-016)
#define PIN_LED_R 13
#define PIN_LED_G 12
#define PIN_LED_B 14

#define KNOB_STEP 4      // encoder steps per click. Use 2 if one click does nothing
#define FETCH_S   10     // seconds between updates (adsb.fi allows at most 1 a second)

static constexpr float A380_KM = 15;      // an A380 this close sets off the alert
static constexpr float NEAR_KM = 5;       // any plane this close makes the light glow
static constexpr float SWEEP_S = 4;       // one turn of the radar line
static constexpr float LOST_S = 60;       // forget a plane after this long without news
static constexpr float INFO_S = 45;       // go back to the radar by itself
