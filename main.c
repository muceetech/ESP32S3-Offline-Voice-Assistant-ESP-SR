
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"

#include "esp_afe_sr_iface.h"
#include "esp_afe_sr_models.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"
#include "esp_wn_iface.h"
#include "esp_wn_models.h"

#include "audio_input.h"

#include "esp_wn_iface.h"
#include "esp_wn_models.h"
#include "esp_afe_sr_iface.h"
#include "esp_afe_sr_models.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"

#include "esp_process_sdkconfig.h"

static const char *TAG = "VOICE_ASSISTANT";

static const esp_afe_sr_iface_t *afe_handle = NULL;

static srmodel_list_t *models = NULL;

static volatile int task_flag = 0;
static volatile int wakeup_flag = 0;


/* ----------------------------------------------------
   AUDIO FEED TASK
   Reads INMP441 samples and feeds ESP-SR AFE
   ---------------------------------------------------- */

static void feed_Task(void *arg)
{
    esp_afe_sr_data_t *afe_data = (esp_afe_sr_data_t *)arg;

    int audio_chunksize =
        afe_handle->get_feed_chunksize(afe_data);

    int feed_channels =
        afe_handle->get_feed_channel_num(afe_data);

    ESP_LOGI(TAG, "AFE feed chunk: %d", audio_chunksize);
    ESP_LOGI(TAG, "AFE feed channels: %d", feed_channels);

    if (feed_channels != 1) {
        ESP_LOGE(TAG, "Expected one microphone channel");
        vTaskDelete(NULL);
        return;
    }

    int16_t *audio_buffer =
        malloc(audio_chunksize * sizeof(int16_t) * feed_channels);

    if (audio_buffer == NULL) {
        ESP_LOGE(TAG, "Audio buffer allocation failed");
        vTaskDelete(NULL);
        return;
    }

    while (task_flag) {

        esp_err_t ret = audio_input_read(
            audio_buffer,
            audio_chunksize * feed_channels,
            1000
        );

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "Microphone read failed: %s",
                     esp_err_to_name(ret));
            continue;
        }

        afe_handle->feed(afe_data, audio_buffer);
    }

    free(audio_buffer);

    ESP_LOGI(TAG, "Audio feed task stopped");

    vTaskDelete(NULL);
}


/* ----------------------------------------------------
   SPEECH RECOGNITION TASK
   WakeNet + English MultiNet
   ---------------------------------------------------- */

