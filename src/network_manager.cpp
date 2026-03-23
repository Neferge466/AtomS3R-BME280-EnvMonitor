#include "network_manager.h"

NetworkManager::NetworkManager() 
    : connected(false), lastConnectAttempt(0), lastSendTime(0) {}

void NetworkManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(true);
}

void NetworkManager::update() {
    unsigned long now = millis();
    
    //检查连接状态
    bool wasConnected = connected;
    connected = (WiFi.status() == WL_CONNECTED);
    
    if (connected) {
        ipAddress = WiFi.localIP().toString();
        
        if (!wasConnected) {
            Serial.println("WiFi connected!");
            Serial.print("IP address: ");
            Serial.println(ipAddress);
        }
    } else {
        if (now - lastConnectAttempt > 10000) { //每10秒尝试一次
            Serial.println("WiFi disconnected, attempting to reconnect...");
            connectWiFi();
            lastConnectAttempt = now;
        }
    }
}

bool NetworkManager::connectWiFi() {
    Serial.printf("Connecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        connected = true;
        ipAddress = WiFi.localIP().toString();
        Serial.println("\nConnected successfully!");
        return true;
    }
    
    Serial.println("\nConnection failed!");
    return false;
}

bool NetworkManager::sendData(const EnvData& data) {
    //只在WiFi连接时尝试发送
    if (!connected) {
        Serial.println("WiFi not connected, skipping data send");
        return false;
    }

    static unsigned long lastAttemptTime = 0;
    static int consecutiveFailures = 0;
    unsigned long now = millis();

    //如果有连续失败，增加重试间隔
    unsigned long retryInterval = 5000; //5秒基础间隔
    if (consecutiveFailures > 0) {
        retryInterval = min(30000UL, 5000UL * (1 << min(consecutiveFailures, 3))); //指数退避，最大30秒
    }

    if (now - lastAttemptTime < retryInterval && consecutiveFailures > 0) {
        return false;
    }

    lastAttemptTime = now;

    Serial.print("Attempting to send data... ");

    HTTPClient http;
    http.setConnectTimeout(5000); //5秒连接超时
    http.setTimeout(5000);        //5秒响应超时

    if (!http.begin(wifiClient, SERVER_URL)) {
        Serial.println("Failed to begin HTTP client");
        consecutiveFailures++;
        return false;
    }

    http.addHeader("Content-Type", "application/json");

    //创建JSON文档
    StaticJsonDocument<256> doc;

    doc["device"] = "AtomS3R";
    doc["timestamp"] = millis();
    doc["temperature"] = data.temperature;
    doc["humidity"] = data.humidity;
    doc["pressure"] = data.pressure;
    doc["altitude"] = data.altitude;
    doc["temp_change"] = data.temp_change;
    doc["hum_change"] = data.hum_change;

    String json;
    serializeJson(doc, json);

    Serial.print("JSON: ");
    Serial.println(json);

    //发送数据
    int httpCode = http.POST(json);

    if (httpCode > 0) {
        Serial.printf("HTTP code: %d\n", httpCode);

        if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
            Serial.println("Data sent successfully");
            consecutiveFailures = 0; //重置失败计数
            http.end();
            return true;
        } else {
            Serial.printf("Server error: %d\n", httpCode);
            consecutiveFailures++;
        }
    } else {
        Serial.printf("HTTP error: %s\n", http.errorToString(httpCode).c_str());
        consecutiveFailures++;
    }

    http.end();

    //如果连续失败多次，暂时禁用网络发送
    if (consecutiveFailures > 5) {
        Serial.println("Too many failures, disabling network sends for 60 seconds");
        lastAttemptTime = millis() + 60000; //禁用60秒
    }

    return false;
}

bool NetworkManager::sendAlarm(const String& alarmType, const EnvData& data) {
    //只在WiFi连接时尝试发送
    if (!connected) {
        Serial.println("Alarm not sent: WiFi not connected");
        return false;
    }

    //ALARM_URL检查，可选
    if (strlen(ALARM_URL) == 0) {
        Serial.println("Alarm not sent: ALARM_URL is not configured");
        return false;
    }

    Serial.print("Attempting to send ALARM... ");

    HTTPClient http;
    http.setConnectTimeout(5000); //5秒连接超时
    http.setTimeout(5000);        //5秒响应超时

    if (!http.begin(wifiClient, ALARM_URL)) {
        Serial.println("Failed to begin HTTP client for alarm");
        return false;
    }

    http.addHeader("Content-Type", "application/json");

    //创建报警JSON文档
    StaticJsonDocument<256> doc;

    doc["device"] = "AtomS3R";
    doc["timestamp"] = millis();//使用当前时间戳
    doc["alarm_type"] = alarmType;//报警类型
    doc["temperature"] = data.temperature;
    doc["humidity"] = data.humidity;
    doc["pressure"] = data.pressure;
    doc["altitude"] = data.altitude;
    doc["temp_change"] = data.temp_change;
    doc["hum_change"] = data.hum_change;
    doc["message"] = "Environment alarm triggered";

    String json;
    serializeJson(doc, json);

    Serial.print("ALARM JSON: ");
    Serial.println(json);

    //发送报警数据
    int httpCode = http.POST(json);

    if (httpCode > 0) {
        Serial.printf("Alarm HTTP code: %d\n", httpCode);

        if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
            Serial.println("Alarm sent successfully!");
            http.end();
            return true;
        } else {
            //服务器返回错误状态码
            Serial.printf("Alarm server error: %d\n", httpCode);
            String response = http.getString();
            Serial.println("Server response: " + response);
        }
    } else {
        Serial.printf("Alarm HTTP error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
    return false;
}

bool NetworkManager::isConnected() const {
    return connected;
}

const String& NetworkManager::getIPAddress() const {
    return ipAddress;
}