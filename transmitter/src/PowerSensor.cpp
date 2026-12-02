#include "PowerSensor.h"

PowerSensor::PowerSensor()
    : _wire(nullptr), _address(0x40), _hardwareFound(false) {}

bool PowerSensor::begin(TwoWire &wireBus, uint8_t address) {
    _wire = &wireBus;
    _address = address;

    // Probe the I2C bus for an external power monitor (e.g., INA219 at 0x40).
    // If absent, fall back gracefully to stub mode so the node can operate without it.
    if (_wire) {
        _wire->beginTransmission(_address);
        if (_wire->endTransmission() == 0) {
            _hardwareFound = true;
            Serial.printf("[PowerSensor] Power monitor hardware found at I2C address 0x%02X.\n", _address);
        } else {
            _hardwareFound = false;
            Serial.println(F("[PowerSensor] I2C device not found. Operating in STUB mode (3.3V nominal)."));
        }
    }
    return true;
}

float PowerSensor::readBusVoltage() {
    if (_hardwareFound) {
        // Placeholder for direct INA219/MAX17048 bus voltage register read
        return 3.30f;
    }
    // Nominal 3.3V fallback when no monitoring IC is attached
    return 3.30f;
}

float PowerSensor::readCurrent_mA() {
    if (_hardwareFound) {
        // Placeholder for direct shunt current register read
        return 45.0f;
    }
    return 0.0f;
}

float PowerSensor::readPower_mW() {
    // Compute instantaneous power dissipation: P = V * I (mW)
    return readBusVoltage() * readCurrent_mA();
}
