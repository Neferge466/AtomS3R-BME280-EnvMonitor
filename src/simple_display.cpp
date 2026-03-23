#include "simple_display.h"

SimpleDisplay::SimpleDisplay() 
    : lastRefresh(0), alarmDisplayed(false) {}

void SimpleDisplay::begin() {
    M5.Display.setRotation(1);
    M5.Display.setBrightness(128);
    M5.Display.clear();
    
    //绘制静态元素
    drawStaticElements();
    
    lastTemp = "";
    lastHum = "";
    lastPres = "";
}

void SimpleDisplay::update(const EnvData& data, const SystemStatus& status, bool alarmActive) {
    unsigned long now = millis();
    if (now - lastRefresh < DISPLAY_REFRESH_INTERVAL) return;
    
    lastRefresh = now;
    
    //若报警激活，显示报警覆盖层
    if (alarmActive) {
        showAlarm("ALERT!");
    } else if (alarmDisplayed) {
        clearAlarm();
    }
    //更新数据区域（只更新变化的部分）
    drawData(data);
    //更新状态栏
    drawStatusBar(status);
}

void SimpleDisplay::drawStaticElements() {
    //清屏并绘制静态背景
    M5.Display.fillScreen(TFT_BLACK);
    //顶部标题栏
    M5.Display.fillRect(0, 0, SCREEN_WIDTH, 20, 0x0010);//深蓝色

    M5.Display.setTextColor(TFT_WHITE, 0x0010);
    M5.Display.setFont(nullptr);
    M5.Display.setTextSize(1);
    M5.Display.setCursor(35, 6);
    M5.Display.print("ENV MONITOR");

    //绘制静态标签
    M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);

    //温度标签
    M5.Display.setCursor(10, 30);
    M5.Display.print("TEMP:");
    M5.Display.setCursor(SCREEN_WIDTH - 20, 30);
    M5.Display.print("C");
    //湿度标签
    M5.Display.setCursor(10, 55);
    M5.Display.print("HUM:");
    M5.Display.setCursor(SCREEN_WIDTH - 20, 55);
    M5.Display.print("%");
    //气压标签
    M5.Display.setCursor(10, 80);
    M5.Display.print("PRES:");
    M5.Display.setCursor(SCREEN_WIDTH - 35, 80);
    M5.Display.print("hPa");
    //绘制分隔线
    M5.Display.drawFastHLine(5, 50, SCREEN_WIDTH - 10, 0x39C4);
    M5.Display.drawFastHLine(5, 75, SCREEN_WIDTH - 10, 0x39C4);
}

void SimpleDisplay::drawData(const EnvData& data) {
    char tempStr[10], humStr[10], presStr[10];

    //格式化数据
    dtostrf(data.temperature, 5, 1, tempStr);
    dtostrf(data.humidity, 5, 1, humStr);
    dtostrf(data.pressure, 6, 1, presStr);

    //只更新变化的数值
    if (String(tempStr) != lastTemp) {
        M5.Display.fillRect(60, 30, 50, 15, TFT_BLACK);
        M5.Display.setTextColor(TFT_RED, TFT_BLACK);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(60, 30);
        M5.Display.print(tempStr);
        lastTemp = String(tempStr);
    }

    if (String(humStr) != lastHum) {
        M5.Display.fillRect(60, 55, 50, 15, TFT_BLACK);
        M5.Display.setTextColor(TFT_GREEN, TFT_BLACK);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(60, 55);
        M5.Display.print(humStr);
        lastHum = String(humStr);
    }

    if (String(presStr) != lastPres) {
        M5.Display.fillRect(60, 80, 60, 15, TFT_BLACK);
        M5.Display.setTextColor(TFT_BLUE, TFT_BLACK);
        M5.Display.setTextSize(2);
        M5.Display.setCursor(60, 80);
        M5.Display.print(presStr);
        lastPres = String(presStr);
    }
}

void SimpleDisplay::drawStatusBar(const SystemStatus& status) {
    int barY = SCREEN_HEIGHT - 20;

    //状态栏背景
    M5.Display.fillRect(0, barY, SCREEN_WIDTH, 20, 0x2104);

    M5.Display.setTextColor(TFT_WHITE, 0x2104);
    M5.Display.setTextSize(1);
    M5.Display.setFont(nullptr);

    //左侧：WiFi状态
    String wifiStatus = status.wifi_connected ? "W:ON" : "W:OFF";
    M5.Display.setCursor(5, barY + 5);
    M5.Display.print(wifiStatus);

    //中间：运行时间
    char timeStr[10];
    snprintf(timeStr, sizeof(timeStr), "%lum", status.uptime / 60);
    M5.Display.setCursor(SCREEN_WIDTH/2 - 15, barY + 5);
    M5.Display.print(timeStr);

    //右侧：传感器状态
    String sensorStatus = status.sensor_connected ? "S:OK" : "S:NO";
    M5.Display.setCursor(SCREEN_WIDTH - 40, barY + 5);
    M5.Display.print(sensorStatus);
}

void SimpleDisplay::showAlarm(const String& message) {
    alarmDisplayed = true;
    drawAlarmOverlay(message);
}

void SimpleDisplay::clearAlarm() {
    alarmDisplayed = false;
    //恢复正常
    drawStaticElements();
    //重置缓存值，强制重绘
    lastTemp = "";
    lastHum = "";
    lastPres = "";
}

void SimpleDisplay::drawAlarmOverlay(const String& message) {
    static unsigned long lastBlink = 0;
    static bool blinkState = false;

    unsigned long now = millis();
    if (now - lastBlink > 500) { //0.5秒闪烁一次
        blinkState = !blinkState;
        lastBlink = now;

        if (blinkState) {
            M5.Display.fillScreen(TFT_RED);
        } else {
            M5.Display.fillScreen(TFT_YELLOW);
        }

        //报警文字
        M5.Display.setTextColor(TFT_BLACK);
        M5.Display.setTextSize(2);

        M5.Display.setCursor(40, 40);
        M5.Display.print("ALARM!");

        M5.Display.setCursor(20, 60);
        M5.Display.print(message);

        M5.Display.setTextSize(1);
        M5.Display.setCursor(25, 90);
        M5.Display.print("Press to clear");
    }
}