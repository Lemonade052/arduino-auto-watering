========================================
Arduino 温湿度采集及自动浇水系统
========================================

【功能说明】
  1. DHT11 传感器采集空气温度与湿度
  2. 土壤湿度传感器检测土壤含水量
  3. LCD1602 (I2C) 实时显示温湿度与土壤状态
  4. 继电器自动控制水泵，高温+干燥时自动浇水

【硬件清单】
  - Arduino UNO / Nano 主控板
  - DHT11 温湿度传感器模块
  - 土壤湿度传感器模块 (YL-69 / FC-28 等)
  - LCD1602 液晶屏 + I2C 转接板
  - 1路继电器模块
  - 小水泵 + 软管
  - 面包板 + 杜邦线若干

【接线说明】
  DHT11 温湿度传感器:
    VCC  → 5V
    GND  → GND
    DATA → 数字引脚 D7

  土壤湿度传感器:
    VCC  → 5V
    GND  → GND
    AOUT → 模拟引脚 A0

  LCD1602 I2C:
    VCC  → 5V
    GND  → GND
    SDA  → A4 (Arduino Uno) 或 对应 SDA 引脚
    SCL  → A5 (Arduino Uno) 或 对应 SCL 引脚

  继电器模块:
    VCC  → 5V
    GND  → GND
    IN   → 数字引脚 D6
    (继电器常开触点串联水泵电源)

  ⚠ 水泵供电请使用独立电源，不要从 Arduino 5V 直接取电！

【所需 Arduino 库】
  1. dht.h — DHT11 传感器库 (作者: Rob Tillaart)
     Arduino IDE 库管理搜索: "DHT sensor library" (选择 Rob Tillaart 版本)
     或者搜索 "DHTlib"

  2. LiquidCrystal_I2C.h — I2C 液晶屏库
     Arduino IDE 库管理搜索: "LiquidCrystal I2C" (作者: Frank de Brabander)

  3. Wire.h — I2C 通信库 (Arduino IDE 自带，无需安装)

【参数校准说明】

  1. 土壤湿度阈值 (在代码中找到 SOIL_DRY 和 SOIL_WET):
     - 将传感器插入干燥土壤，记录串口监视器中的 soilValue
     - 将传感器插入湿润土壤 (浇透水后)，记录 soilValue
     - 用这两个值替换代码中的 SOIL_DRY 和 SOIL_WET
     - 通常: 干燥=500~700, 湿润=200~350

  2. 温度阈值 TEMP_THRESHOLD:
     - 默认为 28°C，可根据植物需求调整

  3. 浇水时长:
     - 代码中为 3000ms (3秒), 根据水泵流量和植物需水量调整

  4. 浇水间隔 WATERING_INTERVAL:
     - 两次浇水间最小间隔，默认 60 秒，防止频繁浇水

  5. 继电器触发电平:
     - 代码中 LOW = 打开水泵, HIGH = 关闭
     - 如果继电器模块是 HIGH 触发 (高电平吸合), 请将逻辑取反

【使用步骤】
  1. 安装上述 Arduino 库
  2. 按接线说明连接硬件
  3. 用 Arduino IDE 打开 .ino 文件
  4. 选择正确的开发板和端口
  5. 上传程序
  6. 打开串口监视器 (波特率 9600) 观察传感器读数
  7. 根据实际情况校准土壤湿度阈值
