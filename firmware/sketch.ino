#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>
#include "DHTesp.h"

#define DHT_PIN 19
#define GAS_PIN 34
#define LED_PIN 5
#define BUZZER_PIN 18

#define TEMP_DANGER_LIMIT 35.0
#define TEMP_WARNING_LIMIT 30.0
#define GAS_DANGER_LIMIT 3000
#define GAS_WARNING_LIMIT 2000

#define READ_INTERVAL_MS 2000
#define MQTT_RECONNECT_INTERVAL_MS 5000

#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

#define MQTT_SERVER "broker.emqx.io"
#define MQTT_PORT 1883
#define MQTT_TOPIC "early-fire-warning-and-gas-detection-system/sensor-data"

DHTesp dht;
LiquidCrystal_I2C lcd(0x27, 20, 4);

WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastReadTime = 0;
unsigned long lastMqttReconnectTime = 0;

float temperature = 0.0;
float humidity = 0.0;
int gas = 0;

String systemStatus = "SAFE";

void setupWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi connecting");

  while (WiFi.status() != WL_CONNECTED) {
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi connected");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(500);
}

bool connectMqtt() {
  if (mqttClient.connected()) {
    return true;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("MQTT connecting");

  String clientId = "ESP32-efwgds-";
  clientId += String(random(0xffff), HEX);
  bool connected = mqttClient.connect(clientId.c_str());
  if (connected) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("MQTT connected");
    delay(500);
  }
  return connected;
}

void readSensors() {
  temperature = dht.getTemperature();
  humidity = dht.getHumidity();
  gas = analogRead(GAS_PIN);
}

void evaluateRisk() {
  if (temperature >= TEMP_DANGER_LIMIT && gas >= GAS_DANGER_LIMIT) {
    systemStatus = "TEMP+GAS DANGER";
  }
  else if (temperature >= TEMP_DANGER_LIMIT) {
    systemStatus = "TEMP DANGER";
  }
  else if (gas >= GAS_DANGER_LIMIT) {
    systemStatus = "GAS DANGER";
  }
  else if (temperature >= TEMP_WARNING_LIMIT && gas >= GAS_WARNING_LIMIT) {
    systemStatus = "TEMP+GAS WARNING";
  }
  else if (temperature >= TEMP_WARNING_LIMIT) {
    systemStatus = "TEMP WARNING";
  }
  else if (gas >= GAS_WARNING_LIMIT) {
    systemStatus = "GAS WARNING";
  }
  else {
    systemStatus = "SAFE";
  }
}

void updateAlarm() {
  if (systemStatus.indexOf("DANGER") >= 0) {
    digitalWrite(LED_PIN, HIGH);
    tone(BUZZER_PIN, 1000);
  }
  else if (systemStatus.indexOf("WARNING") >= 0) {
    digitalWrite(LED_PIN, HIGH);
    noTone(BUZZER_PIN);
  }
  else {
    digitalWrite(LED_PIN, LOW);
    noTone(BUZZER_PIN);
  }
}

void updateDisplay() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(temperature, 1);
  lcd.print(" C");

  lcd.setCursor(0, 1);
  lcd.print("Hum : ");
  lcd.print(humidity, 1);
  lcd.print("%");

  lcd.setCursor(0, 2);
  lcd.print("Gas : ");
  lcd.print(gas);

  lcd.setCursor(0, 3);
  lcd.print("Stat: ");
  lcd.print(systemStatus);
}

void publishMqttData() {
  if (!mqttClient.connected()) {
    return;
  }

  char payload[256];
  snprintf(
    payload,
    sizeof(payload),
    "{\"temperature\":%.1f,\"humidity\":%.1f,\"gas\":%d,\"status\":\"%s\"}",
    temperature,
    humidity,
    gas,
    systemStatus.c_str()
  );

  bool published = mqttClient.publish(MQTT_TOPIC, payload);
}

void setup() {
  Serial.begin(115200);
  dht.setup(DHT_PIN, DHTesp::DHT22);

  pinMode(GAS_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  noTone(BUZZER_PIN);

  Wire.begin(23, 22);
  lcd.init();
  lcd.backlight();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Early Fire Warning");
  lcd.setCursor(0, 1);
  lcd.print("&");
  lcd.setCursor(0, 2);
  lcd.print("Gas Detection");
  lcd.setCursor(0, 3);
  lcd.print("System");
  delay(1500);

  setupWifi();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  connectMqtt();
}

void loop() {
  unsigned long currentTime = millis();

  if (!mqttClient.connected()) {
    if (currentTime - lastMqttReconnectTime >= MQTT_RECONNECT_INTERVAL_MS) {
      lastMqttReconnectTime = currentTime;
      connectMqtt();
    }
  } else {
    mqttClient.loop();
  }

  if (currentTime - lastReadTime >= READ_INTERVAL_MS) {
    lastReadTime = currentTime;

    readSensors();
    evaluateRisk();
    updateAlarm();
    updateDisplay();
    publishMqttData();
  }
}