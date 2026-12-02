#pragma once

#include <Arduino.h>

/**
 * @file Config.h
 * @brief Hardware pinout, peripheral parameters, and LoRa radio settings for the Transmitter Node.
 */

// ============================================================================
// GENERAL CONFIGURATION & DEVICE IDENTIFICATION
// ============================================================================
#define DEVICE_ID               0x00010001   // Unique 32-bit identifier for this sensor node
#define SLEEP_DURATION_MINUTES  5            // Deep Sleep interval between telemetry cycles
#define SLEEP_DURATION_US       ((uint64_t)SLEEP_DURATION_MINUTES * 60ULL * 1000000ULL)
#define SERIAL_BAUD_RATE        115200       // UART baud rate for serial diagnostics

// ============================================================================
// I2C BUS 0 (Environmental Sensors: AHT20 + BMP280, Future INA219)
// ============================================================================
#define PIN_I2C0_SDA            21           // Primary I2C data line (Wire)
#define PIN_I2C0_SCL            22           // Primary I2C clock line (Wire)
#define I2C0_FREQUENCY          400000UL     // Fast-mode I2C clock (400 kHz)

// Expected I2C slave addresses on Bus 0
#define AHT20_I2C_ADDR          0x38
#define BMP280_I2C_ADDR_PRIMARY 0x76
#define BMP280_I2C_ADDR_SEC     0x77

// ============================================================================
// I2C BUS 1 (Motion Sensor: MPU-9250)
// Isolated on a secondary bus to avoid address/timing conflicts with Bus 0
// ============================================================================
#define PIN_I2C1_SDA            32           // Secondary I2C data line (Wire1)
#define PIN_I2C1_SCL            33           // Secondary I2C clock line (Wire1)
#define I2C1_FREQUENCY          400000UL     // Fast-mode I2C clock (400 kHz)
#define MPU9250_I2C_ADDR        0x68         // Default address when AD0 pin is pulled low

// ============================================================================
// I2S BUS (INMP441 Digital MEMS Microphone)
// ============================================================================
#define PIN_I2S_SCK             14           // Serial Clock / Bit Clock (BCLK)
#define PIN_I2S_WS              15           // Word Select / Left-Right Clock (LRCLK)
#define PIN_I2S_SD              13           // Serial Data Output from microphone (DOUT)
#define I2S_SAMPLE_RATE         44100        // Audio sampling rate in Hz
#define I2S_READ_SAMPLES        1024         // Number of PCM samples inspected per wake cycle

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

// LoRa Radio Parameters (must strictly match the Receiver Gateway)
#define LORA_FREQUENCY          433.0        // Carrier frequency in MHz (adjust per local regulation)
#define LORA_BANDWIDTH          125.0        // Signal bandwidth in kHz
#define LORA_SPREADING_FACTOR   9            // Spreading factor (SF7 - SF12)
#define LORA_CODING_RATE        7            // Error coding rate denominator (7 = 4/7)
#define LORA_SYNC_WORD          0x12         // Private network sync word for SX126x/LLCC68
#define LORA_OUTPUT_POWER       22           // Maximum TX output power in dBm (+22 dBm)
#define LORA_PREAMBLE_LEN       8            // Preamble length in symbols
