// wifi
#include <WiFi.h>
#include "secrets.h"
//DS18B20
#include <OneWire.h>//thư viện của DS18B20
#include <DallasTemperature.h>
const int oneWireBus = 5;
OneWire oneWire(oneWireBus);
DallasTemperature ds18b20(&oneWire); 
unsigned long lastSensorRead = 0;
float tempC = 0.0;
//
#include <PubSubClient.h>
const char* mqtt_server = "broker.mqtt-dashboard.com";
WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastPublish = 0;
unsigned long lastReconnectAttempt = 0;
//
#include <TinyGPS++.h>
#define GPS_RX 16
#define GPS_TX 17
TinyGPSPlus gps;
//luu gia tri vao o cung, app dung luu odo
#include <Preferences.h>
Preferences prefs;
double odo = 0.0;
double lastSaveOdo = 0.0;
double prevLat = 0.0, prevLng = 0.0;
bool hasPrevLocation = false;
double curLat = 0.0, curLng = 0.0;
int curSpeed = 0;
//RPM
const int RPM_PIN = 4;
int curRpm = 0;
volatile unsigned long pulseCount = 0;
volatile unsigned long lastRpmIsrMicros = 0;
unsigned long lastRpm = 0;
//LCD I2C
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);
unsigned long lastLcdUpdate = 0;
uint8_t lcdPage = 0; // 0: RPM/Temp/Speed | 1: ODO | 2: GPS
const int BTN_PAGE_PIN = 18;
//button
volatile bool pageBtnPressed = false;
volatile unsigned long lastBtnIsrMicros = 0;

void IRAM_ATTR onPageBtnPress() {
    unsigned long now = micros();
    if (now - lastBtnIsrMicros >= 200000) { // Chống dội phím 200ms (200.000 us)
        pageBtnPressed = true;
        lastBtnIsrMicros = now;
    }
}
void IRAM_ATTR onRpmPulse() {
    unsigned long now = micros();
    if (now - lastRpmIsrMicros >= 3000) {
        pulseCount++;
        lastRpmIsrMicros = now;
    }

}

