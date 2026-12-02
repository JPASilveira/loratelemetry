#include "DisplayManager.h"
#include "Config.h"

DisplayManager::DisplayManager()
    : _display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET_PIN),
      _ready(false),
      _hasData(false),
      _wifiConnected(false),
      _ipAddress(""),
      _apiStatus(ApiPostStatus::IDLE),
      _lastHttpCode(0),
      _lastPacketReceivedTime(0),
      _currentPage(0),
      _lastPageSwitchTime(0) {
    memset(&_payload, 0, sizeof(_payload));
    memset(&_meta, 0, sizeof(_meta));
}

bool DisplayManager::begin(TwoWire &wireBus, int sda, int scl, uint8_t address) {
    wireBus.begin(sda, scl, I2C0_FREQUENCY);

    // Initialize internal charge pump (SSD1306_SWITCHCAPVCC) for 3.3V operation
    if (!_display.begin(SSD1306_SWITCHCAPVCC, address)) {
        Serial.println(F("[DisplayManager] Failed to initialize SSD1306 OLED!"));
        _ready = false;
        return false;
    }

    _ready = true;
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _display.display();

    showBootScreen();
    return true;
}

void DisplayManager::showBootScreen() {
    if (!_ready) return;

    _display.clearDisplay();
    _display.setTextSize(1);
    _display.setCursor(14, 6);
    _display.println(F("LoRa IoT Gateway"));
    _display.drawLine(0, 18, 128, 18, SSD1306_WHITE);
    _display.setCursor(0, 26);
    _display.println(F("Initializing system"));
    _display.setCursor(0, 40);
    _display.println(F("Starting radios..."));
    _display.display();
}

void DisplayManager::showStatus(const char *title, const char *msg) {
    if (!_ready) return;

    _display.clearDisplay();
    _display.setTextSize(1);
    _display.setCursor(0, 4);
    _display.println(title);
    _display.drawLine(0, 16, 128, 16, SSD1306_WHITE);
    _display.setCursor(0, 26);
    _display.println(msg);
    _display.display();
}

void DisplayManager::updateData(const TelemetryPayload &payload, const LoRaPacketMeta &meta, bool wifiConnected, ApiPostStatus apiStatus, int httpCode) {
    _payload = payload;
    _meta = meta;
    _wifiConnected = wifiConnected;
    _apiStatus = apiStatus;
    _lastHttpCode = httpCode;
    _hasData = true;
    _lastPacketReceivedTime = millis();
    _lastPageSwitchTime = millis();
    _currentPage = 0; // Jump back to Page 0 so fresh environmental readings appear immediately
}

void DisplayManager::setApiStatus(ApiPostStatus status, int httpCode) {
    _apiStatus = status;
    if (httpCode != 0) {
        _lastHttpCode = httpCode;
    }
}

void DisplayManager::setWifiStatus(bool connected, const String &ip) {
    _wifiConnected = connected;
    if (ip.length() > 0) {
        _ipAddress = ip;
    }
}

void DisplayManager::tick() {
    if (!_ready) return;

    unsigned long now = millis();

    // Rotate carousel across the 4 telemetry pages on a non-blocking timer
    if (_hasData && (now - _lastPageSwitchTime >= PAGE_DURATION_MS)) {
        _lastPageSwitchTime = now;
        _currentPage = (_currentPage + 1) % 4;
    }

    _display.clearDisplay();

    if (!_hasData) {
        drawAwaitingScreen();
    } else {
        drawHeader();
        switch (_currentPage) {
            case 0:
                drawPage0_Environment();
                break;
            case 1:
                drawPage1_MotionAndAudio();
                break;
            case 2:
                drawPage2_LoRaDiagnostics();
                break;
            case 3:
                drawPage3_ApiAndNetwork();
                break;
            default:
                drawPage0_Environment();
                break;
        }
    }

    _display.display();
}

