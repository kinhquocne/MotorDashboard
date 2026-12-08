# Module 03: Truyền Dữ Liệu IoT (MQTT $\rightarrow$ Node-RED $\rightarrow$ Supabase)

## 1. Kiến trúc luồng dữ liệu End-to-End
Dữ liệu cảm biến từ ESP32 được đóng gói thành chuỗi JSON nhẹ và truyền qua hạ tầng IoT theo 3 tầng độc lập:
`ESP32 (PubSubClient)` $\xrightarrow{\text{MQTT / TCP 1883}}$ `HiveMQ Public Broker` $\xrightarrow{\text{Subscribe}}$ `Node-RED` $\xrightarrow{\text{HTTPS POST / REST API}}$ `Supabase (PostgreSQL)`

## 2. Cấu hình mạng & Giao thức trên ESP32 (`handleNetwork` & `sendMsgMqtt`)
* **Kết nối Wi-Fi:** Thông tin đăng nhập tách riêng trong file `secrets.h` (`ssid`, `password`), kết nối bất đồng bộ qua `WiFi.begin()`.
* **MQTT Broker:** `broker.mqtt-dashboard.com` (Port `1883`).
* **Topic Telemetry:** `motordashboard/24127230/telemetry`
* **Cơ chế tự phục hồi kết nối (`handleNetwork`):** Kiểm tra `client.connected()` liên tục. Nếu mất kết nối với Broker, ESP32 không dùng `while` chặn đứng chương trình mà chỉ thử kết nối lại mỗi **5000 ms** (`lastReconnectAttempt`), đảm bảo cảm biến và ODO vẫn hoạt động bình thường khi đi vào vùng mất sóng 4G/Wi-Fi.
* **Đóng gói bản tin (`sendMsgMqtt`):** Gửi định kỳ mỗi **3000 ms** bằng hàm `snprintf` tạo chuỗi JSON chuẩn:
  ```json
  {
    "temperature": 76.88,
    "lat": -23.466083,
    "lng": -51.840017,
    "speed_kmh": 17.96,
    "odo": 0.3
  }