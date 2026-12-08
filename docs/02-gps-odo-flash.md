# Module 02: Định Vị GPS, Vận Tốc & Công-Tơ-Mét Lưu Flash (NEO-6M)

## 1. Mục tiêu chức năng
Thu thập tọa độ địa lý (vĩ độ, kinh độ) và vận tốc di chuyển từ vệ tinh GPS, đồng thời tính toán quãng đường tích lũy (ODO) theo đơn vị kilômét (`km`) và lưu trữ bền vững vào bộ nhớ Flash để không mất số km khi tắt khóa điện xe.

## 2. Cấu hình phần cứng & Giao tiếp UART2
* **Module:** u-blox NEO-6M GPS.
* **Giao tiếp:** Cổng phần cứng **UART2 (`Serial2`)** trên ESP32, tốc độ truyền **9600 baud** (`SERIAL_8N1`).
* **Sơ đồ nối chéo:**
  * Chân **TX** của NEO-6M $\rightarrow$ **GPIO 16 (RX2)** của ESP32.
  * Chân **RX** của NEO-6M $\rightarrow$ **GPIO 17 (TX2)** của ESP32.
  * Nguồn: **3.3V / 5V** và **GND** chung.

## 3. Luồng xử lý không chặn (`gpsAndOdo`)
* **Xả bộ đệm UART liên tục:** Ngay đầu hàm `gpsAndOdo()`, vòng lặp `while (Serial2.available() > 0)` rút cạn từng byte dữ liệu chuỗi chuẩn **NMEA 0183** từ bộ đệm phần cứng UART2 và nạp vào bộ giải mã `TinyGPSPlus` (`gps.encode()`). Vòng lặp này chạy trong vài micro-giây nên hoàn toàn không gây nghẽn chương trình.
* **Tính toán theo nhịp cập nhật vệ tinh:** Khối cập nhật tọa độ và tính quãng đường chỉ thực thi khi cờ `gps.location.isUpdated()` bật lên `true` (khoảng **1 giây/lần** theo nhịp phát của NEO-6M), tránh lãng phí tài nguyên CPU tính toán lặp lại trên tọa độ cũ.
* **Chốt mốc xuất phát (`hasPrevLocation`):** Ở lần đầu tiên vệ tinh báo hợp lệ (`gps.location.isValid()`), chương trình lưu tọa độ hiện tại vào cặp biến `prevLat`, `prevLng` và bật `hasPrevLocation = true` để tránh tính nhầm khoảng cách từ gốc tọa độ `(0.0, 0.0)`.

## 4. Thuật toán lọc nhiễu ODO & Bảo vệ chip Flash (`Preferences`)
* **Tính khoảng cách:** Sử dụng hàm `TinyGPSPlus::distanceBetween(prevLat, prevLng, curLat, curLng)` trả về khoảng cách giữa hai điểm theo đơn vị **mét**.
* **Bộ lọc nhiễu 2 ngưỡng (ở chu kỳ 1 giây):**
  * **Ngưỡng dưới (`>= 1.0 m`):** Loại bỏ hiện tượng trôi tọa độ (GPS drift) khi xe dừng đèn đỏ hoặc đậu một chỗ.
  * **Ngưỡng trên (`<= 80.0 m`):** Loại bỏ nhiễu nhảy điểm vệ tinh đột ngột (tương đương vận tốc tối đa ~288 km/h, vượt ngưỡng vật lý của xe máy).
  * Chỉ khi `1.0 <= distMeters <= 80.0`, hệ thống mới cộng dồn `odo += (distMeters / 1000.0);` (lưu trực tiếp đơn vị `km`) và cập nhật mốc tọa độ mới.
* **Lưu trữ bền vững chống chai Flash:**
  * Sử dụng thư viện `Preferences.h` (NVS - Non-Volatile Storage) với namespace `"motodashboard"` và key `"odo"`.
  * Trong RAM, biến `double odo` giữ nguyên độ chính xác nhiều chữ số thập phân để không làm mất các đoạn đường ngắn; khi gửi MQTT mới định dạng làm tròn `%.1f`.
  * Chỉ thực hiện lệnh ghi `prefs.putDouble("odo", odo)` xuống Flash khi quãng đường đi thêm đạt đủ **`0.5 km`** (`odo - lastSaveOdo >= 0.5`), giúp giảm số lần ghi/xóa và bảo vệ tuổi thọ bộ nhớ Flash nội của ESP32.

## 5. Câu hỏi vấn đáp trọng tâm
* **Tại sao không ghi ODO vào Flash mỗi giây một lần?** Bộ nhớ Flash của ESP32 có giới hạn chu kỳ ghi/xóa (khoảng 100.000 lần). Nếu ghi mỗi giây một lần, vùng nhớ NVS sẽ nhanh chóng bị hỏng; việc dồn ngưỡng `0.5 km` mới ghi một lần giúp tăng tuổi thọ thiết bị lên hàng chục năm vận hành.
* **Nếu rút dây GPS giữa đường thì ODO có bị nhảy số bậy không?** Không, vì `gps.location.isUpdated()` không kích hoạt, `odo` giữ nguyên giá trị tích lũy hiện tại và bảo toàn số km đã lưu trong Flash.