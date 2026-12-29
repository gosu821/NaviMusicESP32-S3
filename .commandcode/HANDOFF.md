# HANDOFF
Cập nhật: 2026-12-29 14:55 bởi Claude
Nhánh: claude/agent-tiers   Commit: xem git log (code firmware vẫn là v8.44)
## Mục tiêu
Lời bài hát cuộn mượt trên JC3248W535EN, nằm đúng khung ở cả 4 hướng xoay.
## Đã làm
- v8.43 (Command Code): cuộn kiểu lò xo, đẩy riêng vùng lời.
- v8.44 (Claude): sửa v8.43 vẽ lời lên đầu màn hình (QSPI bỏ qua RASET). Đã gộp main và phát hành Release v8.44.
- Tách luật: RULES.md (chung), AGENTS.md (DeepSeek, có auto-compact), CLAUDE.md (chia việc 3 tầng theo độ khó, subagent có mức effort). HANDOFF qua git.
- Nhánh claude/agent-tiers: chia tầng theo rủi ro (firmware là một file .ino), thêm luật không đọc trọn .ino và bản đồ file .ino trong RULES.md. Chưa gộp main.
## Đã kiểm tra / chưa kiểm tra
- Đã: CI build v8.44 qua; test giả lập tấm nền đúng 4 hướng.
- Chưa: chạy trên máy thật.
## Lưu ý kỹ thuật
- Hướng 3 (ngang ngược) phải gửi cả màn hình nên không nhanh hơn flush thường.
## Việc tiếp theo
Người dùng thử v8.44 trên máy thật: bật lời, xoay 4 hướng. Lỗi thì xin ảnh và hướng xoay.
