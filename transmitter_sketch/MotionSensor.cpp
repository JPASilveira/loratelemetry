#include "MotionSensor.h"
#include "Config.h"

MotionSensor::MotionSensor()
    : _wire(nullptr), _address(MPU9250_I2C_ADDR), _initialized(false) {}

bool MotionSensor::begin(TwoWire &wireBus, int sda, int scl, uint8_t address) {
    _wire = &wireBus;
    _address = address;
    _wire->begin(sda, scl, I2C1_FREQUENCY);

    // Probe device presence by reading the WHO_AM_I identification register
    uint8_t whoAmI = 0;
    if (!readRegisters(REG_WHO_AM_I, &whoAmI, 1)) {
        Serial.println(F("[MotionSensor] I2C communication failure on bus I2C1."));
        _initialized = false;
        return false;
    }

    Serial.print(F("[MotionSensor] WHO_AM_I read: 0x"));
    Serial.println(whoAmI, HEX);

    // Exit sleep mode and auto-select the best available PLL clock source (PWR_MGMT_1 = 0x01)
    if (!writeRegister(REG_PWR_MGMT_1, 0x01)) {
        _initialized = false;
        return false;
    }
    delay(10); // Allow internal oscillator and sensor circuits to stabilize

    // Configure accelerometer full-scale range to +/- 2g (sensitivity: 16384 LSB/g)
    writeRegister(REG_ACCEL_CONFIG, 0x00);

    // Enable digital low-pass filter (DLPF_CFG = 3 -> ~44 Hz bandwidth) to attenuate high-frequency noise
    writeRegister(REG_CONFIG, 0x03);

    _initialized = true;
    Serial.println(F("[MotionSensor] MPU-9250 initialized successfully on I2C1."));
    return true;
}

bool MotionSensor::readAcceleration(float &ax, float &ay, float &az) {
    if (!_initialized || !_wire) {
        ax = ay = az = 0.0f;
        return false;
    }

    // Burst-read 6 consecutive bytes starting at ACCEL_XOUT_H (X, Y, Z high/low pairs)
    uint8_t rawData[6];
    if (!readRegisters(REG_ACCEL_XOUT_H, rawData, 6)) {
        Serial.println(F("[MotionSensor] Error reading accelerometer registers!"));
        return false;
    }

    // Reconstruct signed 16-bit big-endian readings
    int16_t rawX = (int16_t)((rawData[0] << 8) | rawData[1]);
    int16_t rawY = (int16_t)((rawData[2] << 8) | rawData[3]);
    int16_t rawZ = (int16_t)((rawData[4] << 8) | rawData[5]);

    // Convert raw ADC counts to Earth gravity units (g) for the +/- 2g range
    constexpr float scaleFactor = 16384.0f;
    ax = (float)rawX / scaleFactor;
    ay = (float)rawY / scaleFactor;
    az = (float)rawZ / scaleFactor;

    return true;
}

void MotionSensor::sleep() {
    if (_initialized && _wire) {
        // Set bit 6 (SLEEP) in PWR_MGMT_1 to put the IMU into low-power sleep mode
        writeRegister(REG_PWR_MGMT_1, 0x40);
    }
}

bool MotionSensor::writeRegister(uint8_t reg, uint8_t data) {
    if (!_wire) return false;
    _wire->beginTransmission(_address);
    _wire->write(reg);
    _wire->write(data);
    return (_wire->endTransmission() == 0);
}

bool MotionSensor::readRegisters(uint8_t reg, uint8_t *buffer, size_t length) {
    if (!_wire) return false;

    // Issue register address with a repeated START (endTransmission(false)) for burst read
    _wire->beginTransmission(_address);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) {
        return false;
    }

    size_t bytesRead = _wire->requestFrom(_address, (uint8_t)length);
    if (bytesRead != length) {
        return false;
    }

    for (size_t i = 0; i < length; i++) {
        buffer[i] = _wire->read();
    }
    return true;
}
