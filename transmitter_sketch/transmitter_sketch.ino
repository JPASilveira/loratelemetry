/**
 * @file main.cpp
 * @brief Entry point for the ESP32 LoRa Telemetry Transmitter Node.
 *
 * Execution flow per wake cycle:
 *   1. Wake from ESP32 Deep Sleep and increment RTC-retained counters.
 *   2. Initialize environmental (I2C0), motion (I2C1), audio (I2S), power (I2C0), and LoRa (VSPI) peripherals.
 *   3. Sample all sensors into a packed binary TelemetryPayload struct.
 *   4. Transmit the payload over LoRa via the LLCC68 transceiver.
 *   5. Power down active sensors/radio and return to Deep Sleep for SLEEP_DURATION_MINUTES.
 */

#include <Arduino.h>
#include <Wire.h>
#include <esp_sleep.h>

#include "Config.h"
#include "Payload.h"
#include "EnvironmentSensor.h"
#include "MotionSensor.h"
#include "AudioSensor.h"
#include "PowerSensor.h"
#include "LoRaManager.h"

// Counters preserved in ESP32 RTC slow memory across Deep Sleep cycles
RTC_DATA_ATTR static uint32_t bootCount = 0;
RTC_DATA_ATTR static uint32_t packetSequence = 0;

// Dedicated secondary I2C controller instance to isolate the MPU-9250 from I2C0
static TwoWire WireI2C1 = TwoWire(1);

// Peripheral driver instances
static EnvironmentSensor environmentSensor;
static MotionSensor      motionSensor;
static AudioSensor       audioSensor;
static PowerSensor       powerSensor;
static LoRaManager       loraManager;

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(500); // Allow USB-UART bridge and power rails to stabilize after wakeup

    bootCount++;
    packetSequence++;

    Serial.println(F("\n======================================================="));
    Serial.printf(" [LoRa Transmitter] Wake from Deep Sleep (Cycle #%u)\n", bootCount);
    Serial.println(F("======================================================="));

    // 1. Initialize Environmental Sensors on I2C0 (Wire: SDA=21, SCL=22)
    Serial.println(F("[Main] Initializing Environmental Sensors (AHT20/BMP280 on I2C0)..."));
    environmentSensor.begin(Wire, PIN_I2C0_SDA, PIN_I2C0_SCL);

    // 2. Initialize Motion Sensor on I2C1 (Wire1: SDA=32, SCL=33)
    Serial.println(F("[Main] Initializing Motion Sensor (MPU-9250 on I2C1)..."));
    motionSensor.begin(WireI2C1, PIN_I2C1_SDA, PIN_I2C1_SCL, MPU9250_I2C_ADDR);

    // 3. Initialize Audio Sensor on I2S (INMP441: SCK=14, WS=15, SD=13)
    Serial.println(F("[Main] Initializing Audio Sensor (INMP441 via I2S)..."));
    audioSensor.begin(PIN_I2S_SCK, PIN_I2S_WS, PIN_I2S_SD, I2S_SAMPLE_RATE);

    // 4. Initialize Power Sensor (Stub / future INA219 on I2C0)
    powerSensor.begin(Wire);

    // 5. Initialize LoRa LLCC68 Radio (RadioLib over VSPI)
    Serial.println(F("[Main] Initializing LoRa Module LLCC68..."));
    bool loraReady = loraManager.begin();

    // 6. Acquire Sensor Data into Packed Binary Payload
    TelemetryPayload payload;
    memset(&payload, 0, sizeof(payload));
    payload.packetId = packetSequence;
    payload.deviceId = DEVICE_ID;

    // Sample temperature, humidity, and barometric pressure
    environmentSensor.readData(payload.temperature, payload.humidity, payload.pressure);

    // Sample 3-axis acceleration vector (g)
    motionSensor.readAcceleration(payload.accelX, payload.accelY, payload.accelZ);

    // Sample peak acoustic amplitude and immediately uninstall I2S to conserve power
    payload.audioPeak = audioSensor.readPeakAmplitude(I2S_READ_SAMPLES);
    audioSensor.end();

    // Sample bus voltage and current draw
    payload.batteryVoltage = powerSensor.readBusVoltage();
    payload.current_mA     = powerSensor.readCurrent_mA();

    // Log telemetry snapshot to serial monitor for bench debugging
    Serial.println(F("\n--- Sampled Telemetry ---"));
    Serial.printf("  Packet ID:   #%u\n", payload.packetId);
    Serial.printf("  Device ID:   0x%08X\n", payload.deviceId);
    Serial.printf("  Temperature: %.2f °C\n", payload.temperature);
    Serial.printf("  Humidity:    %.2f %%\n", payload.humidity);
    Serial.printf("  Pressure:    %.2f hPa\n", payload.pressure);
    Serial.printf("  Accel:       X=%.2f g, Y=%.2f g, Z=%.2f g\n", payload.accelX, payload.accelY, payload.accelZ);
    Serial.printf("  Audio Peak:  %d\n", payload.audioPeak);
    Serial.printf("  Battery:     %.2f V\n", payload.batteryVoltage);
    Serial.printf("  Current:     %.2f mA\n", payload.current_mA);
    Serial.println(F("-------------------------"));

    // 7. Transmit Payload over LoRa and Power Down Radio & IMU
    if (loraReady) {
        loraManager.sendTelemetry(payload);
        loraManager.sleep();
    } else {
        Serial.println(F("[Main] ERROR: LoRa radio unavailable for transmission!"));
    }

    motionSensor.sleep();

    // 8. Schedule RTC Timer Wakeup and Enter ESP32 Deep Sleep
    Serial.printf("\n[Main] Entering Deep Sleep for %d minutes...\n", SLEEP_DURATION_MINUTES);
    Serial.flush(); // Ensure all UART debug logs finish transmitting before power-down

    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);
    esp_deep_sleep_start();
}

void loop() {
    // Unreachable: ESP32 restarts from setup() after every Deep Sleep wakeup
}
