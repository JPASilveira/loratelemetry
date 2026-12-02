#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Payload.h"
#include "LoRaReceiver.h"

enum class ApiPostStatus {
    IDLE,
    SENDING,
    SUCCESS,
    FAILED,
    NO_WIFI
};

class DisplayManager {
public:
    DisplayManager();

    /**
     * @brief Initializes OLED display on I2C bus.
     * @param wireBus I2C bus reference (e.g. Wire)
     * @param sda SDA pin
     * @param scl SCL pin
     * @param address I2C address (Default: 0x3C)
     * @return true if display initialized
     */
    bool begin(TwoWire &wireBus = Wire, int sda = 21, int scl = 22, uint8_t address = 0x3C);

    /**
     * @brief Shows initial boot screen.
     */
    void showBootScreen();

    /**
     * @brief Shows single status screen (used during initialization).
     */
    void showStatus(const char *title, const char *msg);

    /**
     * @brief Updates stored telemetry & status data.
     */
    void updateData(const TelemetryPayload &payload, const LoRaPacketMeta &meta, bool wifiConnected, ApiPostStatus apiStatus, int httpCode = 0);

    /**
     * @brief Sets API sending state directly.
     */
    void setApiStatus(ApiPostStatus status, int httpCode = 0);

    /**
     * @brief Sets Wi-Fi connection state.
     */
    void setWifiStatus(bool connected, const String &ip = "");

    /**
     * @brief Non-blocking tick called inside loop() to rotate through telemetry pages and update elapsed timers.
     */
    void tick();

    bool isReady() const { return _ready; }

private:
    Adafruit_SSD1306 _display;
    bool _ready;
    bool _hasData;

    TelemetryPayload _payload;
    LoRaPacketMeta   _meta;
    bool             _wifiConnected;
    String           _ipAddress;
    ApiPostStatus    _apiStatus;
    int              _lastHttpCode;
    unsigned long    _lastPacketReceivedTime;

    uint8_t          _currentPage;
    unsigned long    _lastPageSwitchTime;
    static constexpr unsigned long PAGE_DURATION_MS = 2800; // Switch page every 2.8s

    void drawHeader();
    void drawPage0_Environment();
    void drawPage1_MotionAndAudio();
    void drawPage2_LoRaDiagnostics();
    void drawPage3_ApiAndNetwork();
    void drawAwaitingScreen();
};
