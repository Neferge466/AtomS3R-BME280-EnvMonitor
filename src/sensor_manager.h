#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Wire.h>
#include <Adafruit_BME280.h>
#include "types.h"
#include "config.h"

class SensorManager {
public:
    SensorManager();
    bool begin();
    void update();
    const EnvData& getData() const;
    bool isConnected() const;
    float getTempChangeRate() const;
    float getHumChangeRate() const;
    
private:
    Adafruit_BME280 bme;
    EnvData currentData;
    EnvData previousData;
    bool sensorConnected;
    unsigned long lastReadTime;
    
    void readSensor();
    void calculateChanges();
};

#endif