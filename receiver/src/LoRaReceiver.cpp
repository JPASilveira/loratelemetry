#include "LoRaReceiver.h"
#include "Config.h"

LoRaReceiver::LoRaReceiver()
    : _module(nullptr), _radio(nullptr), _initialized(false) {
    _meta.rssi = 0.0f;
    _meta.snr = 0.0f;
    _meta.freqError = 0.0f;
    _meta.totalPacketsReceived = 0;
    _meta.totalPacketsError = 0;
}

LoRaReceiver::~LoRaReceiver() {
    if (_radio) {
        delete _radio;
        _radio = nullptr;
    }
    if (_module) {
        delete _module;
        _module = nullptr;
    }
}

bool LoRaReceiver::begin() {
    // Initialize VSPI bus using the pins declared in Config.h
    SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS);

    // Instantiate RadioLib HAL wrapper and LLCC68 transceiver driver
    _module = new Module(PIN_LORA_NSS, PIN_LORA_DIO1, PIN_LORA_NRST, PIN_LORA_BUSY);
    _radio = new LLCC68(_module);

    // Bind external RF switch control pins so RX/TX paths switch automatically
    _radio->setRfSwitchPins(PIN_LORA_RXEN, PIN_LORA_TXEN);

    // Configure LoRa physical layer parameters (must match Transmitter Node)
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
        Serial.println(F("[LoRaReceiver] LLCC68 receiver initialized and listening!"));
        return true;
    } else {
        _initialized = false;
        Serial.printf("[LoRaReceiver] Failed to initialize LLCC68! Error code: %d\n", state);
        return false;
    }
}

bool LoRaReceiver::receive(TelemetryPayload &payload, LoRaPacketMeta &meta) {
    if (!_initialized || !_radio) {
        return false;
    }

    // Allocate receive buffer slightly larger than the expected packed struct
    uint8_t buffer[sizeof(TelemetryPayload) + 8];
    size_t len = sizeof(buffer);

    int state = _radio->receive(buffer, len);

    if (state == RADIOLIB_ERR_NONE) {
        if (len >= sizeof(TelemetryPayload)) {
            // Copy raw bytes directly into the packed TelemetryPayload struct
            memcpy(&payload, buffer, sizeof(TelemetryPayload));

            // Capture RF link diagnostics from the radio for the last received packet
            _meta.rssi = _radio->getRSSI();
            _meta.snr = _radio->getSNR();
            _meta.freqError = _radio->getFrequencyError();
            _meta.totalPacketsReceived++;

            meta = _meta;

            Serial.println(F("\n------------------------------------------------"));
            Serial.printf("[LoRaReceiver] Packet #%u received successfully!\n", payload.packetId);
            Serial.printf("  Device ID: 0x%08X\n", payload.deviceId);
            Serial.printf("  RSSI: %.2f dBm | SNR: %.2f dB | Freq Err: %.2f Hz\n", _meta.rssi, _meta.snr, _meta.freqError);
            Serial.println(F("------------------------------------------------"));
            return true;
        } else {
            Serial.printf("[LoRaReceiver] Packet with invalid size received (%u bytes)!\n", (unsigned)len);
            _meta.totalPacketsError++;
            return false;
        }
    } else if (state == RADIOLIB_ERR_RX_TIMEOUT) {
        // Normal condition when no packet arrives within the receive window
        return false;
    } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
        Serial.println(F("[LoRaReceiver] CRC Mismatch in received packet!"));
        _meta.totalPacketsError++;
        return false;
    } else {
        return false;
    }
}
