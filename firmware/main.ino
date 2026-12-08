#include <WiFi.h>
#include "secrets.h"// wifi

#include <OneWire.h>//thư viện của DS18B20
#include <DallasTemperature.h>
// 3. Cấu hình chân DS18B20
const int oneWireBus = 5;
OneWire oneWire(oneWireBus);
DallasTemperature ds18b20(&oneWire); 
unsigned long lastSensorRead = 0;
float tempC = 0.0;

#include <PubSubClient.h>
const char* mqtt_server = "broker.mqtt-dashboard.com";
WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastPublish = 0;
unsigned long lastReconnectAttempt = 0;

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
double curLat = 0.0, curLng = 0.0, curSpeed = 0.0;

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
        curSpeed = gps.speed.isValid() ? gps.speed.kmph() : 0.0;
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
    if (millis() - lastSensorRead >= 3000) {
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
    if (millis() - lastPublish >= 3000){
        lastPublish = millis();
        // gui msg mqtt
        char msg[160];
        snprintf(msg, sizeof(msg),
        "{\"temperature\": %.2f, \"lat\": %.6f, \"lng\": %.6f, \"speed_kmh\": %.2f, \"odo\": %.1f}",
        tempC, curLat, curLng, curSpeed, odo);
        Serial.print("test mqtt msg - "); Serial.println(msg);//test
        if (client.connected()) client.publish("motordashboard/24127230/telemetry", msg);//mqtt
    
    }
}
void setup() {
    Serial.begin(9600);
    //
    prefs.begin("motodashboard", false);
    odo = prefs.getDouble("odo", 0.0);
    lastSaveOdo = odo;
    Serial.print("test - odo luu tru: ");Serial.println(odo);
    //DS18B20
    ds18b20.begin();
    Serial.println("Khoi dong he thong do nhiet do DS18B20...");
    //gps neo 6m
    Serial2.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
    // Bắt đầu kết nối Wi-Fi
    Serial.println("Dang ket noi mang...");
    WiFi.begin(ssid, password);
    //mqtt
    client.setServer(mqtt_server, 1883);
}

void loop() {
    handleNetwork();
    gpsAndOdo();
    readSensors();
    sendMsgMqtt();
}