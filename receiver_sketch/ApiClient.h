#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "Payload.h"
#include "LoRaReceiver.h"

class ApiClient {
public:
    ApiClient();

    /**
     * @brief Initializes the Wi-Fi connection.
     * @param ssid Wi-Fi SSID
     * @param password Wi-Fi password
     * @return true if connected successfully
     */
    bool begin(const char *ssid = nullptr, const char *password = nullptr);

    /**
     * @brief Verifies Wi-Fi connection and reconnects if disconnected.
     */
    bool ensureWiFi();

    /**
     * @brief Sends sensor telemetry and radio metrics to REST endpoint via HTTP POST (JSON) with fixed API Key header.
     * @param payload Telemetry payload received from sensor node
     * @param meta LoRa radio metrics (RSSI, SNR, frequency error)
     * @param outHttpCode Optional output variable for HTTP response code
     * @return true if server responded with 2xx HTTP status
     */
    bool postTelemetry(const TelemetryPayload &payload, const LoRaPacketMeta &meta, int *outHttpCode = nullptr);

    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
    String getIPAddress() const { return WiFi.localIP().toString(); }
    String getMacAddress() const { return WiFi.macAddress(); }
    int getLastHttpCode() const { return _lastHttpCode; }

private:
    const char *_ssid;
    const char *_password;
    const char *_apiKey;
    int         _lastHttpCode;
};
