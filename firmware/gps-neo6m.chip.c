//   // For information and examples see:
//   // https://link.wokwi.com/custom-chips-alpha
//   //
//   // SPDX-License-Identifier: MIT
//   // Copyright (C) 2022 Uri Shaked / wokwi.com

//   // https://wokwi.com/makers/urish

//   // original project https://wokwi.com/projects/333785509332517459

//   #include "wokwi-api.h"
//   #include <stdio.h>
//   #include <stdlib.h>
//   #include <string.h>    // contains strlen() function

//   #define LEN(arr) ((int)(sizeof(arr) / sizeof(arr)[0]))    // macro

//   #define SECOND 1000000    // micros

//   // A NMEA 0183 sentence can have a maximum of 80 characters plus a
//   // carriage return and a line feed

//   const char gps_tx_data[][80] = { // GPRMC & GPGGA (Hypothetical Data)
//     "$GPGGA,172914.049,2327.985,S,05150.410,W,1,12,1.0,0.0,M,0.0,M,,*60\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172914.049,A,2327.985,S,05150.410,W,009.7,025.9,060622,000.0,W*74\r\n",
//     "$GPGGA,172915.049,2327.982,S,05150.409,W,1,12,1.0,0.0,M,0.0,M,,*6E\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172915.049,A,2327.982,S,05150.409,W,009.7,025.9,060622,000.0,W*7A\r\n",
//     "$GPGGA,172916.049,2327.980,S,05150.408,W,1,12,1.0,0.0,M,0.0,M,,*6E\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172916.049,A,2327.980,S,05150.408,W,009.7,025.9,060622,000.0,W*7A\r\n",
//     "$GPGGA,172917.049,2327.977,S,05150.406,W,1,12,1.0,0.0,M,0.0,M,,*69\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172917.049,A,2327.977,S,05150.406,W,009.7,025.9,060622,000.0,W*7D\r\n",
//     "$GPGGA,172918.049,2327.975,S,05150.405,W,1,12,1.0,0.0,M,0.0,M,,*67\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172918.049,A,2327.975,S,05150.405,W,009.7,025.9,060622,000.0,W*73\r\n",
//     "$GPGGA,172919.049,2327.973,S,05150.404,W,1,12,1.0,0.0,M,0.0,M,,*61\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172919.049,A,2327.973,S,05150.404,W,009.7,025.9,060622,000.0,W*75\r\n",
//     "$GPGGA,172920.049,2327.970,S,05150.403,W,1,12,1.0,0.0,M,0.0,M,,*6F\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172920.049,A,2327.970,S,05150.403,W,009.7,025.9,060622,000.0,W*7B\r\n",
//     "$GPGGA,172921.049,2327.968,S,05150.402,W,1,12,1.0,0.0,M,0.0,M,,*66\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172921.049,A,2327.968,S,05150.402,W,009.7,025.9,060622,000.0,W*72\r\n",
//     "$GPGGA,172922.049,2327.965,S,05150.401,W,1,12,1.0,0.0,M,0.0,M,,*6B\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172922.049,A,2327.965,S,05150.401,W,009.7,025.9,060622,000.0,W*7F\r\n",
//     "$GPGGA,172923.049,2327.963,S,05150.399,W,1,12,1.0,0.0,M,0.0,M,,*6A\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172923.049,A,2327.963,S,05150.399,W,009.7,025.9,060622,000.0,W*7E\r\n",
//     "$GPGGA,172924.049,2327.960,S,05150.398,W,1,12,1.0,0.0,M,0.0,M,,*6F\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172924.049,A,2327.960,S,05150.398,W,009.7,294.1,060622,000.0,W*7B\r\n",
//     "$GPGGA,172925.049,2327.959,S,05150.401,W,1,12,1.0,0.0,M,0.0,M,,*63\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172925.049,A,2327.959,S,05150.401,W,009.7,294.1,060622,000.0,W*77\r\n",
//     "$GPGGA,172926.049,2327.958,S,05150.403,W,1,12,1.0,0.0,M,0.0,M,,*63\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172926.049,A,2327.958,S,05150.403,W,009.7,294.1,060622,000.0,W*77\r\n",
//     "$GPGGA,172927.049,2327.957,S,05150.406,W,1,12,1.0,0.0,M,0.0,M,,*68\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172927.049,A,2327.957,S,05150.406,W,009.7,205.5,060622,000.0,W*70\r\n",
//     "$GPGGA,172928.049,2327.959,S,05150.407,W,1,12,1.0,0.0,M,0.0,M,,*68\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172928.049,A,2327.959,S,05150.407,W,009.7,205.5,060622,000.0,W*70\r\n",
//     "$GPGGA,172929.049,2327.962,S,05150.408,W,1,12,1.0,0.0,M,0.0,M,,*6E\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172929.049,A,2327.962,S,05150.408,W,009.7,205.5,060622,000.0,W*76\r\n",
//     "$GPGGA,172930.049,2327.964,S,05150.410,W,1,12,1.0,0.0,M,0.0,M,,*69\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172930.049,A,2327.964,S,05150.410,W,009.7,205.5,060622,000.0,W*71\r\n",
//     "$GPGGA,172931.049,2327.967,S,05150.411,W,1,12,1.0,0.0,M,0.0,M,,*6A\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172931.049,A,2327.967,S,05150.411,W,009.7,205.5,060622,000.0,W*72\r\n",
//     "$GPGGA,172932.049,2327.969,S,05150.412,W,1,12,1.0,0.0,M,0.0,M,,*64\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172932.049,A,2327.969,S,05150.412,W,009.7,205.5,060622,000.0,W*7C\r\n",
//     "$GPGGA,172933.049,2327.971,S,05150.413,W,1,12,1.0,0.0,M,0.0,M,,*6D\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172933.049,A,2327.971,S,05150.413,W,009.7,205.5,060622,000.0,W*75\r\n",
//     "$GPGGA,172934.049,2327.974,S,05150.414,W,1,12,1.0,0.0,M,0.0,M,,*68\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172934.049,A,2327.974,S,05150.414,W,009.7,205.5,060622,000.0,W*70\r\n",
//     "$GPGGA,172935.049,2327.976,S,05150.415,W,1,12,1.0,0.0,M,0.0,M,,*6A\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172935.049,A,2327.976,S,05150.415,W,009.7,205.5,060622,000.0,W*72\r\n",
//     "$GPGGA,172936.049,2327.979,S,05150.417,W,1,12,1.0,0.0,M,0.0,M,,*64\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172936.049,A,2327.979,S,05150.417,W,009.7,205.5,060622,000.0,W*7C\r\n",
//     "$GPGGA,172937.049,2327.981,S,05150.418,W,1,12,1.0,0.0,M,0.0,M,,*6D\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172937.049,A,2327.981,S,05150.418,W,009.7,117.1,060622,000.0,W*71\r\n",
//     "$GPGGA,172938.049,2327.983,S,05150.415,W,1,12,1.0,0.0,M,0.0,M,,*6D\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172938.049,A,2327.983,S,05150.415,W,009.7,117.1,060622,000.0,W*71\r\n",
//     "$GPGGA,172939.049,2327.984,S,05150.413,W,1,12,1.0,0.0,M,0.0,M,,*6D\r\n",
//     "$GPGSA,A,3,01,02,03,04,05,06,07,08,09,10,11,12,1.0,1.0,1.0*30\r\n",
//     "$GPRMC,172939.049,A,2327.984,S,05150.413,W,009.7,117.1,060622,000.0,W*71\r\n",
//   };


