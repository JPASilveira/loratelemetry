#pragma once

#include <Arduino.h>
#include <driver/i2s.h>

class AudioSensor {
public:
    AudioSensor(i2s_port_t port = I2S_NUM_0);
    ~AudioSensor();

    /**
     * @brief Initializes the native ESP-IDF I2S interface for the INMP441 microphone.
     * @param sck BCLK/SCK pin (Default: 14)
     * @param ws LRCLK/WS pin (Default: 15)
     * @param sd DOUT/SD pin (Default: 13)
     * @param sampleRate Sampling rate in Hz (Default: 44100)
     * @return true if I2S driver installed successfully
     */
    bool begin(int sck = 14, int ws = 15, int sd = 13, uint32_t sampleRate = 44100);

    /**
     * @brief Samples audio and calculates peak amplitude.
     * @param sampleCount Number of samples to read (Default: 1024)
     * @return Maximum absolute peak amplitude found
     */
    int32_t readPeakAmplitude(size_t sampleCount = 1024);

    /**
     * @brief Uninstalls I2S driver to release resources and save power before Deep Sleep.
     */
    void end();

    bool isInitialized() const { return _installed; }

private:
    i2s_port_t _i2sPort;
    bool _installed;
};
