#include <M5Unified.h>
#include "config.h"
#include "types.h"
#include "sensor_manager.h"
#include "simple_display.h"
#include "network_manager.h"
#include "alarm_manager.h"

//全局管理器实例
SensorManager sensorManager;
SimpleDisplay display;
NetworkManager networkManager;
AlarmManager alarmManager;

//系统状态
SystemStatus systemStatus = {false, false, false, false, ALARM_NONE, "", 0};

//时间追踪
unsigned long lastSensorUpdate = 0;
unsigned long lastDataSend = 0;
unsigned long lastAlarmCheck = 0;
unsigned long lastAlarmSend = 0;
bool alarmNotificationSent = false;

void setup() {
    //初始化M5
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    M5.begin(cfg);

    //重新初始化I2C到指定引脚
    //不结束Wire会导致I2C冲突
    Wire.end();
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    delay(1000);
    Serial.println("\n=== AtomS3R Environment Monitor ===");

    //初始化
    systemStatus.sensor_connected = sensorManager.begin();
    display.begin();
    networkManager.begin();

    Serial.println("System initialized");
    Serial.printf("Sensor: %s\n", systemStatus.sensor_connected ? "Connected" : "Not found");

    //检查服务器配置
    if (strlen(SERVER_URL) == 0) {
        Serial.println("Network sending disabled (no server URL)");
    } else {
        Serial.println("Network sending enabled");
    }
}

void loop() {
    M5.update();  //处理按钮事件
    unsigned long currentTime = millis();

    //认报警
    if (M5.BtnA.wasPressed()) {
        alarmManager.acknowledgeAlarm();
        display.clearAlarm();
        Serial.println("Alarm acknowledged");
    }

    //更新传感器数据
    if (currentTime - lastSensorUpdate >= SENSOR_READ_INTERVAL) {
        sensorManager.update();
        lastSensorUpdate = currentTime;
    }

    //更新网络状态
    networkManager.update();
    systemStatus.wifi_connected = networkManager.isConnected();
    systemStatus.ip_address = networkManager.getIPAddress();

    //检查报警
    if (currentTime - lastAlarmCheck >= ALARM_CHECK_INTERVAL) {
        const EnvData& data = sensorManager.getData();
        alarmManager.checkAlarms(data);
        lastAlarmCheck = currentTime;

        //更新系统状态
        systemStatus.alarm_active = alarmManager.isAlarmActive();
        systemStatus.alarm_type = alarmManager.getAlarmState();

        //发送报警通知（只在服务器配置时）
        if (strlen(ALARM_URL) > 0 && systemStatus.alarm_active && !alarmNotificationSent) {
            if (systemStatus.wifi_connected) {
                String alarmMsg = alarmManager.getAlarmMessage();
                networkManager.sendAlarm(alarmMsg, data);
                alarmNotificationSent = true;
                Serial.printf("Alarm sent: %s\n", alarmMsg.c_str());
            }
        } else if (!systemStatus.alarm_active) {
            alarmNotificationSent = false;
        }
    }

    //发送定期数据（只在服务器配置时）
    if (strlen(SERVER_URL) > 0 && currentTime - lastDataSend >= NETWORK_SEND_INTERVAL) {
        if (systemStatus.wifi_connected) {
            systemStatus.sending_data = true;
            bool sent = networkManager.sendData(sensorManager.getData());
            systemStatus.sending_data = false;

            if (sent) {
                lastDataSend = currentTime;
            }
        }
    }

    //更新显示
    display.update(sensorManager.getData(), systemStatus,
                   alarmManager.isAlarmActive());

    //更新运行时间
    systemStatus.uptime = currentTime / 1000;

    //串口输出（10秒一次）
    static unsigned long lastSerialOutput = 0;
    if (currentTime - lastSerialOutput >= 10000) {
        const EnvData& data = sensorManager.getData();
        Serial.printf("\nTemp: %.1fC  Hum: %.1f%%  Pres: %.1fhPa\n",
                     data.temperature, data.humidity, data.pressure);
        Serial.printf("WiFi: %s  Alarm: %s  Uptime: %lum\n",
                     systemStatus.wifi_connected ? "Connected" : "Disconnected",
                     systemStatus.alarm_active ? "ACTIVE" : "Normal",
                     systemStatus.uptime / 60);
        lastSerialOutput = currentTime;
    }

    delay(10);
}