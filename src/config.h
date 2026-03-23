#ifndef CONFIG_H
#define CONFIG_H

//WiFi配置
#define WIFI_SSID " "
#define WIFI_PASSWORD "12345678"

//服务器配置
#define SERVER_URL " "//服务器地址
#define ALARM_URL " "//报警接口

// ============ 传感器配置 ============
#define SEALEVELPRESSURE_HPA 1013.25
#define BME280_I2C_ADDRESS 0x77
#define I2C_SDA_PIN 38
#define I2C_SCL_PIN 39

//采样间隔配置
#define SENSOR_READ_INTERVAL 5000      //5秒读取一次传感器
#define DISPLAY_REFRESH_INTERVAL 1000  //1秒刷新显示
#define NETWORK_SEND_INTERVAL 30000    //30秒发送一次数据
#define ALARM_CHECK_INTERVAL 2000      //2秒检查一次报警

//警阈值配置
#define TEMP_HIGH_THRESHOLD 35.0        //高温
#define TEMP_LOW_THRESHOLD 5.0          //低温
#define HUM_HIGH_THRESHOLD 80.0         //高湿
#define HUM_LOW_THRESHOLD 20.0          //低湿
#define PRES_HIGH_THRESHOLD 1050.0      //高压
#define PRES_LOW_THRESHOLD 950.0        //低压

#define TEMP_SPIKE_THRESHOLD 3.0        //温度突变阈值(°C/5s)
#define HUM_SPIKE_THRESHOLD 10.0        //湿度突变阈值(%/5s)

//颜色配置
#define COLOR_BG 0x0000      // 黑色背景
#define COLOR_TEXT 0xFFFF    // 白色文字
#define COLOR_TEMP 0xF800    // 红色温度
#define COLOR_HUM 0x07E0     // 绿色湿度
#define COLOR_PRES 0x001F    // 蓝色气压
#define COLOR_STATUS 0x07FF  // 青色状态
#define COLOR_WARNING 0xFC00 // 橙色警告
#define COLOR_ALARM 0xF800   // 红色报警

//显示配置
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128
#define SCREEN_ROTATION 1
#define SCREEN_BRIGHTNESS 128

#endif