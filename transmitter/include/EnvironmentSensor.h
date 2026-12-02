#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

class EnvironmentSensor {
public:
    EnvironmentSensor();

    /**
     * @brief Initializes the I2C0 bus and the AHT20 and BMP280 sensors.
     * @param wireBus Reference to TwoWire instance (typically Wire / TwoWire(0))
     * @param sda SDA pin
     * @param scl SCL pin
     * @return true if at least one sensor was successfully initialized
     */
    bool begin(TwoWire &wireBus = Wire, int sda = 21, int scl = 22);

    /**
     * @brief Reads temperature (°C), humidity (%), and pressure (hPa).
     * @param temperature Output variable for temperature
     * @param humidity Output variable for humidity
     * @param pressure Output variable for atmospheric pressure
     * @return true if reading succeeded
     */
    bool readData(float &temperature, float &humidity, float &pressure);

    bool isAhtAvailable() const { return _ahtFound; }
    bool isBmpAvailable() const { return _bmpFound; }

private:
    TwoWire *_wire;
    Adafruit_AHTX0 _aht;
    Adafruit_BMP280 _bmp;
    bool _ahtFound;
    bool _bmpFound;
};
