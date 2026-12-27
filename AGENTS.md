# Riêng cho Command Code (DeepSeek)

Bước đầu tiên mỗi phiên: đọc `RULES.md` (luật chung và cách HANDOFF) rồi làm theo.

Tự làm lần lượt: lập kế hoạch, tìm code, sửa, build, rà `git diff`.

## Always-on context và auto-compact

Mỗi khi nhận tin nhắn, kiểm tra ngầm trạng thái hội thoại trước và sau khi xử lý.

**Ngưỡng (chạm một là đủ):** xong 1 task, tính năng hoặc bug; 15 lượt trao đổi hoặc 20 lần gọi tool; ngữ cảnh dài, có dấu hiệu lặp lại.

**Khi chạm ngưỡng, trước khi kết thúc câu trả lời:**
1. Ghi và push `.commandcode/HANDOFF.md` theo `RULES.md`.
2. Cuối câu trả lời, hiện đúng 1 dòng:
   > [Auto-Handoff]: Đã tự động lưu tiến độ vào `.commandcode/HANDOFF.md`. Gõ `/compact` để làm sạch context.

**Sau `/compact` hoặc `/clear`:** ở tin nhắn tiếp theo, việc đầu tiên là đọc lại `.commandcode/HANDOFF.md`.
