# NaviMusic ESP32-S3 (firmware)

Firmware cho màn hình **ESP32-S3 Guition JC3248W535 (3,5 inch, 320x480, cảm ứng)**: hiển thị **bản đồ, chỉ đường, cảnh báo tốc độ, nhạc, thông báo và cuộc gọi** nhận từ điện thoại qua Bluetooth LE.

App Android đi kèm: [gosu821/NaviMusic-APK](https://github.com/gosu821/NaviMusic-APK)

- Arduino-ESP32 (PlatformIO, pioarduino), Arduino GFX, JPEGDEC, NimBLE-Arduino 2.x
- Flash 16 MB, PSRAM OPI
- Màn dọc và màn ngang; giao diện Việt / Anh theo ngôn ngữ của app

## Nạp firmware

1. Vào tab **Actions**, chọn lần chạy mới nhất, tải **firmware_full** (file `firmware_full.bin`).
2. Nạp ở địa chỉ **0x0**, ví dụ:
   ```
   python -m esptool --chip esp32s3 write-flash 0x0 firmware_full.bin
   ```
   Hoặc dùng công cụ nạp trên web (ESP Web Flasher), chọn file và địa chỉ 0x0.

## Tính năng trên màn hình

### Bản đồ và chỉ đường
- Ảnh bản đồ từ app, nút phóng to / thu nhỏ, mũi tên vị trí.
- Bảng rẽ màu xanh: mũi tên (ảnh từ Google Maps hoặc tự vẽ theo mã rẽ), khoảng cách, chỉ dẫn, giờ đến. Chữ dài tự thu nhỏ, vẫn dài thì chạy ngang.
- Thanh trên: Bluetooth, GPS, pin, tốc độ hiện tại (đỏ khi quá tốc).

### Cảnh báo tốc độ (HUD)
- Cột bên phải bản đồ, dưới nút "-" (màn ngang: hàng ngang), tối đa 3 ô:
  biển giới hạn (nháy đỏ khi quá tốc), vùng cấm vượt, cảnh báo gần nhất kèm khoảng cách.
- Biểu tượng: camera, CSGT, biển đổi tốc độ, cấm vượt, đường cấm, đèn giao thông, trạm thu phí, cấm rẽ, tam giác nguy hiểm.
- Nguồn dữ liệu: Waze Mod qua app (liên kết app) hoặc **Waze HUD Link** (Waze nối thẳng vào ESP32, giao thức HLP/1 qua BLE); không có thì dùng mức cố định chọn trong app.
- Viền màn hình nháy đỏ khi chạy quá giới hạn hơn 2 giây.

### Nhạc
- Ảnh bìa, tên bài, ca sĩ, bài tiếp theo, nút điều khiển.
- Cử chỉ trên ảnh bìa: vuốt lên / xuống chỉnh âm lượng, chạm 2 lần dừng / phát, chạm 3 lần bật lời bài hát, vuốt ngang chuyển bài.
- Lời bài hát trong khung cố định 5 hàng, cuộn mượt sang câu mới (chỉ vẽ lại khung lời, khoảng 25 đến 30 khung/giây), mờ dần ở mép trên dưới. Câu đang hát sáng dần từng chữ: theo thời gian từng chữ khi app gửi (NaviMusic Desktop 3.0.3 trở lên, nguồn có karaoke), không thì chạy đều từ đầu câu tới câu sau.
- **Gần đây**: chip góc trên trái ảnh bìa mở bảng 4 bài (màn ngang: 3 bài luôn hiện ở cột phải). Chạm để phát, vuốt ngang để đổi lượt, chạm ra ngoài để đóng.

### Thông báo và cuộc gọi
- Thanh thông báo kéo xuống, popup, vuốt để xóa (đồng bộ với điện thoại).
- Thẻ cuộc gọi đến: tên người gọi, nút Nghe / Từ chối.

### Pin và nguồn
- Đọc pin LiPo (chân ADC GPIO5), phân biệt: chỉ pin, chỉ USB-C, đang sạc, đầy.
- Ngủ nhẹ: tắt màn, giảm xung CPU, quảng bá BLE chậm; thức khi chạm, khi điện thoại nối lại hoặc khi app gửi lệnh đánh thức.

### Cập nhật từ xa (qua app, bằng Bluetooth)
- App tải `firmware_ota.bin` của bản mới nhất rồi gửi qua Bluetooth; ESP32 hiện thanh tiến trình, kiểm tra MD5, ghi vào vùng OTA còn trống rồi tự khởi động lại.
- Mất điện hoặc rớt kết nối giữa chừng: ESP32 vẫn chạy bản cũ.
- ESP32 báo phiên bản đang chạy cho app (`FW_VERSION`) để app biết có bản mới; app hỏi lại sau khi nối (CFG `FV`) nên không còn báo "?".
- Lần đầu phải nạp bằng dây bản có hỗ trợ cập nhật qua Bluetooth (từ v8.36).

### Màn hình chờ
- AOD: đồng hồ, ảnh, chạm 2 lần để vào màn chính.

### Desktop mode (laptop Windows)
- Kết nối cùng lúc điện thoại và laptop (app [NaviMusic Desktop](https://github.com/gosu821/NaviMusic-Desktop-)).
- Laptop nối vào: tự bật desktop mode. Nhạc, ảnh bìa, lời bài hát và nút điều khiển dùng nhạc của laptop.
- Điện thoại vẫn lo cuộc gọi, thông báo, bản đồ và cảnh báo tốc độ.
- Thanh trên hiện giờ, CPU, RAM và pin laptop. Thẻ dưới màn chờ có đồng hồ, thanh CPU / RAM / pin và bài đang phát.
- Màn chờ chọn được: đồng hồ, ảnh nền Windows hoặc ảnh tự chọn (trình chiếu).
- Laptop ngắt: tự về chế độ thường, điện thoại gửi lại nhạc và ảnh.

## Giao tiếp với app (BLE)

- Tối đa 3 kết nối BLE cùng lúc (điện thoại + laptop).
- Dịch vụ NaviMusic: ảnh bản đồ / ảnh bìa, chỉ đường, nhạc, thông báo, lời bài hát, cấu hình (CFG), lệnh điều khiển (CTRL) và cập nhật firmware (OTA).
- Dịch vụ Waze HUD Link (HLP/1): UUID dịch vụ `8a7e0001-4d6e-4c48-9a9d-484c504c0001`.
- Quảng bá: gói chính chứa UUID Waze HUD Link, gói phụ chứa UUID NaviMusic và tên `NaviMusic`.

## Build

- `pio run` với `platformio.ini` trong repo (thư mục mã: `JC3248_NaviMusic`).
- Workflow `.github/workflows/build.yml` build và ghép `firmware_full.bin` (bootloader, partitions, boot_app0, firmware) mỗi lần đẩy lên; trên `main` còn tạo GitHub Release `v<FW_VERSION>` kèm `firmware_ota.bin` (cập nhật từ xa) và `firmware_full.bin` (nạp bằng dây).

## Bản mới nhất

Mục này tự cập nhật theo commit phát hành mới nhất (dạng `vX.Y: mô tả`, workflow `.github/workflows/readme.yml`).

<!-- CHANGELOG:START -->
- **v8.40** (2026-12-17): lời bài hát cuộn mượt, khung cố định, câu đang hát sáng dần từng chữ (nhận thời gian từng chữ 0x44)
<!-- CHANGELOG:END -->
