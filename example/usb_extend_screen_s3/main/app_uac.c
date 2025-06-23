/*
 * SPDX-FileCopyrightText: 2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app_usb.h"
#include "esp_log.h"
#include "usb_device_uac.h"
#include "bsp/esp-bsp.h"

static const char *TAG = "app_uac";

static esp_codec_dev_handle_t play_dev_handle;
static esp_codec_dev_handle_t record_dev_handle;

static esp_err_t uac_device_output_cb(uint8_t *buf, size_t len, void *arg)
{
    esp_err_t ret = ESP_OK;
    ret = esp_codec_dev_write(play_dev_handle, buf, len);
    return ret;
}

static esp_err_t uac_device_input_cb(uint8_t *buf, size_t len, size_t *bytes_read, void *arg)
{
    esp_err_t ret = ESP_OK;
    ret = esp_codec_dev_read(record_dev_handle, buf, len);
    *bytes_read = len;
    return ret;
}

static void uac_device_set_mute_cb(uint32_t mute, void *arg)
{
    ESP_LOGD(TAG, "uac_device_set_mute_cb: %"PRIu32"", mute);
    esp_codec_dev_set_out_mute(play_dev_handle, mute);
}

static void uac_device_set_volume_cb(uint32_t volume, void *arg)
{
    ESP_LOGD(TAG, "uac_device_set_volume_cb: %"PRIu32"", volume);
    esp_codec_dev_set_out_vol(play_dev_handle, volume);
}

esp_err_t app_uac_init(void)
{
    // bsp_extra_codec_init();
    // bsp_extra_codec_set_fs(CONFIG_UAC_SAMPLE_RATE, 16, CONFIG_UAC_SPEAKER_CHANNEL_NUM);

    play_dev_handle = bsp_audio_codec_speaker_init();
    assert((play_dev_handle) && "play_dev_handle not initialized");

    record_dev_handle = bsp_audio_codec_microphone_init();
    assert((record_dev_handle) && "record_dev_handle not initialized");


    esp_codec_dev_sample_info_t fs = {
        .sample_rate = CONFIG_UAC_SAMPLE_RATE,
        .channel = CONFIG_UAC_SPEAKER_CHANNEL_NUM,
        .bits_per_sample = 16,
    };

    if (play_dev_handle) {
        esp_codec_dev_close(play_dev_handle);
    }
    if (record_dev_handle) {
        esp_codec_dev_close(record_dev_handle);
        esp_codec_dev_set_in_gain(record_dev_handle, 24.0);
    }

    if (play_dev_handle) {
        esp_codec_dev_open(play_dev_handle, &fs);
    }
    if (record_dev_handle) {
        esp_codec_dev_open(record_dev_handle, &fs);
    }

    uac_device_config_t config = {
        .skip_phy_init = true,
        .output_cb = uac_device_output_cb,
        .input_cb = uac_device_input_cb,
        .set_mute_cb = uac_device_set_mute_cb,
        .set_volume_cb = uac_device_set_volume_cb,
        .cb_ctx = NULL,
    };

    uac_device_init(&config);

    return ESP_OK;
}