//   typedef struct {
//     uart_dev_t uart0;
//     uint32_t   gps_tx_index;
//   } chip_state_t;


//   static void chip_timer_event  (void *user_data);


//   void chip_init(void) {

//     setvbuf(stdout, NULL, _IOLBF, 1024);                // ???     // Disable buffering for debug logs

//     chip_state_t *chip = malloc(sizeof(chip_state_t));

//     const uart_config_t uart_config = {
//       .tx         = pin_init("TX", INPUT_PULLUP),
//       .rx         = pin_init("RX", INPUT),
//       .baud_rate  = 9600,
//       .user_data  = chip,
//     };

//     chip->uart0        = uart_init(&uart_config);
  
//     chip->gps_tx_index = 0;

//     const timer_config_t timer_config = {
//       .callback  = chip_timer_event,
//       .user_data = chip,
//     };

//     timer_t timer = timer_init(&timer_config);

//     timer_start(timer, SECOND, true);

//     printf("GPS Chip initialized!\n");         // prints to web browser console (developer tools)

//   }

//   void chip_timer_event(void *user_data) {

//     chip_state_t *chip = (chip_state_t*) user_data;

//     printf("chip_timer_event\n");
// //  printf ("LEN(gps_tx_data):  %d\n", LEN(gps_tx_data)   );    // number of messages
// //  printf ("message length  :  %d\n", strlen(message)    );    // actual message length
// //  printf ("gps_tx_index    :  %u\n", chip->gps_tx_index );    // message index

//     const char * message = gps_tx_data[chip->gps_tx_index++];

//     uart_write(chip->uart0, (uint8_t *) message, strlen(message));

//     if (chip->gps_tx_index >= LEN(gps_tx_data)) {       
//       chip->gps_tx_index = 0;
//     }
//   }

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SECOND 1000000 // 1 giây (micros)

typedef struct {
  uart_dev_t uart0;
  uint32_t tick;       // Thời gian chạy (giây)
  double lat;          // Vĩ độ hiện tại (độ thập phân)
  double lng;          // Kinh độ hiện tại (độ thập phân)
  double speed_kmh;    // Vận tốc hiện tại (km/h)
} chip_state_t;

static void chip_timer_event(void *user_data);

// Hàm tính Checksum NMEA 0183 chuẩn (XOR các ký tự nằm giữa '$' và '*')
static uint8_t nmea_checksum(const char *sentence) {
  uint8_t crc = 0;
  for (int i = 1; sentence[i] != '\0' && sentence[i] != '*'; i++) {
    crc ^= (uint8_t)sentence[i];
  }
  return crc;
}

