#pragma once

#include <Arduino.h>

/**
 * @file Payload.h
 * @brief Shared binary packet definition for LoRa telemetry communication.
 *
 * Both the transmitter node and the receiver gateway MUST compile with the
 * exact same packed struct layout so raw bytes can be transmitted and decoded
 * directly via memcpy without serialization overhead.
 */

// Enforce 1-byte packing to eliminate struct padding across compiler targets
#pragma pack(push, 1)
struct TelemetryPayload {
    uint32_t packetId;       // Monotonically increasing packet counter (persisted in RTC memory)
    uint32_t deviceId;       // Unique 32-bit node identifier (e.g., 0x00010001)
    float    temperature;    // Ambient temperature in degrees Celsius (°C)
    float    humidity;       // Relative humidity in percentage (%)
    float    pressure;       // Barometric pressure in hectopascals (hPa)
    float    accelX;         // Linear acceleration along X axis (g)
    float    accelY;         // Linear acceleration along Y axis (g)
    float    accelZ;         // Linear acceleration along Z axis (g)
    int32_t  audioPeak;      // Peak 24-bit PCM audio amplitude sampled from INMP441
    float    batteryVoltage; // Supply / battery bus voltage in Volts (V)
    float    current_mA;     // Instantaneous current draw in milliamperes (mA)
};
#pragma pack(pop)