void DisplayManager::drawHeader() {
    _display.setTextSize(1);
    _display.setCursor(0, 0);

    // Compact status bar: packet sequence, Wi-Fi state, and API upload state
    _display.printf("#%u|WF:%s|API:", _payload.packetId, _wifiConnected ? "OK" : "NC");

    switch (_apiStatus) {
        case ApiPostStatus::SENDING:
            _display.print(F("POST"));
            break;
        case ApiPostStatus::SUCCESS:
            _display.print(F("200"));
            break;
        case ApiPostStatus::FAILED:
            if (_lastHttpCode > 0) {
                _display.printf("%d", _lastHttpCode);
            } else {
                _display.print(F("ERR"));
            }
            break;
        case ApiPostStatus::NO_WIFI:
            _display.print(F("NW"));
            break;
        default:
            _display.print(F("--"));
            break;
    }

    // Horizontal divider below the status bar
    _display.drawLine(0, 9, 128, 9, SSD1306_WHITE);

    // Carousel page indicators anchored at the bottom-right corner
    for (int i = 0; i < 4; i++) {
        if (i == _currentPage) {
            _display.fillRect(100 + (i * 7), 58, 5, 4, SSD1306_WHITE);
        } else {
            _display.drawRect(100 + (i * 7), 58, 5, 4, SSD1306_WHITE);
        }
    }
}

void DisplayManager::drawPage0_Environment() {
    _display.setTextSize(1);
    _display.setCursor(0, 13);
    _display.println(F("[1/4 ENVIRONMENT]"));

    _display.setCursor(0, 25);
    _display.printf("Temp:     %.1f C\n", _payload.temperature);

    _display.setCursor(0, 36);
    _display.printf("Humidity: %.1f %%\n", _payload.humidity);

    _display.setCursor(0, 47);
    _display.printf("Pressure: %.0f hPa\n", _payload.pressure);
}

void DisplayManager::drawPage1_MotionAndAudio() {
    _display.setTextSize(1);
    _display.setCursor(0, 13);
    _display.println(F("[2/4 MOTION & AUDIO]"));

    _display.setCursor(0, 25);
    _display.printf("Acc X: %+.2f g\n", _payload.accelX);

    _display.setCursor(0, 36);
    _display.printf("Acc Y: %+.2f | Z: %+.2f\n", _payload.accelY, _payload.accelZ);

    _display.setCursor(0, 47);
    _display.printf("Audio Peak: %d\n", (int)_payload.audioPeak);
}

void DisplayManager::drawPage2_LoRaDiagnostics() {
    _display.setTextSize(1);
    _display.setCursor(0, 13);
    _display.println(F("[3/4 LoRa RF LINK]"));

    _display.setCursor(0, 25);
    _display.printf("RSSI:    %d dBm\n", (int)_meta.rssi);

    _display.setCursor(0, 36);
    _display.printf("SNR:     %+.1f dB\n", _meta.snr);

    _display.setCursor(0, 47);
    _display.printf("FreqErr: %+.0f Hz\n", _meta.freqError);
}

void DisplayManager::drawPage3_ApiAndNetwork() {
    _display.setTextSize(1);
    _display.setCursor(0, 13);
    _display.println(F("[4/4 API & POWER]"));

    _display.setCursor(0, 25);
    _display.printf("Battery:  %.2f V\n", _payload.batteryVoltage);

    _display.setCursor(0, 36);
    const char *statusStr = "Idle";
    if (_apiStatus == ApiPostStatus::SENDING) statusStr = "Sending...";
    else if (_apiStatus == ApiPostStatus::SUCCESS) statusStr = "Success (200)";
    else if (_apiStatus == ApiPostStatus::FAILED) statusStr = "Failed (Retry)";
    else if (_apiStatus == ApiPostStatus::NO_WIFI) statusStr = "No Wi-Fi";
    _display.printf("API Stat: %s\n", statusStr);

    _display.setCursor(0, 47);
    unsigned long elapsedSec = (millis() - _lastPacketReceivedTime) / 1000;
    _display.printf("Last RX:  %lus ago\n", elapsedSec);
}

void DisplayManager::drawAwaitingScreen() {
    _display.setTextSize(1);
    _display.setCursor(0, 2);
    _display.printf("GATEWAY | WF:%s\n", _wifiConnected ? "OK" : "NC");
    _display.drawLine(0, 12, 128, 12, SSD1306_WHITE);

    _display.setCursor(10, 22);
    _display.println(F("Awaiting LoRa..."));

    _display.setCursor(0, 38);
    if (_wifiConnected) {
        _display.printf("IP: %s\n", _ipAddress.c_str());
    } else {
        _display.println(F("Connecting Wi-Fi..."));
    }

    _display.setCursor(0, 52);
    _display.printf("Freq: %.1f MHz\n", LORA_FREQUENCY);
}