// Chuyển đổi độ thập phân (VD: 10.870000) sang định dạng NMEA DDMM.MMMM
static void to_nmea_coord(double deg, char *buf, size_t len, int is_lon) {
  double abs_deg = fabs(deg);
  int d = (int)abs_deg;
  double m = (abs_deg - d) * 60.0;
  if (is_lon) {
    snprintf(buf, len, "%03d%07.4f", d, m);
  } else {
    snprintf(buf, len, "%02d%07.4f", d, m);
  }
}

void chip_init(void) {
  setvbuf(stdout, NULL, _IOLBF, 1024);
  chip_state_t *chip = malloc(sizeof(chip_state_t));

  const uart_config_t uart_config = {
    .tx        = pin_init("TX", INPUT_PULLUP),
    .rx        = pin_init("RX", INPUT),
    .baud_rate = 9600,
    .user_data = chip,
  };

  chip->uart0     = uart_init(&uart_config);
  chip->tick      = 0;
  chip->lat       = 10.870000;  // Xuất phát gần ĐHQG-HCM (Bắc)
  chip->lng       = 106.803000; // Kinh độ Đông
  chip->speed_kmh = 0.0;

  const timer_config_t timer_config = {
    .callback  = chip_timer_event,
    .user_data = chip,
  };

  timer_t timer = timer_init(&timer_config);
  timer_start(timer, SECOND, true); // Phát gói tin mỗi đúng 1 giây

  printf("Dynamic GPS Chip initialized!\n");
}

void chip_timer_event(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  uint32_t t = chip->tick++;

  // 1. Kịch bản vận tốc (km/h)
  // 0 -> 15s: Tăng tốc mượt lên đỉnh 60 km/h
  // 16 -> 22s: Giảm tốc nhẹ về dải hành trình 40 km/h
  // > 22s: Giữ ổn định quanh 40 ± 10 km/h (dao động 30 <-> 50 km/h)
  if (t <= 15) {
    chip->speed_kmh = (60.0 / 15.0) * t; 
  } else if (t <= 22) {
    chip->speed_kmh = 60.0 - (20.0 / 7.0) * (t - 15);
  } else {
    chip->speed_kmh = 40.0 + 10.0 * sin((t - 22) * 0.25);
  }

  // 2. Cập nhật tọa độ khớp 100% với vận tốc trong 1 giây (để ODO cộng chính xác)
  double dist_meters = chip->speed_kmh / 3.6; // Quãng đường đi được trong 1s (m)
  // 1 độ vĩ tuyến ~ 111,320 mét
  chip->lat += (dist_meters / 111320.0);
// 3. Định dạng chuỗi thời gian UTC & tọa độ NMEA
  int hh = 10 + (t / 3600);
  int mm = (t / 60) % 60;
  int ss = t % 60;

  char lat_str[16], lng_str[16];
  to_nmea_coord(chip->lat, lat_str, sizeof(lat_str), 0);
  to_nmea_coord(chip->lng, lng_str, sizeof(lng_str), 1);

  double speed_knots = chip->speed_kmh / 1.852; // NMEA dùng đơn vị Knots

  // 4. Tạo các câu chuẩn $GPRMC (đưa lên đầu), $GPVTG và $GPGGA
  char rmc_body[96], vtg_body[96], gga_body[96];
  char rmc_full[110], vtg_full[110], gga_full[110];

  // Đưa $GPRMC lên trước và dùng %05.1f (VD: 021.6) giống hệt format chip gốc
  snprintf(rmc_body, sizeof(rmc_body),
           "$GPRMC,%02d%02d%02d.000,A,%s,N,%s,E,%05.1f,000.0,091226,000.0,E",
           hh, mm, ss, lat_str, lng_str, speed_knots);
  snprintf(rmc_full, sizeof(rmc_full), "%s*%02X\r\n", rmc_body, nmea_checksum(rmc_body));

  // Bổ sung $GPVTG (câu báo tốc độ trực tiếp bằng km/h và knots)
  snprintf(vtg_body, sizeof(vtg_body),
           "$GPVTG,000.0,T,,M,%05.1f,N,%05.1f,K,A",
           speed_knots, chip->speed_kmh);
  snprintf(vtg_full, sizeof(vtg_full), "%s*%02X\r\n", vtg_body, nmea_checksum(vtg_body));

  snprintf(gga_body, sizeof(gga_body),
           "$GPGGA,%02d%02d%02d.000,%s,N,%s,E,1,10,1.0,15.0,M,0.0,M,,",
           hh, mm, ss, lat_str, lng_str);
  snprintf(gga_full, sizeof(gga_full), "%s*%02X\r\n", gga_body, nmea_checksum(gga_body));

  // Gửi qua UART2 vào ESP32 theo thứ tự RMC -> VTG -> GGA
  uart_write(chip->uart0, (uint8_t *)rmc_full, strlen(rmc_full));
  uart_write(chip->uart0, (uint8_t *)vtg_full, strlen(vtg_full));
  uart_write(chip->uart0, (uint8_t *)gga_full, strlen(gga_full));
}