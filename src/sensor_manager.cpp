#include "sensor_manager.h"

SensorManager::SensorManager() 
    : sensorConnected(false), lastReadTime(0) {
    currentData = {0};
    previousData = {0};
}

bool SensorManager::begin() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    delay(100);
    
    sensorConnected = bme.begin(BME280_I2C_ADDRESS, &Wire);

    if (sensorConnected) {
        bme.setSampling(
            Adafruit_BME280::MODE_NORMAL,
            Adafruit_BME280::SAMPLING_X2,
            Adafruit_BME280::SAMPLING_X16,
            Adafruit_BME280::SAMPLING_X1,
            Adafruit_BME280::FILTER_X16,
            Adafruit_BME280::STANDBY_MS_0_5
        );

        //初始读取
        readSensor();
        previousData = currentData;
    }

    return sensorConnected;
}

void SensorManager::update() {
    unsigned long now = millis();
    if (now - lastReadTime >= SENSOR_READ_INTERVAL) {
        previousData = currentData;
        readSensor();
        calculateChanges();
        lastReadTime = now;
    }
}

void SensorManager::readSensor() {
    if (sensorConnected) {
        currentData.temperature = bme.readTemperature();
        currentData.humidity = bme.readHumidity();
        currentData.pressure = bme.readPressure() / 100.0F;
        currentData.altitude = bme.readAltitude(SEALEVELPRESSURE_HPA);
    } else {
        //模拟数据用于测试
        currentData.temperature = 22.0 + (rand() % 100) * 0.1;
        currentData.humidity = 50.0 + (rand() % 100) * 0.2;
        currentData.pressure = 1013.0;
        currentData.altitude = 0.0;
    }
    currentData.timestamp = millis();
}

void SensorManager::calculateChanges() {
    currentData.temp_change = currentData.temperature - previousData.temperature;
    currentData.hum_change = currentData.humidity - previousData.humidity;
    currentData.pres_change = currentData.pressure - previousData.pressure;
}

const EnvData& SensorManager::getData() const {
    return currentData;
}

bool SensorManager::isConnected() const {
    return sensorConnected;
}

float SensorManager::getTempChangeRate() const {
    return currentData.temp_change;
}

float SensorManager::getHumChangeRate() const {
    return currentData.hum_change;
}