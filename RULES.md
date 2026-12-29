# NaviMusic ESP32-S3: luật chung cho Claude và Command Code (DeepSeek)

## Cách làm
- Đọc file trước khi sửa; chỉ đọc lại khi file đã đổi. Bỏ qua file trên 100KB nếu không cần.
- File `.ino` hơn 4000 dòng: không đọc trọn (kể cả khi trên 100KB vẫn phải tra nó), tìm bằng grep rồi đọc đúng đoạn.
- Suy nghĩ kỹ, trả lời ngắn, tiếng Việt. Vào thẳng việc, không emoji, không em-dash.
- API, phiên bản, flag, commit SHA, tên gói: kiểm chứng bằng code hoặc tài liệu rồi mới khẳng định.

## Bản đồ file `.ino` (grep tên hàm, đừng đọc trọn file)
| Mảng | Neo để grep |
| :-- | :-- |
| BLE nhận dữ liệu | `class .*CB`, `bleInit`, `sendCmd` |
| OTA | `OtaCB`, `otaPoll` |
| Lời bài hát | `LyrCB`, `lyLayout`, `lyCompose`, `lyPartialFlush` |
| Cảm ứng, bố cục | `touchTask`, `handleTouch`, `placeButtons` |
| Vẽ UI chung, thông báo | `drawBtn`, `drawShade`, `drawPopup`, `finishFrame` |
| Màn nhạc, bản đồ, HUD | `renderMusic`, `renderMap`, `drawHud` |
| AOD, desktop | `aodTick`, `deskOverlay` |
| Pin, ngủ | `batTick`, `enterSleep` |
| Khởi động, vòng lặp | `setup`, `loop`, `render` |

## README và phát hành
- Thêm hoặc đổi tính năng: cập nhật mục "Tính năng" trong README.md cùng commit đó (đúng repo: app hay firmware).
- Commit phát hành: `vX.Y: mô tả ngắn`, tăng `FW_VERSION`. Khối giữa `<!-- CHANGELOG:START -->` và `<!-- CHANGELOG:END -->` do workflow `readme.yml` ghi.
- Push vào `main` là phát hành firmware (`build.yml`). Chỉ push `main` khi người dùng bảo; bình thường làm trên nhánh riêng. Giữ lịch sử, không force-push.

## Phần cứng cần nhớ
- Màn AXS15231B chạy QSPI bỏ qua lệnh chọn hàng (RASET): mỗi lần đẩy ảnh phải bắt đầu từ hàng 0, trọn chiều rộng 320.
- Build thử: `pio run`. Máy không tải được gói PlatformIO thì push nhánh riêng và xem CI bằng `gh run watch`.
- Build qua chưa có nghĩa chạy đúng trên máy thật: nói rõ phần nào chưa thử.

## Ai làm gì
- Người dùng giao việc cho công cụ nào, công cụ đó làm trọn việc. Công cụ kia tiếp tục từ HANDOFF.
- Mỗi lúc chỉ một công cụ sửa một nhánh.

## HANDOFF giữa Claude và Command Code
File duy nhất: `.commandcode/HANDOFF.md`. Git là kênh trao đổi: chưa push thì bên kia không thấy.

**Khi bắt đầu phiên:**
1. `git fetch --all`
2. Tìm bản mới nhất trên mọi nhánh: `git log --all -1 --format=%H -- .commandcode/HANDOFF.md`
3. Đọc: `git show <hash>:.commandcode/HANDOFF.md`
4. Đối chiếu với `git log` và CI. Lệch thì tin repo và CI, rồi sửa HANDOFF.
5. Làm tiếp trên nhánh ghi trong HANDOFF, trừ khi người dùng giao việc khác.

**Khi nào ghi (tự làm, không đợi nhắc):** xong một việc; trước khi dừng hoặc chuyển công cụ.

**Cách ghi:** ghi đè, dưới 50 dòng, theo mẫu:
```
# HANDOFF
Cập nhật: <ngày giờ> bởi <Claude | Command Code>
Nhánh: <nhánh>   Commit: <hash code cuối>
## Mục tiêu
## Đã làm
## Đã kiểm tra / chưa kiểm tra
## Lưu ý kỹ thuật
## Việc tiếp theo
```
Sau đó `git add .commandcode/HANDOFF.md`, commit `docs: handoff [skip ci]`, push nhánh đang làm. HANDOFF không chứa khóa, token hay mật khẩu.
