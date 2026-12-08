# Module 01: Đo Nhiệt Độ Lốc Máy (DS18B20)

## 1. Mục tiêu chức năng
Theo dõi liên tục nhiệt độ động cơ (lốc máy) theo thời gian thực để cảnh báo tình trạng quá nhiệt khi vận hành đường dài, đảm bảo không làm chặn luồng xử lý của các tác vụ khác trên ESP32.

## 2. Cấu hình phần cứng & Sơ đồ nối dây
* **Cảm biến:** Dallas DS18B20 (giao tiếp chuẩn 1-Wire).
* **Chân tín hiệu (DQ):** Nối vào **GPIO 5** của ESP32 DevKit V1.
* **Nguồn nuôi (VDD):** 3.3V (chế độ cấp nguồn trực tiếp, không dùng Parasite Power).
* **Điện trở kéo lên (Pull-up Resistor):** Bắt buộc gắn điện trở **4.7kΩ** nối giữa chân tín hiệu **GPIO 5** và nguồn **3.3V** để đảm bảo sườn xung giao tiếp 1-Wire ổn định.

## 3. Thiết kế phần mềm (`readSensors`)
* **Thư viện sử dụng:** `OneWire.h`, `DallasTemperature.h`.
* **Cơ chế định thời (Non-blocking):** Sử dụng bộ đếm `millis()` với mốc `lastSensorRead` theo chu kỳ **3000 ms** (3 giây/lần) thay vì dùng `delay()`, giúp CPU rảnh tay phục vụ giải mã GPS và duy trì kết nối MQTT.
* **Biến toàn cục chia sẻ:** `float tempC = 0.0;` lưu giá trị nhiệt độ mới nhất để hàm `sendMsgMqtt()` đóng gói gửi đi.

## 4. Xử lý lỗi & An toàn dữ liệu
* Khi cảm biến bị lỏng dây, đứt cáp hoặc lỗi giao tiếp 1-Wire, thư viện trả về hằng số `DEVICE_DISCONNECTED_C` (`-127.00`).
* Hàm `readSensors()` kiểm tra điều kiện `tempC != DEVICE_DISCONNECTED_C`: nếu phát hiện lỗi kết nối, hệ thống in cảnh báo `Err` ra Serial Monitor và ép giá trị về **`0.0`** trước khi gửi lên MQTT/Database nhằm tránh làm sai lệch biểu đồ và thống kê trên Supabase.

## 5. Câu hỏi vấn đáp trọng tâm
* **Tại sao phải dùng trở kéo lên 4.7kΩ ở chân GPIO 5?** Giao thức 1-Wire hoạt động ở chế độ cực thu hở (Open-Drain), cảm biến chỉ có khả năng kéo đường truyền xuống mức thấp (GND) mà không tự đẩy lên mức cao (3.3V) được, nên cần điện trở kéo lên để tạo mức logic `1`.
* **Điều gì xảy ra nếu dây cảm biến nhiệt độ bị tuột khi xe đang chạy?** Code không bị treo; `tempC` tự động chuyển về `0.0` và các module GPS, ODO, MQTT vẫn hoạt động bình thường.