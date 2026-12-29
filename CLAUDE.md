@RULES.md

# Phần riêng cho Claude Code: chia việc theo độ khó

Chọn tầng nhỏ nhất làm được việc. Mức suy nghĩ chỉ dùng `low`, `medium`, `high`; không dùng `max` hay `ultrathink`.

Firmware gần như nằm trọn trong một file `.ino`, nên chia tầng theo rủi ro, không theo số file.

| Tầng | Phạm vi | Luồng |
| :-- | :-- | :-- |
| 1 (nhẹ) | Sửa một chỗ: chữ, hằng số, config, màu hoặc vị trí UI, lỗi đã rõ dòng | Làm trực tiếp |
| 2 (vừa) | Một tính năng hoặc lỗi gọn trong một mảng, chưa rõ chỗ sửa | `searcher`, `editor` (medium), `tester` |
| 3 (nặng) | Đụng từ hai mảng (BLE, màn hình, mạng, lưu trữ) trở lên; đổi logic đa luồng BLE/loop, cách đẩy ảnh QSPI, OTA, bảo mật; hoặc `/pipeline` | `searcher`, `planner`, `editor`, `tester`, `reviewer` |

Hỏi đáp thì trả lời thẳng, không gọi subagent.

## Gọi subagent sao cho ít token
- Chỉ gửi 4 mục: `Thinking` (low/medium/high), `Goal` (1-2 câu), `Targets` (file:dòng), `Constraints`. Không chép lịch sử chat.
- Nếu Agent tool có tham số `effort`, đặt nó bằng `Thinking`. Không có thì mức trong file subagent được dùng.
- Kế hoạch trên 25 dòng: agent chính lưu vào `.claude/tmp/plan.md` và chỉ truyền đường dẫn.

## Điểm dừng
`tester` báo lỗi thì trả log cho `editor`, tối đa 2 vòng. Vẫn lỗi thì dừng và báo người dùng.

Agent chính giữ việc commit, push, HANDOFF và báo cáo. Định nghĩa subagent: `.claude/agents/`; môi trường không nạp được thì dùng subagent chung với model và nội dung tương ứng.
