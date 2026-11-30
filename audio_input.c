#include "audio_input.h"

#include <stdint.h>
#include <stddef.h>

#include "driver/i2s_std.h"
#include "driver/gpio.h"

#include "freertos/FreeRTOS.h"

#include "esp_log.h"

#define I2S_PORT       I2S_NUM_0

#define I2S_BCLK       GPIO_NUM_4
#define I2S_WS         GPIO_NUM_5
#define I2S_DIN        GPIO_NUM_6

#define AUDIO_SAMPLE_RATE 16000

#define RAW_BUFFER_SIZE 512

static const char *TAG = "AUDIO_INPUT";

static i2s_chan_handle_t rx_handle = NULL;

/* Internal buffer for 32-bit I2S samples */
static int32_t raw_buffer[RAW_BUFFER_SIZE];


esp_err_t audio_input_init(void)
{
    esp_err_t ret;

    i2s_chan_config_t channel_config =
        I2S_CHANNEL_DEFAULT_CONFIG(
            I2S_PORT,
            I2S_ROLE_MASTER
        );

    ret = i2s_new_channel(
        &channel_config,
        NULL,
        &rx_handle
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2S channel creation failed");
        return ret;
    }

    i2s_std_config_t standard_config = {

        .clk_cfg =
            I2S_STD_CLK_DEFAULT_CONFIG(
                AUDIO_SAMPLE_RATE
            ),

        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
                I2S_DATA_BIT_WIDTH_32BIT,
                I2S_SLOT_MODE_MONO
            ),

        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK,
            .ws = I2S_WS,
            .dout = I2S_GPIO_UNUSED,
            .din = I2S_DIN,

            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false
            }
        }
    };

    /* INMP441 L/R connected to GND: left channel */
    standard_config.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    ret = i2s_channel_init_std_mode(
        rx_handle,
        &standard_config
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2S standard mode initialization failed");
        return ret;
    }

    ret = i2s_channel_enable(rx_handle);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2S channel enable failed");
        return ret;
    }

    ESP_LOGI(TAG, "INMP441 initialized");
    ESP_LOGI(TAG, "Sample rate: %d Hz", AUDIO_SAMPLE_RATE);
    ESP_LOGI(TAG, "I2S pins: BCLK=%d WS=%d DIN=%d",
             I2S_BCLK, I2S_WS, I2S_DIN);

    return ESP_OK;
}


esp_err_t audio_input_read(
    int16_t *pcm_buffer,
    size_t sample_count,
    uint32_t timeout_ms
)
{
    if (rx_handle == NULL || pcm_buffer == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    size_t samples_done = 0;

    while (samples_done < sample_count) {

        size_t remaining = sample_count - samples_done;

        size_t samples_to_read =
            remaining > RAW_BUFFER_SIZE
            ? RAW_BUFFER_SIZE
            : remaining;

        size_t bytes_read = 0;

        esp_err_t ret = i2s_channel_read(
            rx_handle,
            raw_buffer,
            samples_to_read * sizeof(int32_t),
            &bytes_read,
            pdMS_TO_TICKS(timeout_ms)
        );

        if (ret != ESP_OK) {
            return ret;
        }

        size_t samples_read = bytes_read / sizeof(int32_t);

        if (samples_read == 0) {
            return ESP_ERR_TIMEOUT;
        }

        for (size_t i = 0; i < samples_read; i++) {

            /*
             * INMP441:
             * 24-bit signed samples in 32-bit I2S slots.
             *
             * Convert to signed 16-bit PCM by taking
             * the upper 16 bits of the left-aligned sample.
             */

            pcm_buffer[samples_done + i] =
                (int16_t)(raw_buffer[i] >> 16);
        }

        samples_done += samples_read;
    }

    return ESP_OK;
}