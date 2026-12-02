#include <WiFi.h>

//thư viện của DS18B20
#include <OneWire.h>
#include <DallasTemperature.h>
#include "secrets.h"// apikey
// 3. Cấu hình chân DS18B20
const int oneWireBus = 5;
OneWire oneWire(oneWireBus);
DallasTemperature ds18b20(&oneWire);

#include <PubSubClient.h>
const char* mqtt_server = "broker.mqtt-dashboard.com";
WiFiClient espClient;
PubSubClient client(espClient);

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.println("try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(9600);
  //DS18B20
  ds18b20.begin();
  Serial.println("Khoi động hệ thống đo nhiệt độ DS18B20...");
  
  // Bắt đầu kết nối Wi-Fi
  Serial.print("Đang kết nối mạng Wokwi-GUEST...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { //WL_CONNECTED là const 3, đã kết nối và có ip
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nĐã kết nối Wi-Fi thành công!");
  
  //
  client.setServer(mqtt_server, 1883);
}

void loop() {
  //duy trì kết nối mqtt
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  //DS18B20
  ds18b20.requestTemperatures(); 
  float tempC = ds18b20.getTempCByIndex(0);

  if (tempC != DEVICE_DISCONNECTED_C) {   //DEVICE_DISCONNECTED_C là -127
    Serial.print("Nhiệt độ lốc máy: "); 
    Serial.print(tempC);
    Serial.println(" °C");
    
    char msg[64];
    snprintf(msg, sizeof(msg), "{\"temperature\": %.2f}", tempC);
    client.publish("motordashboard/24127230/telemetry", msg);
    
  } else {
    Serial.println("Lỗi: Không đọc được cảm biến!");
  }
  
  delay(5000); 
}