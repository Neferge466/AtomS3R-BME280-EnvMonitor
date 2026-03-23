#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

//环境数据结构
struct EnvData {
    float temperature;
    float humidity;
    float pressure;
    float altitude;
    
    //变化率（用于突变检测）
    float temp_change;
    float hum_change;
    float pres_change;
    
    //时间戳
    uint32_t timestamp;
};

//报警状态
enum AlarmState {
    ALARM_NONE = 0,
    ALARM_TEMP_HIGH,
    ALARM_TEMP_LOW,
    ALARM_HUM_HIGH,
    ALARM_HUM_LOW,
    ALARM_PRES_HIGH,
    ALARM_PRES_LOW,
    ALARM_TEMP_SPIKE,
    ALARM_HUM_SPIKE
};

//系统状态
struct SystemStatus {
    bool wifi_connected;
    bool sensor_connected;
    bool sending_data;
    bool alarm_active;
    AlarmState alarm_type;
    String ip_address;
    uint32_t uptime;
};

#endif