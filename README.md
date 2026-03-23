# **AtomS3R环境监测分析系统项目技术文档**

## **1. 项目概述**

### **1.1 项目简介**
AtomS3R环境监测分析系统是一个基于M5Stack **AtomS3R**开发板与微雪**BME280**环境传感器的综合性物联网设备。它能够实时采集温度、湿度、气压与海拔数据，通过Wi-Fi上传至远程服务器，并在本地**128x128像素**的TFT屏幕上进行可视化显示。项目集成了阈值报警与突变检测功能，当环境参数异常时会触发本地声光报警（屏幕闪烁）并推送报警信息至服务器。

### **1.2 核心功能**
- **环境数据监测**： 每5秒读取一次BME280传感器的温度、湿度、气压数据，并计算实时海拔。
- **本地实时显示**： 在AtomS3R内置屏幕上以清晰、美观的界面动态更新环境数据与系统状态。
- **智能网络上报**： 将数据以JSON格式通过HTTP POST请求，每30秒发送至用户配置的服务器接口，内置指数退避重试机制。
- **多级报警系统**：
    - **阈值报警**： 支持对温度、湿度、气压设置上下限阈值。
    - **突变报警**： 检测温度、湿度在单位时间内的剧烈变化。
    - **本地响应**： 报警触发时，屏幕以红黄两色交替闪烁警示。
    - **远程上报**： 报警信息通过独立接口实时上报服务器，并与常规数据流分离。
    - **一键消警**： 短按设备物理按钮可确认并清除当前报警状态。
- **系统健壮性**：
    - Wi-Fi自动重连。
    - 传感器断线模拟数据保护。
    - 网络失败智能规避（指数退避与暂停机制）。

## **2. 硬件架构**

### **2.1 核心组件清单**
| 组件 | 型号/规格 | 说明 |
| :--- | :--- | :--- |
| **主控制器** | M5Stack AtomS3R | 核心板，基于ESP32-S3，内置128x128 TFT屏幕、按钮及USB-C接口。 |
| **环境传感器** | Waveshare BME280 Environmental Sensor | I2C接口，测量温度、湿度、气压。ADDR引脚悬空，地址为`0x77`。 |
| **连接线** | 4Pin杜邦线（母对母） | 用于连接AtomS3R与BME280模块。 |

### **2.2 硬件连接图**
```
AtomS3R (底部扩展口) <---> BME280模块
        3.3V          <--->    VCC
        GND           <--->    GND
        GPIO38        <--->    SDA (数据线)
        GPIO39        <--->    SCL (时钟线)
```
**关键说明**：
- **电源匹配**： 双方工作电压均为3.3V，可直接连接。
- **引脚指定**： AtomS3R的默认I2C引脚为GPIO21/22，但根据其设计，**用于扩展的I2C总线是GPIO38和GPIO39**，此为本项目硬件连接的关键。
- **上拉电阻**： 微雪BME280模块已集成I2C上拉电阻，无需外接。

## **3. 软件架构**

### **3.1 系统框架图**
整个软件采用面向对象设计，核心功能模块化，由主程序协调。
```
┌─────────────────────────────────────────────────────────┐
│                      main.cpp                            │
│  协调所有管理器，处理主循环、按钮事件与全局定时逻辑      │
└─────────────────┬──────────┬────────────┬──────────────┘
                  │          │            │
         ┌────────▼─┐ ┌─────▼────┐ ┌─────▼─────┐ ┌───────▼──────┐
         │ Sensor   │ │ Display  │ │ Network   │ │ Alarm        │
         │ Manager  │ │ Manager  │ │ Manager   │ │ Manager      │
         └──────────┘ └──────────┘ └───────────┘ └──────────────┘
              │             │             │              │
         ┌────┴─────┐ ┌────┴─────┐ ┌─────┴──────┐ ┌─────┴──────┐
         │ BME280   │ │ M5.Display│ │ HTTPClient │ │ 阈值/突变  │
         │ 驱动库   │ │ 图形库    │ │ WiFi库     │ │ 检测逻辑   │
         └──────────┘ └──────────┘ └────────────┘ └────────────┘
```

### **3.2 核心模块说明**