void reconnect() {
    if (!client.connected()) {
        String clientId = "ESP32Client-";
        clientId += String(random(0xffff), HEX);
        if (client.connect(clientId.c_str())) {
            Serial.println("connected");
        } else {
            Serial.println(client.state());
        }
    }
}
void gpsAndOdo() {
    while (Serial2.available() > 0) { //non-blocking
        gps.encode(Serial2.read());
    }
    if (gps.location.isUpdated()) {
        //neo 6m
        curLat = gps.location.isValid() ? gps.location.lat() : 0.0;
        curLng = gps.location.isValid() ? gps.location.lng() : 0.0;
        curSpeed = gps.speed.isValid() ? (int)round(gps.speed.kmph()) : 0;
        Serial.println(curSpeed);
        //
        if (gps.location.isValid()) {
            if (!hasPrevLocation) { // duy nhat lan 1
                prevLat = curLat;
                prevLng = curLng;
                hasPrevLocation = true;
            } else {
                double distMeters = TinyGPSPlus::distanceBetween(prevLat, prevLng, curLat, curLng);
                if (distMeters >= 1.0 && distMeters <= 80.0) {
                    odo += (distMeters / 1000.0); 
                    prevLat = curLat;
                    prevLng = curLng;
                }
            }
        }
        if (odo - lastSaveOdo >= 0.5) { // ghi vao flash
            prefs.putDouble("odo", odo);
            lastSaveOdo = odo;
        }
    }
}
void handleNetwork() {
    if(WiFi.status() == WL_CONNECTED) {
        if (!client.connected()) {
            if (millis() - lastReconnectAttempt >= 5000) {
                lastReconnectAttempt = millis();
                reconnect();
            }
        }
        client.loop();
    }
}
void readSensors() {
    if (millis() - lastSensorRead >= 1000) {
        lastSensorRead = millis();
        //DS18B20
        ds18b20.requestTemperatures(); 
        tempC = ds18b20.getTempCByIndex(0);
        if (tempC != DEVICE_DISCONNECTED_C) {   //DEVICE_DISCONNECTED_C la -127
            Serial.print("Nhiet do loc may: "); 
            Serial.print(tempC);
            Serial.println(" do C");
        } else {
            Serial.println("Nhiet do loc may: Err");
            tempC = 0.0;
        }
    }
}
void sendMsgMqtt() {
    if (millis() - lastPublish >= 5000){
        lastPublish = millis();
        // gui msg mqtt
        char msg[160];
        snprintf(msg, sizeof(msg),
        "{\"temperature\": %.2f, \"lat\": %.6f, \"lng\": %.6f, \"speed_kmh\": %d, \"odo\": %.1f, \"rpm\": %d}",
        tempC, curLat, curLng, curSpeed, odo, curRpm);
        Serial.print("test mqtt msg - "); Serial.println(msg);//test
        if (client.connected()) client.publish("motordashboard/24127230/telemetry", msg);//mqtt
    
    }
}
void updateLcd() {
    unsigned long now = millis();

    if (pageBtnPressed) {
        pageBtnPressed = false;
        lcdPage = (lcdPage + 1) % 3;
        lastLcdUpdate = 0; // Ép LCD vẽ trang mới ngay khi vừa thoát tác vụ mạng
    }

    // Làm tươi dữ liệu mỗi 500ms
    if (now - lastLcdUpdate >= 500) {
        lastLcdUpdate = now;
        char line0[17];
        char line1[17];
        char netStatus = client.connected() ? 'M' : '!';

        switch (lcdPage) {
            case 0:
                snprintf(line0, sizeof(line0), "Rpm:%-4d t:%5.1f", curRpm, tempC);
                snprintf(line1, sizeof(line1), "km/h:%-3d       %c", curSpeed, netStatus);
                break;
            case 1: {
                double nextService = (floor(odo / 1500.0) + 1.0) * 1500.0;
                snprintf(line0, sizeof(line0), "ODO:  %7.1f km", odo);
                snprintf(line1, sizeof(line1), "Next: %7.1f km", nextService);
                break;
            }
            case 2:
                snprintf(line0, sizeof(line0), "Lat: %9.6f  ", curLat);
                snprintf(line1, sizeof(line1), "Lng:%10.6f  ", curLng);
                break;
      }
      lcd.setCursor(0, 0);
      lcd.print(line0);
      lcd.setCursor(0, 1);
      lcd.print(line1);
    }
}
void readRpm() {
    if (millis() - lastRpm >= 1000) {
        lastRpm = millis();
        noInterrupts();
        unsigned long tmp = pulseCount;
        pulseCount = 0;
        interrupts();
        curRpm = tmp * 60;
    }
}
void setup() {
    Serial.begin(9600);
    //LCD
    pinMode(BTN_PAGE_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(BTN_PAGE_PIN), onPageBtnPress, RISING);
    lcd.init();
    lcd.backlight();
    //RPM
    pinMode(RPM_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(RPM_PIN), onRpmPulse, RISING);
    //Flash ODO
    prefs.begin("motodashboard", false);
    odo = prefs.getDouble("odo", 0.0);
    lastSaveOdo = odo;
    Serial.print("test - odo luu tru: ");Serial.println(odo);
    //DS18B20
    ds18b20.begin();
    ds18b20.setWaitForConversion(false);
    Serial.println("Khoi dong he thong do nhiet do DS18B20...");
    //GPS NEO-6M
    Serial2.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
    //Wi-Fi & MQTT
    Serial.println("Dang ket noi mang...");
    WiFi.begin(ssid, password);
    client.setServer(mqtt_server, 1883);
}

void loop() {
    gpsAndOdo();
    readSensors();
    readRpm();
    updateLcd();
    handleNetwork();
    sendMsgMqtt();
}