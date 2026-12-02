/**
 * @file main.cpp
 * @brief Entry point for the ESP32 LoRa Telemetry Receiver (Gateway).
 *
 * Continuously listens for binary TelemetryPayload packets over LoRa (LLCC68),
 * displays real-time sensor readings and RF diagnostics on a local SSD1306 OLED
 * screen, and forwards each packet as authenticated JSON over Wi-Fi to the
 * lora-telemetry-api REST backend.
 */

#include <Arduino.h>
#include <Wire.h>

#include "Config.h"
#include "Payload.h"
#include "LoRaReceiver.h"
#include "DisplayManager.h"
#include "ApiClient.h"

// Gateway subsystem instances
static LoRaReceiver   loraReceiver;
static DisplayManager displayManager;
static ApiClient      apiClient;

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(500);

    Serial.println(F("\n======================================================="));
    Serial.println(F(" [LoRa IoT Gateway] Initializing System..."));
    Serial.println(F("======================================================="));

    // 1. Initialize OLED Display (I2C0: SDA=21, SCL=22)
    Serial.println(F("[Main] Initializing OLED Display..."));
    displayManager.begin(Wire, PIN_I2C0_SDA, PIN_I2C0_SCL, OLED_I2C_ADDRESS);

    // 2. Initialize LLCC68 LoRa Receiver via RadioLib (VSPI)
    Serial.println(F("[Main] Initializing LoRa LLCC68 Receiver..."));
    displayManager.showStatus("Initializing", "Configuring LoRa...");
    bool loraOk = loraReceiver.begin();
    if (!loraOk) {
        displayManager.showStatus("ERROR", "LoRa Module Failed!");
        Serial.println(F("[Main] FATAL ERROR: Failed to initialize LoRa module!"));
    }

    // 3. Connect to Wi-Fi network configured in Config.h
    Serial.println(F("[Main] Connecting to Wi-Fi..."));
    displayManager.showStatus("Wi-Fi", "Connecting...");
    bool wifiOk = apiClient.begin();
    if (wifiOk) {
        displayManager.showStatus("Wi-Fi Connected", apiClient.getIPAddress().c_str());
        displayManager.setWifiStatus(true, apiClient.getIPAddress());
    } else {
        displayManager.showStatus("Wi-Fi Warning", "No Connection!");
        displayManager.setWifiStatus(false);
    }
    delay(1200);

    Serial.println(F("[Main] Gateway active! Listening for incoming LoRa telemetry..."));
}

void loop() {
    TelemetryPayload currentPayload;
    LoRaPacketMeta currentMeta;

    // 1. Poll the LoRa transceiver for incoming telemetry packets
    if (loraReceiver.receive(currentPayload, currentMeta)) {
        // Immediately reflect new packet and SENDING status on OLED before blocking on HTTP
        displayManager.updateData(currentPayload, currentMeta, apiClient.isConnected(), ApiPostStatus::SENDING);
        displayManager.tick();

        // 2. Forward telemetry and RF link metrics to the REST API via HTTP POST
        int httpCode = 0;
        bool postSuccess = apiClient.postTelemetry(currentPayload, currentMeta, &httpCode);

        // 3. Update upload result indicator on OLED
        ApiPostStatus status = postSuccess ? ApiPostStatus::SUCCESS : ApiPostStatus::FAILED;
        if (!apiClient.isConnected()) {
            status = ApiPostStatus::NO_WIFI;
        }
        displayManager.setApiStatus(status, httpCode);
    }

    // Periodic Wi-Fi link supervision and automatic reconnection (every 10 seconds)
    static unsigned long lastWifiCheck = 0;
    if (millis() - lastWifiCheck > 10000) {
        lastWifiCheck = millis();
        bool connected = apiClient.isConnected();
        if (!connected) {
            connected = apiClient.ensureWiFi();
        }
        displayManager.setWifiStatus(connected, apiClient.getIPAddress());
    }

    // 4. Advance non-blocking OLED page carousel and elapsed-time display
    displayManager.tick();

    delay(20); // Short yield to keep watchdog fed and reduce busy-loop power draw
}