#### **3.2.1 SensorManager (`sensor_manager.h/cpp`)**
- **职责**： 封装与BME280传感器的所有交互。
- **关键特性**：
    - **自动引脚配置**： 在`begin()`函数中，强制重设I2C引脚至`GPIO38`和`GPIO39`，以解决与M5库默认I2C引脚（GPIO21/22）的冲突。
    - **数据缓存**： 保存当前及上一次读数，用于计算变化率（`temp_change`, `hum_change`）。
    - **容错处理**： 传感器初始化失败时，可提供模拟数据，确保系统其它功能正常运行。

#### **3.2.2 DisplayManager (`simple_display.h/cpp`)**
- **职责**： 管理AtomS3R屏幕的所有绘制操作。
- **关键特性**：
    - **无闪烁更新**： 采用局部刷新策略，仅重绘数值变化区域，避免全屏闪烁。
    - **简洁线性布局**： 采用清晰的三行文本布局显示温度、湿度、气压，取代了早期易错的圆形布局。
    - **报警可视化**： `drawAlarmOverlay()`函数实现红黄背景交替闪烁，提供强烈的视觉警示。
    - **字体兼容性**： 使用`M5.Display.print()`及默认字体，确保英文字符稳定显示，避免中文乱码。

#### **3.2.3 NetworkManager (`network_manager.h/cpp`)**
- **职责**： 处理所有网络连接与数据上传逻辑。
- **关键特性**：
    - **双接口上报**：
        - `sendData()`: 发送常规环境数据至`SERVER_URL`。
        - `sendAlarm()`: 发送报警事件至独立的`ALARM_URL`。
    - **健壮性机制**：
        - **指数退避重试**： 发送失败后，重试间隔按 `5s → 10s → 20s → 30s（上限）` 增长。
        - **失败熔断**： 连续失败超过5次，暂停发送60秒，防止在服务器故障时耗尽资源。
        - **连接保持**： Wi-Fi断开后自动尝试重连。
    - **时间戳**： 目前使用`millis()`作为设备运行时间戳。

#### **3.2.4 AlarmManager (`alarm_manager.h/cpp`)**
- **职责**： 根据配置的阈值与实时数据变化率，判断并管理报警状态。
- **关键特性**：
    - **两级报警检测**：
        1.  **静态阈值报警**： 超过`config.h`中设定的`TEMP_HIGH_THRESHOLD`等绝对值。
        2.  **动态突变报警**： 相邻两次读数变化超过`TEMP_SPIKE_THRESHOLD`等设定值。
    - **状态管理**： 维护`alarmActive`, `alarmAcknowledged`等状态，防止报警重复触发。
    - **报警信息映射**： 将内部枚举的`AlarmState`转换为可读的字符串（如`"HIGH TEMP!"`），供网络上报和日志使用。

## **4. 编译、配置与部署指南**

### **4.1 开发环境**
- **IDE**： CLion with PlatformIO插件
- **框架**： Arduino (for ESP32)
- **目标板**： `esp32-s3-devkitc-1` (兼容AtomS3R)

### **4.2 项目文件结构**
```
AtomS3R_Env_Monitor/
├── platformio.ini              # PlatformIO项目配置文件
├── src/
│   ├── main.cpp               # 程序主入口
│   ├── config.h               # 全局配置文件
│   ├── types.h                # 公共数据结构定义
│   ├── sensor_manager.h/cpp   # 传感器管理模块
│   ├── simple_display.h/cpp   # 显示管理模块
│   ├── network_manager.h/cpp  # 网络管理模块
│   └── alarm_manager.h/cpp    # 报警管理模块
└── README.md                  # 项目说明文档
```

### **4.3 关键配置 (`config.h`)**
在编译前，**必须**根据实际情况修改`src/config.h`文件：
```cpp
//Wi-Fi凭证
#define WIFI_SSID "WiFi_SSID"
#define WIFI_PASSWORD "WiFi_Password"

//服务器接口地址
#define SERVER_URL "http://***.com/api/data"    //常规数据接收接口
#define ALARM_URL  "http://***.com/api/alarm"   //报警事件接收接口

//传感器I2C地址与引脚（针对AtomS3R已优化）
#define BME280_I2C_ADDRESS 0x77
#define I2C_SDA_PIN 38  //AtomS3R扩展I2C的SDA
#define I2C_SCL_PIN 39  //AtomS3R扩展I2C的SCL

//报警阈值（根据应用场景调整）
#define TEMP_HIGH_THRESHOLD 35.0    //高温报警线（摄氏度）
#define HUM_HIGH_THRESHOLD 80.0     //高湿报警线（%）
#define TEMP_SPIKE_THRESHOLD 3.0    //温度突变阈值（摄氏度/5秒）
```

