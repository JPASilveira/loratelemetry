#include "AudioSensor.h"
#include <cmath>
#include <algorithm>

AudioSensor::AudioSensor(i2s_port_t port)
    : _i2sPort(port), _installed(false) {}

AudioSensor::~AudioSensor() {
    end();
}

bool AudioSensor::begin(int sck, int ws, int sd, uint32_t sampleRate) {
    // Reinstall cleanly if already initialized
    if (_installed) {
        end();
    }

    // Configure ESP32 I2S peripheral as Master Receiver for the 24-bit INMP441 microphone
    i2s_config_t i2sConfig = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = sampleRate,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT, // INMP441 L/R pin grounded selects Left channel
        .communication_format = i2s_comm_format_t(I2S_COMM_FORMAT_STAND_I2S),
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pinConfig = {
        .bck_io_num = sck,
        .ws_io_num = ws,
        .data_out_num = I2S_PIN_NO_CHANGE, // RX-only microphone requires no TX data pin
        .data_in_num = sd
    };

    esp_err_t err = i2s_driver_install(_i2sPort, &i2sConfig, 0, NULL);
    if (err != ESP_OK) {
        Serial.printf("[AudioSensor] Failed to install I2S driver: 0x%x\n", err);
        return false;
    }

    err = i2s_set_pin(_i2sPort, &pinConfig);
    if (err != ESP_OK) {
        Serial.printf("[AudioSensor] Failed to configure I2S pins: 0x%x\n", err);
        i2s_driver_uninstall(_i2sPort);
        return false;
    }

    // Clear stale DMA buffers prior to sampling
    i2s_zero_dma_buffer(_i2sPort);
    _installed = true;
    Serial.println(F("[AudioSensor] I2S driver initialized successfully for INMP441."));
    return true;
}

int32_t AudioSensor::readPeakAmplitude(size_t sampleCount) {
    if (!_installed) {
        return 0;
    }

    constexpr size_t CHUNK_SIZE = 128;
    int32_t samples[CHUNK_SIZE];
    size_t bytesRead = 0;
    size_t totalSamplesRead = 0;

    int32_t maxPeak = 0;

    // Read PCM audio in small chunks to avoid allocating a large stack buffer
    while (totalSamplesRead < sampleCount) {
        size_t samplesToRead = std::min(CHUNK_SIZE, sampleCount - totalSamplesRead);
        esp_err_t err = i2s_read(_i2sPort, samples, samplesToRead * sizeof(int32_t), &bytesRead, pdMS_TO_TICKS(100));

        if (err != ESP_OK || bytesRead == 0) {
            break;
        }

        size_t count = bytesRead / sizeof(int32_t);
        for (size_t i = 0; i < count; i++) {
            // INMP441 outputs 24-bit signed PCM MSB-aligned inside a 32-bit word;
            // arithmetic right shift by 8 restores the signed 24-bit sample value.
            int32_t sample = samples[i] >> 8;
            int32_t absVal = std::abs(sample);
            if (absVal > maxPeak) {
                maxPeak = absVal;
            }
        }
        totalSamplesRead += count;
    }

    return maxPeak;
}

void AudioSensor::end() {
    if (_installed) {
        // Release DMA buffers and disable I2S peripheral clocks to save power
        i2s_driver_uninstall(_i2sPort);
        _installed = false;
        Serial.println(F("[AudioSensor] I2S driver uninstalled."));
    }
}
