#include "ApiClient.h"
#include "Config.h"

ApiClient::ApiClient()
    : _ssid(WIFI_SSID), _password(WIFI_PASSWORD), _apiKey(API_KEY), _lastHttpCode(0) {}

bool ApiClient::begin(const char *ssid, const char *password) {
    if (ssid) _ssid = ssid;
    if (password) _password = password;

    return ensureWiFi();
}

bool ApiClient::ensureWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
        return true;
    }

    Serial.printf("[ApiClient] Connecting to Wi-Fi: %s ...\n", _ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid, _password);

    // Wait up to WIFI_CONNECT_TIMEOUT_MS for station association
    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_CONNECT_TIMEOUT_MS) {
        delay(300);
        Serial.print(F("."));
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[ApiClient] Wi-Fi connected! IP: %s | MAC: %s\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.macAddress().c_str());
        return true;
    } else {
        Serial.println(F("[ApiClient] Wi-Fi connection failed (Timeout)."));
        return false;
    }
}

bool ApiClient::postTelemetry(const TelemetryPayload &payload, const LoRaPacketMeta &meta, int *outHttpCode) {
    if (!ensureWiFi()) {
        Serial.println(F("[ApiClient] Cannot send HTTP POST: No Wi-Fi connection."));
        _lastHttpCode = 0;
        if (outHttpCode) *outHttpCode = 0;
        return false;
    }

    HTTPClient http;
    http.begin(API_ENDPOINT_URL);
    http.setTimeout(API_TIMEOUT_MS);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-API-Key", _apiKey);

    // Serialize binary payload and RF metadata into the JSON schema expected by lora-telemetry-api
    char jsonBuffer[512];
    snprintf(jsonBuffer, sizeof(jsonBuffer),
        "{"
        "\"gatewayMac\":\"%s\","
        "\"deviceId\":\"0x%08X\","
        "\"packetId\":%u,"
        "\"environment\":{"
            "\"temperature\":%.2f,"
            "\"humidity\":%.2f,"
            "\"pressure\":%.2f"
        "},"
        "\"motion\":{"
            "\"accelX\":%.3f,"
            "\"accelY\":%.3f,"
            "\"accelZ\":%.3f"
        "},"
        "\"audio\":{"
            "\"peakAmplitude\":%d"
        "},"
        "\"power\":{"
            "\"batteryVoltage\":%.2f,"
            "\"current_mA\":%.2f"
        "},"
        "\"lora\":{"
            "\"rssi\":%.2f,"
            "\"snr\":%.2f,"
            "\"freqError\":%.2f"
        "}"
        "}",
        WiFi.macAddress().c_str(),
        payload.deviceId,
        payload.packetId,
        payload.temperature,
        payload.humidity,
        payload.pressure,
        payload.accelX,
        payload.accelY,
        payload.accelZ,
        payload.audioPeak,
        payload.batteryVoltage,
        payload.current_mA,
        meta.rssi,
        meta.snr,
        meta.freqError
    );

    Serial.printf("[ApiClient] Sending POST to %s...\n", API_ENDPOINT_URL);
    Serial.printf("[ApiClient] Payload: %s\n", jsonBuffer);

    int httpCode = http.POST((uint8_t*)jsonBuffer, strlen(jsonBuffer));
    _lastHttpCode = httpCode;
    if (outHttpCode) {
        *outHttpCode = httpCode;
    }

    bool success = false;
    if (httpCode > 0) {
        Serial.printf("[ApiClient] HTTP Response Code: %d\n", httpCode);
        if (httpCode >= 200 && httpCode < 300) {
            success = true;
            String response = http.getString();
            Serial.printf("[ApiClient] Server Response: %s\n", response.c_str());
        }
    } else {
        Serial.printf("[ApiClient] HTTP Request failed: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
    return success;
}
