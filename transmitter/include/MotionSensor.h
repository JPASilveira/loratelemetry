#pragma once

#include <Arduino.h>
#include <Wire.h>

class MotionSensor {
public:
    MotionSensor();

    /**
     * @brief Initializes the I2C1 bus and the MPU-9250 sensor.
     * @param wireBus Reference to TwoWire (e.g. Wire1 = TwoWire(1))
     * @param sda SDA pin (Default: 32)
     * @param scl SCL pin (Default: 33)
     * @param address MPU9250 I2C address (Default: 0x68)
     * @return true if MPU-9250 responded to WHO_AM_I check
     */
    bool begin(TwoWire &wireBus, int sda = 32, int scl = 33, uint8_t address = 0x68);

    /**
     * @brief Reads acceleration across three axes (X, Y, Z) in units of g (earth gravity).
     * @param ax X axis acceleration
     * @param ay Y axis acceleration
     * @param az Z axis acceleration
     * @return true if read was successful
     */
    bool readAcceleration(float &ax, float &ay, float &az);

    /**
     * @brief Puts MPU-9250 into low-power Sleep mode.
     */
    void sleep();

    bool isAvailable() const { return _initialized; }

private:
    TwoWire *_wire;
    uint8_t _address;
    bool _initialized;

    // Standard MPU-9250 / MPU-6500 registers
    static constexpr uint8_t REG_SMPLRT_DIV   = 0x19;
    static constexpr uint8_t REG_CONFIG       = 0x1A;
    static constexpr uint8_t REG_GYRO_CONFIG  = 0x1B;
    static constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
    static constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
    static constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;
    static constexpr uint8_t REG_WHO_AM_I     = 0x75;

    bool writeRegister(uint8_t reg, uint8_t data);
    bool readRegisters(uint8_t reg, uint8_t *buffer, size_t length);
};
