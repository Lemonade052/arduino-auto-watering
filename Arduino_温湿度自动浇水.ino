/*
 * Arduino 温湿度采集及自动浇水系统
 * =====================================
 * 功能：
 *   1. DHT11 采集温湿度
 *   2. 土壤湿度传感器检测土壤干湿
 *   3. LCD1602 (I2C) 显示温湿度及土壤状态
 *   4. 继电器控制水泵，根据温度+土壤湿度自动浇水
 *
 * 硬件连接：
 *   DHT11 数据线  → 数字引脚 7
 *   继电器控制线  → 数字引脚 6
 *   土壤湿度传感器 → 模拟引脚 A0
 *   LCD1602 I2C   → SDA(A4) / SCL(A5)  (Uno/Nano)
 *   LCD1602 I2C 地址: 0x27
 */

// ==================== 库文件包含 ====================
#include <dht.h>                  // DHT11 温湿度传感器库 (Rob Tillaart)
#include <LiquidCrystal_I2C.h>    // LCD1602 I2C 液晶屏库
#include <Wire.h>                 // I2C 通信库 (LiquidCrystal_I2C 依赖)

// ==================== 常量与引脚定义 ====================
const int DHT11_PIN     = 7;      // DHT11 温湿度传感器信号输入引脚
const int RELAY_PIN     = 6;      // 继电器控制引脚
const int SOIL_PIN      = A0;     // 土壤湿度传感器模拟输入引脚

// ==================== 阈值设定 ====================
const int   TEMP_THRESHOLD    = 28;    // 温度阈值(°C): 超过此温度才考虑浇水
const int   SOIL_DRY          = 500;   // 土壤干燥阈值: 模拟值 > 此值表示土壤干燥 (需根据实际传感器校准)
const int   SOIL_WET          = 300;   // 土壤湿润阈值: 模拟值 < 此值表示土壤湿润 (需根据实际传感器校准)
const unsigned long WATERING_INTERVAL = 60000;  // 两次浇水最小间隔 (毫秒), 防止频繁浇水

// ==================== 全局变量 ====================
dht DHT;                                  // 创建 DHT 传感器对象
LiquidCrystal_I2C lcd(0x27, 16, 2);       // 创建 LCD 对象: 地址0x27, 16列, 2行

unsigned long lastWateringTime = 0;        // 上次浇水时间
bool isWatering = false;                   // 当前是否正在浇水

// ==================== 初始化 ====================
void setup() {
  // 串口初始化 (调试用)
  Serial.begin(9600);
  Serial.println(F("=== 温湿度自动浇水系统启动 ==="));

  // 引脚模式设置
  pinMode(DHT11_PIN, INPUT);      // DHT11 数据线为输入
  pinMode(RELAY_PIN, OUTPUT);     // 继电器控制为输出
  digitalWrite(RELAY_PIN, HIGH);  // 继电器初始关闭 (高电平 = 断开, 取决于模块类型)

  // LCD 液晶屏初始化
  lcd.init();                     // 显示屏初始化
  lcd.backlight();                // 打开背光

  // 启动欢迎画面
  lcd.setCursor(2, 0);
  lcd.print(F("Welcome!"));
  lcd.setCursor(0, 1);
  lcd.print(F("Watering Sys"));
  delay(2000);
  lcd.clear();
}

// ==================== 主循环 ====================
void loop() {
  // ---- 1. 读取 DHT11 温湿度 ----
  int chk = DHT.read11(DHT11_PIN);

  // 根据读取结果处理
  switch (chk) {
    case DHTLIB_OK:
      // 读取成功
      break;
    case DHTLIB_ERROR_CHECKSUM:
      // 校验和错误 — 忽略本次读数, 下个循环重试
      Serial.println(F("[警告] DHT11 校验和错误"));
      delay(500);
      return;
    case DHTLIB_ERROR_TIMEOUT:
      // 超时 — 重试读取
      Serial.println(F("[警告] DHT11 超时, 重试中..."));
      delay(100);
      chk = DHT.read11(DHT11_PIN);   // 再读一次
      if (chk != DHTLIB_OK) {
        Serial.println(F("[错误] DHT11 重试失败"));
        delay(500);
        return;
      }
      break;
    default:
      Serial.println(F("[错误] DHT11 未知错误"));
      delay(500);
      return;
  }

  float temperature = DHT.temperature;   // 获取温度
  float humidity    = DHT.humidity;      // 获取湿度

  // ---- 2. 读取土壤湿度传感器 ----
  int soilValue = analogRead(SOIL_PIN);
  // 将土壤模拟值映射为 0-100% 的湿度百分比
  // 注意: 土壤湿度传感器在干燥时读数高, 湿润时读数低
  // 这里的映射需要根据实际传感器校准值调整
  int soilPercent = map(soilValue, SOIL_WET, SOIL_DRY, 100, 0);
  soilPercent = constrain(soilPercent, 0, 100);

  // ---- 3. 串口输出 (调试用) ----
  Serial.print(F("温度: "));
  Serial.print(temperature, 1);
  Serial.print(F("°C  |  湿度: "));
  Serial.print(humidity, 1);
  Serial.print(F("%  |  土壤: "));
  Serial.print(soilValue);
  Serial.print(F(" ("));
  Serial.print(soilPercent);
  Serial.println(F("%)"));

  // ---- 4. LCD 第一行: 显示温度 ----
  lcd.setCursor(0, 0);
  lcd.print(F("T:"));
  lcd.print(temperature, 0);
  lcd.print(char(223));   // ° 符号
  lcd.print(F("C"));

  // LCD 第一行后半: 显示空气湿度
  lcd.setCursor(8, 0);
  lcd.print(F("H:"));
  lcd.print(humidity, 0);
  lcd.print(F("%"));

  // ---- 5. LCD 第二行: 显示土壤湿度与浇水状态 ----
  lcd.setCursor(0, 1);
  lcd.print(F("Soil:"));
  lcd.print(soilPercent);
  lcd.print(F("% "));

  if (isWatering) {
    lcd.print(F("WATER"));    // 正在浇水
  } else {
    lcd.print(F("IDLE "));    // 空闲
  }

  // ---- 6. 自动浇水逻辑判断 ----
  unsigned long now = millis();

  // 浇水条件:
  //   a) 温度超过阈值 (高温需要浇水降温/补水)
  //   b) 土壤湿度低于阈值 (土壤干燥需要浇水)
  //   c) 距离上次浇水已超过最小间隔
  //   d) 当前未在浇水
  bool needWater = (temperature > TEMP_THRESHOLD) &&
                   (soilPercent < 40) &&
                   (now - lastWateringTime > WATERING_INTERVAL) &&
                   (!isWatering);

  if (needWater) {
    // 开始浇水
    Serial.println(F(">>> 开始自动浇水 <<<"));
    digitalWrite(RELAY_PIN, LOW);    // 继电器吸合 (LOW 触发, 取决于模块类型)
    isWatering = true;
    lastWateringTime = now;

    // 浇水持续 3 秒 (可根据实际水泵调整)
    delay(3000);

    // 停止浇水
    digitalWrite(RELAY_PIN, HIGH);   // 继电器断开
    isWatering = false;
    Serial.println(F(">>> 浇水结束 <<<"));
  }

  // ---- 7. 循环间隔 ----
  delay(2000);  // 每 2 秒检测一次
}
