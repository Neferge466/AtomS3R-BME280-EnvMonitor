#ifndef SIMPLE_DISPLAY_H
#define SIMPLE_DISPLAY_H

#include <M5Unified.h>
#include "types.h"
#include "config.h"

class SimpleDisplay {
public:
    SimpleDisplay();
    void begin();
    void update(const EnvData& data, const SystemStatus& status, bool alarmActive);
    void showAlarm(const String& message);
    void clearAlarm();
    
private:
    unsigned long lastRefresh;
    bool alarmDisplayed;
    String lastTemp, lastHum, lastPres; //缓存上次显示的值，避免重复绘制
    
    void drawStaticElements();
    void drawData(const EnvData& data);
    void drawStatusBar(const SystemStatus& status);
    void drawAlarmOverlay(const String& message);
};

#endif