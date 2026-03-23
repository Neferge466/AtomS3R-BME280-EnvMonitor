#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "types.h"
#include "config.h"

class NetworkManager {
public:
    NetworkManager();
    void begin();
    void update();
    bool sendData(const EnvData& data);
    bool sendAlarm(const String& alarmType, const EnvData& data);
    bool isConnected() const;
    const String& getIPAddress() const;

private:
    WiFiClient wifiClient;
    String ipAddress;
    bool connected;
    unsigned long lastConnectAttempt;
    unsigned long lastSendTime;

    bool connectWiFi();
    void disconnectWiFi();
};

#endif
