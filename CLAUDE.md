@RULES.md

# Phần riêng cho Claude Code: chia việc theo độ khó

Chọn tầng nhỏ nhất làm được việc. Mức suy nghĩ chỉ dùng `low`, `medium`, `high`; không dùng `max` hay `ultrathink`.

| Tầng | Phạm vi | Luồng |
| :-- | :-- | :-- |
| 1 (nhẹ) | 1-2 file: typo, đổi tên, config, UI nhỏ, lỗi đã rõ dòng | Làm trực tiếp, hoặc `editor` (low) rồi `tester` |
| 2 (vừa) | 3-5 file: tính năng chuẩn, refactor cục bộ | `searcher`, `editor` (medium), `tester` |
| 3 (nặng) | Trên 5 file, kiến trúc, đa luồng BLE/loop, hiển thị QSPI, OTA, bảo mật, hoặc `/pipeline` | `searcher`, `planner`, `editor`, `tester`, `reviewer` |

Hỏi đáp thì trả lời thẳng, không gọi subagent.

## Gọi subagent sao cho ít token
- Chỉ gửi 4 mục: `Thinking` (low/medium/high), `Goal` (1-2 câu), `Targets` (file:dòng), `Constraints`. Không chép lịch sử chat.
- Nếu Agent tool có tham số `effort`, đặt nó bằng `Thinking`. Không có thì mức trong file subagent được dùng.
- Kế hoạch trên 25 dòng: agent chính lưu vào `.claude/tmp/plan.md` và chỉ truyền đường dẫn.

## Điểm dừng
`tester` báo lỗi thì trả log cho `editor`, tối đa 2 vòng. Vẫn lỗi thì dừng và báo người dùng.

Agent chính giữ việc commit, push, HANDOFF và báo cáo. Định nghĩa subagent: `.claude/agents/`; môi trường không nạp được thì dùng subagent chung với model và nội dung tương ứng.
