#include "LoRaManager.h"
#include "Config.h"

LoRaManager::LoRaManager()
    : _module(nullptr), _radio(nullptr), _initialized(false) {}

LoRaManager::~LoRaManager() {
    if (_radio) {
        delete _radio;
        _radio = nullptr;
    }
    if (_module) {
        delete _module;
        _module = nullptr;
    }
}

bool LoRaManager::begin() {
    // Initialize VSPI bus with the pinout defined in Config.h
    SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS);

    // Create RadioLib HAL module and LLCC68 transceiver instances
    _module = new Module(PIN_LORA_NSS, PIN_LORA_DIO1, PIN_LORA_NRST, PIN_LORA_BUSY);
    _radio = new LLCC68(_module);

    // Configure external RF front-end switch pins (RXEN / TXEN) for antenna path routing
    _radio->setRfSwitchPins(PIN_LORA_RXEN, PIN_LORA_TXEN);

    // Initialize radio with modulation parameters matching the gateway receiver
    int state = _radio->begin(
        LORA_FREQUENCY,
        LORA_BANDWIDTH,
        LORA_SPREADING_FACTOR,
        LORA_CODING_RATE,
        LORA_SYNC_WORD,
        LORA_OUTPUT_POWER,
        LORA_PREAMBLE_LEN
    );

    if (state == RADIOLIB_ERR_NONE) {
        _initialized = true;
        Serial.println(F("[LoRaManager] LLCC68 successfully initialized for TX!"));
        return true;
    } else {
        _initialized = false;
        Serial.printf("[LoRaManager] Error initializing LLCC68! Code: %d\n", state);
        return false;
    }
}

bool LoRaManager::sendTelemetry(const TelemetryPayload &payload) {
    if (!_initialized || !_radio) {
        Serial.println(F("[LoRaManager] Radio not initialized. Cannot transmit."));
        return false;
    }

    Serial.printf("[LoRaManager] Transmitting packet #%u (%u bytes)...\n", payload.packetId, (unsigned)sizeof(payload));

    // Blocking transmission of the raw packed binary TelemetryPayload struct
    int state = _radio->transmit((uint8_t*)&payload, sizeof(payload));

    if (state == RADIOLIB_ERR_NONE) {
        Serial.println(F("[LoRaManager] Packet transmitted successfully!"));
        return true;
    } else if (state == RADIOLIB_ERR_PACKET_TOO_LONG) {
        Serial.println(F("[LoRaManager] Error: Packet too long!"));
        return false;
    } else if (state == RADIOLIB_ERR_TX_TIMEOUT) {
        Serial.println(F("[LoRaManager] Error: TX Timeout!"));
        return false;
    } else {
        Serial.printf("[LoRaManager] Transmission failed. Code: %d\n", state);
        return false;
    }
}

void LoRaManager::sleep() {
    if (_initialized && _radio) {
        // Place transceiver into ultra-low-power sleep prior to ESP32 Deep Sleep
        _radio->sleep();
        Serial.println(F("[LoRaManager] LLCC68 entered Sleep mode."));
    }
}
