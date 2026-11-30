#ifndef AUDIO_INPUT_H
#define AUDIO_INPUT_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

esp_err_t audio_input_init(void);

esp_err_t audio_input_read(
    int16_t *pcm_buffer,
    size_t sample_count,
    uint32_t timeout_ms
);

#endif