static void detect_Task(void *arg)
{
    esp_afe_sr_data_t *afe_data = (esp_afe_sr_data_t *)arg;

    int afe_chunksize =
        afe_handle->get_fetch_chunksize(afe_data);

    char *mn_name = esp_srmodel_filter(
        models,
        ESP_MN_PREFIX,
        ESP_MN_ENGLISH
    );

    if (mn_name == NULL) {
        ESP_LOGE(TAG, "English MultiNet model not found");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "MultiNet model: %s", mn_name);

    esp_mn_iface_t *multinet =
        esp_mn_handle_from_name(mn_name);

    if (multinet == NULL) {
        ESP_LOGE(TAG, "MultiNet interface unavailable");
        vTaskDelete(NULL);
        return;
    }

    model_iface_data_t *model_data =
        multinet->create(mn_name, 6000);

    if (model_data == NULL) {
        ESP_LOGE(TAG, "MultiNet initialization failed");
        vTaskDelete(NULL);
        return;
    }

    int mn_chunksize =
        multinet->get_samp_chunksize(model_data);

    ESP_LOGI(TAG, "AFE fetch chunk: %d", afe_chunksize);
    ESP_LOGI(TAG, "MultiNet chunk: %d", mn_chunksize);

    if (mn_chunksize != afe_chunksize) {
        ESP_LOGE(TAG, "AFE and MultiNet chunk sizes differ");
        multinet->destroy(model_data);
        vTaskDelete(NULL);
        return;
    }

    esp_mn_commands_update_from_sdkconfig(
        multinet,
        model_data
    );

    multinet->print_active_speech_commands(model_data);

    ESP_LOGI(TAG, "Waiting for wake word...");

    while (task_flag) {

        afe_fetch_result_t *res =
            afe_handle->fetch(afe_data);

        if (res == NULL || res->ret_value == ESP_FAIL) {
            ESP_LOGE(TAG, "AFE fetch error");
            break;
        }

        /* Wake word detected */

        if (res->wakeup_state == WAKENET_DETECTED) {

            ESP_LOGI(TAG, "WAKE WORD DETECTED");

            multinet->clean(model_data);

            wakeup_flag = 1;
        }

        /* Single microphone channel */

        if (wakeup_flag == 1) {

            esp_mn_state_t mn_state =
                multinet->detect(model_data, res->data);

            if (mn_state == ESP_MN_STATE_DETECTING) {
                continue;
            }

            if (mn_state == ESP_MN_STATE_DETECTED) {

                esp_mn_results_t *mn_result =
                    multinet->get_results(model_data);

                if (mn_result != NULL) {

                    for (int i = 0; i < mn_result->num; i++) {

                        ESP_LOGI(
                            TAG,
                            "COMMAND %d: ID=%d PHRASE=%d TEXT=%s PROB=%.3f",
                            i + 1,
                            mn_result->command_id[i],
                            mn_result->phrase_id[i],
                            mn_result->string,
                            mn_result->prob[i]
                        );
                    }
                }

                ESP_LOGI(TAG, "Command recognition complete");
            }

            if (mn_state == ESP_MN_STATE_TIMEOUT) {

                esp_mn_results_t *mn_result =
                    multinet->get_results(model_data);

                if (mn_result != NULL) {
                    ESP_LOGI(TAG, "Recognition timeout: %s",
                             mn_result->string);
                }

                afe_handle->enable_wakenet(afe_data);

                wakeup_flag = 0;

                ESP_LOGI(TAG, "Waiting for wake word again");
            }
        }
    }

    multinet->destroy(model_data);

    ESP_LOGI(TAG, "Detection task stopped");

    vTaskDelete(NULL);
}


/* ----------------------------------------------------
   APPLICATION ENTRY POINT
   ---------------------------------------------------- */

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 Voice Recognition Starting");

    /* Initialize INMP441 microphone */

    ESP_ERROR_CHECK(audio_input_init());

    ESP_LOGI(TAG, "INMP441 initialized");

    /* Load models from model partition */

    models = esp_srmodel_init("model");

    if (models == NULL) {
        ESP_LOGE(TAG, "Speech model partition initialization failed");
        return;
    }

    ESP_LOGI(TAG, "Speech models loaded");

    /* Single microphone input */

    afe_config_t *afe_config = afe_config_init(
        "M",
        models,
        AFE_TYPE_SR,
        AFE_MODE_LOW_COST
    );

    if (afe_config == NULL) {
        ESP_LOGE(TAG, "AFE configuration failed");
        return;
    }

    afe_handle = esp_afe_handle_from_config(afe_config);

    if (afe_handle == NULL) {
        ESP_LOGE(TAG, "AFE interface initialization failed");
        afe_config_free(afe_config);
        return;
    }

    esp_afe_sr_data_t *afe_data =
        afe_handle->create_from_config(afe_config);

    afe_config_free(afe_config);

    if (afe_data == NULL) {
        ESP_LOGE(TAG, "AFE data initialization failed");
        return;
    }

    ESP_LOGI(TAG, "AFE initialized successfully");

    /* Start independent tasks */

    task_flag = 1;

    BaseType_t detect_result = xTaskCreatePinnedToCore(
        detect_Task,
        "detect",
        8 * 1024,
        afe_data,
        5,
        NULL,
        1
    );

    BaseType_t feed_result = xTaskCreatePinnedToCore(
        feed_Task,
        "feed",
        8 * 1024,
        afe_data,
        5,
        NULL,
        0
    );

    if (detect_result != pdPASS || feed_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create recognition tasks");
        task_flag = 0;
        return;
    }

    ESP_LOGI(TAG, "Voice recognition tasks started");
}

