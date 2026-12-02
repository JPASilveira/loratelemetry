#include "EnvironmentSensor.h"
#include "Config.h"

EnvironmentSensor::EnvironmentSensor()
    : _wire(nullptr), _ahtFound(false), _bmpFound(false) {}

bool EnvironmentSensor::begin(TwoWire &wireBus, int sda, int scl) {
    _wire = &wireBus;
    _wire->begin(sda, scl, I2C0_FREQUENCY);

    // Initialize AHT20 for high-accuracy temperature and relative humidity readings
    if (_aht.begin(_wire)) {
        _ahtFound = true;
        Serial.println(F("[EnvironmentSensor] AHT20 initialized successfully."));
    } else {
        _ahtFound = false;
        Serial.println(F("[EnvironmentSensor] AHT20 not found on I2C0 bus!"));
    }

    // Initialize BMP280 for barometric pressure (probe primary 0x76, then fallback 0x77)
    if (_bmp.begin(BMP280_I2C_ADDR_PRIMARY)) {
        _bmpFound = true;
        Serial.println(F("[EnvironmentSensor] BMP280 initialized at 0x76."));
    } else if (_bmp.begin(BMP280_I2C_ADDR_SEC)) {
        _bmpFound = true;
        Serial.println(F("[EnvironmentSensor] BMP280 initialized at 0x77."));
    } else {
        _bmpFound = false;
        Serial.println(F("[EnvironmentSensor] BMP280 not found on I2C0 bus!"));
    }

    // Use FORCED mode so the BMP280 returns to sleep immediately after each reading,
    // minimizing current consumption between Deep Sleep cycles.
    if (_bmpFound) {
        _bmp.setSampling(Adafruit_BMP280::MODE_FORCED,
                         Adafruit_BMP280::SAMPLING_X2,     // Temperature oversampling
                         Adafruit_BMP280::SAMPLING_X16,    // Pressure oversampling
                         Adafruit_BMP280::FILTER_X16,      // IIR filter coefficient
                         Adafruit_BMP280::STANDBY_MS_500);
    }

    return (_ahtFound || _bmpFound);
}

bool EnvironmentSensor::readData(float &temperature, float &humidity, float &pressure) {
    temperature = 0.0f;
    humidity = 0.0f;
    pressure = 0.0f;

    bool tempRead = false;

    // Prefer AHT20 for ambient temperature and humidity
    if (_ahtFound) {
        sensors_event_t humidityEvent, tempEvent;
        if (_aht.getEvent(&humidityEvent, &tempEvent)) {
            temperature = tempEvent.temperature;
            humidity = humidityEvent.relative_humidity;
            tempRead = true;
        } else {
            Serial.println(F("[EnvironmentSensor] Failed to read event from AHT20!"));
        }
    }

    // Trigger a single forced BMP280 measurement for barometric pressure
    // and use its temperature sensor as a fallback if AHT20 is unavailable.
    if (_bmpFound) {
        _bmp.takeForcedMeasurement();
        pressure = _bmp.readPressure() / 100.0F; // Convert Pascals (Pa) to hectopascals (hPa)
        if (!tempRead) {
            temperature = _bmp.readTemperature();
        }
    }

    return (tempRead || _bmpFound);
}
