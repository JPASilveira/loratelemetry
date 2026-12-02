#pragma once

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>
#include "Payload.h"

/**
 * @brief RF link quality metrics and packet counters captured upon LoRa reception.
 */
struct LoRaPacketMeta {
    float rssi;                  // Received Signal Strength Indicator (dBm)
    float snr;                   // Signal-to-Noise Ratio (dB)
    float freqError;             // Estimated carrier frequency offset (Hz)
    uint32_t totalPacketsReceived; // Cumulative count of valid packets received
    uint32_t totalPacketsError;    // Cumulative count of CRC or size errors
};

class LoRaReceiver {
public:
    LoRaReceiver();
    ~LoRaReceiver();

    /**
     * @brief Initializes SPI bus and LLCC68 in RX mode via RadioLib.
     * @return true if successfully initialized
     */
    bool begin();

    /**
     * @brief Polls and receives a telemetry packet if available.
     * @param payload Output decoded telemetry payload
     * @param meta Output signal and link metrics (RSSI, SNR, frequency error)
     * @return true if a valid packet was received
     */
    bool receive(TelemetryPayload &payload, LoRaPacketMeta &meta);

    LoRaPacketMeta getMetadata() const { return _meta; }
    bool isInitialized() const { return _initialized; }

private:
    Module *_module;
    LLCC68 *_radio;
    bool _initialized;
    LoRaPacketMeta _meta;
};
