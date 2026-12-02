#pragma once

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>
#include "Payload.h"

class LoRaManager {
public:
    LoRaManager();
    ~LoRaManager();

    /**
     * @brief Initializes SPI bus and LLCC68 radio module via RadioLib.
     * @return true if radio configured with RADIOLIB_ERR_NONE
     */
    bool begin();

    /**
     * @brief Transmits binary telemetry payload over LoRa.
     * @param payload Telemetry payload struct
     * @return true if transmission was successful
     */
    bool sendTelemetry(const TelemetryPayload &payload);

    /**
     * @brief Puts LLCC68 radio into low power sleep mode.
     */
    void sleep();

    bool isInitialized() const { return _initialized; }

private:
    Module *_module;
    LLCC68 *_radio;
    bool _initialized;
};
