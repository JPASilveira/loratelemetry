#pragma once

#include <Arduino.h>
#include <Wire.h>

/**
 * @brief Stub class for future power & battery monitoring integration (e.g. INA219, MAX17048).
 */
class PowerSensor {
public:
    PowerSensor();

    /**
     * @brief Initializes power sensor on I2C0 bus.
     * @param wireBus I2C bus reference (e.g. Wire)
     * @param address I2C address of monitoring chip
     * @return true if detected or initialized in stub mode
     */
    bool begin(TwoWire &wireBus = Wire, uint8_t address = 0x40);

    /**
     * @brief Reads bus / battery voltage in Volts (V).
     */
    float readBusVoltage();

    /**
     * @brief Reads instantaneous current in milliamperes (mA).
     */
    float readCurrent_mA();

    /**
     * @brief Reads instantaneous power in milliwatts (mW).
     */
    float readPower_mW();

    bool isHardwareConnected() const { return _hardwareFound; }

private:
    TwoWire *_wire;
    uint8_t _address;
    bool _hardwareFound;
};
