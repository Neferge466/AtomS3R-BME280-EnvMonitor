#include "alarm_manager.h"
#include <Arduino.h>

AlarmManager::AlarmManager()
    : alarmActive(false), currentAlarm(ALARM_NONE),
      alarmAcknowledged(false), alarmStartTime(0) {}

void AlarmManager::checkAlarms(const EnvData& data) {
    if (alarmAcknowledged) return;

    alarmActive = false;

    //检查阈值报警
    if (data.temperature > TEMP_HIGH_THRESHOLD) {
        currentAlarm = ALARM_TEMP_HIGH;
        alarmActive = true;
    } else if (data.temperature < TEMP_LOW_THRESHOLD) {
        currentAlarm = ALARM_TEMP_LOW;
        alarmActive = true;
    } else if (data.humidity > HUM_HIGH_THRESHOLD) {
        currentAlarm = ALARM_HUM_HIGH;
        alarmActive = true;
    } else if (data.humidity < HUM_LOW_THRESHOLD) {
        currentAlarm = ALARM_HUM_LOW;
        alarmActive = true;
    } else if (data.pressure > PRES_HIGH_THRESHOLD) {
        currentAlarm = ALARM_PRES_HIGH;
        alarmActive = true;
    } else if (data.pressure < PRES_LOW_THRESHOLD) {
        currentAlarm = ALARM_PRES_LOW;
        alarmActive = true;
    }
    //检查突变报警
    else if (fabs(data.temp_change) > TEMP_SPIKE_THRESHOLD) {
        currentAlarm = ALARM_TEMP_SPIKE;
        alarmActive = true;
    } else if (fabs(data.hum_change) > HUM_SPIKE_THRESHOLD) {
        currentAlarm = ALARM_HUM_SPIKE;
        alarmActive = true;
    }

    if (alarmActive && alarmStartTime == 0) {
        alarmStartTime = millis();
    } else if (!alarmActive) {
        currentAlarm = ALARM_NONE;
        alarmStartTime = 0;
    }
}

void AlarmManager::acknowledgeAlarm() {
    alarmAcknowledged = true;
    alarmActive = false;
    currentAlarm = ALARM_NONE;
}

bool AlarmManager::isAlarmActive() const {
    //如果已经确认过报警，返回false
    if (alarmAcknowledged) {
        //检查是否过了5秒，如果是则重置确认状态
        if (millis() - alarmStartTime > 5000) {
            const_cast<AlarmManager*>(this)->alarmAcknowledged = false;
        }
        return false;
    }
    return alarmActive;
}

AlarmState AlarmManager::getAlarmState() const {
    return currentAlarm;
}

String AlarmManager::getAlarmMessage() const {
    switch (currentAlarm) {
        case ALARM_TEMP_HIGH: return "HIGH TEMP!";
        case ALARM_TEMP_LOW: return "LOW TEMP!";
        case ALARM_HUM_HIGH: return "HIGH HUM!";
        case ALARM_HUM_LOW: return "LOW HUM!";
        case ALARM_PRES_HIGH: return "HIGH PRES!";
        case ALARM_PRES_LOW: return "LOW PRES!";
        case ALARM_TEMP_SPIKE: return "TEMP SPIKE!";
        case ALARM_HUM_SPIKE: return "HUM SPIKE!";
        default: return "";
    }
}