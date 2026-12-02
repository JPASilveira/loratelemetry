#pragma once

#include <Arduino.h>

/**
 * @file Config.h
 * @brief Hardware pinout, network credentials, and LoRa radio settings for the Receiver Gateway.
 */

// ============================================================================
// GENERAL CONFIGURATION & SERIAL
// ============================================================================
#define SERIAL_BAUD_RATE        115200       // UART baud rate for serial diagnostics

// ============================================================================
// WI-FI & REST API CONFIGURATION
// ============================================================================
// Replace the placeholder values below with your own network and API credentials
// before flashing the firmware. Never commit real credentials to version control.
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"
#define WIFI_CONNECT_TIMEOUT_MS 10000        // Maximum wait time for Wi-Fi association (ms)

// REST API Endpoint & Fixed Authentication Token (X-API-Key)
// Must match the TELEMETRY_API_KEY configured on the lora-telemetry-api backend.
#define API_ENDPOINT_URL        "http://your-api-host:8080/api/v1/telemetry"
#define API_KEY                 "YOUR_FIXED_API_KEY_SECRET_TOKEN"
#define API_TIMEOUT_MS          5000         // HTTP request timeout in milliseconds

// ============================================================================
// I2C BUS 0 & OLED DISPLAY (SSD1306)
// ============================================================================
#define PIN_I2C0_SDA            21           // Primary I2C data line (Wire)
#define PIN_I2C0_SCL            22           // Primary I2C clock line (Wire)
#define I2C0_FREQUENCY          400000UL     // Fast-mode I2C clock (400 kHz)

#define SCREEN_WIDTH            128          // OLED width in pixels
#define SCREEN_HEIGHT           64           // OLED height in pixels
#define OLED_RESET_PIN          -1           // -1 indicates sharing the ESP32 reset pin
#define OLED_I2C_ADDRESS        0x3C         // Default SSD1306 I2C address

// ============================================================================
// SPI & LoRa CONTROL PINS (LLCC68 Module on VSPI)
// ============================================================================
#define PIN_LORA_SCK            18           // VSPI Serial Clock
#define PIN_LORA_MISO           19           // VSPI Master In Slave Out
#define PIN_LORA_MOSI           23           // VSPI Master Out Slave In
#define PIN_LORA_NSS            5            // SPI Chip Select (CS)
#define PIN_LORA_NRST           17           // Active-low hardware reset
#define PIN_LORA_BUSY           16           // Radio busy indicator pin
#define PIN_LORA_DIO1           4            // Hardware interrupt pin (TX/RX done)
#define PIN_LORA_TXEN           25           // External RF switch TX enable
#define PIN_LORA_RXEN           26           // External RF switch RX enable

// LoRa Radio Parameters (must strictly match the Transmitter Node)
#define LORA_FREQUENCY          433.0        // Carrier frequency in MHz (adjust per local regulation)
#define LORA_BANDWIDTH          125.0        // Signal bandwidth in kHz
#define LORA_SPREADING_FACTOR   9            // Spreading factor (SF7 - SF12)
#define LORA_CODING_RATE        7            // Error coding rate denominator (7 = 4/7)
#define LORA_SYNC_WORD          0x12         // Private network sync word for SX126x/LLCC68
#define LORA_OUTPUT_POWER       22           // Maximum TX output power in dBm (+22 dBm)
#define LORA_PREAMBLE_LEN       8            // Preamble length in symbols
