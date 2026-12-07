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
- Lời bài hát 3 đến 6 dòng, tự co theo độ dài.
- **Gần đây**: chip góc trên trái ảnh bìa mở bảng 4 bài (màn ngang: 3 bài luôn hiện ở cột phải). Chạm để phát, vuốt ngang để đổi lượt, chạm ra ngoài để đóng.

### Thông báo và cuộc gọi
- Thanh thông báo kéo xuống, popup, vuốt để xóa (đồng bộ với điện thoại).
- Thẻ cuộc gọi đến: tên người gọi, nút Nghe / Từ chối.

### Pin và nguồn
- Đọc pin LiPo (chân ADC GPIO5), phân biệt: chỉ pin, chỉ USB-C, đang sạc, đầy.
- Ngủ nhẹ: tắt màn, giảm xung CPU, quảng bá BLE chậm; thức khi chạm, khi điện thoại nối lại hoặc khi app gửi lệnh đánh thức.

### Màn hình chờ và Chế độ Bàn
- AOD: đồng hồ, ảnh, chạm 2 lần để vào màn chính.
- Chế độ Bàn: ảnh nền Bing mỗi ngày, nhiệt độ và AQI trên thanh trên, màn nhạc đầy đủ.

## Giao tiếp với app (BLE)

- Dịch vụ NaviMusic: ảnh bản đồ / ảnh bìa, chỉ đường, nhạc, thông báo, lời bài hát, cấu hình (CFG) và lệnh điều khiển (CTRL).
- Dịch vụ Waze HUD Link (HLP/1): UUID dịch vụ `8a7e0001-4d6e-4c48-9a9d-484c504c0001`.
- Quảng bá: gói chính chứa UUID Waze HUD Link, gói phụ chứa UUID NaviMusic và tên `NaviMusic`.

## Build

- `pio run` với `platformio.ini` trong repo (thư mục mã: `JC3248_NaviMusic`).
- Workflow `.github/workflows/build.yml` build và ghép `firmware_full.bin` (bootloader, partitions, boot_app0, firmware) mỗi lần đẩy lên.

## Lịch sử phiên bản

Mục này tự cập nhật từ các commit có dạng `vX.Y: mô tả` (workflow `.github/workflows/readme.yml`).

<!-- CHANGELOG:START -->
- **v8.35** (2026-12-06): recent panel ~half size centered on cover (tap outside to close)
- **v8.34** (2026-12-06): recently played panel on music screen (chip + 4 rows portrait, 3 rows landscape), RECENT/RPLAY
- **v8.33** (2026-12-06): Waze HUD column (limit, cameras, police, hazards, signs, no-passing) right of map with toggles (CFG LH, WA); nav banner long text 63 chars + marquee
- **v8.31** (2026-12-06): hide zoom label in top bar (overlapped speed sign)
- **v8.30** (2026-12-05): remove OSM speed limit; Waze sources only
- **v8.29.1** (2026-12-05): nav banner big line no longer cut at 11 chars (shrink / marquee)
- **v8.29** (2026-12-05): CFG LW = speed limit from Waze Mod app link
- **v8.28** (2026-12-05): Waze HUD Link (HLP/1 BLE) speed limit, OSM limit from app, road speed sign
- **v8.27** (2026-12-05): thông báo đồng bộ + vuốt xóa mượt, cuộc gọi đến, cảnh báo tốc độ
<!-- CHANGELOG:END -->
