#ifndef ALARM_MANAGER_H
#define ALARM_MANAGER_H

#include "types.h"
#include "config.h"
#include <Arduino.h>

class AlarmManager {
public:
    AlarmManager();
    void checkAlarms(const EnvData& data);
    void acknowledgeAlarm();//确认报警（按钮按下）
    bool isAlarmActive() const;
    AlarmState getAlarmState() const;
    String getAlarmMessage() const;

private:
    bool alarmActive;
    AlarmState currentAlarm;
    bool alarmAcknowledged;
    unsigned long alarmStartTime;

    bool checkThresholdAlarms(const EnvData& data);
    bool checkSpikeAlarms(const EnvData& data);
};

#endif
