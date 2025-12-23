#include <Arduino.h>

// ------------------- Edge Impulse -------------------
#include "edge-impulse-sdk/CMSIS/Core/Include/cmsis_compiler.h"
#ifndef __STATIC_FORCEINLINE
#define __STATIC_FORCEINLINE __attribute__((always_inline)) static inline
#endif
#ifndef __STATIC_INLINE
#define __STATIC_INLINE static inline
#endif
#include "Natnail-project-1_inferencing.h"

// ------------------- Grove libraries -------------------
#include <Wire.h>
#include "TM1637.h"      // Grove 4-Digit Display
#include "Ultrasonic.h"  // Grove Ultrasonic Ranger

// ------------------- NeoPixel (MakeCode neopixel equivalent) -------------------
#include <Adafruit_NeoPixel.h>

#define LED_PIN 19
#define NUM_LEDS 30

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// ------------------- Pins (match your MakeCode) -------------------
const int DISPLAY_CLK_PIN = 0;    // P0
const int DISPLAY_DIO_PIN = 14;   // P14
const int ULTRASONIC_PIN  = 1;    // P1
const int GESTURE_PIN     = 2;    // P2

const int NEAR_DISTANCE_CM = 60;

// ------------------- Grove objects -------------------
TM1637   display4(DISPLAY_CLK_PIN, DISPLAY_DIO_PIN);
Ultrasonic ultrasonic(ULTRASONIC_PIN);

// ------------------- State (ported from your Python) -------------------
bool in_knock     = false;
bool is_knock_now = false;
bool is_near      = false;

int  knock_sets   = 0;
int  last_gesture = 0;

unsigned long last_knock_ms = 0;

// ------------------- TinyML knock detection -------------------
// Same classifier logic as you had, just wrapped in a function.
// NOTE: features[] is uninitialized here – later you’ll plug in real audio.

bool detect_knock_ml() {
    float *features = (float*) malloc(EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE * sizeof(float));
    if (!features) {
        ei_printf("Failed to allocate features buffer\n");
        delay(10);
        return false;
    }

    signal_t signal;
    int err = numpy::signal_from_buffer(
        features,
        EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE,
        &signal
    );
    if (err != 0) {
        ei_printf("Failed to create signal (%d)\n", err);
        free(features);
        delay(10);
        return false;
    }

    ei_impulse_result_t result;
    EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
    if (res != EI_IMPULSE_OK) {
        ei_printf("run_classifier failed (%d)\n", res);
        free(features);
        delay(10);
        return false;
    }

    float knock_prob = 0.0f;

    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
        ei_printf("%s: %f\n",
                  result.classification[ix].label,
                  result.classification[ix].value);
        if (strcmp(result.classification[ix].label, "knock") == 0) {
            knock_prob = result.classification[ix].value;
        }
    }

    ei_printf("----\n");
    free(features);

    // threshold – adjust after testing
    return knock_prob > 0.8f;
}

// ------------------- Logic helpers (ported from MakeCode) -------------------

void show_knock_sets() {
    int n = knock_sets;
    if (n < 0) n = 0;
    if (n > 9999) n = 9999;

    int8_t digits[4];
    digits[0] = (n / 1000) % 10;
    digits[1] = (n / 100)  % 10;
    digits[2] = (n / 10)   % 10;
    digits[3] =  n         % 10;

    display4.display(digits);   // matches TM1637::display(int8_t[])

    Serial.print("Knock sets: ");
    Serial.println(knock_sets);
}



void blink_strip() {
    for (int i = 0; i < 3; i++) {
        // red
        for (int p = 0; p < strip.numPixels(); p++) {
            strip.setPixelColor(p, strip.Color(255, 0, 0));
        }
        strip.show();
        delay(150);

        // off
        strip.clear();
        strip.show();
        delay(150);
    }
}

float read_distance_cm() {
    return ultrasonic.MeasureInCentimeters();
}

int read_gesture_raw() {
    return digitalRead(GESTURE_PIN);  // like pins.digital_read_pin(GESTURE_PIN)
}

// ------------------- setup() -------------------

void setup() {
    Serial.begin(115200);
    while (!Serial) { }

    ei_printf("Edge Impulse firmware starting...\n");

    Wire.begin();

    // Grove 4-digit display setup (similar to display4.set(7) in MakeCode)
    display4.init();
    display4.set(7);       // brightness 0–7
    display4.display(0);

    // NeoPixel init
    strip.begin();
    strip.clear();
    strip.show();

    // Gesture pin as input
    pinMode(GESTURE_PIN, INPUT);

    show_knock_sets();
    Serial.println("Setup complete.");
}

// ------------------- loop() (MakeCode on_forever equivalent) -------------------

void loop() {
    // Gesture logic: rising edge => "HAPPY" event
    int gesture_now = read_gesture_raw();
    if (gesture_now == 1 && last_gesture == 0) {
        strip.clear();
        strip.show();
        Serial.println("Gesture: HAPPY");
    }
    last_gesture = gesture_now;

    // Ultrasonic distance
    float distance = read_distance_cm();
    is_near = (distance > 0 && distance < NEAR_DISTANCE_CM);

    // TinyML knock detection replaces level2 > knock_threshold
    is_knock_now = detect_knock_ml();

    // Knock event logic (same structure as your Python)
    if (is_near && is_knock_now && !in_knock) {
        in_knock = true;
        knock_sets += 1;
        show_knock_sets();
        blink_strip();
        Serial.println("SURPRISED: knock detected");
        last_knock_ms = millis();
    }

    // End of knock: simple timeout instead of sound_level drop
    if (in_knock && (millis() - last_knock_ms > 1000)) {
        in_knock = false;
        Serial.println("HOUSE state");
    }

    // equivalent of basic.pause(50)
    delay(50);
}