### **4.4 依赖库 (`platformio.ini`)**
项目依赖以下库，PlatformIO会自动处理安装：
```ini
lib_deps =
    adafruit/Adafruit BME280 Library   # BME280传感器驱动
    adafruit/Adafruit Unified Sensor   # 传感器抽象层
    m5stack/M5Unified                  # AtomS3R硬件抽象与图形库（核心）
    bblanchon/ArduinoJson              # JSON序列化/反序列化（v6.x）
```

### **4.5 编译与烧录**
在CLion的PlatformIO终端中执行：
```bash
# 清理并重新构建
pio run -t clean
pio run

# 上传至设备（确保AtomS3R通过USB连接）
pio run -t upload

# 监视串口输出（用于调试）
pio device monitor
```

## **5. 部署与操作**

1.  **硬件连接**： 按第2.2节所示连接AtomS3R与BME280模块。
2.  **上电启动**： 通过USB-C接口为AtomS3R供电。
3.  **初始化观察**： 设备启动后，屏幕将显示标题及初始化状态，串口终端会输出详细的启动日志（Wi-Fi连接、传感器检测、IP地址等）。
4.  **正常监测**： 设备将自动开始采集数据、更新显示并按间隔上报服务器。
5.  **触发报警**： 手动改变传感器环境（如用手握热），使其超过阈值，观察屏幕闪烁，并检查串口日志中的报警发送记录。
6.  **消警操作**： 报警时，短按AtomS3R板载的物理按钮，屏幕将恢复正常显示。

## **6. 数据通信协议**

### **6.1 常规环境数据包 (JSON - 发送至 `SERVER_URL`)**
```json
{
  "device": "AtomS3R",
  "timestamp": 155896,
  "temperature": 22.5,
  "humidity": 50.28,
  "pressure": 996.22,
  "altitude": 142.74,
  "temp_change": -0.01,
  "hum_change": -0.10
}
```
**字段说明**：
- `timestamp`： **设备本次启动后的运行毫秒数 (`millis()`)**，非真实世界时间。服务器处理时需注意。
- `temp_change`/`hum_change`： 过去一个采样间隔（5秒）内的变化量。

### **6.2 报警事件数据包 (JSON - 发送至 `ALARM_URL`)**
```json
{
  "device": "AtomS3R",
  "timestamp": 156027,
  "alarm_type": "HIGH TEMP!",
  "temperature": 36.5,
  "humidity": 50.28,
  "pressure": 996.22,
  "altitude": 142.74,
  "temp_change": 2.5,
  "hum_change": -0.10,
  "message": "Environment alarm triggered"
}
```
**字段说明**：
- `alarm_type`： 报警类型字符串，可能的值包括：`HIGH TEMP!`, `LOW TEMP!`, `HIGH HUM!`, `LOW HUM!`, `HIGH PRES!`, `LOW PRES!`, `TEMP SPIKE!`, `HUM SPIKE!`。

## **7. 故障诊断与常见问题**

| 现象 | 可能原因 | 解决方案 |
| :--- | :--- | :--- |
| **屏幕无显示或白屏** | 1. 背光未开启<br>2. M5库初始化失败 | 1. 检查代码中`M5.Display.setBrightness()`是否调用。<br>2. 确认使用`M5Unified`库并正确调用`M5.begin()`。 |
| **BME280传感器未找到** | I2C引脚冲突 | 确认在`sensor_manager.cpp`的`begin()`中已执行`Wire.begin(38, 39)`。 |
| **Wi-Fi连接失败** | SSID/密码错误，或信号弱 | 检查`config.h`中的凭证，并将设备靠近路由器。 |
| **服务器返回 404 错误** | `SERVER_URL` 或 `ALARM_URL` 配置错误 | 使用浏览器或Postman工具手动测试配置的URL，确保其存在且可访问。 |
| **报警未发送** | 1. `ALARM_URL` 未配置<br>2. 阈值未触发 | 1. 在`config.h`中正确配置`ALARM_URL`。<br>2. 检查日志确认`alarmActive`状态是否为真。 |
| **串口输出彩色乱码** | PlatformIO串口监视器过滤器导致 | 在`platformio.ini`中将`monitor_filters`设置为`direct`或`time`。 |

---
**文档版本**： 1.0  
**最后更新**： 2026年3月
**项目状态**： 功能完整，通过基础测试。