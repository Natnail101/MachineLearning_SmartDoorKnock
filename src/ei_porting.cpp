#include <Arduino.h>
#include <stdarg.h>
#include <stdlib.h>
#include "edge-impulse-sdk/porting/ei_classifier_porting.h"

// Provide the essential porting functions required by Edge Impulse

EI_IMPULSE_ERROR ei_run_impulse_check_canceled() {
    return EI_IMPULSE_OK;
}

EI_IMPULSE_ERROR ei_sleep(int32_t time_ms) {
    delay(time_ms);
    return EI_IMPULSE_OK;
}

uint64_t ei_read_timer_ms() {
    return (uint64_t)millis();
}

uint64_t ei_read_timer_us() {
    return (uint64_t)micros();
}

void ei_serial_set_baudrate(int baudrate) {
    Serial.begin(baudrate);
}

void ei_putchar(char c) {
    Serial.write(c);
}

char ei_getchar() {
    if (Serial.available() > 0) {
        return (char)Serial.read();
    }
    return 0;
}

__attribute__((weak)) void ei_printf(const char *format, ...) {
    static char print_buf[256];
    va_list args;
    va_start(args, format);
    vsnprintf(print_buf, sizeof(print_buf), format, args);
    va_end(args);
    Serial.print(print_buf);
}

__attribute__((weak)) void ei_printf_float(float f) {
    Serial.print(f, 6);
}

__attribute__((weak)) void *ei_malloc(size_t size) {
    return malloc(size);
}

__attribute__((weak)) void *ei_calloc(size_t nitems, size_t size) {
    return calloc(nitems, size);
}

__attribute__((weak)) void ei_free(void *ptr) {
    free(ptr);
}

#if defined(__cplusplus) && EI_C_LINKAGE == 1
extern "C" {
#endif

__attribute__((weak)) void DebugLog(const char* s) {
    ei_printf("%s", s);
}

#if defined(__cplusplus) && EI_C_LINKAGE == 1
}
#endif
